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
 * 	(c) 1986, 1987, 1988, 1989, 1990, 1991  Sun Microsystems, Inc
 * 	(c) 1983, 1984, 1985, 1986, 1987, 1988, 1989  AT&T.
 *		All rights reserved.
 *
 */

#ident	"@(#)vm_page.c	1.113	92/09/23 SMI"
/*	From:	SVr4.0	"kernel:vm/vm_page.c	1.52"		*/

/*
 * VM - physical page management.
 */

#include <sys/types.h>
#include <sys/t_lock.h>
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/errno.h>
#include <sys/time.h>
#include <sys/vnode.h>
#include <sys/vm.h>
#include <sys/vtrace.h>
#include <sys/swap.h>
#include <sys/cmn_err.h>
#include <sys/tuneable.h>
#include <sys/sysmacros.h>
#include <sys/cpuvar.h>
#include <sys/debug.h>

#include <vm/hat.h>
#include <vm/anon.h>
#include <vm/page.h>
#include <vm/seg.h>
#include <vm/pvn.h>
#include <vm/seg_kmem.h>

extern int needfree;
static int nopageage = 1;

static u_int max_page_get;	/* max page_get request size in pages */
static u_int freemem_wait;	/* someone waiting for freemem */
static u_int total_pages = 0;	/* total number of pages */

kcondvar_t freemem_cv;

/*
 * freemem_lock protects all freemem variables:
 * availsmem, availrmem, pages_pp_locked and pages_pp_kernel.
 */
kmutex_t freemem_lock;
int availrmem;
int availsmem;

u_int pages_pp_locked = 0;	/* physical pages actually locked */
u_int pages_pp_claimed = 0;	/* physical pages reserved */
u_int pages_pp_kernel = 0;	/* physical page locks by kernel */
u_int kvp_pages = 0;		/* number of pages allocated for the kernel */

int fault_type;			/* used by sun4/110 to allocate pages */

static void page_unfree(page_t *);
extern void	call_debug(char *);

#ifdef PAGE_DEBUG

int do_checks = 0;
int do_check_free = 1;
int do_check_list = 1;
int do_check_pp = 1;

static void page_free_check();
static void page_list_check();
static void page_pp_check();

#define	CHECKFREE()	if (do_checks && do_check_free) page_free_check()
#define	CHECKLIST(pp)	if (do_checks && do_check_list) page_list_check(pp)
#define	CHECKPP(pp)	if (do_checks && do_check_pp) page_pp_check(pp)

#else /* PAGE_DEBUG */

#define	CHECKFREE()
#define	CHECKLIST(pp)
#define	CHECKPP(pp)

#endif /* PAGE_DEBUG */

/*
 * Set to non-zero to avoid reclaiming pages which are
 * busy being paged back until the i/o is completed.
 */
int nopagereclaim = 0;

/*
 * The logical page free list is maintained as two physical lists.
 * The free list contains those pages that should be reused first.
 * The cache list contains those pages that should remain unused as
 * long as possible so that they might be reclaimed.
 *
 * The implementation of the free list is machine dependent.
 * page_freelist_add(), page_freelist_sub(), get_page_freelist()
 * are the interface to the machine dependent implementation.
 */

extern page_t **get_page_freelist();

static page_t *page_cachelist;		/* cache list of free pages */
static int page_freelist_size;		/* size of free list */
static int page_cachelist_size;		/* size of cache list */

page_t *pages;				/* array of all page structures */
page_t *epages;				/* end of all pages */
struct memseg *memsegs = NULL;		/* list of memory segments */
static struct memseg *last_memseg;	/* cache of last segment accessed */

#define	PAGE_LOCK_MAXIMUM \
	((1 << (sizeof (((page_t *)0)->p_lckcnt) * NBBY)) - 1)

/*
 * Fields in this data structure are always protected by the
 * "page_freelock" except in the PAGE_HASH_SEARCH() macro.
 * The fields modified by PAGE_HASH_SEARCH() are not protected, but just
 * used as statistics.
 */
static struct page_tcnt {
	int	pc_free_cache;		/* free's into cache list */
	int	pc_free_dontneed;	/* free's with dontneed */
	int	pc_free_pageout;	/* free's from pageout */
	int	pc_free_free;		/* free's into free list */
	int	pc_get_cache;		/* get's from cache list */
	int	pc_get_free;		/* get's from free list */
	int	pc_reclaim;		/* reclaim's */
	int	pc_abortfree;		/* abort's of free pages */
	int	pc_find_hit;		/* find's that find page */
	int	pc_find_miss;		/* find's that don't find page */
#define	PC_HASH_CNT	(2*PAGE_HASHAVELEN)
	int	pc_find_hashlen[PC_HASH_CNT+1];
} pagecnt;


#define	PAGE_HASH_SEARCH(pp, vp, off) { \
	for ((pp) = page_hash[PAGE_HASHFUNC((vp), (off))]; (pp); \
	    (pp) = (pp)->p_hash, len++) { \
		if ((pp)->p_vnode == (vp) && (pp)->p_offset == (off)) \
			break; \
	} \
	if ((pp) != NULL) \
		pagecnt.pc_find_hit++; \
	else \
		pagecnt.pc_find_miss++; \
	if (len > PC_HASH_CNT) \
		len = PC_HASH_CNT; \
	pagecnt.pc_find_hashlen[len]++; \
}

/*
 * Initialize the physical page structures.
 * Since we cannot call the dynamic memory allocator yet,
 * we have startup() allocate memory for the page
 * structs, the hash tables and memseg struct for us.
 * num is the number of page structures and base is the
 * physical page number to be associated with the first page.
 *
 * NOTE:  We insist on being called with increasing (but not necessarily
 * contiguous) physical addresses and with contiguous page structures.
 */
void
page_init(pp, num, base, memseg)
	register page_t *pp;
	u_int num, base;
	register struct memseg *memseg;
{
	register struct memseg *tseg;
	u_int pnum;

	/*
	 * XXX:	Should probably store additional information.
	 */
	TRACE_2 (TR_FAC_VM, TR_PAGE_INIT,
		"page_init:pp %x num %d", pp, num);

	/*
	 * Store away info in globals.  These can be used to walk the
	 * page struct array linearly since all the page structures in
	 * the system are allocated contiguously, although they can
	 * represent discontiguous physical pages.
	 */
	if (pages == (page_t *)NULL)
		pages = pp;
	epages = &pp[num];

	/*
	 * Add this segment to the list of physical memory.
	 */
	if (memsegs == (struct memseg *)NULL)
		memsegs = memseg;
	else {
		for (tseg = memsegs; tseg->next != (struct memseg *)NULL;
		    tseg = tseg->next)
			;
		ASSERT(tseg->pages_base < base);
		ASSERT(tseg->epages == pp);
		tseg->next = memseg;
	}
	memseg->next = (struct memseg *)NULL;
	/*
	 * Initialize the segment cache.
	 */
	last_memseg = memseg;
	/*
	 * Fill in segment info.
	 */
	memseg->pages = pp;
	memseg->epages = &pp[num];
	memseg->pages_base = base;
	memseg->pages_end = base + num * (PAGESIZE/MMU_PAGESIZE);

	/*
	 * Arbitrarily limit the max page_get request
	 * to 1/2 of the page structs we have.
	 */
	total_pages += num;
	max_page_get = total_pages / 2;

	/*
	 * The physical space for the pages array
	 * representing ram pages has already been
	 * allocated.  Here we initialize each lock
	 * in the page structure.  These page structures
	 * will be freed in memialloc().
	 */
	pnum = base;
	for (; pp < epages; pp++) {
		/*
		 * Initialize and acquire the write version
		 * of the per-page readers/writer lock.
		 */
		se_init(&pp->p_selock, "page selock", SE_DEFAULT, DEFAULT_WT);

		/*
		 * Initialize the semaphore and the mutex.
		 */
		sema_init(&pp->p_iolock, 1, "page iolock",
		    SEMA_DEFAULT, DEFAULT_WT);

		/*
		 * Initialize physical page number.
		 */
		pp->p_pagenum = pnum++;
	}


	/*
	 * Verify that the hashing stuff has been initialized (machdep.c).
	 */
	if (page_hash == NULL || page_hashsz == 0)
		cmn_err(CE_PANIC, "page_init");

#if defined(lint) && defined(PAGE_DEBUG)
	page_print(pp);
#endif /* lint && PAGE_DEBUG */
}

