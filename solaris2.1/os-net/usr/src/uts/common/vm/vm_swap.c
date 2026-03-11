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

#ident	"@(#)vm_swap.c	1.48	92/09/24 SMI"
/*	From:	SVr4.0	"kernel:vm/vm_swap.c	1.47"		*/

/*
 * XXX Talk about swapfs, difference between memory and physical
 * XXX swap space and ramification of reserving and allocating from each.
 *
 * Each physical swap area has an associated bitmap representing
 * its physical storage. The bitmap records which swap slots are
 * currently allocated or freed.  Allocation is done by searching
 * through the bitmap for the first free slot. Thus, there's
 * no linear relation between offset within the swap device and the
 * address (within its segment(s)) of the page that the slot backs;
 * instead, it's an arbitrary one-to-one mapping.
 *
 * Associated with each swap area is a swapinfo structure.  These
 * structures are linked into a linear list that determines the
 * ordering of swap areas in the logical swap device.  Each contains a
 * pointer to the corresponding bitmap, the area's size, and its
 * associated vnode.
 */


#include <sys/types.h>
#include <sys/param.h>
#include <sys/t_lock.h>
#include <sys/sysmacros.h>
#include <sys/systm.h>
#include <sys/signal.h>
#include <sys/errno.h>
#include <sys/user.h>
#include <sys/var.h>
#include <sys/proc.h>
#include <sys/kmem.h>
#include <sys/vfs.h>
#include <sys/stat.h>
#include <sys/vnode.h>
#include <sys/mode.h>
#include <sys/file.h>
#include <sys/uio.h>
#include <sys/conf.h>
#include <sys/cmn_err.h>
#include <sys/debug.h>
#include <sys/tuneable.h>
#include <sys/inline.h>
#include <sys/bootconf.h>
#include <sys/vtrace.h>
#include <sys/stat.h>
#include <vm/as.h>
#include <vm/seg.h>
#include <vm/page.h>
#include <vm/seg_vn.h>
#include <vm/hat.h>
#include <vm/anon.h>
#include <sys/swap.h>
#include <vm/seg_map.h>
#include <sys/fs/swapnode.h>


extern struct	vnode *common_specvp();
extern int	lookupname();
extern int	suser();

/*
 * To balance the load among multiple swap areas, we don't allow
 * more than swap_maxcontig allocations to be satisfied from a
 * single swap area before moving on to the next swap area.  This
 * effectively "interleaves" allocations among the many swap areas.
 * XXX doesn't include swapfs.  Might not be a great idea anyway depending
 * on whether we want to keep allocations contiguous when renaming.
 */
static	int swap_maxcontig = 1024 * 1024 / PAGESIZE;	/* 1MB of pages */

#define	MINIROOTSIZE	12000	/* ~6 Meg XXX */

/*
 * XXX - this lock is a kludge. It serializes some aspects of swapadd() and
 * swapdel() (namely VOP_OPEN, VOP_CLOSE, VN_RELE).  It protects against
 * somebody swapadd'ing and getting swap slots from a vnode, while someone
 * else is in the process of closing or rele'ing it. If this is allowed,
 * someone can add a page to a swap vnode (via swap_rename()) while someone
 * else is traversing it's page list to clean all the pages off.  The correct
 * solution is to fix page_renaming so that it honors the filesystem-specifc
 * lock protecting the page list hanging off the vnode.  For further
 * explanation, see the page_rename() header comment.
 */
extern kmutex_t swap_lock;

/*
 * Permanently reserved physical anon slots. They are reserved when a
 * a physical swap device is added and unreserved when it is removed.
 * Clients of the anon layer can never get their hands on these.
 * They are for internal use by the swap/anon layer which simply uses
 * them without doing a reservation.  Users of these reservations are
 * responsible for making sure there are physical swap devices in use,
 * not using more than the available number of slots, and allocating only
 * physical slots against the reservation.
 */
int perm_resv = 3;


int 	swap_nophys;			/* No physical swap left to allocate */
struct	swapinfo *swapinfo;		/* protected by the anon_lock */
void	swapconf();			/* configure first swap device */
int	swapadd();
static	struct	swapinfo *silast;
static	int	nswapfiles;
static	void	swapinfo_free();
static	int	swapdel();
static	void	delswap();
static	void	undelswap();

/*
 * swap device bitmap allocation macros
 */
#define	MAPSHIFT	5
#define	NBBW		(NBPW * NBBY)	/* number of bits per word */
#define	TESTBIT(map, i)		(((map)[(i) >> MAPSHIFT] & (1 << (i) % NBBW)))
#define	SETBIT(map, i)		(((map)[(i) >> MAPSHIFT] |= (1 << (i) % NBBW)))
#define	CLEARBIT(map, i)	(((map)[(i) >> MAPSHIFT] &= ~(1 << (i) % NBBW)))

int swap_debug = 0;	/* set for debug printf's */
int swap_verify = 0;	/* set to verify slots when freeing and allocating */

/*
 * Allocate a single slot (page) from the virtual swap device.
 * Flags are one of:
 * 	SA_ANY	Will accept any slot (in other words, from swapfs).
 *	SA_NOT  Must have a slot from a swapinfo other than the
 * 		the one containing input (ap->an_vp, ap->an_off).
 * The name of the new slot is returned in ap->an_vp, ap->an_off.
 * Returns 1 for a successful allocation, 0 for couldn't allocate.
 */
