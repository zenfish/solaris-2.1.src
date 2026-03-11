/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ident	"@(#)swap_vnops.c	1.15	92/10/16 SMI"
#include <sys/types.h>
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/buf.h>
#include <sys/cred.h>
#include <sys/errno.h>
#include <sys/vnode.h>
#include <sys/cmn_err.h>
#include <sys/swap.h>
#include <sys/mman.h>
#include <sys/vmsystm.h>
#include <sys/vtrace.h>
#include <sys/debug.h>

#include <sys/fs/swapnode.h>

#include <vm/seg.h>
#include <vm/page.h>
#include <fs/fs_subr.h>

int swap_putpagecnt;

/*
 * Define the routines within this file.
 */
int 	swap_open(), swap_close();
int	swap_getpage(), swap_putpage();
int	swap_getapage(), swap_putapage();
void	swap_inactive();
int	swap_getattr(), swap_setattr();
struct	swapinfo *swapfs_sip = NULL;

struct vnodeops swap_vnodeops = {
	swap_open,
	swap_close,
	fs_nosys,	/* read */
	fs_nosys,	/* write */
	fs_nosys,	/* ioctl */
	fs_nosys,
	swap_getattr,	/* getattr */
	swap_setattr,	/* setattr */
	fs_nosys,	/* access */
	fs_nosys,	/* lookup */
	fs_nosys,	/* create */
	fs_nosys,	/* remove */
	fs_nosys,	/* link */
	fs_nosys,	/* rename */
	fs_nosys,	/* mkdir */
	fs_nosys,	/* rmdir */
	fs_nosys,	/* readdir */
	fs_nosys,	/* symlink */
	fs_nosys,	/* readlink */
	fs_nosys,	/* fsync */
	swap_inactive,	/* inactive */
	fs_nosys,	/* fid */
	fs_rwlock,	/* rwlock */
	fs_rwunlock,	/* rwunlock */
	fs_nosys, 	/* seek */
	fs_nosys,	/* cmp */
	fs_nosys,	/* frlock */
	fs_nosys,	/* space */
	fs_nosys,	/* realvp */
	swap_getpage,	/* getpages */
	swap_putpage,	/* putpages */
	fs_nosys,	/* map */
	fs_nosys,	/* addmap */
	fs_nosys,	/* delmap */
	fs_nosys,	/* poll */
	fs_nosys,	/* dump */
	fs_nosys	/* pathconf */
};

int
swap_open(vpp, flag, crp)
	struct vnode **vpp;
	int flag;
	struct cred *crp;
{
	SWAPFS_PRINT(SWAP_VOPS, "swap_open: vp %x, flag %x\n",
	    *vpp, flag, 0, 0, 0);

	return (0);
}

int
swap_close(vp, flag, count, offset, crp)
	struct vnode *vp;
	int flag;
	int count;
	offset_t offset;
	struct cred *crp;
{
	SWAPFS_PRINT(SWAP_VOPS, "swap_close: vp %x, flag %x, count %d\n",
		vp, flag, count, 0, 0);
	return (0);
}


/* ARGSUSED */
int
swap_getattr(vp, vap, flags, crp)
	struct vnode *vp;
	struct vattr *vap;
	int flags;
	struct cred *crp;
{
	struct swapnode *mp = VPTOSWAP(vp);

	SWAPFS_PRINT(SWAP_VOPS, "swap_getattr: vp %x\n", vp, 0, 0, 0, 0);

	vap->va_size = mp->swap_size;

	return (0);
}

/*ARGSUSED*/
int
swap_setattr(vp, vap, flags, crp)
	struct vnode *vp;
	register struct vattr *vap;
	int flags;
	struct cred *crp;
{
	struct swapnode *mp = VPTOSWAP(vp);

	SWAPFS_PRINT(SWAP_VOPS, "swap_setattr: vp %x size %d\n", vp,
	    vap->va_size, 0, 0, 0);

	if (vap->va_mask != AT_SIZE)
		return (EINVAL);

	mp->swap_size = vap->va_size;
	return (0);
}

void
swap_inactive(vp, cr)
	struct vnode *vp;
	struct cred *cr;
{
	SWAPFS_PRINT(SWAP_VOPS, "swap_inactive: vp %x\n", vp, 0, 0, 0, 0);
}

/*
 * Return all the pages from [off..off+len] in given file
 */