/*
 * Find a page representing the specified [vp, offset].
 * If we find the page but it is intransit coming in,
 * it will have an "exclusive" lock and we wait for
 * the i/o to complete.  A page found on the free list
 * is always reclaimed and then locked.  On success, the page
 * is locked, its data is valid and it isn't on the free
 * list, while a NULL is returned if the page doesn't exist.
 */
page_t *
page_lookup(vp, off, se)
	struct vnode *vp;
	u_int off;
	register se_t se;
{
	register page_t *pp;
	register int len = 0;
	register se_t ose = se;

	/*
	 * Acquire the shared version of the "page_idlock" since
	 * we have to search the hash list.  Hashed pages can't
	 * change identity when this lock is held.
	 */
	page_idlock_enter(SE_SHARED);
top:
	PAGE_HASH_SEARCH(pp, vp, off);
	if (pp != NULL) {
		/*
		 * If "nopagereclaim" is set and the "shared" lock
		 * is requested then we must not reclaim a page
		 * involved in i/o, so acquire the "exclusive"
		 * lock to ensure that the caller is blocked
		 * until the i/o completes.
		 */
		if (nopagereclaim && se == SE_SHARED)
			se = SE_EXCL;

		if (!page_lock(pp, se))
			goto top;

		if (nopagereclaim && ose == SE_SHARED)
			page_downgrade(pp);
	}
	page_idlock_exit();
	return (pp);
}


/*
 * Search the hash list for the page representing the
 * specified [vp, offset] and return it locked.  Skip
 * free pages and pages that cannot be locked as requested.
 * Used while attempting to kluster pages.
 */
page_t *
page_lookup_nowait(vp, off, se)
	struct vnode *vp;
	register u_int off;
	register se_t se;
{
	register page_t *pp;
	register int len = 0;

	page_idlock_enter(SE_SHARED);	/* to search the hash list   */

	PAGE_HASH_SEARCH(pp, vp, off);
	if (pp == NULL || pp->p_free)
		pp = NULL;
	else {
		if (!page_trylock(pp, se))
			pp = NULL;
		else {
			if (pp->p_free) {
				page_unlock(pp);
				pp = NULL;
			}
		}
	}
	page_idlock_exit();
	return (pp);
}

/*
 * Search the hash list for a page with the specified [vp, off]
 * that is known to exist and is already locked.  This routine
 * is typically used by segment SOFTUNLOCK routines.
 */
page_t *
page_find(vp, off)
	register struct vnode *vp;
	register u_int off;
{
	register page_t *pp;
	register int len = 0;

	page_idlock_enter(SE_SHARED);	/* to search the hash list */
	PAGE_HASH_SEARCH(pp, vp, off);
	page_idlock_exit();

	ASSERT(pp != NULL);
	ASSERT(se_assert(&pp->p_selock) || panicstr);
	return (pp);
}

/*
 * Determine whether a page with the specified [vp, off]
 * currently exists in the system.  Obviously this should
 * only be considered as a hint since nothing prevents the
 * page from disappearing or appearing immediately after
 * the return from this routine.
 */
int
page_exists(vp, off)
	register struct vnode *vp;
	register u_int off;
{
	register page_t *pp;
	register int len = 0;

	page_idlock_enter(SE_SHARED);	/* to search the hash list */
	PAGE_HASH_SEARCH(pp, vp, off);
	page_idlock_exit();
	return (pp != NULL);
}

/*
 * Find a device page representing the specified [vp, offset].  This is
 * similar to page_lookup, but we don't do the "nopagereclaim" hack,
 * since these pages are really devpages and always have at least one
 * "shared" lock on them.  A page found on the free list is an error
 * (devpages can't be on the free list).  On success, the page is locked
 * as requested, while a NULL is returned if the page doesn't exist.
 *
 * Used only be devpage_lookup().
 */
page_t *
page_lookup_dev(vp, off, se)
	struct vnode *vp;
	u_int off;
	register se_t se;
{
	register page_t *pp;
	register int len = 0;

	/*
	 * Acquire the shared version of the "page_idlock" since
	 * we have to search the hash list.  Hashed pages can't
	 * change identity when this lock is held.
	 */
	page_idlock_enter(SE_SHARED);
top:
	PAGE_HASH_SEARCH(pp, vp, off);
	if (pp != NULL) {
		if (pp->p_free) {
			page_idlock_exit();
			cmn_err(CE_PANIC, "page_lookup_dev: free page");
		}

		if (!page_lock(pp, se))
			goto top;
	}
	page_idlock_exit();
	return (pp);
}

/*
 * Create enough pages for "bytes" worth of data starting at
 * "off" in "vp".
 *
 *	Where flag must be one of:
 *
 *		PG_EXCL:	Exclusive create (fail if any page already
 *				exists in the page cache) which does not
 *				wait for memory to become available.
 *
 *		PG_WAIT:	Non-exclusive create which can wait for
 *				memory to become available.
 *
 *		PG_PHYSCONTIG:	Allocate physically contiguous pages.
 *				(Not Supported)
 *
 * A doubly linked list of pages is returned to the caller.  Each page
 * on the list has the "exclusive" (p_selock) lock and "iolock" (p_iolock)
 * lock.
 */