int
swap_alloc(struct anon *ap, u_int flags)
{
	register struct swapinfo *sip = silast;
	int foff;

	ASSERT(MUTEX_HELD(&anon_lock) && anlock_held(ap));
	ASSERT(flags);
	/*
	 * Unless we specifically specify otherwise (i.e. for a rename),
	 * always pick a page from swapfs swapinfo.
	 */
	if ((flags & SA_NOT) == 0 && swapfsvp && !swapfs_switch) {
		sip = swapfs_sip;
		/*
		 * We should always be able to allocate the swap space
		 * from swapfs since we've already reserved it.
		 */
		ASSERT(swapfs_sip->si_nfpgs > 0);
		goto found;
	}
	/*
	 * The basic algorithm here is find a desirable device
	 * and allocate from it.
	 */
	do {
		if ((sip->si_flags & ST_INDEL) == 0 && sip->si_nfpgs > 0) {
			/* Caller wants other than specified swap device */
			if (flags & SA_NOT) {
				if (ap->an_vp != sip->si_vp ||
				    ap->an_off < sip->si_soff ||
				    ap->an_off > sip->si_eoff)
					goto found;
			/* Caller is loose, will take anything */
			} else if (flags & SA_ANY)
				goto found;
		} else if (sip->si_nfpgs == 0)
			sip->si_allocs = 0;
		if ((sip = sip->si_next) == NULL)
			sip = swapinfo;
	} while (sip != silast);
	if (!swap_nophys && ((flags & SA_ANY) ||
	    ((flags & SA_NOT) && (ap->an_vp == swapfsvp))))
		swap_nophys = 1;
	return (0);
found:
	foff = swap_getoff(sip);
	if (foff == -1) {
		mutex_exit(&anon_lock);
		cmn_err(CE_PANIC, "swap_alloc: swap_getoff failed!\n");
	}
	ap->an_vp = sip->si_vp;
	ap->an_off = (u_int)foff;
	sip->si_nfpgs--;
	ASSERT(sip->si_nfpgs >= 0);
	if (sip->si_vp != swapfsvp && ++sip->si_allocs >= swap_maxcontig) {
		sip->si_allocs = 0;
		if ((silast = sip->si_next) == NULL)
			silast = swapinfo;
	}
	TRACE_3 (TR_FAC_VM, TR_SWAP_ALLOC,
		"swap_alloc:vp %x offset %x ap %x",
		sip->si_vp, foff, ap);
	return (1);
}

int swap_backsearch = 0;

/*
 * Get a free offset on swap device sip.
 * Return >=0 offset if succeeded, -1 for failure.
 */
int
swap_getoff(struct swapinfo *sip)
{
	u_int *sp, *ep;
	register int aoff, boff, poff, slotnumber;

	ASSERT(MUTEX_HELD(&anon_lock));

	sip->si_alloccnt++;
	for (sp = &sip->si_swapslots[sip->si_hint >> MAPSHIFT],
	    ep = &sip->si_swapslots[sip->si_mapsize / NBPW]; sp < ep; sp++) {
		if (*sp != (u_int) 0xffffffff)
			goto foundentry;
		else
			sip->si_checkcnt++;
	}
	SWAP_PRINT(SW_ALLOC,
	    "swap_getoff: couldn't find slot from hint %d to end\n",
	    sip->si_hint, 0, 0, 0, 0);
	/*
	 * Go backwards? Check for faster method XXX
	 */
	if (swap_backsearch) {
		for (sp = &sip->si_swapslots[sip->si_hint >> MAPSHIFT],
		    ep = sip->si_swapslots; sp > ep; sp--) {
			if (*sp != (u_int) 0xffffffff)
				goto foundentry;
			else
				sip->si_checkcnt++;
		}
	} else {
		for (sp = sip->si_swapslots,
		    ep = &sip->si_swapslots[sip->si_hint >> MAPSHIFT];
		    sp < ep; sp++) {
			if (*sp != (u_int) 0xffffffff)
				goto foundentry;
			else
				sip->si_checkcnt++;
		}
	}
	if (*sp == 0xffffffff) {
		cmn_err(CE_WARN, "No free swap slots!\n");
		return (-1);
	}

foundentry:
	/*
	 * aoff is the page number offset of the si_swapslots
	 * array element containing a free page
	 *
	 * boff is the page number offset of the free page
	 * (i.e. cleared bit) in si_swapslots[aoff].
	 */
	aoff = ((char *)sp - (char *)sip->si_swapslots) * NBBY;

	for (boff = (sip->si_hint % NBBW); boff < NBBW; boff++) {
		if (!TESTBIT(sip->si_swapslots, aoff + boff))
			goto foundslot;
		else
			sip->si_checkcnt++;
	}
	for (boff = 0; boff < (sip->si_hint % NBBW); boff++) {
		if (!TESTBIT(sip->si_swapslots, aoff + boff))
			goto foundslot;
		else
			sip->si_checkcnt++;
	}
	cmn_err(CE_PANIC, "swap_getoff: didn't find slot in word hint %d\n",
	    sip->si_hint);

foundslot:
	/*
	 * Return the offset of the free page in swap device.
	 * Convert page number of byte offset and add starting
	 * offset of swap device.
	 */
	slotnumber = aoff + boff;
	SWAP_PRINT(SW_ALLOC, "swap_getoff: allocating slot %d\n",
	    slotnumber, 0, 0, 0, 0);
	poff = ptob(slotnumber);
	if (poff + sip->si_soff >= sip->si_eoff)
		printf("ptob(aoff(%d) + boff(%d))(%d) >= eoff(%d)\n",
		    aoff, boff, ptob(slotnumber), sip->si_eoff);
	ASSERT(poff < sip->si_eoff);
	if (swap_verify) {
		struct anon *ap;

		/*
		 * swap_anon is expensive so don't do this lightly...
		 */
		if ((ap = swap_anon(sip->si_vp,
		    (poff + sip->si_soff))) != NULL) {
			printf("swap_getoff: offset 0x%x in sip %x not free\n",
			    poff + sip->si_soff, sip);
			printf("swap_getoff: aoff %d boff %d ap %x\n",
			    aoff, boff, ap);
			ASSERT(swap_anon(sip->si_vp,
			    (poff + sip->si_soff)) == NULL);
		}
	}
	SETBIT(sip->si_swapslots, slotnumber);
	sip->si_hint = slotnumber + 1;	/* hint = next slot */
	return (poff + sip->si_soff);
}

/*
 * Free a swap page.
 */
