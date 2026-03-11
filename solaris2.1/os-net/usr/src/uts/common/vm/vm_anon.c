/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 * +++++++++++++++++++++++++++++++++++++++++++++++++++++++++
 * 		PROPRIETARY NOTICE (Combined)
 *
 * This source code is unpublished proprietary information
 * constituting, or derived under license from AT&T's UNIX(r) System V.
 * In addition, portions of such source code were derived from Berkeley
 * 4.3 BSD under license from the Regents of the University of
 * California.
 *
 *
 *
 * 		Copyright Notice
 *
 * Notice of copyright on this source code product does not indicate
 * publication.
 *
 * 	(c) 1986, 1987, 1988, 1989, 1990  Sun Microsystems, Inc
 * 	(c) 1983, 1984, 1985, 1986, 1987, 1988, 1989  AT&T.
 *		All rights reserved.
 *
 */

#ident	"@(#)vm_anon.c	1.85	92/08/13 SMI"
/*	From:	SVr4.0	"kernel:vm/vm_anon.c	1.24"		*/

/*
 * VM - anonymous pages.
 *
 * This layer sits immediately above the vm_swap layer.  It manages
 * physical pages that have no permanent identity in the file system
 * name space, using the services of the vm_swap layer to allocate
 * backing storage for these pages.  Since these pages have no external
 * identity, they are discarded when the last reference is removed.
 *
 * An important function of this layer is to manage low-level sharing
 * of pages that are logically distinct but that happen to be
 * physically identical (e.g., the corresponding pages of the processes
 * resulting from a fork before one process or the other changes their
 * contents).  This pseudo-sharing is present only as an optimization
 * and is not to be confused with true sharing in which multiple
 * address spaces deliberately contain references to the same object;
 * such sharing is managed at a higher level.
 *
 * The key data structure here is the anon struct, which contains a
 * reference count for its associated physical page and a hint about
 * the identity of that page.  Anon structs typically live in arrays,
 * with an instance's position in its array determining where the
 * corresponding backing storage is allocated; however, the swap_xlate()
 * routine abstracts away this representation information so that the
 * rest of the anon layer need not know it.  (See the swap layer for
 * more details on anon struct layout.)
 *
 * In the future versions of the system, the association between an
 * anon struct and its position on backing store will change so that
 * we don't require backing store all anonymous pages in the system.
 * This is important for consideration for large memory systems.
 * We can also use this technique to delay binding physical locations
 * to anonymous pages until pageout/swapout time where we can make
 * smarter allocation decisions to improve anonymous klustering.
 *
 * Many of the routines defined here take a (struct anon **) argument,
 * which allows the code at this level to manage anon pages directly,
 * so that callers can regard anon structs as opaque objects and not be
 * concerned with assigning or inspecting their contents.
 *
 * Clients of this layer refer to anon pages indirectly.  That is, they
 * maintain arrays of pointers to anon structs rather than maintaining
 * anon structs themselves.  The (struct anon **) arguments mentioned
 * above are pointers to entries in these arrays.  It is these arrays
 * that capture the mapping between offsets within a given segment and
 * the corresponding anonymous backing storage address.
 */

#define	ANON_DEBUG

#include "sys/types.h"
#include "sys/t_lock.h"
#include "sys/param.h"
#include "sys/systm.h"
#include "sys/mman.h"
#include "sys/time.h"
#include "sys/cred.h"
#include "sys/vnode.h"
#include "sys/cpuvar.h"
#include "sys/swap.h"
#include "sys/tuneable.h"
#include "sys/cmn_err.h"
#include "sys/debug.h"
#include "sys/vtrace.h"
#include "sys/kmem.h"
#include "sys/sysmacros.h"
#include "vm/hat.h"
#include "vm/anon.h"
#include "vm/as.h"
#include "vm/page.h"
#include "vm/seg.h"
#include "vm/pvn.h"
#include "vm/rm.h"