page_t *
page_create(vp, off, bytes, flags)
	struct vnode *vp;
	register u_int off;
	u_int bytes;
	u_int flags;
{
	page_t *plist = NULL;
	register int npages;
	register u_int found_on_free = 0;
	u_int pages_req;

	TRACE_5 (TR_FAC_VM, TR_PAGE_CREATE_START,
		"page_create_start:vp %x off %x bytes %u flags %x freemem %d",
		vp, off, bytes, flags, freemem);

	ASSERT(flags != 0 && (flags & PG_PHYSCONTIG) == 0);
	ASSERT(bytes != 0 && vp != NULL);

	if ((flags & PG_EXCL) == 0 && (flags & PG_WAIT) == 0)
		cmn_err(CE_PANIC, "page_create: invalid flags");

	pages_req = npages = btopr(bytes);
	/*
	 * Try to see whether request is too large to *ever* be
	 * satisfied, in order to prevent deadlock.  We arbitrarily
	 * decide to limit maximum size requests to max_page_get.
	 */
	if (npages >= max_page_get) {
		TRACE_4 (TR_FAC_VM, TR_PAGE_CREATE_TOOBIG,
		"page_create_toobig:vp %x off %x npages %d max_page_get %d",
			vp, off, npages, max_page_get);
		return (plist);
	}

	/*
	 * XXX - Removed support for allocating physically
	 *	 contiguous memory.
	 */

	/*
	 * Wait until there are enough free pages to satisfy our
	 * entire request.
	 * We set needfree += npages before prodding pageout, to make sure
	 * it does real work when npages > lotsfree > freemem.
	 */

	mutex_enter(&freemem_lock);
	while (freemem < npages) {
		if ((flags & PG_WAIT) == 0) {
			TRACE_4 (TR_FAC_VM, TR_PAGE_CREATE_NOMEM,
			"page_create_nomem:vp %x off %x npages %d freemem %d",
				vp, off, npages, freemem);
			mutex_exit(&freemem_lock);
			return (plist);
		}
		/*
		 * There's nothing immediate waiting to become available.
		 * Turn the pageout daemon loose to find something.
		 */

		needfree += npages;
		TRACE_1 (TR_FAC_VM, TR_PAGEOUT_CV_SIGNAL,
			"pageout_cv_signal:freemem %d", freemem);
		cv_signal(&proc_pageout->p_cv);
		freemem_wait++;

		TRACE_4 (TR_FAC_VM, TR_PAGE_CREATE_SLEEP_START,
		"page_create_sleep_start:vp %x off %x freemem %d needfree %d",
			vp, off, freemem, needfree);
		cv_wait(&freemem_cv, &freemem_lock);
		needfree -= npages;

		TRACE_4 (TR_FAC_VM, TR_PAGE_CREATE_SLEEP_END,
		"page_create_sleep_end:vp %x off %x freemem %d needfree %d",
			vp, off, freemem, needfree);
	}

	freemem -= npages;
	TRACE_3 (TR_FAC_VM, TR_PAGE_CREATE_SUCCESS,
		"page_create_success:vp %x off %x freemem %d",
		vp, off, freemem);

	/*
	 * If satisfying this request has left us with too little
	 * memory, start the wheels turning to get some back.  The
	 * first clause of the test prevents waking up the pageout
	 * daemon in situations where it would decide that there's
	 * nothing to do.
	 *
	 * XXX: Check against lotsfree rather than desfree?
	 */
	if (nscan < desscan && freemem < desfree) {
		TRACE_1 (TR_FAC_VM, TR_PAGEOUT_CV_SIGNAL,
			"pageout_cv_signal:freemem %d", freemem);
		cv_signal(&proc_pageout->p_cv);
	}
	mutex_exit(&freemem_lock);

	/*
	 * Acquire the write version of the "page_idlock", pull
	 * pages off the free list and build the return list.
	 */
	page_idlock_enter(SE_EXCL);
	while (npages--) {
		register page_t *pp;
		register page_t **ppl;
		register int len = 0;

		/*
		 * Acquire the page free list lock.
		 */
	top:
		page_freelock_enter();
		PAGE_HASH_SEARCH(pp, vp, off);
		if (pp == NULL) {
			ppl = get_page_freelist();
			pp = *ppl;
			if (pp == NULL) {
				pp = *(ppl = &page_cachelist);
				if (pp == NULL)
					cmn_err(CE_PANIC,
					    "page_create: out of memory");
				ASSERT(pp->p_age == 0);
			}

			TRACE_5 (TR_FAC_VM, TR_PAGE_CREATE_ALLOC,
			"page_create_alloc:pp %x vp %x off %x plist %x age %x",
				pp, pp->p_vnode, pp->p_offset,
				plist, pp->p_age);

			if (pp->p_age) {
				page_freelist_sub(pp);
				pagecnt.pc_get_free++;
				page_freelist_size--;
			} else {
				page_sub(&page_cachelist, pp);
				pagecnt.pc_get_cache++;
				page_cachelist_size--;
				if (pp->p_vnode) {
					/* destroy old vnode association */
					page_hashout(pp);
				}
			}
			ASSERT(pp->p_vnode == NULL);
			ASSERT(pp->p_mapping == NULL);
			pp->p_free = pp->p_age = 0;
			page_freelock_exit();

			/*
			 * Now acquire the "exclusive" lock on the page.
			 */
			(void) page_lock(pp, SE_EXCL);	/* can't fail */

			/*
			 * The "hat_mutex" need not be acquired to set
			 * the following bits since the page is not hashed
			 * and was on the free list (i.e., has no mappings).
			 */
			pp->p_nrm = 0;
			/* protect against immediate pageout */
			PP_SETREF(pp);
			page_hashin(pp, vp, off);
			found_on_free++;
		} else {
			if (flags & PG_EXCL) {
				page_freelock_exit();
				page_idlock_exit();
				while (plist != NULL) {
					pp = plist;
					page_sub(&plist, pp);
					page_io_unlock(pp);
					page_destroy(pp, 0);
				}
				goto fail;
			}
			ASSERT(flags & PG_WAIT);

			if (pp->p_free) {
				ASSERT(pp->p_age == 0);
				page_sub(&page_cachelist, pp);
				pagecnt.pc_get_cache++;
				page_cachelist_size--;
				pp->p_free = 0;
				found_on_free++;
			}
			page_freelock_exit();

			/*
			 * Start all over again if we blocked trying
			 * to acquire a lock on the page.
			 */
			if (!page_lock(pp, SE_EXCL))
				goto top;
		}
		page_io_lock(pp);

		/*
		 * Add page to end of page list.
		 */
		page_add(&plist, pp);
		plist = plist->p_next;
		off += PAGESIZE;
	}
	page_idlock_exit();

fail:
	mutex_enter(&freemem_lock);
	freemem += pages_req - found_on_free;
	if (vp == &kvp)
		kvp_pages += pages_req;

	fault_type = 0;
	mutex_exit(&freemem_lock);

	CHECKFREE();
	return (plist);
}

/*
 * Put page on the "free" list.  The free list is really two
 * circular lists with page_freelist and page_cachelist pointers
 * into the middle of the lists.
 */
void
page_free(pp, dontneed)
	register page_t *pp;
	int dontneed;
{
	register struct vnode *vp;

	ASSERT((se_excl_assert(&pp->p_selock) &&
	    !page_iolock_assert(pp)) || panicstr);

	page_freelock_enter();
	if (pp->p_free)
		cmn_err(CE_PANIC, "page_free: page %x is free", pp);

	vp = pp->p_vnode;

	/*
	 * The page_struct_lock need not be acquired to examine these
	 * fields since the page has an "exclusive" lock.
	 */
	if (pp->p_mapping != NULL || pp->p_lckcnt != 0 || pp->p_cowcnt != 0)
		cmn_err(CE_PANIC, "page_free");

	mutex_enter(&freemem_lock);
	/*
	 * Now we add the page to the head of the free list.
	 * But if this page is associated with a paged vnode
	 * then we adjust the head forward so that the page is
	 * effectively at the end of the list.
	 */
	freemem++;
	pp->p_free = 1;
	hat_clrrefmod(pp);
	if (vp == NULL) {
		/*
		 * Page has no identity, put it on the free list.
		 */
		pp->p_age = 1;
		page_freelist_size++;
		page_freelist_add(pp);
		pagecnt.pc_free_free++;
		TRACE_5 (TR_FAC_VM, TR_PAGE_FREE_FREE,
			"page_free_free:\
pp %x vp %x off %x dontneed %x freemem %x",
			pp, vp, pp->p_offset, dontneed, freemem);
	} else {
		pp->p_age = 0;
		page_cachelist_size++;
		page_add(&page_cachelist, pp);
		if (!dontneed || nopageage) {
			/* move it to the tail of the list */
			page_cachelist = page_cachelist->p_next;
			pagecnt.pc_free_cache++;
			TRACE_5 (TR_FAC_VM, TR_PAGE_FREE_CACHE_TAIL,
				"page_free_cache_tail:\
pp %x vp %x off %x dontneed %x freemem %x",
				pp, vp, pp->p_offset, dontneed, freemem);
		} else {
			pagecnt.pc_free_dontneed++;
			TRACE_5 (TR_FAC_VM, TR_PAGE_FREE_CACHE_HEAD,
				"page_free_cache_head:\
pp %x vp %x off %x dontneed %x freemem %x",
				pp, vp, pp->p_offset, dontneed, freemem);
		}
	}
	page_unlock(pp);

	if (freemem_wait) {
		freemem_wait = 0;
		cv_broadcast(&freemem_cv);
	}
	mutex_exit(&freemem_lock);
	page_freelock_exit();
	CHECKFREE();
}

static int free_pages = 0;