void
swap_free(register struct anon *ap)
{
	register struct swapinfo *sip = swapinfo;
	int pagenumber;

	ASSERT(MUTEX_HELD(&anon_lock) && anlock_held(ap));

	do {
		if (sip->si_vp == ap->an_vp &&
		    sip->si_soff <= ap->an_off && ap->an_off < sip->si_eoff) {
			pagenumber = btop(ap->an_off - sip->si_soff);
			if (sip == swapfs_sip) {
				SWAP_PRINT(SW_ALLOC,
				    "swap_free: freeing slot %d on swapfs\n",
				    pagenumber, 0, 0, 0, 0);
			} else {
				SWAP_PRINT(SW_ALLOC,
				    "swap_free: freeing slot %d on sip %x\n",
				    pagenumber, sip, 0, 0, 0);
			}

			if (!TESTBIT(sip->si_swapslots, pagenumber)) {
				cmn_err(CE_PANIC,
				    "swap_free: freeing free slot %x, %x\n",
					ap->an_vp, ap->an_off);
			}
			CLEARBIT(sip->si_swapslots, pagenumber);
			sip->si_nfpgs++;
			ASSERT(sip->si_nfpgs <= sip->si_npgs);

			/*
			 * If we're freeing the page on the swapinfo
			 * for swapfs, set the swaphint now.  The idea
			 * here is that we don't really care where we're
			 * allocating from in swapfs, contiguous allocation
			 * for disk backed swap is much more important.
			 *
			 * XXX On the other hand, we would be preserving some
			 * sense of how pages are allocated to swapfs so
			 * that if we batch pages in the swapfs async daemon,
			 * we can rename them in the same order on disk.
			 */
			if (sip == swapfs_sip) {
			/*
			 * For now, don't do this.
			 *
			 *	sip->si_hint = pagenumber;
			 */
				/*
				 * If swapfs_switch is set, we're disabling
				 * swapfs by always setting the number of
				 * free pages to 0.  This is so we can't
				 * allocate any more pages from it.
				 * XXX make sure this works right
				 */
				if (swapfs_switch)
					sip->si_nfpgs = 0;
			}
			if (swap_nophys && ap->an_vp != swapfsvp)
				swap_nophys = 0;
			return;
		}
	} while ((sip = sip->si_next) != NULL);
	cmn_err(CE_PANIC, "swap_free");
	/*NOTREACHED*/
}

/*
 * Like swap_xlate, but return a status instead of panic'ing.
 * Used by dump routines when we know we may be corrupted.
 */
int
swap_xlate_nopanic(
	register struct anon *ap,
	register struct vnode **vpp,
	register u_int *offsetp)
{
	register struct swapinfo *sip = swapinfo;

	/*
	 * We don't require an_lock be held for this as we're dumping so we
	 * don't want to block waiting for a lock which a hosed thread might
	 * never release. Also since we're dumping we'll be the only one running
	 * here so don't have to worry about data races.
	 */
	do {
		if (sip->si_vp == ap->an_vp &&
		    sip->si_soff <= ap->an_off && ap->an_off < sip->si_eoff) {
			*offsetp = ap->an_off;
			*vpp = ap->an_vp;
			return (1);
		}
	} while ((sip = sip->si_next) != NULL);
	/* Couldn't find it; return failure */
	return (0);
}

/*
 * Return the anon struct corresponding for the given
 * <vnode, off> if it is part of the virtual swap device.
 * This is used by swap_rename to change the name of a
 * page and it's associated anon slot if there is one.
 * Return the anon struct if found, otherwise NULL.
 */
struct anon *
swap_anon(register struct vnode *vp, register u_int off)
{
	register struct anon *ap;

	ASSERT(MUTEX_HELD(&anon_lock));

	for (ap = anon_hash[ANON_HASH(vp, off)]; ap != NULL; ap = ap->an_hash) {
		if (ap->an_vp == vp && ap->an_off == off)
			return (ap);
	}
	return (NULL);
}

/*
 * Determine if the vp offset range overlap a swap device.
 */
int
swap_in_range(register struct vnode *vp, register u_int offset, u_int len)
{
	register struct swapinfo *sip;
	register u_int eoff;

	eoff = offset + len;
	ASSERT (eoff > offset);
	mutex_enter(&anon_lock);
	sip = swapinfo;
	if (vp && sip) {
		do {
			if (vp != sip->si_vp || eoff <= sip->si_soff ||
			    offset >= sip->si_eoff)
				continue;
			mutex_exit(&anon_lock);
			return (1);
		} while ((sip = sip->si_next) != NULL);
	}
	mutex_exit(&anon_lock);
	return (0);
}

/*
 * See if name is one of our swap files
 * even though lookupname failed.
 * This can be used by swapdel to delete
 * swap resources on remote machines
 * where the link has gone down.
 */
static struct vnode *
swapdel_byname(
	char 	*name,		/* pathname to delete. */
	register u_int	lowblk)	/* Low block number of area to delete. */
{
	register struct swapinfo **sipp, *osip;
	register u_int	soff;

	/*
	 * Find the swap file entry for the file to
	 * be deleted. Skip any entries that are in
	 * transition.
	 */

	soff = ptob(btopr(lowblk << SCTRSHFT)); /* must be page aligned */

	mutex_enter(&anon_lock);
	for (sipp = &swapinfo; (osip = *sipp) != NULL; sipp = &osip->si_next) {
		if ((strcmp(osip->si_pname, name) == 0) &&
		    (osip->si_soff == soff) && (osip->si_flags == 0)) {
			struct vnode *vp = osip->si_vp;

			VN_HOLD(vp);
			mutex_exit(&anon_lock);
			return (vp);
		}
	}
	mutex_exit(&anon_lock);
	return (NULL);
}

/*
 * New system call to manipulate swap files.
 */
struct swapcmda	{
	int	sc_dummy;	/* uadmin cmd argument	*/
	int	sc_cmd;		/* command code for swapctl	*/
	void	*sc_arg;	/* argument pointer for swaptcl	*/
};

