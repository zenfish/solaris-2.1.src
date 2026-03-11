/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)fsflush.c	1.20	92/07/14 SMI"	/* SVr4.0 1.12	*/

#include <sys/types.h>
#include <sys/t_lock.h>
#include <sys/param.h>
#include <sys/tuneable.h>
#include <sys/inline.h>
#include <sys/systm.h>
#include <sys/proc.h>
#include <sys/user.h>
#include <sys/var.h>
#include <sys/buf.h>
#include <sys/vfs.h>
#include <sys/cred.h>
#include <sys/kmem.h>
#include <sys/vnode.h>
#include <sys/swap.h>
#include <sys/vm.h>
#include <sys/debug.h>
#include <sys/cmn_err.h>
#include <sys/sysinfo.h>

#include <vm/hat.h>
#include <vm/page.h>
#include <vm/pvn.h>
#include <vm/seg_kmem.h>

int doiflush = 1;	/* non-zero to turn inode flushing on */
int dopageflush = 1;	/* non-zero to turn page flushing on */

kcondvar_t fsflush_cv;

/*
 * As part of file system hardening, this daemon is awakened
 * every second to flush cached data which includes the
 * buffer cache, the inode cache and mapped pages.
 */
void
fsflush()
{
	register struct buf *bp;
	register autoup;
	register page_t *pp = pages;
	register int index;
	register int c;
	unsigned int i, s, nscan, pcount, icount, count = 0;
	struct buf *next;
	struct buf *blist = NULL;
	extern kmutex_t bfree_lock;
	extern kmutex_t blist_lock;
	extern krwlock_t buf_cache_lock;

	proc_fsflush = ttoproc(curthread);
	proc_fsflush->p_cstime = 0;
	proc_fsflush->p_stime =  0;
	proc_fsflush->p_cutime =  0;
	proc_fsflush->p_utime = 0;
	bcopy("fsflush", u.u_psargs, 8);
	bcopy("fsflush", u.u_comm, 7);

	if (v.v_autoup <= 0)
		cmn_err(CE_PANIC, "v.v_autoup <= 0");
	if (tune.t_fsflushr <= 0)
		cmn_err(CE_PANIC, "tune.t_fsflushr <= 0");
	autoup = v.v_autoup * HZ;
	nscan = ((epages-pages) * (tune.t_fsflushr))/v.v_autoup;
	icount = v.v_autoup / tune.t_fsflushr;
loop:
	index = 0;
	mutex_enter(&bfree_lock);
	cv_wait(&fsflush_cv, &bfree_lock);		/* wait for clock */
	mutex_exit(&bfree_lock);
	/*
	 * Write out all eligible B_DELWRI buffers (async)
	 */
	mutex_enter(&blist_lock);
	/*
	 * Gather up all B_DELWRI buffers
	 */
	mutex_enter(&bfree_lock);
	for (bp = bfreelist.av_forw; bp != &bfreelist; bp = bp->av_forw) {
		if ((bp->b_flags & B_DELWRI) && lbolt - bp->b_start >= autoup) {
			bp->b_list = blist;
			blist = bp;
		}
	}
	mutex_exit(&bfree_lock);
	/*
	 * Now write out bufs that still have B_DELWRI set
	 */
	for (bp = blist; bp != NULL; bp = next) {
		next = bp->b_list;
		bp->b_list = NULL;
		if (!sema_tryp(&bp->b_sem))
			continue;
		if ((bp->b_flags & B_DELWRI) && lbolt - bp->b_start >= autoup) {
			bp->b_flags |= B_ASYNC;
			mutex_enter(&bfree_lock);
			notavail(bp);
			mutex_exit(&bfree_lock);
			bwrite(bp);
		} else {
			sema_v(&bp->b_sem);
		}
	}
	mutex_exit(&blist_lock);

	if (!dopageflush)
		goto iflush_out;

	/*
	 * Flush dirty pages.
	 */
	pcount = 0;
	while (pcount++ <= nscan) {
		struct vnode *vp;
		u_int	offset;
		int	mod;

		/*
		 * Skip pages associated with the kernel vnode since
		 * they are always "exclusively" locked or pages which are
		 * on the free list.
		 *
		 * NOTE:  These optimizations assume that reads are atomic.
		 */
		if (pp->p_vnode == &kvp || pp->p_free ||
		    !se_nolock(&pp->p_selock))
			goto skip_pp;

		/*
		 * Acquire the "page_idlock" and the
		 * "page_freelock" before examining each page.
		 */
		page_idlock_enter(SE_SHARED);
		vp = pp->p_vnode;

		/*
		 * Skip the page if it has no vnode or
		 * if it is associated with a swap device.
		 */
		if (vp == NULL || (vp->v_flag & VISSWAP)) {
			page_idlock_exit();
			goto skip_pp;
		}

		page_freelock_enter();

		/*
		 * Reject pages that don't make sense to free or can't
		 * be "exclusively" locked.
		 */
		if (pp->p_free || !page_trylock(pp, SE_EXCL)) {
			page_freelock_exit();
			page_idlock_exit();
			goto skip_pp;
		}
		page_freelock_exit();
		page_idlock_exit();

		/*
		 * The page_struct_lock need not be acquired to
		 * examine these fields since the page has an
		 * "exclusive" lock.
		 */
		if (pp->p_lckcnt != 0 || pp->p_cowcnt != 0) {
			page_unlock(pp);
			goto skip_pp;
		}

		ASSERT(vp == pp->p_vnode);
		if (vp->v_type == VCHR)
			cmn_err(CE_PANIC, "vp->v_type == VCHR");

		/*
		 * hat_pagesync will turn off ref and mod bits loaded
		 * into the hardware.
		 */
		if ((mod = PP_ISMOD(pp)) == 0) {
			hat_pagesync(pp, HAT_ZERORM);
			mod = PP_ISMOD(pp) ? 1 : 0;
		}
		offset = pp->p_offset;

		if (mod) {
			/*
			 * Hold the vnode before releasing the page lock
			 * to prevent it from being freed and re-used by
			 * some other thread.
			 */
			VN_HOLD(vp);
			page_unlock(pp);

			VOP_PUTPAGE(vp, (offset_t)offset,
			    PAGESIZE, B_ASYNC, kcred);
			VN_RELE(vp);
		} else {
			page_unlock(pp);
		}

	skip_pp:
		if (++pp >= epages)
			pp = pages;
	}

iflush_out:
	if (!doiflush)
		goto loop;

	/*
	 * Flush cached attribute information (e.g. inodes).
	 */
	if (count++ >= icount) {
		count = 0;

		/*
		 * Sync back cached data.
		 */
		for (i = 1; i < nfstype; i++) {
			RLOCK_VFSSW();
			if (vfssw[i].vsw_vfsops != NULL)
				(void) (*vfssw[i].vsw_vfsops->vfs_sync)(NULL,
					SYNC_ATTR, kcred);
			RUNLOCK_VFSSW();
		}
	}
	goto loop;
}