void
free_vp_pages(vp, off, len)
	register struct vnode *vp;
	register u_int off;
	u_int len;
{
	extern int swap_in_range();
	register page_t *pp, *epp;
	register u_int eoff;

	eoff = off + len;

	if (free_pages == 0)
		return;
	if (swap_in_range(vp, off, len))
		return;

	/*
	 * Acquire the shared version of the "page_idlock" since
	 * we are going through the "vp" list.
	 */
	page_idlock_enter(SE_SHARED);
	if ((pp = epp = vp->v_pages) != 0) {
		do {
			ASSERT(pp->p_vnode == vp);
			if (pp->p_offset < off || pp->p_offset >= eoff)
				continue;
			/* XXX - somebody needs to handle these (pageout) */
			if (PP_ISMOD(pp) || pp->p_mapping)
				continue;
			page_freelock_enter();
			if (pp->p_free || !page_trylock(pp, SE_EXCL)) {
				page_freelock_exit();
				continue;
			}
			page_freelock_exit();

			/*
			 * The page_struct_lock need not be acquired to
			 * examine these fields since the page has an
			 * "exclusive" lock.
			 */
			if (pp->p_lckcnt != 0 || pp->p_cowcnt != 0 ||
			    pp->p_mapping) {
				page_unlock(pp);
				continue;
			}
			page_free(pp, 0);
		} while ((pp = pp->p_vpnext) != epp);
	}
	page_idlock_exit();
}

/*
 * Reclaim the given page from the free list to vp list,
 * returns 1 on success or 0 on failure.
 *
 * The page is unlocked if it can't be reclaimed (when freemem == 0)
 * from the free list.
 */
/* static */
int
page_reclaim(pp)
	register page_t *pp;
{
	struct cpu *cpup;
	int retval;

	ASSERT(se_assert(&page_idlock) && MUTEX_HELD(&page_freelock));
	ASSERT(se_assert(&pp->p_selock) && pp->p_free);

	mutex_enter(&freemem_lock);

	/*
	 * If freemem is 0, we cannot reclaim this page from the
	 * freelist, so release the lock on the page, "page_freelock"
	 * and "page_idlock" before blocking.
	 */
	if (freemem == 0) {
		register se_t se;

		page_unlock(pp);
		page_freelock_exit();
		if (se_shared_lock(&page_idlock))
			se = SE_SHARED;
		else
			se = SE_EXCL;

		/*
		 * Wakeup anybody waiting for "page_idlock" and
		 * release the "freemem" lock.
		 */
		page_idlock_exit();
		freemem_wait++;
		cv_wait(&freemem_cv, &freemem_lock);

		/*
		 * Give up the "freemem" lock before acquiring the
		 * page_idlock and page_freelock to avoid a lock
		 * ordering problem.
		 */
		mutex_exit(&freemem_lock);
		page_idlock_enter(se);
		page_freelock_enter();
		retval = 0;
	} else {
		page_unfree(pp);
		pagecnt.pc_reclaim++;
		mutex_exit(&freemem_lock);

		cpup = CPU;
		CPU_STAT_ENTER(cpup);
		CPU_STAT_ADDQ(cpup, cpu_vminfo.pgrec, 1);
		CPU_STAT_ADDQ(cpup, cpu_vminfo.pgfrec, 1);
		CPU_STAT_EXIT(cpup);
		retval = 1;
	}
	return (retval);
}

/*
 * Remove the page from the free list.
 */
static void
page_unfree(pp)
	register page_t *pp;
{
	ASSERT(se_assert(&page_idlock) && MUTEX_HELD(&page_freelock));
	ASSERT(se_assert(&pp->p_selock) && pp->p_free);
	ASSERT(MUTEX_HELD(&freemem_lock));

	if (pp->p_age) {
		page_freelist_sub(pp);
		page_freelist_size--;
		TRACE_3 (TR_FAC_VM, TR_PAGE_UNFREE_FREE,
			"page_unfree_free:pp %x age %x freelist_size %d",
			pp, pp->p_age, page_freelist_size);
	} else {
		page_sub(&page_cachelist, pp);
		page_cachelist_size--;
		TRACE_3 (TR_FAC_VM, TR_PAGE_UNFREE_CACHE,
			"page_unfree_cache:pp %x age %x cachelist_size %d",
			pp, pp->p_age, page_cachelist_size);
	}
	pp->p_free = pp->p_age = 0;
	freemem--;
}

/*
 * Destroy identity of the page and put it back on
 * the page free list.  Assumes that the caller has
 * acquired the "exclusive" lock on the page.
 */
void
page_destroy(pp, dontfree)
	register page_t *pp;
	int dontfree;
{
	ASSERT((se_excl_assert(&pp->p_selock) &&
	    !page_iolock_assert(pp)) || panicstr);

	TRACE_3 (TR_FAC_VM, TR_PAGE_DESTROY,
		"page_destroy:pp %x vp %x offset %x",
		pp, pp->p_vnode, pp->p_offset);

	if (pp->p_vnode == &kvp)
		kvp_pages--;

	/*
	 * Unload translations, if any.
	 */
	hat_pageunload(pp);

	/*
	 * Acquire the exclusive version of the "page_idlock"
	 * since we're going to change the page's name.
	 */
	page_idlock_enter(SE_EXCL);
	page_hashout(pp);

	/*
	 * The "hat_mutex" need not be acquired to set
	 * the following bits since the page is not hashed
	 * and has no mappings.
	 */
	pp->p_nrm = 0;
	pp->p_mapping = NULL;

	if (!dontfree) {
		/*
		 * Acquire the "freemem_lock" for availsmem, availrmem
		 * and pages_pp_locked. The page_struct_lock need not be
		 * acquired for lckcnt and cowcnt since the page has an
		 * "exclusive" lock.
		 */
		mutex_enter(&freemem_lock);
		if (pp->p_lckcnt != 0) {
			pages_pp_locked--;
			availrmem++;
			pp->p_lckcnt = 0;
		}
		if (pp->p_cowcnt != 0) {
			pages_pp_locked -= pp->p_cowcnt;
			availrmem += pp->p_cowcnt;
			pp->p_cowcnt = 0;
		}
		mutex_exit(&freemem_lock);
	}

	/*
	 * Wake up anyone waiting for this page, since it
	 * no longer exists.
	 */
	mutex_enter(&page_sync_lock);
	cv_broadcast(&pp->p_cv);
	mutex_exit(&page_sync_lock);
	page_idlock_exit();

	if (!dontfree) {
		/*
		 * Put the page on the "free" list.
		 */
		page_free(pp, 0);
	}
}

/*
 * Similar to page_destroy(), but destroys pages which are
 * not locked and known to be on the page free list.  Since
 * the page is known to be free, no one can be using it or
 * can access it as we have the "page_freelock" mutex, so we
 * don't have to wakeup anyone.
 */
void
page_destroy_free(pp)
	register page_t *pp;
{
	ASSERT(se_excl_assert(&page_idlock) && MUTEX_HELD(&page_freelock));
	ASSERT(!se_assert(&pp->p_selock) && pp->p_free && pp->p_vnode != NULL);

	mutex_enter(&freemem_lock);
	if (pp->p_age) {
		page_freelist_sub(pp);
		page_freelist_size--;
	} else {
		page_sub(&page_cachelist, pp);
		page_cachelist_size--;
	}
	page_hashout(pp);

	/*
	 * The "hat_mutex" need not be acquired to set
	 * the following bits since the page is not hashed
	 * and has no mappings.
	 */
	pp->p_nrm = 0;
	ASSERT(pp->p_mapping == NULL);

	/*
	 * Page has no identity, put it on the free list.
	 */
	pp->p_age = 1;
	pp->p_free = 1;
	page_freelist_size++;
	page_freelist_add(pp);

	if (freemem_wait) {
		freemem_wait = 0;
		cv_broadcast(&freemem_cv);
	}
	mutex_exit(&freemem_lock);
}