int
swapctl(register struct swapcmda *uap, rval_t *rvp)
{
	register struct swapinfo *sip, *csip, *tsip;
	register error = 0;

	struct swapent st, *ust;
	struct swapres sr;
	struct vnode *vp, *cvp;
	register int cnt = 0;
	int nswap;
	int length, nlen;
	int gplen = 0, plen;
	char *swapname;
	char *pname;
	char *tpname;
	struct anoninfo ai;

	switch (uap->sc_cmd) {
	case SC_GETNSWP:
		rvp->r_val1 = nswapfiles;
		return (0);

	case SC_AINFO:
		/*
		 * Return anoninfo information with these changes:
		 * ani_max = maximum amount of swap space
		 *	(including potentially available physical memory
		 *	 which is allocated via swapfs)
		 * ani_free = amount of unallocated anonymous memory
		 *	(some of which might be reserved and including
		 *	 potentially available physical memory for swapfs)
		 * ani_resv = amount of claimed (reserved) anonymous memory
		 */
		ai.ani_max = MAX(anoninfo.ani_resv, anoninfo.ani_max) +
		    availrmem - swapfs_minfree;
		ai.ani_free = anoninfo.ani_free + (availrmem - swapfs_minfree);
		ai.ani_resv = anoninfo.ani_resv;

		if (copyout((caddr_t)&ai, (caddr_t)uap->sc_arg,
		    sizeof (struct anoninfo)) != 0)
			return (EFAULT);
		return (0);

	case SC_LIST:
		if (copyin((caddr_t)uap->sc_arg,
		    (caddr_t)&length, sizeof (int)) != 0)
			return (EFAULT);

		/* Return an error if not enough space for the whole table. */
		if (length < nswapfiles)
			return (ENOMEM);
		/*
		 * Get memory to hold the swap entries and their names. We'll
		 * copy the real entries into these and then copy these out.
		 * Allocating the pathname memory is only a guess so we may
		 * find that we need more and have to do it again.
		 * All this is because we have to hold the anon lock while
		 * traversing the swapinfo list, and we can't be doing copyouts
		 * and/or kmem_alloc()s during this.
		 */
		csip = (struct swapinfo *)
			kmem_zalloc(length * sizeof (struct swapinfo),
			KM_SLEEP);
retry:
		nlen = length * (gplen += 100);
		pname = kmem_zalloc(nlen, KM_SLEEP);

		mutex_enter(&anon_lock);
		for (sip = swapinfo, tsip = csip, tpname = pname, nswap = 0;
		    sip && nswap < length;
		    sip = sip->si_next, tsip++, tpname += plen, nswap++) {
			plen = sip->si_pnamelen;
			if (tpname + plen - pname > nlen) {
				mutex_exit(&anon_lock);
				kmem_free(pname, nlen);
				goto retry;
			}
			*tsip = *sip;
			tsip->si_pname = tpname;
			strcpy(tsip->si_pname, sip->si_pname);
		}
		mutex_exit(&anon_lock);

		if (sip) {
			error = ENOMEM;
			goto lout;
		}
		ust = (swapent_t *)((swaptbl_t *)uap->sc_arg)->swt_ent;
		for (tsip = csip, cnt = 0; cnt < nswap;  tsip++, ust++, cnt++) {
			if (copyin((caddr_t)ust, (caddr_t)&st,
			    sizeof (swapent_t)) != 0) {
				error = EFAULT;
				goto lout;
			}
			st.ste_flags = tsip->si_flags;
			st.ste_length =
				(tsip->si_eoff-tsip->si_soff) >> SCTRSHFT;
			st.ste_start = tsip->si_soff >> SCTRSHFT;
			st.ste_pages = tsip->si_npgs;
			st.ste_free = tsip->si_nfpgs;
			if (copyout((caddr_t)&st, (caddr_t)ust,
			    sizeof (swapent_t)) != 0) {
				error = EFAULT;
				goto lout;
			}
			if (!tsip->si_pnamelen)
				continue;
			if (copyout(tsip->si_pname, st.ste_path,
				tsip->si_pnamelen) != 0) {
				error = EFAULT;
				goto lout;
			}
		}
		rvp->r_val1 = nswap;
lout:
		kmem_free((caddr_t)csip, length * sizeof (struct swapinfo));
		kmem_free(pname, nlen);
		return (error);

	case SC_ADD:
	case SC_REMOVE:
		break;
	default:
		return (EINVAL);
	}
	if (!suser(CRED()))
		return (EPERM);

	if (copyin((caddr_t)uap->sc_arg, (caddr_t)&sr, sizeof (swapres_t)))
		return (EFAULT);

	/* Allocate the space to read in pathname */
	if ((swapname = (char *)kmem_alloc(MAXPATHLEN, KM_NOSLEEP)) == NULL)
		return (ENOMEM);

	error = copyinstr(sr.sr_name, swapname, MAXPATHLEN, 0);
	if (error)
		goto out;

	error = lookupname(swapname, UIO_SYSSPACE, FOLLOW, NULLVPP, &vp);
	if (error) {
		if (uap->sc_cmd == SC_ADD)
			goto out;
		/* see if we match by name */
		vp = swapdel_byname(swapname, (u_int)sr.sr_start);
		if (vp == NULL)
			goto out;
	}

	if (vp->v_flag & (VNOMAP | VNOSWAP)) {
		VN_RELE(vp);
		error = ENOSYS;
		goto out;
	}
	switch (vp->v_type) {
	case VBLK:
		break;

	case VREG:
		if (vp->v_vfsp && (vp->v_vfsp->vfs_flag & VFS_RDONLY))
			error = EROFS;
		else
			error = VOP_ACCESS(vp, VREAD|VWRITE, 0, CRED());
		break;

	case VDIR:
		error = EISDIR;
		break;
	default:
		error = ENOSYS;
		break;
	}
	if (error == 0) {
		if (uap->sc_cmd == SC_REMOVE)
			error = swapdel(vp, sr.sr_start);
		else
			error = swapadd(vp, sr.sr_start, sr.sr_length,
			    swapname);
	}
	VN_RELE(vp);
out:
	kmem_free(swapname, MAXPATHLEN);
	return (error);

}

/*
 * Add a new swap file.
 */