extern int	availsmem;
int anon_debug;

struct	anoninfo anoninfo;

static int npagesteal;

/* Global hash table for (vp, off) -> anon slot */
struct anon *anon_hash[ANON_HASH_SIZE];


/*
 * Global anon slot hash table manipulation.
 */

anon_addhash(ap)
	struct anon *ap;
{
	ASSERT(MUTEX_HELD(&anon_lock));

	ap->an_hash = anon_hash[ANON_HASH(ap->an_vp, ap->an_off)];
	anon_hash[ANON_HASH(ap->an_vp, ap->an_off)] = ap;
}

anon_rmhash(ap)
	struct anon *ap;
{
	struct anon **app;

	ASSERT(MUTEX_HELD(&anon_lock));

	for (app = &anon_hash[ANON_HASH(ap->an_vp, ap->an_off)];
	    *app; app = &((*app)->an_hash)) {
		if (*app == ap) {
			*app = ap->an_hash;
			break;
		}
	}
}

/* Amount of swap space taken from availrmem. */
int mem_resv;
/*
 * Reserve anon space.
 *
 * It's no longer simply a matter of incrementing ani_resv to
 * reserve swap space, we need to check memory-based as well
 * as disk-backed (physical) swap.  The following algorithm
 * is used:
 * 	Check the space on physical swap
 * 		i.e. amount needed < ani_max - ani_resv
 * 	If we are swapping on swapfs check
 *		amount needed < (availrmem - swapfs_minfree) +
 *		    (ani_max - ani_resv)
 * Since the algorithm to check for the quantity of swap space is
 * almost the same as that for reserving it, we'll just use anon_resvmem
 * with a flag to decrement availrmem.
 *
 * Return non-zero on success.
 */
int
anon_resvmem(size, takemem)
	u_int size;
	u_int takemem;
{
	register int spages = btopr(size);
	register int mswap_pages = 0;
	register int pswap_pages = 0;
	extern struct vnode *swapfsvp;
	extern int swapfs_minfree;

	mutex_enter(&anon_lock);
	/*
	 * pswap_pages is the number of pages we can take from
	 * physical (i.e. disk-backed) swap.  If pswap_pages is
	 * negative, this means we've already begun reserving
	 * from memory
	 */
	pswap_pages = anoninfo.ani_max - anoninfo.ani_resv;
	ANON_PRINT(A_RESV,
		"anon_resvmem: spages %d takemem %d pswap %d caller %x\n",
		spages, takemem, pswap_pages, caller(), 0);
	if (spages <= pswap_pages) {
		/*
		 * we have the space on a physical swap
		 */
		if (takemem) {
			/*
			 * Avoid the memory swap checking
			 */
			goto reserve;
		} else {
			mutex_exit(&anon_lock);
			return (1);
		}
	} else if (!swapfsvp) {
		/*
		 * We don't have the space on physical swap
		 * and we're not using swapfs
		 */
		mutex_exit(&anon_lock);
		ANON_PRINT(A_RESV, "anon_resvmem: can resv from phys swap\n",
		    0, 0, 0, 0, 0);
		return (0);
	}

	/*
	 * mswap_pages is the number of pages needed from availrmem
	 */
	mswap_pages = pswap_pages > 0 ? spages - pswap_pages : spages;
	ASSERT(swapfsvp);
	ANON_PRINT(A_RESV, "anon_resvmem: need %d pages from swapfs\n",
	    mswap_pages, 0, 0, 0, 0);

	/*
	 * Since swapfs is available, we can use up to
	 * (availrmem - swapfs_minfree) bytes of physical memory
	 * as reservable swap space
	 */
	mutex_enter(&freemem_lock);
	if (mswap_pages > (availrmem - swapfs_minfree)) {
		/*
		 * Fail if not enough memory
		 */
		mutex_exit(&freemem_lock);
		mutex_exit(&anon_lock);
		ANON_PRINT(A_RESV,
		    "anon_resvmem: not enough space from swapfs\n",
		    0, 0, 0, 0, 0);
		return (0);
	} else if (takemem) {
		/*
		 * Take the memory from the rest of the system.
		 */
		availrmem -= mswap_pages;
		mem_resv += mswap_pages;
		mutex_exit(&freemem_lock);
		anoninfo.ani_free += mswap_pages;
		ANON_PRINT((A_RESV | A_MRESV),
		    "anon_resvmem: took %d pages of availrmem\n",
		    mswap_pages, 0, 0, 0, 0);
	} else
		mutex_exit(&freemem_lock);
reserve:
	if (takemem) {
		anoninfo.ani_resv += spages;
		mutex_enter(&freemem_lock);
		availsmem -= spages;
		mutex_exit(&freemem_lock);
	}
	ASSERT(!mem_resv || mem_resv == anoninfo.ani_resv - anoninfo.ani_max);
	mutex_exit(&anon_lock);
	ASSERT(mem_resv >= 0);
	return (1);
}