/*
 * Rename the page "opp" to have an identity specified
 * by [vp, off].  Returns 0, if another page with the
 * same identity already exists, otherwise returns 1
 * to indicate that the page was successfully renamed.
 * Used by the anon layer to "steal" the original page
 * and is not unlike destroying a page and creating a
 * new page using the same page frame.
 * Note that the page's translations are unloaded during the rename.
 * Thus some pages which can't have their translations unloaded (e.g.,
 * stacks of running threads) can't be renamed using this routine. However,
 * for segvn pages, the only current client, it's safe.
 */
int
page_rename(opp, vp, off)
	register page_t *opp;
	struct vnode *vp;
	u_int off;
{
	register page_t *pp;
	register int len = 0;

	ASSERT(se_excl_assert(&opp->p_selock) && !page_iolock_assert(opp));

	/*
	 * Acquire the write version of "page_idlock" since
	 * we're going to rename the page.
	 */
	page_idlock_enter(SE_EXCL);
	PAGE_HASH_SEARCH(pp, vp, off);
	if (pp != NULL) {
		page_idlock_exit();
		return (0);
	}

	/*
	 * Unload translations, if any.
	 */
	if (opp->p_mapping) {
		page_idlock_exit();
		hat_pageunload(opp);
		page_idlock_enter(SE_EXCL);
	}
	page_hashout(opp);

	page_freelock_enter();
	opp->p_free = 0;
	opp->p_age = 0;
	page_freelock_exit();

	/*
	 * The "hat_mutex" need not be acquired to set
	 * the following bits since the page is not hashed
	 * and has no mappings.
	 */
	opp->p_nrm = 0;
	ASSERT(opp->p_mapping == NULL);

	/*
	 * Wakeup anyone waiting for this page, since it
	 * no longer exists.
	 */
	mutex_enter(&page_sync_lock);
	cv_broadcast(&opp->p_cv);
	mutex_exit(&page_sync_lock);

	/*
	 * Hash in the page with the new identity.
	 */
	page_hashin(opp, vp, off);
	page_idlock_exit();
	return (1);
}

/*
 * Forcibly rename the page "opp" to have an identity specified by [vp, off].
 * If a page already exists with this name it is acquired and destroyed.
 * Note that unlike page_rename we don't unload the translations to the
 * page during the rename.
 *
 *	Not unloading the translations means that you are willing to let all
 * users accessing the page via it's old name continue to access it with it's
 * new name, i.e., even though the system's name (vp, off) for the page has
 * changed users still consider it to be the same page.  This is true, e.g, in
 * the case of renaming swap pages for swapoff(), but not true when stealing
 * a page to implement copy-on-write.  In this latter case, the page goes
 * from being a shareable page associated with an exectuable to being a
 * private page accessible only by the process doing the COW.  Thus the
 * identity of the page changes from both the system's and the user's
 * perspective.  For this reason the COW case is implemented using page_rename()
 * which unloads the translations before the rename, thus insuring that all
 * users previously accessing the page will fault and get the appropriate
 * page after the rename has taken place.
 *
 * 	For swap vnodes (the only current client), we are renaming
 * to a newly allocated swap slot.  Normally there would be no existing
 * destination page already there, (since pages associated with swap slots
 * are destroyed when the slot is freed), however, the page may have been
 * created due to clustering when bringing in a nearby page, or it may have
 * been created by someone who opened and directly read the swap vnode.
 *
 * XXX -- could deadlock if caller 1 tries to rename A to B while
 * caller 2 tries to rename B to A (the swap layer will never do this).
 */
void
page_rename_force(opp, vp, off)
	register page_t *opp;
	struct vnode *vp;
	u_int off;
{
	register page_t *pp;
	register int len = 0;
	int olckcnt = 0, ocowcnt = 0;

	ASSERT(se_excl_assert(&opp->p_selock) && !page_iolock_assert(opp));

	/*
	 * Acquire the write version of "page_idlock", since
	 * we're going to rename the page.
	 */
	page_idlock_enter(SE_EXCL);

	ASSERT(opp->p_free == 0);

	opp->p_free = 0;
	opp->p_age = 0;
top:
	/*
	 * Look for an existing page with this name and
	 * destroy it if found.
	 */
	PAGE_HASH_SEARCH(pp, vp, off);
	if (pp != NULL) {
		if (!page_lock(pp, SE_EXCL))
			goto top;

		/*
		 * Unload translations, if any.
		 */
		if (pp->p_mapping) {
			page_idlock_exit();
			hat_pageunload(pp);
			page_idlock_enter(SE_EXCL);
		}
		page_hashout(pp);

		pp->p_nrm = 0;
		pp->p_mapping = NULL;

		/*
		 * Save the locks for transfer to the new page and then
		 * clear them so page_free doesn't think they're important.
		 * The page_struct_lock need not be acquired for lckcnt and
		 * cowcnt since the page has an "exclusive" lock.
		 */
		olckcnt = pp->p_lckcnt;
		ocowcnt = pp->p_cowcnt;
		pp->p_lckcnt = pp->p_cowcnt = 0;

		/*
		 * Wake up anyone waiting for this page, since it
		 * no longer exists.
		 */
		mutex_enter(&page_sync_lock);
		cv_broadcast(&pp->p_cv);
		mutex_exit(&page_sync_lock);

		/* Put the page on the "free" list. */
		page_free(pp, 0);
	}

	page_hashout(opp);

	/*
	 * Wakeup anyone waiting for this page, since it
	 * no longer exists.
	 */
	mutex_enter(&page_sync_lock);
	cv_broadcast(&opp->p_cv);
	mutex_exit(&page_sync_lock);

	/*
	 * Hash in the page with the new identity.
	 */
	page_hashin(opp, vp, off);

	/*
	 * Transfer the lock count from the old page (if any).
	 * The page_struct_lock need not be acquired for lckcnt and
	 * cowcnt since the page has an "exclusive" lock.
	 */
	opp->p_lckcnt += olckcnt;
	opp->p_cowcnt += ocowcnt;
	page_idlock_exit();
}


/*
 * Add page ``pp'' to the hash/vp chains for [vp, offset].
 *
 * It is required that pages be added to the end of the vplist
 * in order for pvn_vplist_dirty to work properly.
 */
void
page_hashin(pp, vp, offset)
	register page_t *pp;
	register struct vnode *vp;
	u_int offset;
{
	register page_t **hpp;

	ASSERT(se_excl_assert(&page_idlock) && se_excl_assert(&pp->p_selock));
	ASSERT(vp != NULL);

	TRACE_3 (TR_FAC_VM, TR_PAGE_HASHIN,
		"page_hashin:pp %x vp %x offset %x",
		pp, vp, offset);

	pp->p_vnode = vp;
	pp->p_offset = offset;

	hpp = &page_hash[PAGE_HASHFUNC(vp, offset)];
	pp->p_hash = *hpp;
	*hpp = pp;

	/*
	 * Add the page to the end of the linked list of pages.
	 * Assuming that we are traversing the vnode in forward,
	 * sequential order, this will leave the page list sorted.
	 */
	if (vp->v_pages)
		page_vpadd(&vp->v_pages->p_vpprev->p_vpnext, pp);
	else
		page_vpadd(&vp->v_pages, pp);
	CHECKPP(pp);
}

/*
 * Remove page ``pp'' from the hash and vp chains
 * and remove vp association.
 */