int
swapadd(struct vnode *vp, u_int lowblk, u_int nblks, char *swapname)
{
	register struct anon *ap, *ap2;
	register struct swapinfo **sipp, *nsip = NULL, *esip = NULL;
	struct vnode *cvp;
	struct vattr vattr;
	register u_int pages;
	u_int soff, eoff;
	int error;
	int i, start, end;
	extern struct vnode *rootvp;
	extern int klustsize;
	u_int *new_swapslot, newmapsize;
	u_short wasswap;
	int startblk;
	extern int mem_resv;
	extern struct vnode *dumpvp;
	extern int swapfs_desfree;

	SWAP_PRINT(SW_CTL, "swapadd: vp %x lowblk %d nblks %d swapname %s\n",
	    vp, lowblk, nblks, swapname, 0);
	/*
	 * Get the real vnode. (If vp is not a specnode it just returns vp, so
	 * it does the right thing, but having this code know about specnodes
	 * violates the spirit of having it be indepedent of vnode type.)
	 */
	cvp = common_specvp(vp);

	/*
	 * Or in VISSWAP so file system has chance to deny swap-ons during open.
	 */
	mutex_enter(&cvp->v_lock);
	wasswap = cvp->v_flag & VISSWAP;
	cvp->v_flag |= VISSWAP;
	mutex_exit(&cvp->v_lock);

	mutex_enter(&swap_lock);
	if (error = VOP_OPEN(&cvp, FREAD|FWRITE, CRED())) {
		mutex_exit(&swap_lock);

		/*
		 * restore state of v_lock
		 */
		if (!wasswap) {
			mutex_enter(&cvp->v_lock);
			cvp->v_flag &= ~VISSWAP;
			mutex_exit(&cvp->v_lock);
		}
		return (error);
	}
	mutex_exit(&swap_lock);

	/*
	 * Get partition size. Return error if empty partition,
	 * or if request does not fit within the partition.
	 * If this is the first swap device, we can reduce
	 * the size of the swap area to match what is
	 * available.  This can happen if the system was built
	 * on a machine with a different size swap partition.
	 */
	vattr.va_mask = AT_SIZE;
	if (error = VOP_GETATTR(cvp, &vattr, ATTR_COMM, CRED()))
		goto out;

	/*
	 * If swapping on the root filesystem don't put swap blocks that
	 * correspond to the miniroot filesystem on the swap free list.
	 */
	if (cvp == rootdir)
		startblk = roundup(MINIROOTSIZE<<SCTRSHFT, klustsize)>>SCTRSHFT;
	else if (cvp == swapfsvp)
		startblk = lowblk = 0;
	else
		startblk = lowblk ? lowblk : 1; /* Skip 1st page (disk label) */


	soff = startblk << SCTRSHFT;

	if ((vattr.va_size == 0) || (soff >= vattr.va_size)) {
		error = EINVAL;
		goto out;
	}

	/*
	 * If user specified 0 blks, use the size of the device
	 */
	eoff = nblks ?  soff + (nblks - (startblk - lowblk) << SCTRSHFT) :
	    vattr.va_size;

	SWAP_PRINT(SW_CTL, "swapadd: va_size %d soff %d eoff %d\n",
	    vattr.va_size, soff, eoff, 0, 0);

	if (eoff > vattr.va_size) {
		error = EINVAL;
		goto out;
	}

	/*
	 * The starting and ending offsets must be page aligned.
	 * Round soff up to next page boundary, round eoff
	 * down to previous page boundary.
	 */
	soff = ptob(btopr(soff));
	eoff = ptob(btop(eoff));
	if (soff >= eoff) {
		SWAP_PRINT(SW_CTL, "swapadd: soff %d >= eoff %d\n",
		    soff, eoff, 0, 0, 0);
		error = EINVAL;
		goto out;
	}

	pages = btop(eoff - soff);

	/* Allocate and partially set up the new swapinfo */
	nsip = (struct swapinfo *)
	    kmem_zalloc(sizeof (struct swapinfo), KM_SLEEP);
	nsip->si_vp = cvp;

	mutex_enter(&cvp->v_lock);
	cvp->v_flag |= VISSWAP;
	mutex_exit(&cvp->v_lock);

	nsip->si_soff = soff;
	nsip->si_eoff = eoff;
	nsip->si_hint = 0;
	nsip->si_checkcnt = nsip->si_alloccnt = 0;

	nsip->si_pnamelen = strlen(swapname) + 1;
	nsip->si_pname = (char *)kmem_zalloc(nsip->si_pnamelen, KM_SLEEP);
	bcopy(swapname, nsip->si_pname, nsip->si_pnamelen - 1);
	SWAP_PRINT(SW_CTL, "swapadd: allocating swapinfo for %s, %d pages\n",
	    swapname, pages, 0, 0, 0);
	/*
	 * Size of swapslots map in bytes
	 */
	nsip->si_mapsize = roundup(pages, NBBW) / NBBY;
	nsip->si_swapslots = (u_int *)kmem_zalloc(nsip->si_mapsize, KM_SLEEP);

	/*
	 * Permanently set the bits that can't ever be allocated,
	 * i.e. those from the ending offset to the round up slot for the
	 * swapslots bit map.
	 */
	start = pages;
	end = roundup(pages, NBBW);
	for (i = start; i < end; i++) {
		SWAP_PRINT(SW_CTL, "swap_add: set bit for page %d\n", i,
		    0, 0, 0, 0);
		SETBIT(nsip->si_swapslots, i);
	}

	if (cvp == swapfsvp)
		swapfs_sip = nsip;

	nsip->si_npgs = nsip->si_nfpgs = pages;

	/*
	 * Now check to see if we can add it. We wait til now to check because
	 * we need the anon_lock and we don't want sleep with it (e.g., during
	 * kmem_alloc()) while we're setting up the swapinfo.
	 */
	mutex_enter(&anon_lock);
	for (sipp = &swapinfo; esip = *sipp; sipp = &esip->si_next) {
		if (esip->si_vp == cvp) {
			if (esip->si_soff == soff && esip->si_npgs == pages &&
			    (esip->si_flags & ST_DOINGDEL)) {
				/*
				 * We are adding a device that we are in the
				 * middle of deleting. Just clear the
				 * ST_DOINGDEL flag to signal this and
				 * the deletion routine will eventually notice
				 * it and add it back.
				 */
				esip->si_flags &= ~ST_DOINGDEL;
				mutex_exit(&anon_lock);
				goto out;
			}
			/* disallow overlapping swap files */
			if ((soff < esip->si_eoff) && (eoff > esip->si_soff)) {
				error = EEXIST;
				mutex_exit(&anon_lock);
				goto out;
			}
		}
	}

	/*
	 * If we've swapped on to swapfs, we need to grow the swapfs bitmap
	 * to cover all swap devices.  This is so we can always
	 * allocate from swapfs with the assurance that we'll have a place
	 * on disk backed swap to rename if necessary.
	 */
	if (swapfsvp && cvp != swapfsvp && !swapfs_switch) {
		/*
		 * newmapsize is the minimum size in bytes necessary
		 * to cover all the allocatable swap pages.
		 */
		newmapsize = roundup(
		    swapfs_sip->si_npgs + nsip->si_npgs, NBBW) / NBBY;

		/*
		 * check the current size of swapfs and grow the bitmap
		 * as necessary to cover the additional swap space.
		 * It might already be covered because we don't shrink
		 * it if we've done a swapdel.  Increase the number of
		 * nfpgs in swapfs for the additional space.
		 */
		if (swapfs_sip->si_mapsize > newmapsize) {
			SWAP_PRINT(SW_CTL,
"swapadd: not growing swapfs sip, swapfs.mapsize %d > newmapsize %d\n",
			    swapfs_sip->si_mapsize, newmapsize, 0, 0, 0);
		} else {
			/*
			 * XXX we shouldn't be holding the anonlock here
			 */
			new_swapslot =
			    (u_int *)kmem_zalloc(newmapsize, KM_SLEEP);
			SWAP_PRINT(SW_CTL, "swapadd: growing swapfs %d pages\n",
			    nsip->si_npgs, 0, 0, 0, 0);
			bcopy((caddr_t) swapfs_sip->si_swapslots,
			    (caddr_t) new_swapslot, swapfs_sip->si_mapsize);
			kmem_free(swapfs_sip->si_swapslots,
			    swapfs_sip->si_mapsize);
			/*
			 * Add the number of pages in the new map to find the
			 * ending offset
			 */
			swapfs_sip->si_swapslots = new_swapslot;
			swapfs_sip->si_mapsize = newmapsize;
			swapfs_sip->si_eoff = swapfs_sip->si_soff +
			    (newmapsize * NBBY) * PAGESIZE;
		}
		swapfs_sip->si_nfpgs += nsip->si_npgs;
		swapfs_sip->si_npgs += nsip->si_npgs;
	}

	/*
	 * Update the total amount of reservable swap space
	 * swapfs swap allocation is accounted for differently (via availrmem)
	 */
	if (cvp != swapfsvp) {
		/* New swap device soaks up currently reserved memory swap */
		if (anoninfo.ani_resv > anoninfo.ani_max) {
			int returnmem =
			MIN((int)(anoninfo.ani_resv - anoninfo.ani_max), pages);

			ASSERT(swapfsvp);
			anoninfo.ani_free -= returnmem;
			mutex_enter(&freemem_lock);
			availrmem += returnmem;
			mutex_exit(&freemem_lock);
		}
		anoninfo.ani_free += pages;
		anoninfo.ani_max += pages;
		anoninfo.ani_resv += MIN(perm_resv, pages);  /* perm slts */
		mem_resv =
		    MAX((int) anoninfo.ani_resv - (int) anoninfo.ani_max, 0);
		/*
		 * swapfs was dangerously big at boot time to permit booting
		 * small memory machines using only swapfs; now that we've
		 * added more backing store bump swapfs down to a safer size.
		 */
		if (swapfs_minfree < swapfs_desfree) {
			mutex_enter(&freemem_lock);
			if (availrmem > swapfs_desfree || !mem_resv)
				swapfs_minfree = swapfs_desfree;
			mutex_exit(&freemem_lock);
		}
	}
	nswapfiles++;

	SWAP_PRINT(SW_CTL, "swapadd: ani_max %d ani_free %d\n",
	    anoninfo.ani_free, anoninfo.ani_free, 0, 0, 0);

	mutex_enter(&freemem_lock);
	availsmem += pages;
	mutex_exit(&freemem_lock);

	*sipp = nsip; 		/* Add it to the list */
	silast = nsip; 		/* shift allocations to the new device */
	swap_nophys = 0;
	mutex_exit(&anon_lock);

	/* Initialize the dump device */
	if (cvp != swapfsvp && !dumpvp)
		dumpinit(cvp, swapname);

	VN_HOLD(cvp);
out:
	if (error || esip) {
		SWAP_PRINT(SW_CTL, "swapadd: error (%d)\n", error, 0, 0, 0, 0);

		if (!wasswap) {
			mutex_enter(&cvp->v_lock);
			cvp->v_flag &= ~VISSWAP;
			mutex_exit(&cvp->v_lock);
		}
		/*
		 * Back swapfs out...
		 */
		if (cvp == swapfsvp)
			swapfsvp = NULL;
		if (nsip) {
			kmem_free(nsip->si_swapslots,
			    (size_t) nsip->si_mapsize);
			kmem_free(nsip->si_pname, nsip->si_pnamelen);
			kmem_free(nsip, sizeof (*nsip));
		}
		mutex_enter(&swap_lock);
		/* XXX FIX ME Compiler chokes on (offset_t)0 */
		(void) VOP_CLOSE(cvp, FREAD|FWRITE, 1, (off_t)0, CRED());
		mutex_exit(&swap_lock);
	}
	return (error);
}