int
swap_getpage(vp, off, len, protp, pl, plsz, seg, addr, rw, cr)
	struct vnode *vp;
	offset_t off;
	u_int len;
	u_int *protp;
	page_t *pl[];
	u_int plsz;
	struct seg *seg;
	caddr_t addr;
	enum seg_rw rw;
	struct cred *cr;
{
	int err;

	SWAPFS_PRINT(SWAP_VOPS, "swap_getpage: vp %x, off %x %x, len %x\n",
		vp, ((off_t *)&off)[0], ((off_t *)&off)[1], len, 0);

	if (len <= PAGESIZE)
		err = swap_getapage(vp, (u_int)off, len, protp, pl, plsz,
		    seg, addr, rw, cr);
	else
		err = pvn_getpages(swap_getapage, vp, (u_int)off, len,
		    protp, pl, plsz, seg, addr, rw, cr);

	return (err);
}

/*
 * Called from pvn_getpages or swap_getpage to get a particular page.
 * This may be called to create a page when the anon layer first wants
 * to associate a page with an anon slot (e.g., anon_zero()). It may
 * also be called later if the page has been freed and re-used. This can
 * happen if the pageout daemon gets to the page before it is modified
 * by the user. Once the page has been modified it can't go away until
 * no more clients are referencing it through it's associated anon slot
 * and the anon slot is destroyed.
 */
/*ARGSUSED*/
int
swap_getapage(vp, off, len, protp, pl, plsz, seg, addr, rw, cr)
	struct vnode *vp;
	register u_int off;
	u_int len;
	u_int *protp;
	page_t *pl[];
	u_int plsz;
	struct seg *seg;
	caddr_t addr;
	enum seg_rw rw;
	struct cred *cr;
{
	struct page *pp;

	SWAPFS_PRINT(SWAP_VOPS, "swap_getapage: vp %x, off %x, len %x\n",
		vp, off, len, 0, 0);

	if (pl == NULL)
		return (0);

	if (protp != NULL)
		*protp = PROT_ALL;

	if (pp = page_lookup(vp, off, rw == S_CREATE ? SE_EXCL : SE_SHARED)) {
		pl[0] = pp;
		pl[1] = NULL;
	} else {
		pp = page_create(vp, off, PAGESIZE, PG_WAIT);
		ASSERT(pp);
		pvn_plist_init(pp, pl, plsz, off, PAGESIZE, rw);
	}

	if (rw != S_CREATE)
		SWAPFS_PRINT(SWAP_PGC,
		    "swap_getapage: ~0 vp %x, off %x, pp %x\n",
		    vp, off, pp, 0, 0);
	return (0);
}


/*
 * Flags are composed of {B_INVAL, B_DIRTY B_FREE, B_DONTNEED}.
 * If len == 0, do from off to EOF.
 */
int swap_nopage = 0;	/* Don't do swap_putpage's if set */

/* ARGSUSED */
int
swap_putpage(vp, off, len, flags, cr)
	register struct vnode *vp;
	offset_t off;
	u_int len;
	int flags;
	struct cred *cr;
{
	register struct swapnode *mp = VPTOSWAP(vp);
	register page_t *pp;
	u_int io_off, io_len;
	int err = 0;
	long size;

	if (swap_nopage)
		return (0);

	ASSERT(vp->v_count != 0);

	SWAPFS_PRINT(SWAP_VOPS,
		"swap_putpage: vp %x, off %x %x, len %x, flags %x\n",
		vp, ((off_t *)&off)[0], ((off_t *)&off)[1], len, flags);

	if (vp->v_flag & VNOMAP)
		return (ENOSYS);

	/*
	 * Return an error if this is looks like the pageout daemon trying
	 * to free up memory and there's no physical swap to rename to.
	 */
	if (flags == (B_ASYNC|B_FREE) && vswap_stuck())
		return (ENOMEM);

	size = mp->swap_size;
	/*
	 * XXX we don't check that the offset in the request is greater
	 * than the size inthe swapfs vnode any more because we don't grow
	 * the size of the vnode to cover additional swap devices
	 */
	if (vp->v_pages == NULL)
		return (0);