void
page_hashout(pp)
	register page_t *pp;
{
	register page_t **hpp, *hp;
	register struct vnode *vp;

	ASSERT(se_excl_assert(&page_idlock));
	ASSERT(pp->p_vnode != NULL);
	ASSERT(((se_nolock(&pp->p_selock)) ?
	    (MUTEX_HELD(&page_freelock) && pp->p_free) :
	    (se_excl_assert(&pp->p_selock) &&
	    !page_iolock_assert(pp))) || panicstr);

	CHECKPP(pp);
	vp = pp->p_vnode;

	TRACE_3 (TR_FAC_VM, TR_PAGE_HASHOUT,
		"page_hashout:pp %x vp %x offset %x",
		pp, vp, pp->p_offset);

	hpp = &page_hash[PAGE_HASHFUNC(vp, pp->p_offset)];
	for (;;) {
		hp = *hpp;
		if (hp == pp)
			break;
		if (hp == NULL)
			cmn_err(CE_PANIC, "page_hashout");
		hpp = &hp->p_hash;
	}
	*hpp = pp->p_hash;

	pp->p_hash = NULL;
	pp->p_vnode = NULL;
	pp->p_offset = 0;

	/*
	 * Remove this page from the linked list of pages
	 * using p_vpnext/p_vpprev pointers for the list.
	 */
	page_vpsub(&vp->v_pages, pp);
}

/*
 * Add the page to the front of the linked list of pages
 * using p_next/p_prev pointers for the list.
 * The caller is responsible for protecting the list pointers.
 */
void
page_add(ppp, pp)
	register page_t **ppp, *pp;
{
	ASSERT((se_nolock(&pp->p_selock)) ?
	    (MUTEX_HELD(&page_freelock) && pp->p_free) :
	    ((se_excl_assert(&pp->p_selock)) ||
	    (se_shared_assert(&pp->p_selock) && page_iolock_assert(pp))));

	if (*ppp == NULL) {
		pp->p_next = pp->p_prev = pp;
	} else {
		pp->p_next = *ppp;
		pp->p_prev = (*ppp)->p_prev;
		(*ppp)->p_prev = pp;
		pp->p_prev->p_next = pp;
	}
	*ppp = pp;
}

/*
 * Remove this page from the linked list of pages
 * using p_next/p_prev pointers for the list.
 * The caller is responsible for protecting the list pointers.
 */
void
page_sub(ppp, pp)
	register page_t **ppp, *pp;
{
	ASSERT((pp->p_free) ? MUTEX_HELD(&page_freelock) :
	    ((se_excl_assert(&pp->p_selock)) ||
	    se_shared_assert(&pp->p_selock) && page_iolock_assert(pp)));

	if (*ppp == NULL || pp == NULL)
		cmn_err(CE_PANIC, "page_sub");

	if (*ppp == pp)
		*ppp = pp->p_next;		/* go to next page */

	if (*ppp == pp)
		*ppp = NULL;			/* page list is gone */
	else {
		pp->p_prev->p_next = pp->p_next;
		pp->p_next->p_prev = pp->p_prev;
	}
	pp->p_prev = pp->p_next = pp;		/* make pp a list of one */
}


/*
 * Add the page to the front of the linked list of pages
 * using p_vpnext/p_vpprev pointers for the list.
 */
void
page_vpadd(ppp, pp)
	register page_t **ppp, *pp;
{
	ASSERT(se_assert(&page_idlock));

	if (*ppp == NULL) {
		pp->p_vpnext = pp->p_vpprev = pp;
	} else {
		pp->p_vpnext = *ppp;
		pp->p_vpprev = (*ppp)->p_vpprev;
		(*ppp)->p_vpprev = pp;
		pp->p_vpprev->p_vpnext = pp;
	}
	*ppp = pp;
}

/*
 * Remove this page from the linked list of pages
 * using p_vpnext/p_vpprev pointers for the list.
 */
void
page_vpsub(ppp, pp)
	register page_t **ppp, *pp;
{
	ASSERT(se_assert(&page_idlock));

	if (*ppp == NULL || pp == NULL)
		cmn_err(CE_PANIC, "page_vpsub");

	if (*ppp == pp)
		*ppp = pp->p_vpnext;		/* go to next page */

	if (*ppp == pp)
		*ppp = NULL;			/* page list is gone */
	else {
		pp->p_vpprev->p_vpnext = pp->p_vpnext;
		pp->p_vpnext->p_vpprev = pp->p_vpprev;
	}
	pp->p_vpprev = pp->p_vpnext = pp;	/* make pp a list of one */
}
/*
 * Add this page to the list of pages, sorted by offset.
 * Assumes that the list given by *ppp is already sorted.
 * The caller is responsible for protecting the list pointers.
 *
 * XXX - This routine is not used at all.
 */
void
page_sortadd(ppp, pp)
	register page_t **ppp, *pp;
{
	register page_t *p1;
	register u_int off;

	/*
	 * XXX pvn_vplist_dirty cannot tolorate pages added before it's
	 * end marker.
	 */
	cmn_err(CE_PANIC, "page_sortadd: Not to be used");
	ASSERT(se_assert(&pp->p_selock) && page_iolock_assert(pp));
	CHECKLIST(*ppp);

	if (*ppp == NULL) {
		pp->p_next = pp->p_prev = pp;
		*ppp = pp;
	} else {
		/*
		 * Figure out where to add the page to keep list sorted
		 */
		p1 = *ppp;
		if (pp->p_vnode != p1->p_vnode && p1->p_vnode != NULL &&
		    pp->p_vnode != NULL)
			cmn_err(CE_PANIC, "page_sortadd: bad vp");

		off = pp->p_offset;
		if (off < p1->p_prev->p_offset) {
			do {
				if (off == p1->p_offset)
					cmn_err(CE_PANIC,
						"page_sortadd: same offset");
				if (off < p1->p_offset)
					break;
				p1 = p1->p_next;
			} while (p1 != *ppp);
		}

		/* link in pp before p1 */
		pp->p_next = p1;
		pp->p_prev = p1->p_prev;
		p1->p_prev = pp;
		pp->p_prev->p_next = pp;

		if (off < (*ppp)->p_offset)
			*ppp = pp;		/* pp is at front */
	}
	CHECKLIST(*ppp);
}


/*
 * Lock a physical page into memory "long term".  Used to support "lock
 * in memory" functions.  Accepts the page to be locked, and a cow variable
 * to indicate whether a the lock will travel to the new page during
 * a potential copy-on-write.
 */
/*ARGSUSED*/
int
page_pp_lock(pp, cow, kernel)
	page_t *pp;			/* page to be locked */
	int cow;			/* cow lock */
	int kernel;			/* must succeed -- ignore checking */
{
	int r = 0;			/* result -- assume failure */

	ASSERT(se_assert(&pp->p_selock));

	page_struct_lock(pp);
	ASSERT((short)pp->p_lckcnt >= 0);
	ASSERT((short)pp->p_cowcnt >= 0);

	/*
	 * Acquire the "freemem_lock" for pages_pp_[locked, kernel]
	 * and availrmem.
	 */
	mutex_enter(&freemem_lock);
	if (cow) {
		if ((availrmem - 1) >= pages_pp_maximum) {
			--availrmem;
			pages_pp_locked++;
			if (pp->p_cowcnt < (u_short) PAGE_LOCK_MAXIMUM)
				if (++pp->p_cowcnt == PAGE_LOCK_MAXIMUM)
					cmn_err(CE_WARN,
					"Page frame 0x%x locked permanently\n",
					    page_pptonum(pp));
			r = 1;
		}
	} else {
		if (pp->p_lckcnt) {
			if (pp->p_lckcnt < (u_short) PAGE_LOCK_MAXIMUM)
				if (++pp->p_lckcnt == PAGE_LOCK_MAXIMUM)
					cmn_err(CE_WARN,
					"Page frame 0x%x locked permanently\n",
					    page_pptonum(pp));
			r = 1;
		} else {
			if (kernel) {
				/* availrmem accounting done by caller */
				pages_pp_kernel++;
				++pp->p_lckcnt;
				r = 1;
			} else if ((availrmem - 1) >= pages_pp_maximum) {
				pages_pp_locked++;
				--availrmem;
				++pp->p_lckcnt;
				r = 1;
			}
		}
	}

	ASSERT((short)pp->p_lckcnt >= 0);
	ASSERT((short)pp->p_cowcnt >= 0);
	mutex_exit(&freemem_lock);
	page_struct_unlock(pp);
	return (r);
}