/*
 * Delete a swap file.
 */
static int
swapdel(
	register struct vnode *vp,
	register int lowblk) /* Low block number of area to delete. */
{
	register struct swapinfo **sipp, *osip = NULL;
	register struct vnode *cvp;
	register u_int soff;
	int i;
	int error = 0;
	u_int toff = 0;
	struct vnode *tvp = NULL;
	int pages;
	extern int mem_resv;

	/* Find the swap file entry for the file to be deleted */
	cvp = common_specvp(vp);

	lowblk = lowblk ? lowblk : 1; 	/* Skip first page (disk label) */
	soff = ptob(btopr(lowblk << SCTRSHFT)); /* must be page aligned */

	mutex_enter(&anon_lock);
	for (sipp = &swapinfo; osip = *sipp; sipp = &osip->si_next) {
		if ((osip->si_vp == cvp) &&
		    (osip->si_soff == soff) && (osip->si_flags == 0))
			break;
	}

	/* If the file was not found, error.  */
	if (osip == NULL) {
		error = EINVAL;
		goto out;
	}

	pages = osip->si_npgs;

	/*
	 * Do not delete if we will be low on swap pages.
	 */
	mutex_enter(&freemem_lock);
	if ((MAX((int)anoninfo.ani_max - (int)anoninfo.ani_resv, 0) +
	    (swapfsvp ? availrmem - swapfs_minfree : 0)) < pages) {
		mutex_exit(&freemem_lock);
		error = ENOMEM;
		cmn_err(CE_WARN, "swapdel - too few free pages");
		goto out;
	}
	/* If needed, reserve memory swap to replace old device */
	if ((int) (anoninfo.ani_max - anoninfo.ani_resv) < pages) {
		availrmem -= MIN(pages,
		    pages - (int)(anoninfo.ani_max - anoninfo.ani_resv));
	}
	mutex_exit(&freemem_lock);
	anoninfo.ani_max -= pages;
	anoninfo.ani_free -= pages;
	anoninfo.ani_resv -= MIN(perm_resv, pages); /* Releae perm slots */
	mem_resv = MAX((int) anoninfo.ani_resv - (int) anoninfo.ani_max, 0);

	/*
	 * Set the delete flag.  We will not allocate any more pages from this
	 * device. Also set ST_DOINGDEL. Someone who wants to add it back
	 * while we're deleting it will signify by clearing this flag.
	 */
	osip->si_flags |= ST_INDEL|ST_DOINGDEL;

	mutex_enter(&freemem_lock);
	/* assume success */
	availsmem -= pages;
	mutex_exit(&freemem_lock);

	for (i = 0; i < osip->si_npgs; i++) {
		/* Skip unallocated slots */
		if (!TESTBIT(osip->si_swapslots, i))
			continue;

		/* Rename the slot */
		tvp = osip->si_vp;
		toff = ptob(i) + osip->si_soff;
		mutex_exit(&anon_lock);

		error = swap_rename(tvp, toff, &tvp, &toff, SA_NOT|SA_NORESV);
		if (!error)
			VN_RELE(tvp);
		mutex_enter(&anon_lock);

		ASSERT(error != SE_NOSWAP);
		if ((error && error != SE_NOANON) ||
		    ((osip->si_flags & ST_DOINGDEL) == 0)) {
			if (error)
				cmn_err(CE_WARN, "rename failed! %d\n", error);
			anoninfo.ani_free += pages;
			anoninfo.ani_max += pages;
			mem_resv = MAX((int) anoninfo.ani_resv -
			    (int) anoninfo.ani_max, 0);
			anoninfo.ani_resv += MIN(perm_resv, pages);
			mutex_enter(&freemem_lock);
			availsmem += pages;
			mutex_exit(&freemem_lock);
			osip->si_flags &= ~(ST_INDEL | ST_DOINGDEL);
			goto out;
		}
	}

	/* All done, they'd better all be free! */
	/* "si_npgs may not be true number of anon entries allocated" ? */
	ASSERT(osip->si_nfpgs == osip->si_npgs);

	/* Now remove it from the swapinfo list */
	for (sipp = &swapinfo; *sipp != NULL; sipp = &(*sipp)->si_next) {
		if (*sipp == osip)
			break;
	}
	ASSERT(*sipp);
	if (silast == osip)
		if ((silast = osip->si_next) == NULL)
			silast = swapinfo;
	*sipp = osip->si_next;
	mutex_exit(&anon_lock);

	/*
	 * Decrement the number of allocatable pages on the swapfs swapinfo
	 */
	if (swapfs_sip && !swapfs_switch) {
		swapfs_sip->si_npgs -= pages;
		swapfs_sip->si_nfpgs -= pages;
	}

	/*
	 * Don't hold the "anon_lock" during kmem_free since it
	 * results in a lock hierarchy violation.
	 * (kma_lock > anon_lock > kma_lock)
	 */
	kmem_free(osip->si_swapslots, osip->si_mapsize);
	kmem_free(osip->si_pname, osip->si_pnamelen);
	kmem_free((caddr_t)osip, sizeof (*osip));

	/* Release the vnode */

	mutex_enter(&swap_lock);
	(void) VOP_CLOSE(cvp, FREAD|FWRITE, 1, (offset_t) 0, CRED());
	mutex_enter(&cvp->v_lock);
	cvp->v_flag &= ~VISSWAP;
	mutex_exit(&cvp->v_lock);
	VN_RELE(cvp);
	mutex_exit(&swap_lock);
	mutex_enter(&anon_lock);
	nswapfiles--;
out:
	mutex_exit(&anon_lock);
	return (error);
}