/*
 * Give back an anon reservation.
 */
void
anon_unresv(size)
	u_int size;
{
	register u_int spages = btopr(size);
	register u_int mempages = 0;
	u_int resv;
	extern struct vnode *swapfsvp;

	mutex_enter(&freemem_lock);
	availsmem += spages;
	mutex_exit(&freemem_lock);

	mutex_enter(&anon_lock);
	/*
	 * If some of this reservation belonged to swapfs
	 * give it back to availrmem.
	 * ani_resv - ani_max is the amount of availrmem
	 * swapfs has allocated.
	 */
	if (anoninfo.ani_resv > anoninfo.ani_max) {
		ANON_PRINT((A_RESV | A_MRESV),
		    "anon_unresv: growing availrmem by %d pages\n",
		    MIN(anoninfo.ani_resv - anoninfo.ani_max, spages),
			0, 0, 0, 0);
		ASSERT(swapfsvp);
		mempages = MIN(anoninfo.ani_resv - anoninfo.ani_max, spages);
		mutex_enter(&freemem_lock);
		availrmem += mempages;
		mem_resv -= mempages;
		mutex_exit(&freemem_lock);
		anoninfo.ani_free -= mempages;
	}
	anoninfo.ani_resv -= spages;
	ASSERT(!mem_resv || mem_resv == anoninfo.ani_resv - anoninfo.ani_max);
	resv = anoninfo.ani_resv;
	mutex_exit(&anon_lock);
	ASSERT(mem_resv >= 0);
	ANON_PRINT(A_RESV, "anon_unresv: %d, tot %d, caller %x\n",
		spages, resv, caller(), 0, 0);
	if ((int)resv < 0)
		cmn_err(CE_WARN, "anon: reservations below zero?\n");
}

/*
 * Allocate an anon slot.
 */
struct anon *
anon_alloc()
{
	register struct anon *ap;

	ap = (struct anon *) kmem_zalloc(sizeof (*ap), KM_SLEEP);
	anlock_init(ap);
	anlock_enter(ap);
	mutex_enter(&anon_lock);
	if (swap_alloc(ap, SA_ANY)) {
		anoninfo.ani_free--;
		ap->an_refcnt = 1;
		anon_addhash(ap);
		mutex_exit(&anon_lock);
		anlock_exit(ap);
	} else {
		mutex_exit(&anon_lock);
		anlock_exit(ap);
		anlock_destroy(ap);
		kmem_free((caddr_t)ap, sizeof (*ap));
		ap = NULL;
	}
	ANON_PRINT(A_ANON, "anon_alloc: returning ap %x, vp %x, off %x\n",
		ap, ap ? ap->an_vp : NULL, ap ? ap->an_off : NULL, 0, 0);
	return (ap);
}

/*
 * Decrement the reference count of an anon page.
 * If reference count goes to zero, free it and
 * its associated page (if any).
 */