/*
 * Decommit a lock on a physical page frame.  Account for cow locks if
 * appropriate.
 */
/*ARGSUSED*/
void
page_pp_unlock(pp, cow, kernel)
	page_t *pp;			/* page to be unlocked */
	int cow;			/* expect cow lock */
	int kernel;			/* this was a kernel lock */
{
	ASSERT(se_assert(&pp->p_selock));

	page_struct_lock(pp);
	/*
	 * Acquire the "freemem_lock" for pages_pp_[locked, kernel]
	 * and availrmem.
	 */
	mutex_enter(&freemem_lock);
	ASSERT((short)pp->p_lckcnt >= 0);
	ASSERT((short)pp->p_cowcnt >= 0);

	if (cow) {
		ASSERT(pp->p_cowcnt != 0);
		pp->p_cowcnt--;
		pages_pp_locked--;
		availrmem++;
	} else {
		ASSERT(pp->p_lckcnt != 0);
		if (--pp->p_lckcnt == 0) {
			if (kernel) {
				pages_pp_kernel--;
			} else {
				pages_pp_locked--;
				availrmem++;
			}
		}
	}

	if ((short)pp->p_lckcnt < 0)
		cmn_err(CE_PANIC, "page_pp_unlock: page %x lckcnt is bad", pp);
	if ((short)pp->p_cowcnt < 0)
		cmn_err(CE_PANIC, "page_pp_unlock: page %x cowcnt is bad", pp);
	mutex_exit(&freemem_lock);
	page_struct_unlock(pp);
}

/*
 * Transfer a cow lock to a real lock on a physical page.  Used after a
 * copy-on-write of a locked page has occurred.  "npp" will be "opp" if
 * anon_private() is stealing the original page, so don't attempt to lock
 * "npp".
 */
void
page_pp_useclaim(opp, npp, cow)
	page_t *opp;		/* original page frame losing lock */
	page_t *npp;		/* new page frame gaining lock */
	int cow;		/* expect cowcnt instead of lckcnt */
{
	ASSERT(se_assert(&opp->p_selock));

	page_struct_lock(opp);
	ASSERT((short)opp->p_lckcnt >= 0);
	ASSERT((short)opp->p_cowcnt >= 0);

	if (npp != opp) {
		ASSERT(se_assert(&npp->p_selock));

		ASSERT((short)npp->p_lckcnt >= 0);
		ASSERT((short)npp->p_cowcnt >= 0);

		npp->p_lckcnt++;
	} else {
		npp->p_lckcnt++;
	}

	if (cow) {
		ASSERT(opp->p_cowcnt != 0);
		opp->p_cowcnt--;
	} else {
		ASSERT(opp->p_lckcnt != 0);
		opp->p_lckcnt--;
	}

	ASSERT((short)opp->p_lckcnt >= 0);
	ASSERT((short)opp->p_cowcnt >= 0);
	page_struct_unlock(opp);
}

/*
 * Simple claim adjust functions -- used to support to support changes in
 * claims due to changes in access permissions.  Used by segvn_setprot().
 */
int
page_addclaim(pp)
	page_t *pp;
{
	int r = 1;			/* result */

	ASSERT(se_assert(&pp->p_selock));

	page_struct_lock(pp);
	mutex_enter(&freemem_lock);	/* for pages_pp_locked and availrmem */
	ASSERT((short)pp->p_lckcnt >= 0);
	ASSERT((short)pp->p_cowcnt >= 0);
	ASSERT(pp->p_lckcnt != 0);

	if (--pp->p_lckcnt == 0) {
		pp->p_cowcnt++;
	} else {
		if ((availrmem - 1) >= pages_pp_maximum) {
			--availrmem;
			pages_pp_locked++;
			if (pp->p_cowcnt < (u_short) PAGE_LOCK_MAXIMUM)
				if (++pp->p_cowcnt == PAGE_LOCK_MAXIMUM)
					cmn_err(CE_WARN,
					"Page frame 0x%x locked permanently\n",
						page_pptonum(pp));
		} else {
			pp->p_lckcnt++;
			r = 0;
		}
	}

	ASSERT((short)pp->p_lckcnt >= 0);
	ASSERT((short)pp->p_cowcnt >= 0);
	mutex_exit(&freemem_lock);
	page_struct_unlock(pp);
	return (r);
}

void
page_subclaim(pp)
	page_t *pp;
{
	ASSERT(se_assert(&pp->p_selock));

	page_struct_lock(pp);
	mutex_enter(&freemem_lock);	/* for pages_pp_locked and availrmem */
	ASSERT(pp->p_cowcnt != 0);

	pp->p_cowcnt--;
	if (pp->p_lckcnt) {
		availrmem++;
		pages_pp_locked--;
	}
	pp->p_lckcnt++;
	mutex_exit(&freemem_lock);
	page_struct_unlock(pp);
}

/*
 * Simple functions to transform a page pointer to a
 * physical page number and vice versa.  They search the memory
 * segments to locate the desired page.  Within a segment, pages
 * increase linearly with one page structure per PAGESIZE / MMU_PAGESIZE
 * physical page frame.  The search begins with the segment that was
 * accessed last, to take advantage of locality.
 */
u_int
page_pptonum(pp)
	page_t *pp;
{
	return (pp->p_pagenum);
}

static page_t *
search_memsegs(pfnum)
	register u_int pfnum;
{
	register struct memseg *tseg;
	/* make sure it's on the stack to avoid race conditions */
	register struct memseg *l_memseg;
	register page_t *pp;

	l_memseg = last_memseg;
	for (tseg = l_memseg; tseg != (struct memseg *)NULL;
	    tseg = tseg->next) {
		if (pfnum >= tseg->pages_base && pfnum < tseg->pages_end) {
			last_memseg = tseg;
			pp = tseg->pages + ((pfnum - tseg->pages_base) /
			    (PAGESIZE/MMU_PAGESIZE));
			return (pp);
		}
	}
	for (tseg = memsegs; tseg != l_memseg; tseg = tseg->next) {
		if (pfnum >= tseg->pages_base && pfnum < tseg->pages_end) {
			last_memseg = tseg;
			pp = tseg->pages + ((pfnum - tseg->pages_base) /
			    (PAGESIZE/MMU_PAGESIZE));
			return (pp);
		}
	}
	return ((page_t *)NULL);
}

page_t *
page_numtopp(pfnum, se)
	register u_int pfnum;
	register se_t se;
{
	register page_t *pp;

	pp = search_memsegs(pfnum);
	if (pp == NULL)
		return ((page_t *)NULL);

	page_idlock_enter(SE_SHARED);
	/*
	 * Acquire the appropriate lock on the page.
	 */
	while (!page_lock(pp, se))
		continue;

	page_idlock_exit();
	return (pp);
}

/*
 * This routine is typically used by 2 types of callers when they need
 * the page structure corresponding to the page frame.  Page structures
 * returned by this routine are NOT locked and hence can change identity
 * or loose mappings at any time.
 *
 * The first type of caller does not want the identity of the page to
 * change (e.g., hat_vacsync() wants to walk the mapping list assocaited
 * with the page inorder to flush the cache before or after an i/o operation).
 * In such cases, it is the caller's responsibility to ensure that the
 * page identity does not change by ensuring that the following conditions
 * are true:
 *
 *	The page has a "shared/exclusive" lock.
 * 	The page is on an iolist (i.e., p_iolock is held).
 *	The page is not be free.
 *
 * The second type of caller doesn't care about the page identity and just
 * wants the page structure (e.g., hat_getstat()).
 */