/*
 * Rename an anon slot and its associated page from their old name (ovp, ooff)
 * to a new name.
 * (*nvpp, *noffp) may contain a suggestion for the new name depending on
 * the value of flags.
 *
 * flags:
 * 	SA_ANY  -- Rename to any name.
 * 	SA_NOT	-- The rename must be done to a device other than that on which
 *		 (*nvp, *noffp) resides, otherwise fail and return an error.
 *	SA_NORESV -- swap_rename() requires an extra swap slot temporarily
 *		for the rename. Normally it reserves the slot up front
 * 		and unreserves it when done. This flag says not to reserve
 *		the space; it is then the caller's responsibility to do so.
 *
 * The new name is returned in (*nvpp, *noff). The new vnode is returned
 * held so that it is guaranteed valid for the caller. It is the caller's
 * responsibility to release this hold.
 * Return:
 *	0 for success,
 *	<0:
 *	SE_NOANON  if there was no anon slot corresponding to the swap slot
 *		to be renamed. This could happen if someone raced in and freed
 *		the anon slot after the decision was made to rename but before
 *		the anon slot was obtained.
 * 	SE_NOSWAP  if couldn't get a swap slot which met the caller's
 *		  requirements.
 *	>0 for other errors.
 *
 * 	The rename of the page and the slot must be atomic. Otherwise someone
 * else could race through the slot and get the wrong page. To provide
 * atomicity  both the page and the slot must be locked while both are renamed.
 *
 * Algorithm:
 * 	Lock the anon_lock
 *	Get the new swap slot and temp anon slot for (*nvpp, *noffp)
 * 	Lock temp anon slot lock
 *	Get the anon slot for (ovp, ooff)
 * 	Lock the anon slot lock
 * 	Release the anon_lock
 * 	Get the page for (ovp, ooff)
 *	Get the necessary page locks
 *	Lock the anon_lock
 * 	Free the old swap slot (ovp, off)
 *	Rename the anon slot to (*nvpp, *noffp)
 *	Release the anon_lock
 * 	Rename the page	to (*nvpp, *noffp)
 * 	Release the page locks
 *	Release the anon slot lock
 *	Release the temp anon slot lock
 */