void
anon_decref(ap)
	register struct anon *ap;
{
	register page_t *pp;
	struct vnode *vp;
	u_int off;

	anlock_enter(ap);
	ASSERT(ap->an_refcnt != 0);
	if (ap->an_refcnt == 0)
		cmn_err(CE_PANIC, "anon_decref: slot count 0\n");
	if (--ap->an_refcnt == 0) {
		/*
		 * If there is a page for this anon slot we will need to
		 * call page_abort to get rid of the vp association and
		 * put the page back on the free list as really free.
		 */
		swap_xlate(ap, &vp, &off);

		/* XXX -- unlinked tmpfs file fake anon slot has NULL vp. */
		if (vp == NULL) {
			anlock_exit(ap);
			anlock_destroy(ap);
			kmem_free((caddr_t)ap, sizeof (*ap));
			return;
		}
		/*
		 * Acquire the "exclusive" lock to ensure that any
		 * pending i/o always completes before the swap slot
		 * is freed.
		 */
		pp = page_lookup(vp, off, SE_EXCL);
		if (pp != NULL)
			page_destroy(pp, 0);
		mutex_enter(&anon_lock);
		anon_rmhash(ap);
		swap_free(ap);
		anoninfo.ani_free++;
		mutex_exit(&anon_lock);
		anlock_exit(ap);
		anlock_destroy(ap);
		ANON_PRINT(A_ANON, "anon_decref: free ap %x, vp %x, off %x\n",
		    ap, ap->an_vp, ap->an_off, 0, 0);
		kmem_free((caddr_t)ap, sizeof (*ap));
	} else
		anlock_exit(ap);
}

/*
 * Duplicate references to size bytes worth of anon pages.
 * Used when duplicating a segment that contains private anon pages.
 * This code assumes that procedure calling this one has already used
 * hat_chgprot() to disable write access to the range of addresses that
 * that *old actually refers to.
 */
void
anon_dup(old, new, size)
	register struct anon **old, **new;
	u_int size;
{
	register int i;

	i = btopr(size);
	while (i-- > 0) {
		if ((*new = *old) != NULL) {
			anlock_enter(*new);
			(*new)->an_refcnt++;
			anlock_exit(*new);
		}
		old++;
		new++;
	}
}

/*
 * Free a group of "size" anon pages, size in bytes,
 * and clear out the pointers to the anon entries.
 */
void
anon_free(app, size)
	register struct anon **app;
	u_int size;
{
	register int i;
	struct anon *ap;

	i = btopr(size);
	while (i-- > 0) {
		if ((ap = *app) != NULL) {
			*app = NULL;
			anon_decref(ap);
		}
		app++;
	}
}

/*
 * Return the kept page(s) and protections back to the segment driver.
 */
int
anon_getpage(app, protp, pl, plsz, seg, addr, rw, cred)
	struct anon **app;
	u_int *protp;
	page_t *pl[];
	u_int plsz;
	struct seg *seg;
	caddr_t addr;
	enum seg_rw rw;
	struct cred *cred;
{
	register page_t *pp, **ppp;
	register struct anon *ap = *app;
	struct vnode *vp;
	u_int off;
	int err;

	anlock_enter(ap);
	swap_xlate(ap, &vp, &off);

	/* XXX -- unlinked tmpfs file fake anon slot has NULL vp. */
	if (vp == NULL) {
		anlock_exit(ap);
		return (EFAULT);
	}

	/*
	 * Lookup the page. If page is being paged in,
	 * wait for it to finish as we must return a list of
	 * pages since this routine acts like the VOP_GETPAGE
	 * routine does.
	 */
	if (pl != NULL && (pp = page_lookup(vp, off, SE_SHARED))) {
		if (ap->an_refcnt == 1)
			*protp = PROT_ALL;
		else
			*protp = PROT_ALL & ~PROT_WRITE;
		pl[0] = pp;
		pl[1] = NULL;
		anlock_exit(ap);
		return (0);
	}