page_t *
page_numtopp_nolock(pfnum)
	register u_int pfnum;
{
	return (search_memsegs(pfnum));
}

/*
 * This routine is like page_numtopp, but will only return page structs
 * for pages which are ok for loading into hardware using the page struct.
 */
page_t *
page_numtopp_nowait(pfnum, se)
	register u_int pfnum;
	register se_t se;
{
	register page_t *pp;

	pp = search_memsegs(pfnum);
	if (pp == NULL)
		return ((page_t *)NULL);

	page_idlock_enter(SE_SHARED);
	/*
	 * XXX - Try to acquire the appropriate lock on the page.
	 */
	if (pp->p_free)
		pp = NULL;
	else {
		if (!page_trylock(pp, se))
			pp = NULL;
		else {
			if (pp->p_free) {
				page_unlock(pp);
				pp = NULL;
			}
		}
	}
	page_idlock_exit();
	return (pp);
}

#ifdef notneeded
/*
 * This routine is like page_numtopp, but will only return page structs
 * for pages which are ok for loading into hardware using the page struct.
 * If not for the things like the window system lock page where we
 * want to make sure that the kernel and the user are exactly cache
 * consistent, we could just always return a NULL pointer here since
 * anyone mapping physical memory isn't guaranteed all that much
 * on a virtual address cached machine anyways.  The important thing
 * here is not to return page structures for things that are possibly
 * currently loaded in DVMA space, while having the window system lock
 * page still work correctly.
 */
page_t *
page_numtouserpp(pfnum, se)
	register u_int pfnum;
	register se_t se;
{
	register page_t *pp;

	pp = search_memsegs(pfnum);
	if (pp == NULL)
		return ((page_t *)NULL);

	page_idlock_enter(SE_SHARED);
	/*
	 * Try to acquire the appropriate lock on the page.
	 *
	 * XXX - This routine cannot acquire a lock on the window
	 * system page since it already has a "shared" lock.
	 */
	page_freelock_enter();
	if (pp->p_free || !page_trylock(pp, se))
		pp = NULL;
	page_freelock_exit();
	page_idlock_exit();
	return (pp);
}
#endif /* notneeded */

/*
 * Debugging routine only!
 */
#include <sys/reboot.h>
#include <sys/debug/debug.h>

void
call_debug(mess)
	char *mess;
{
	if (boothowto & RB_DEBUG) {
		cmn_err(CE_WARN, mess);
		debug_enter((char *)NULL);
	} else {
		cmn_err(CE_PANIC, mess);
	}
}

#ifdef PAGE_DEBUG
/*
 * Debugging routine only!
 */
static void
page_free_check()
{
	int err = 0;
	int count = 0;
	register page_t *pp;

	page_freelock_enter();
	if (page_freelist != NULL) {
		pp = page_freelist;
		do {
			if (pp->p_free == 0 || pp->p_age == 0) {
				page_freelock_exit();
				err++;
				cmn_err(CE_CONT,
				    "page_free_check: free pp = %x\n", pp);
				page_freelock_enter();
			}
			count++;
			pp = pp->p_next;
		} while (pp != page_freelist);
	}
	if (page_cachelist != NULL) {
		pp = page_cachelist;
		do {
			if (pp->p_free == 0 || pp->p_age != 0) {
				page_freelock_exit();
				err++;
				cmn_err(CE_CONT,
				    "page_free_check: cache pp = %x\n", pp);
				page_freelock_enter();
			}
			count++;
			pp = pp->p_next;
		} while (pp != page_cachelist);
	}
	page_freelock_exit();

	if (err || count != freemem) {
		cmn_err(CE_CONT, "page_free_check:  count = %x, freemem = %x\n",
		    count, freemem);
		call_debug("page_check_free");
	}
}

/*
 * Debugging routine only!
 * Verify that the list is properly sorted by offset on same vp
 */
static void
page_list_check(plist)
	page_t *plist;
{
	register page_t *pp = plist;

	if (pp == NULL)
		return;
	while (pp->p_next != plist) {
		if (pp->p_next->p_offset <= pp->p_offset ||
		    pp->p_vnode != pp->p_next->p_vnode) {
			cmn_err(CE_CONT,
			    "pp = %x <%x, %x> pp next = %x <%x, %x>\n",
			    pp, pp->p_vnode, pp->p_offset, pp->p_next,
			    pp->p_next->p_vnode, pp->p_next->p_offset);
			call_debug("page_list_check");
		}
		pp = pp->p_next;
	}
}

/*
 * Debugging routine only!
 * Verify that pp is actually on vp page list.
 */
static void
page_pp_check(pp)
	register page_t *pp;
{
	register page_t *p1;
	register struct vnode *vp;
	register se_t se;

	ASSERT(se_assert(&page_idlock));

	if ((vp = pp->p_vnode) == (struct vnode *)NULL)
		return;

	if ((p1 = vp->v_pages) == (page_t *)NULL) {
		/*
		 * cmn_err() can potentially allocate memory (e.g., mblks)
		 * which in turn will try to acquire the "page_idlock"
		 * in page_create() resulting in a deadlock.  So, drop the
		 * "page_idlock" and re-acquire it before returning.
		 */
		if (se_shared_lock(&page_idlock))
			se = SE_SHARED;
		else
			se = SE_EXCL;

		/*
		 * Wakeup anybody waiting for "page_idlock" and
		 * release the "page_mutex" atomically before
		 * invoking printf.
		 */
		page_idlock_exit();

		cmn_err(CE_CONT, "pp = %x, vp = %x\n", pp, vp);
		call_debug("NULL vp page list");
		page_idlock_enter(se);
		return;
	}

	do {
		if (p1 == pp)
			return;
	} while ((p1 = p1->p_vpnext) != vp->v_pages);

	if (se_shared_lock(&page_idlock))
		se = SE_SHARED;
	else
		se = SE_EXCL;

	page_idlock_exit();

	cmn_err(CE_CONT, "page %x not on vp %x page list\n", pp, vp);
	call_debug("vp page list");
	page_idlock_enter(se);
}

/*
 * Debugging routine only!
 */
static void
page_print(pp)
	register page_t *pp;
{
	register struct vnode *vp;

	cmn_err(CE_CONT, "^mapping 0x%x lck %d cow %d",
	    pp->p_mapping, pp->p_lckcnt, pp->p_cowcnt);
	cmn_err(CE_CONT, "^%s%s%s%s%s\n",
	    (pp->p_free)	? " FREE"    : "",
	    (pp->p_age)		? " AGE"     : "",
	    (PP_ISMOD(pp))	? " MOD"     : "",
	    (PP_ISREF(pp))	? " REF"     : "",
	    (PP_ISNC(pp))	? " NC"      : "");
	cmn_err(CE_CONT, "^vnode 0x%x, offset 0x%x",
	    pp->p_vnode, pp->p_offset);

	mutex_enter(&anon_lock);
	if (swap_anon(pp->p_vnode, pp->p_offset))
		cmn_err(CE_CONT, "^  (ANON)");
	else if ((vp = pp->p_vnode) != 0)
		cmn_err(CE_CONT, "^  v_flag 0x%x, v_count %d, v_type %d",
		    vp->v_flag, vp->v_count, vp->v_type);
	mutex_exit(&anon_lock);
	cmn_err(CE_CONT, "^\nnext 0x%x, prev 0x%x, vpnext 0x%x vpprev 0x%x\n",
	    pp->p_next, pp->p_prev, pp->p_vpnext, pp->p_vpprev);
}
#endif /* PAGE_DEBUG */