	if (len == 0) {
		if (curproc == proc_pageout)
			cmn_err(CE_PANIC, "swapfs: pageout can't block");

		/*
		 * Search the entire vp list for pages >= off.
		 * XXX need to be locked against page_rename's.
		 */
		err = pvn_vplist_dirty(vp, (u_int)off, swap_putapage,
		    flags, cr);
	} else {
		register u_int eoff;

		/*
		 * Loop over all offsets in the range [off...off + len]
		 * looking for pages to deal with.
		 */
		eoff = (u_int)off + len;
		/*
		 * XXX we used to check for io_off < size to terminate
		 * the for loop.  Don't bother for now since we don't
		 * really know the full size of the swapfs swap device
		 * which is what we're really allocating from
		 */
		/* for (io_off = (u_int)off; io_off < eoff && io_off < size; */
		for (io_off = (u_int)off; io_off < eoff; io_off += io_len) {
			/*
			 * If we are not invalidating pages, use the
			 * routine page_lookup_nowait() to prevent
			 * reclaiming them from the free list.
			 */
			if ((flags & B_INVAL) ||
			    (flags & (B_ASYNC | B_FREE)) == B_FREE)
				pp = page_lookup(vp, io_off, SE_EXCL);
			else
				pp = page_lookup_nowait(vp, io_off,
					(flags & B_FREE) ? SE_EXCL : SE_SHARED);

			if (pp == NULL || pvn_getdirty(pp, flags) == 0)
				io_len = PAGESIZE;
			else {
				err = swap_putapage(vp, pp, &io_off, &io_len,
				    flags, cr);
				if (err != 0)
					break;
			}
		}
	}
	if (err == 0 && off == 0 && (len == 0 || len >= size)) {
		/*
		 * If invalidating, verify all pages on vnode list are gone.
		 * XXX could happen. Need to lock out page rename's to fix.
		 */
		if ((flags & B_INVAL) && len == 0 && vp->v_pages != NULL) {
			cmn_err(CE_WARN,
			    "swap_putpage: B_INVAL, pages not gone");
		}
	}
	return (err);
}

/*
 * Write out a single page, For swapfs this means rename it to a vnode which
 * has real backing store, and let it write it out.
 * No clustering (for now?)
 */
/*ARGSUSED*/
static int
swap_putapage(vp, pp, offp, lenp, flags, cr)
	struct vnode *vp;
	page_t *pp;
	u_int *offp, *lenp;		/* return values */
	int flags;
	struct cred *cr;
{
	int err;
	struct vnode *nvp;
	u_int noff, off;
	int rename_flags;
	extern int perm_resv;

	SWAPFS_PRINT(SWAP_PUTP,
		"swap_putapage: pp %x, vp %x, off %x, flags %x\n",
		pp, vp, pp->p_offset, flags, 0);

	ASSERT(se_assert(&pp->p_selock));

	off = pp->p_offset;
	nvp = pp->p_vnode;
	noff = pp->p_offset;
	/*
	 * pvn_getdirty got this dirty page for us and cleared the mod bit.
	 * If the swap_rename fails, the page goes nowhere so it's still
	 * dirty. Thus, we must set the mod bit again.
	 */
	hat_setmod(pp);
	page_io_unlock(pp);
	page_unlock(pp);

	/*
	 * If this is async tell swap_rename() not to reserve a temporary
	 * anon slot during the rename. We'll rely instead on the permanently
	 * reserved slots. We do this because this might be a pageout daemon
	 * putpage and we want it to succeed if possible even if all the
	 * anonymous memory has been reserved.
	 */
	rename_flags = SA_NOT |
			((flags & B_ASYNC) && perm_resv ? SA_NORESV : 0);

	/* Rename the page */
	err = swap_rename(vp, off, &nvp, &noff, rename_flags);

	SWAPFS_PRINT(SWAP_PUTP,
	"swap_putapage: after rename vp %x, off %x, nvp %x, noff %x, err %x\n",
		vp, off, nvp, noff, err);

	/* Slot/page is gone or no swap slot to rename to, count as success */
	if (err == SE_NOANON || err == SE_NOSWAP) {
		err = 0;
		goto out;
	} else if (err) {
		cmn_err(CE_WARN,
		"swap_putpage: couldn't rename pp %x, vp %x, off %x, err %d\n",
			pp, vp, off, err);
		goto out;
	}
	/* Write it out */
	err = VOP_PUTPAGE(nvp, (offset_t)noff, (u_int)PAGESIZE, flags, cr);

	/* Statistics */
	swap_putpagecnt++;

	/* done with new vnode, release swap_rename's hold on it */
	VN_RELE(nvp);
out:
	if (lenp)
		*lenp = PAGESIZE;
	return (err);
}