int
swap_rename(
	struct vnode *ovp,
	u_int ooff,
	struct vnode **nvpp,
	u_int *noffp,
	int flags)
{
	struct page *pl[2], *pp;
	extern struct seg *segkmap; 	/* Fake seg for GETPAGE */
	struct anon *ap = NULL;		/* old anon slot */
	struct anon ta;			/* fake anon slot for new swap slot */
	int error = 0;

	if (!(flags & SA_NORESV)) {
		if (!anon_resv(ptob(1)))
			return (SE_NOSWAP);
		TRACE_5 (TR_FAC_VM, TR_ANON_SWAP, "anon swap:%u %u %u %u %u",
		    ovp, ooff, 0, ptob(1), 1);
	}
	/*
	 * Get the new swap slot. We fake up an associated anon slot and
	 * lock it, to prevent someone from mucking with the new swap slot
	 * (e.g., via swapdel()) while our rename is in progress.
	 */
	bzero((caddr_t)&ta, sizeof (ta));
	anlock_init(&ta);
	anlock_enter(&ta);
	ta.an_vp = *nvpp;
	ta.an_off = *noffp;
	mutex_enter(&anon_lock);
	if (!swap_alloc(&ta, flags & SA_MASK)) {
		mutex_exit(&anon_lock);
		error = SE_NOSWAP;
		goto out;
	}
	anon_addhash(&ta);

	*nvpp = ta.an_vp;
	*noffp = ta.an_off;
top:
	/*
	 * Get the anon slot associated with the old swap slot. If no anon
	 * slot, there is no rename to do.
	 */
	if ((ap = swap_anon(ovp, ooff)) == NULL) {
		mutex_exit(&anon_lock);
		error = SE_NOANON;
		goto out;
	}
	/*
	 * Now need the anon slot lock to rename the slot. Can't block trying
	 * to get it as this would violate the lock ordering hierarchy
	 * (anon slot lock -> anon lock). So try to get the anon slot lock,
	 * but if fail, atomically give up the anon_lock and try again later.
	 */
	if (!anlock_tryenter(ap)) {
		cv_wait(&ap->an_cv, &anon_lock);
		goto top;
	}
	/* Now give up anon_lock, so it's not held a long time getting page */
	mutex_exit(&anon_lock);
again:
	/* Get the page */
	error = VOP_GETPAGE(ovp, (offset_t)ooff, ptob(1), (u_int *)NULL,
	    pl, ptob(1), segkmap, (caddr_t) 0, S_READ, CRED());
	if (error)  {
		anlock_exit(ap);
		goto out;
	}
	pp = pl[0];

	/*
	 * VOP_GETPAGE() returns the page share-locked. We need the
	 * exclusive lock to change its identity, so get the page_idlock
	 * drop the share lock and try to get the exclusive lock. If we
	 * fail page may be gone so have to start over again. This whole
	 * sequence disappears if VOP_GETPAGE is modified to take a flag
	 * specifying that we want the page return exclusive-locked.
	 */
	page_idlock_enter(SE_EXCL);
	page_unlock(pp);
	if (!page_lock(pp, SE_EXCL)) {
		page_idlock_exit();
		goto again;
	}
	page_idlock_exit();

	/* Rename the slot */
	mutex_enter(&anon_lock); 	/* Get anon_lock */
	anon_rmhash(&ta);		/* Remove temp slot from hash list */
	anon_rmhash(ap); 		/* Remove anon slot from hash list */
	swap_free(ap); 			/* Free old swap slot */
	ap->an_vp = *nvpp; 		/* Rename anon slot */
	ap->an_off = *noffp;
	anon_addhash(ap);		/* Put renamed slot back in hash list */
	mutex_exit(&anon_lock);		/* Release anon_lock */

	/* Rename the associated page */
	page_rename_force(pp, *nvpp, *noffp);

	/* XXXXXX - Need to allocate the destination slot's page with GETPAGE */

	SWAP_PRINT(SW_RENAME,
	    "swap_rename: ovp %x, ooff %x, nvp %x, noff %x, pp %x\n",
	    ovp, ooff, pp->p_vnode, pp->p_offset, pp);

	/* Invalidate possible segmap mapping to the old name */
	segmap_inval(segkmap, ovp, (ooff & MAXBMASK));

	/* Hold the new vnode, so it's still valid when we return to caller */
	VN_HOLD(*nvpp);

	/* mark as modified, so page will be written out to new backing store */
	hat_setmod(pp);

	/* Release the page lock */
	page_unlock(pp);

	/* Release the anon slot lock */
	anlock_exit(ap);
out:
	/* Cleanup temp slot and reservation */
	if (error && error != SE_NOSWAP) {
		mutex_enter(&anon_lock);
		anon_rmhash(&ta);
		swap_free(&ta);
		mutex_exit(&anon_lock);
	}
	anlock_exit(&ta);
	anlock_destroy(&ta);
	if (!(flags & SA_NORESV)) {
		anon_unresv(ptob(1));
		TRACE_5 (TR_FAC_VM, TR_ANON_SWAP, "anon swap:%u %u %u %u %u",
		    ovp, ooff, 0, ptob(1), 0);
	}
	return (error);
}


/*
 * Check if virtual swap page can be renamed to physical swap. Used to
 * determine whether to bother trying to push this page out. The
 * anon_lock is not held so this is only an approximation
 * (good enough for pageout).
 * Returns
 * 		1 if no physical swap space for rename
 *		0 otherwise
 */

int vswap_check = 1;
int stuckcnt;

int
vswap_stuck()
{
	if (!vswap_check)
		return (0);

	if (swap_nophys) {
		stuckcnt++;
		return (1);
	}

	return (0);
}