	/*
	 * Simply treat it as a vnode fault on the anon vp.
	 */

	TRACE_3 (TR_FAC_VM, TR_ANON_GETPAGE,
		"anon_getpage:seg %x addr %x vp %x",
		seg, addr, vp);

	err = VOP_GETPAGE(vp, (offset_t)off, PAGESIZE, protp, pl, plsz,
	    seg, addr, rw, cred);

	if (err == 0 && pl != NULL) {
		if (ap->an_refcnt != 1)
			*protp &= ~PROT_WRITE;	/* make read-only */
	}
	anlock_exit(ap);
	return (err);
}

/*
 * Turn a reference to an object or shared anon page
 * into a private page with a copy of the data from the
 * original page which is always locked by the caller.
 * This routine unloads the translation and unlocks the
 * original page, if it isn't being stolen, before returning
 * to the caller.
 *
 * NOTE:  The original anon slot is not freed by this routine
 *	  It must be freed by the caller while holding the
 *	  "anon_map" lock to prevent races which can occur if
 *	  a process has multiple lwps in its address space.
 */
page_t *
anon_private(app, seg, addr, opp, oppflags, cred)
	struct anon **app;
	struct seg *seg;
	caddr_t addr;
	page_t *opp;
	u_int oppflags;
	struct cred *cred;
{
	register struct anon *old = *app;
	register struct anon *new;
	register page_t *pp;
	struct vnode *vp;
	u_int off;
	page_t *anon_pl[1 + 1];
	int err;

	if (oppflags & STEAL_PAGE)
		ASSERT(se_excl_assert(&opp->p_selock));
	else
		ASSERT(se_assert(&opp->p_selock));

	CPU_STAT_ADD_K(CPU, cpu_vminfo.cow_fault, 1);

	new = anon_alloc();
	if (new == (struct anon *)NULL) {
		rm_outofanon();
		page_unlock(opp);
		return ((page_t *)NULL);	/* out of swap space */
	}
	*app = new;

	anlock_enter(new);
	swap_xlate(new, &vp, &off);

	if ((oppflags & STEAL_PAGE) && page_rename(opp, vp, off)) {
		pp = opp;
		TRACE_5 (TR_FAC_VM, TR_ANON_PRIVATE,
			"anon_private:seg %x addr %x pp %x vp %x off %x",
			seg, addr, pp, vp, off);
		hat_setmod(pp);
		/*
		 * If original page is ``locked'', transfer
		 * the lock from a "cowcnt" to a "lckcnt" since
		 * we know that it is not a private page.
		 */
		if (oppflags & LOCK_PAGE)
			page_pp_useclaim(pp, pp, 1);
		npagesteal++;
		anlock_exit(new);
		return (pp);
	}

	/*
	 * Call the VOP_GETPAGE routine to create the page, thereby
	 * enabling the vnode driver to allocate any filesystem
	 * space (e.g., disk block allocation for UFS).  This also
	 * prevents more than one page from being added to the
	 * vnode at the same time.
	 */
	err = VOP_GETPAGE(vp, (offset_t)off, PAGESIZE, (u_int *)NULL,
	    anon_pl, PAGESIZE, seg, addr, S_CREATE, cred);
	if (err) {
		*app = old;
		anlock_exit(new);
		anon_decref(new);
		page_unlock(opp);
		return ((page_t *)NULL);
	}
	pp = anon_pl[0];

	/*
	 * Now copy the contents from the original page,
	 * which is locked and loaded in the MMU by
	 * the caller to prevent yet another page fault.
	 */
	ppcopy(opp, pp);		/* XXX - should set mod bit in here */

	hat_setmod(pp);			/* mark as modified */

	anlock_exit(new);
	/*
	 * If the original page was locked, we need
	 * to move the lock to the new page.
	 * If we did not have an anon page before,
	 * page_pp_useclaim should expect opp
	 * to have a cowcnt instead of lckcnt.
	 */
	if (oppflags & LOCK_PAGE)
		page_pp_useclaim(opp, pp, old == NULL);

	/*
	 * Unload the old translation.
	 */
	hat_unload(seg->s_as, addr, PAGESIZE);

	/*
	 * Ok, now release the lock on the original page,
	 * or else the process will sleep forever in
	 * anon_decref() waiting for the "exclusive" lock
	 * on the page.
	 */
	page_unlock(opp);

	/*
	 * NOTE:  The original anon slot must be freed by the
	 * caller while holding the "anon_map" lock, if we
	 * copied away from an anonymous page.
	 */
	return (pp);
}

/*
 * Allocate a private zero-filled anon page.
 */
page_t *
anon_zero(seg, addr, app, cred)
	struct seg *seg;
	caddr_t addr;
	struct anon **app;
	struct cred *cred;
{
	register struct anon *ap;
	register page_t *pp;
	struct vnode *vp;
	u_int off;
	page_t *anon_pl[1 + 1];
	int err;

	*app = ap = anon_alloc();
	if (ap == NULL) {
		rm_outofanon();
		return ((page_t *)NULL);
	}
	anlock_enter(ap);
	swap_xlate(ap, &vp, &off);

	/*
	 * Call the VOP_GETPAGE routine to create the page, thereby
	 * enabling the vnode driver to allocate any filesystem
	 * dependent structures (e.g., disk block allocation for UFS).
	 * This also prevents more than on page from being added to
	 * the vnode at the same time since it is locked.
	 */
	err = VOP_GETPAGE(vp, (offset_t)off, PAGESIZE, (u_int *)NULL,
	    anon_pl, PAGESIZE, seg, addr, S_CREATE, cred);
	if (err) {
		*app = NULL;
		anlock_exit(ap);
		anon_decref(ap);
		return ((page_t *)NULL);
	}
	pp = anon_pl[0];

	pagezero(pp, 0, PAGESIZE);	/* XXX - should set mod bit */
	page_downgrade(pp);
	CPU_STAT_ADD_K(CPU, cpu_vminfo.zfod, 1);
	hat_setmod(pp);		/* mark as modified so pageout writes back */
	anlock_exit(ap);
	return (pp);
}

static struct anon_map *anonmap_freelist;
static int anonmap_freeincr = 21;

/*
 * Allocate and initialize an anon_map structure for seg
 * associating the given swap reservation with the new anon_map.
 */
struct anon_map *
anonmap_alloc(size, swresv)
	u_int size;
	u_int swresv;
{
	struct anon_map *amp;		/* XXX - For locknest */

	mutex_enter(&anon_kmemlock);
	amp = (struct anon_map *) kmem_fast_alloc((caddr_t *)&anonmap_freelist,
	    sizeof (*anonmap_freelist), anonmap_freeincr, KM_SLEEP);
	mutex_exit(&anon_kmemlock);

	mutex_init(&amp->lock, "anon map lock", MUTEX_DEFAULT, NULL);
	mutex_init(&amp->serial_lock, "anon map serial lock", MUTEX_DEFAULT,
		NULL);
	amp->refcnt = 1;
	amp->size = size;
	amp->anon = (struct anon **)
	    kmem_zalloc((u_int)btopr(size) * sizeof (struct anon *), KM_SLEEP);
	amp->swresv = swresv;
	return (amp);
}

void
anonmap_free(amp)
	struct anon_map *amp;
{
	ASSERT(amp->anon);
	ASSERT(amp->refcnt == 0);

	kmem_free((caddr_t)amp->anon,
	    btopr(amp->size) * sizeof (struct anon *));
	mutex_enter(&anon_kmemlock);
	kmem_fast_free((caddr_t *)&anonmap_freelist, (caddr_t)amp);
	mutex_exit(&anon_kmemlock);
}
