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

#ident	"@(#)vm_pvn.c	1.114	92/09/23 SMI"
/*	From:	SVr4.0	"kernel:vm/vm_pvn.c	1.29"		*/

/*
 * VM - paged vnode.
 *
 * This file supplies vm support for the vnode operations that deal with pages.
 */

#include <sys/types.h>
#include <sys/t_lock.h>
#include <sys/param.h>
#include <sys/sysmacros.h>
#include <sys/systm.h>
#include <sys/inline.h>
#include <sys/time.h>
#include <sys/buf.h>
#include <sys/vnode.h>
#include <sys/uio.h>
#include <sys/vmmeter.h>
#include <sys/vmsystm.h>
#include <sys/mman.h>
#include <sys/vfs.h>
#include <sys/cred.h>
#include <sys/user.h>
#include <sys/kmem.h>
#include <sys/cmn_err.h>
#include <sys/debug.h>
#include <sys/cpuvar.h>
#include <sys/vtrace.h>

#include <vm/hat.h>
#include <vm/as.h>
#include <vm/seg.h>
#include <vm/rm.h>
#include <vm/pvn.h>
#include <vm/page.h>
#include <vm/seg_map.h>

extern int	kzero();

int pvn_nofodklust = 0;
int pvn_write_noklust = 0;

/*
 * Find the largest contiguous block which contains `addr' for file offset
 * `offset' in it while living within the file system block sizes (`vp_off'
 * and `vp_len') and the address space limits for which no pages currently
 * exist and which map to consecutive file offsets.
 */
page_t *
pvn_read_kluster(vp, off, seg, addr, offp, lenp, vp_off, vp_len, isra)
	struct vnode *vp;
	register u_int off;
	register struct seg *seg;
	register caddr_t addr;
	u_int *offp, *lenp;		/* return values */
	u_int vp_off, vp_len;
	int isra;
{
	register int deltaf, deltab;
	register page_t *pp;
	page_t *plist = NULL;
	int bytesavail;
	u_int vp_end;

	ASSERT(off >= vp_off && off < vp_off + vp_len);

	/*
	 * We only want to do klustering/read ahead if there
	 * is more than minfree pages currently available.
	 */
	bytesavail = ptob(freemem - minfree);

	if (bytesavail <= 0) {
		if (isra)
			return ((page_t *)NULL);    /* ra case - give up */
		else
			bytesavail = PAGESIZE;	    /* must return a page */
	}

	if (bytesavail < vp_len) {
		/*
		 * Don't have enough free memory for the
		 * max request, try sizing down vp request.
		 */
		deltab = off - vp_off;
		vp_len -= deltab;
		vp_off += deltab;
		if (bytesavail < vp_len) {
			/*
			 * Still not enough memory, just settle for
			 * bytesavail which is at least PAGESIZE.
			 */
			vp_len = bytesavail;
		}
	}

	vp_end = vp_off + vp_len;
	ASSERT(off >= vp_off && off < vp_end);

	if (isra && SEGOP_KLUSTER(seg, addr, 0))
		return ((page_t *)NULL);	/* segment driver says no */

	if ((plist = page_create(vp, off,
	    PAGESIZE, PG_EXCL | PG_WAIT)) == NULL)
		return ((page_t *)NULL);

	if (vp_len <= PAGESIZE || pvn_nofodklust) {
		*offp = off;
		*lenp = MIN(vp_len, PAGESIZE);
	} else {
		/*
		 * Scan back from front by incrementing "deltab" and
		 * comparing "off" with "vp_off + deltab" to avoid
		 * "signed" versus "unsigned" conversion problems.
		 */
		for (deltab = PAGESIZE; off >= vp_off + deltab;
		    deltab += PAGESIZE) {
			/*
			 * Call back to the segment driver to verify that
			 * the klustering/read ahead operation makes sense.
			 */
			if (SEGOP_KLUSTER(seg, addr, -deltab))
				break;		/* page not eligible */
			if ((pp = page_create(vp, off - deltab,
			    PAGESIZE, PG_EXCL)) == NULL)
				break;		/* already have the page */
			/*
			 * Add page to front of page list.
			 */
			page_add(&plist, pp);
		}
		deltab -= PAGESIZE;

		/* scan forward from front */
		for (deltaf = PAGESIZE; off + deltaf < vp_end;
		    deltaf += PAGESIZE) {
			/*
			 * Call back to the segment driver to verify that
			 * the klustering/read ahead operation makes sense.
			 */
			if (SEGOP_KLUSTER(seg, addr, deltaf))
				break;		/* page not file extension */
			if ((pp = page_create(vp, off + deltaf,
			    PAGESIZE, PG_EXCL)) == NULL)
				break;		/* already have page */

			/*
			 * Add page to end of page list.
			 */
			page_add(&plist, pp);
			plist = plist->p_next;
		}
		*offp = off = off - deltab;
		*lenp = deltab + deltaf;
		ASSERT(off >= vp_off);

		/*
		 * If we ended up getting more than was actually
		 * requested, retract the returned length to only
		 * reflect what was requested.  This might happen
		 * if we were allowed to kluster pages across a
		 * span of (say) 5 frags, and frag size is less
		 * than PAGESIZE.  We need a whole number of
		 * pages to contain those frags, but the returned
		 * size should only allow the returned range to
		 * extend as far as the end of the frags.
		 */
		if ((vp_off + vp_len) < (off + *lenp)) {
			ASSERT(vp_end > off);
			*lenp = vp_end - off;
		}
	}
	TRACE_3 (TR_FAC_VM, TR_PVN_READ_KLUSTER,
		"pvn_read_kluster:seg %x addr %x isra %x",
		seg, addr, isra);
	return (plist);
}

/*
 * Handle pages for this vnode on either side of the page "pp"
 * which has been locked by the caller.  This routine will also
 * do klustering in the range [vp_off, vp_off + vp_len] up
 * until a page which is not found.  The offset and length
 * of pages included is returned in "*offp" and "*lenp".
 *
 * Returns a list of dirty locked pages all ready to be
 * written back.
 */
page_t *
pvn_write_kluster(vp, pp, offp, lenp, vp_off, vp_len, flags)
	register struct vnode *vp;
	page_t *pp;
	u_int *offp, *lenp;		/* return values */
	u_int vp_off, vp_len;
	int flags;
{
	register u_int off;
	page_t *dirty;
	register u_int deltab, deltaf;
	se_t se;
	u_int vp_end;

	off = pp->p_offset;

	/*
	 * Kustering should not be done if we are invalidating
	 * pages since we could destroy pages that belong to
	 * some other process if this is a swap vnode.
	 */
	if (pvn_write_noklust || (flags & B_INVAL)) {
		*offp = off;
		*lenp = PAGESIZE;
		return (pp);
	}

	if (flags & B_FREE)
		se = SE_EXCL;
	else
		se = SE_SHARED;

	dirty = pp;
	/*
	 * Scan backwards looking for pages to kluster by incrementing
	 * "deltab" and comparing "off" with "vp_off + deltab" to
	 * avoid "signed" versus "unsigned" conversion problems.
	 */
	for (deltab = PAGESIZE; off >= vp_off + deltab; deltab += PAGESIZE) {
		pp = page_lookup_nowait(vp, off - deltab, se);
		if (pp == NULL)
			break;		/* page not found */
		if (pvn_getdirty(pp, flags | B_DELWRI) == 0)
			break;
		page_add(&dirty, pp);
	}
	deltab -= PAGESIZE;

	vp_end = vp_off + vp_len;
	/* now scan forwards looking for pages to kluster */
	for (deltaf = PAGESIZE; off + deltaf < vp_end; deltaf += PAGESIZE) {
		pp = page_lookup_nowait(vp, off + deltaf, se);
		if (pp == NULL)
			break;		/* page not found */
		if (pvn_getdirty(pp, flags | B_DELWRI) == 0)
			break;
		page_add(&dirty, pp);
		dirty = dirty->p_next;
	}

	*offp = off - deltab;
	*lenp = deltab + deltaf;
	return (dirty);
}

/*
 * Generic entry point used to release the "shared/exclusive" lock
 * and the "p_iolock" on pages after i/o is complete.
 */
void
pvn_io_done(plist)
	page_t *plist;
{
	page_t *pp;

	while (plist != NULL) {
		pp = plist;
		page_sub(&plist, pp);
		page_io_unlock(pp);
		page_unlock(pp);
	}
}

/*
 * Entry point to be used by file system getpage subr's and
 * other such routines which either want to unlock pages (B_ASYNC
 * request) or destroy a list of pages if an error occurred.
 */
void
pvn_read_done(plist, flags)
	page_t *plist;
	register int flags;
{
	page_t *pp;

	while (plist != NULL) {
		pp = plist;
		page_sub(&plist, pp);
		page_io_unlock(pp);
		if (flags & B_ERROR)
			page_destroy(pp, 0);
		else
			page_unlock(pp);
	}
}

/*
 * Automagic pageout.
 * When memory gets tight, start freeing pages popping out of the
 * write queue.
 */
int	write_free = 1;
int	pages_before_pager = 200;	/* LMXXX */

/*
 * Routine to be called when page-out's complete.  Can only be
 * called from process context, not from interrupt level.  The
 * caller, typically VOP_PUTPAGE, has to explicity call this routine
 * after waiting for i/o to complete (biowait) to free the list of
 * pages associated with the buffer.  These pages must be locked
 * before i/o is initiated.
 *
 * If a write error occurs, the pages are marked as modified
 * so the write will be re-tried later.
 */
void
pvn_write_done(plist, flags)
	page_t *plist;
	register int flags;
{
	int dfree = 0;
	int pgrec = 0;
	int pgout = 0;
	int pgpgout = 0;
	page_t *pp;
	extern	freemem, lotsfree;
	struct cpu *cpup;

	ASSERT((flags & B_READ) == 0);

	/*
	 * If we are about to start paging anyway, start freeing pages.
	 */
	if (write_free && freemem < lotsfree + pages_before_pager &&
	    (flags & B_ERROR) == 0) {
		flags |= B_FREE;
	}

	/*
	 * Handle each page involved in the i/o operation.
	 */
	while (plist != NULL) {
		pp = plist;
		ASSERT(se_assert(&pp->p_selock) && page_iolock_assert(pp));
		page_sub(&plist, pp);

		if (flags & B_ERROR) {
			/*
			 * Write operation failed.  We don't want
			 * to destroy (or free) the page unless B_FORCE
			 * is set. We set the mod bit again and release
			 * all locks on the page so that it will get written
			 * back again later when things are hopefully
			 * better again.
			 * If B_INVAL and B_FORCE is set we really have
			 * to destroy the page.
			 */
			if ((flags & (B_INVAL|B_FORCE)) == (B_INVAL|B_FORCE)) {
				page_io_unlock(pp);
				page_destroy(pp, 0);
			} else {
				hat_setmod(pp);
				page_io_unlock(pp);
				page_unlock(pp);
			}
		} else if (flags & B_INVAL) {
			/*
			 * XXX - Failed writes with B_INVAL set are
			 * not handled appropriately.
			 */
			page_io_unlock(pp);
			page_destroy(pp, 0);
		} else if (flags & B_FREE) {
			page_io_unlock(pp);
			pgout = 1;
			pgpgout++;
			TRACE_3 (TR_FAC_VM, TR_PAGE_WS_OUT,
				"page_ws_out:pp %x vp %x offset %x",
				pp, pp->p_vnode, pp->p_offset);

			/*
			 * The page_struct_lock need not be acquired to
			 * examine "p_lckcnt" and "p_cowcnt" since we'll
			 * have an "exclusive" lock if the upgrade succeeds.
			 */
			if (page_tryupgrade(pp) &&
			    pp->p_lckcnt == 0 && pp->p_cowcnt == 0) {
				/*
				 * Check if someone has reclaimed the
				 * page.  If ref and mod are not set, no
				 * one is using it so we can free it.
				 * The rest of the system is careful
				 * to use the NOSYNC flag to unload
				 * translations set up for i/o w/o
				 * affecting ref and mod bits.
				 *
				 * Obtain a copy of the real hardware
				 * mod bit using hat_pagesync(pp, HAT_DONTZER0)
				 * to avoid having to flush the cache.
				 *
				 * Note that we look at the "p_mod"
				 * bit and the "p_mapping" field without
				 * holding the "hat_mutex" as a safe
				 * "optimistic" optimization that we
				 * will verify below.
				 */
				if (!PP_ISMOD(pp) && pp->p_mapping)
					hat_pagesync(pp, HAT_DONTZERO);
			ck_refmod:
				if (!PP_ISREF(pp) && !PP_ISMOD(pp)) {
					if (pp->p_mapping) {
						/*
						 * Doesn't look like the page
						 * was modified so now we
						 * really have to unload the
						 * translations.  Meanwhile
						 * another CPU could've
						 * modified it so we have to
						 * check again.  We don't loop
						 * forever here because now
						 * the translations are gone
						 * and no one can get a new one
						 * since we have the "exclusive"
						 * lock on the page.
						 */
						hat_pageunload(pp);
						goto ck_refmod;
					}
					page_free(pp, flags & B_DONTNEED);
					dfree++;
				} else {
					page_unlock(pp);
					pgrec++;
					TRACE_3 (TR_FAC_VM, TR_PAGE_WS_FREE,
					"page_ws_free:pp %x vp %x offset %x",
					pp, pp->p_vnode, pp->p_offset);
				}
			} else {
				/*
				 * Page is either `locked' in memory
				 * or was reclaimed and now has a
				 * "shared" lock, so release it.
				 */
				page_unlock(pp);
			}
		} else {
			/*
			 * Neither B_FREE nor B_INVAL nor B_ERROR.
			 * Just release locks.
			 */
			page_io_unlock(pp);
			page_unlock(pp);
		}
	}

	CPU_STAT_ENTER_K(CPU);
	cpup = CPU;		/* get cpup now that CPU cannot change */
	CPU_STAT_ADDQ(cpup, cpu_vminfo.dfree, dfree);
	CPU_STAT_ADDQ(cpup, cpu_vminfo.pgrec, pgrec);
	CPU_STAT_ADDQ(cpup, cpu_vminfo.pgout, pgout);
	CPU_STAT_ADDQ(cpup, cpu_vminfo.pgpgout, pgpgout);
	CPU_STAT_EXIT_K(cpup);
}

/*
 * Flags are composed of {B_ASYNC, B_INVAL, B_FREE, B_DONTNEED, B_DELWRI,
 * B_TRUNC, B_FORCE}.  B_DELWRI indicates that this page is part of a kluster
 * operation and is only to be considered if it doesn't involve any
 * waiting here.  B_TRUNC indicates that the file is being truncated
 * and so no i/o needs to be done. B_FORCE indicates that the page
 * must be destroyed so don't try wrting it out.
 *
 * The caller must ensure that the page is locked.  Returns 1, if
 * the page should be written back (the "iolock" is held in this
 * case), or 0 if the page has been dealt with or has been
 * unlocked.
 */
int
pvn_getdirty(pp, flags)
	register page_t *pp;
	int flags;
{
	ASSERT((flags & (B_INVAL | B_FREE)) ?
	    se_excl_assert(&pp->p_selock) : se_shared_assert(&pp->p_selock));
	ASSERT(pp->p_free == 0);

	/*
	 * If trying to invalidate or free a logically `locked' page,
	 * forget it.  Don't need page_struct_lock to check p_lckcnt and
	 * p_cowcnt as the page is exclusively locked.
	 */
	if ((flags & (B_INVAL | B_FREE)) && !(flags & (B_TRUNC|B_FORCE)) &&
	    (pp->p_lckcnt != 0 || pp->p_cowcnt != 0)) {
		page_unlock(pp);
		return (0);
	}

	/*
	 * Now acquire the i/o lock so we can add it to the dirty
	 * list (if necessary).  We avoid blocking on the i/o lock
	 * in the following cases:
	 *
	 *	If B_DELWRI is set, which implies that this request is
	 *	due to a klustering operartion.
	 *
	 *	If this is an async (B_ASYNC) operation and we are not doing
	 *	invalidation (B_INVAL) [The current i/o or fsflush will ensure
	 *	that the the page is written out].
	 */
	if ((flags & B_DELWRI) || ((flags & (B_INVAL|B_ASYNC)) == B_ASYNC)) {
		if (!page_io_trylock(pp)) {
			page_unlock(pp);
			return (0);
		}
	} else {
		page_io_lock(pp);
	}

	/*
	 * If we want to free or invalidate the page then
	 * we need to unload it so that anyone who wants
	 * it will have to take a minor fault to get it.
	 * Otherwise, we're just writing the page back so we
	 * need to sync up the hardwre and software mod bit to
	 * detect any future modifications.  We clear the
	 * software mod bit when we put the page on the dirty
	 * list.
	 */
	if (flags & (B_INVAL | B_FREE)) {
		if (pp->p_mapping)
			hat_pageunload(pp);
	} else {
		if (pp->p_mapping)
			hat_pagesync(pp, HAT_ZERORM);
	}

	if (!PP_ISMOD(pp) || (flags & B_TRUNC)) {
		/*
		 * Don't need to add it to the
		 * list after all.
		 */
		page_io_unlock(pp);
		if (flags & B_INVAL) {
			page_destroy(pp, 0);
		} else if (flags & B_FREE) {
			page_free(pp, (flags & B_DONTNEED));
		} else {
			page_unlock(pp);
		}
		return (0);
	}

	/*
	 * Page is dirty, get it ready for the write back
	 * and add page to the dirty list.
	 */
	hat_clrrefmod(pp);

	/*
	 * If we're going to free the page when we're done
	 * then we can let others try to use it starting now.
	 * We'll detect the fact that they used it when the
	 * i/o is done and avoid freeing the page.
	 */
	if (flags & B_FREE)
		page_downgrade(pp);


	TRACE_3 (TR_FAC_VM, TR_PVN_GETDIRTY,
		"pvn_getdirty:pp %x vp %x offset %x",
		pp, pp->p_vnode, pp->p_offset);

	return (1);
}

/*
 * Run down the vplist and handle all pages whose offset is >= off.
 * Call the putapage routine to write back each dirty page.  The
 * "exclusive" lock is acquired for each page if B_INVAL or B_FREE
 * is specified, otherwise they are "shared" locked.
 *
 * Flags are {B_ASYNC, B_INVAL, B_FREE, B_DONTNEED, B_TRUNC}
 *
 * It is important that pages are *always* added to the end of the
 * vplist in order to guarantee that this operation will terminate.
 */
int
pvn_vplist_dirty(vp, off, putapage, flags, cred)
	register struct vnode *vp;
	u_int off;
	int (*putapage)();
	int flags;
	struct cred *cred;
{
	register page_t *pp;
	page_t *ppnext;
	page_t	mark;		/* next page marker */
	page_t	end;		/* end page marker */
	se_t se;
	int err = 0;

	ASSERT(vp->v_type != VCHR);

	if (vp->v_pages == NULL)
		return (0);
	if (flags & (B_INVAL | B_FREE))
		se = SE_EXCL;
	else
		se = SE_SHARED;
	/*
	 * Serialize vplist_dirty operations on this vnode. We
	 * cannot allow more than 1 thread to insert marker pages
	 * in the vplist.
	 */
	mutex_enter(&vp->v_lock);
	while (vp->v_flag & VVMLOCK)
		cv_wait(&vp->v_cv, &vp->v_lock);

	vp->v_flag |= VVMLOCK;
	mutex_exit(&vp->v_lock);

	page_idlock_enter(se);
	/*
	 * Insert an end marker on the vplist to signal the
	 * termination of the list traversal.
	 * All pages on the vplist at the time of the call are
	 * processed.  New pages may be added (always at the
	 * end of the list) and pages may be deleted
	 * during this operation.  The new pages added will not be
	 * processed by this invocation.
	 */
	end.p_vnode = vp;
	end.p_offset = -1;
	mark.p_vnode = vp;
	mark.p_offset = -2;

	if (vp->v_pages) {
		/*
		 * Since mark and end are local, we must keep the
		 * stack from being swapped out while they're on the
		 * page list.
		 */
		curthread->t_dontswap++;	/* keep end resident */

		/* Add end marker to end of list */
		page_vpadd(&vp->v_pages->p_vpprev->p_vpnext, &end);
	} else {
		/* Nothing to do */
		page_idlock_exit();
		mutex_enter(&vp->v_lock);
		vp->v_flag &= ~VVMLOCK;
		cv_broadcast(&vp->v_cv);
		mutex_exit(&vp->v_lock);
		return (0);
	}
top:
	for (pp = vp->v_pages; pp != &end && err == 0; pp = ppnext) {
		ASSERT(pp->p_vnode == vp);
		ppnext = pp->p_vpnext;
		if (pp->p_offset < off)
			continue;	/* skip it */

		page_freelock_enter();
		if (pp->p_free) {
			if (flags & B_INVAL)
				page_destroy_free(pp);
			page_freelock_exit();
		} else {
			if (flags & (B_INVAL | B_FREE)) {
				page_freelock_exit();
				if (!page_lock(pp, SE_EXCL)) {
					/*
					 * Can`t lock the page, so
					 * start all over again.
					 */
					goto top;
				}
			} else {
				if (!page_trylock(pp, SE_SHARED)) {
					/*
					 * Couldn't lock the page.  This
					 * implies that the page contents
					 * are invalid or it is in the
					 * process of being destroyed.
					 * Since we were only attempting
					 * to write the page out, skip it
					 * on the assumption that someone
					 * else is (or will) deal with it
					 * later.
					 */
					page_freelock_exit();
					continue;
				}
				page_freelock_exit();
			}

			/*
			 * Successfully locked the page.  Before processing
			 * it further, insert a dummy page after it so we
			 * can find the "next" page to process when we're
			 * done with this one.  This must be done before
			 * releasing the "page_idlock" to prevent pages
			 * from disappearing off the vp list, and causing
			 * "ppnext" that we saved at the top of the loop
			 * from becoming invalid.
			 */
			page_vpadd(&ppnext, &mark); /* insert before ppnext */
			page_idlock_exit();

			/*
			 * pvn_getdirty() will deal with the page, either
			 * destroying, freeing, or skipping (in which case
			 * our lock is gone), or adding it to the dirty list
			 * (in which case our lock will be used to hold the
			 * page during the i/o and will be released on
			 * i/o completion).
			 */
			if (pvn_getdirty(pp, flags)) {
				/*
				 * The page is dirty and needs to be written
				 * back.  The putapage() routine will write
				 * it, and will kluster any other adjacent
				 * dirty pages it can.
				 */
				err = (*putapage)(vp, pp, NULL, NULL, flags,
				    cred);
			}
			page_idlock_enter(se);

			/*
			 * Recompute the next page (i.e., the one right
			 * after the marker page) to be dealt with and
			 * remove the marker page.
			 */
			ppnext = mark.p_vpnext;
			page_vpsub(&vp->v_pages, &mark);
		}
	}
	/*
	 * Remove marker page and wakeup anyone blocked
	 */
	mutex_enter(&vp->v_lock);
	page_vpsub(&vp->v_pages, &end);
	vp->v_flag &= ~VVMLOCK;
	cv_broadcast(&vp->v_cv);
	mutex_exit(&vp->v_lock);

	curthread->t_dontswap--;	/* allow swapping */

	page_idlock_exit();
	return (err);
}

/*
 * Zero out zbytes worth of data. Caller should be aware that this
 * routine may enter back into the fs layer (xxx_getpage). Locks
 * that the xxx_getpage routine may need should not be held while
 * calling this.
 */
void
pvn_vpzero(vp, vplen, zbytes)
	register struct vnode *vp;
	register u_int vplen;
	u_int zbytes;
{
	caddr_t addr;

	ASSERT(vp->v_type != VCHR);

	if (vp->v_pages == NULL || zbytes == 0)
		return;

	/*
	 * We get the last page and handle the partial
	 * zeroing via kernel mappings.  This will make the page
	 * dirty so that we know that when this page is written
	 * back, the zeroed information will go out with it.  If
	 * the page is not currently in memory, then the kzero
	 * operation will cause it to be brought it.  We use kzero
	 * instead of bzero so that if the page cannot be read in
	 * for any reason, the system will not panic.  We need
	 * to zero out a minimum of the fs given zbytes, but we
	 * might also have to do more to get the entire last page.
	 */

	if ((zbytes + (vplen & MAXBOFFSET)) > MAXBSIZE)
		cmn_err(CE_PANIC, "pvn_vptrunc zbytes");
	addr = segmap_getmapflt(segkmap, vp, vplen, zbytes, 1, S_WRITE);
	(void) kzero(addr + (vplen & MAXBOFFSET),
	    MAX(zbytes, PAGESIZE - (vplen & PAGEOFFSET)));
	(void) segmap_release(segkmap, addr, SM_WRITE | SM_ASYNC);
}

/*
 * Handles common work of the VOP_GETPAGE routines when more than
 * one page must be returned by calling a file system specific operation
 * to do most of the work.  Must be called with the vp already locked
 * by the VOP_GETPAGE routine.
 */
int
pvn_getpages(getapage, vp, off, len, protp, pl, plsz, seg, addr, rw, cred)
	int (*getapage)();
	struct vnode *vp;
	u_int off, len;
	u_int *protp;
	page_t *pl[];
	u_int plsz;
	struct seg *seg;
	register caddr_t addr;
	enum seg_rw rw;
	struct cred *cred;
{
	register page_t **ppp;
	register u_int o, eoff;
	u_int sz, xlen;
	int err;

	ASSERT(plsz >= len);		/* insure that we have enough space */

	/*
	 * Loop one page at a time and let getapage function fill
	 * in the next page in array.  We only allow one page to be
	 * returned at a time (except for the last page) so that we
	 * don't have any problems with duplicates and other such
	 * painful problems.  This is a very simple minded algorithm,
	 * but it does the job correctly.  We hope that the cost of a
	 * getapage call for a resident page that we might have been
	 * able to get from an earlier call doesn't cost too much.
	 */
	ppp = pl;
	sz = PAGESIZE;
	eoff = off + len;
	xlen = len;
	for (o = off; o < eoff; o += PAGESIZE, addr += PAGESIZE,
	    xlen -= PAGESIZE) {
		if (o + PAGESIZE >= eoff) {
			/*
			 * Last time through - allow the all of
			 * what's left of the pl[] array to be used.
			 */
			sz = plsz - (o - off);
		}
		err = (*getapage)(vp, o, xlen, protp, ppp, sz, seg, addr,
		    rw, cred);
		if (err) {
			/*
			 * Release any pages we already got.
			 */
			if (o > off && pl != NULL) {
				for (ppp = pl; *ppp != NULL; *ppp++ = NULL)
					page_unlock(*ppp);
			}
			break;
		}
		if (pl != NULL)
			ppp++;
	}
	return (err);
}

/*
 * Initialize the page list array.
 */
void
pvn_plist_init(pp, pl, plsz, off, io_len, rw)
	page_t *pp;
	page_t *pl[];
	u_int plsz;
	u_int off;
	u_int io_len;
	enum seg_rw rw;
{
	register int sz;
	register page_t *ppcur, **ppp;

	if (plsz >= io_len) {
		/*
		 * Everything fits, set up to load
		 * all the pages.
		 */
		sz = io_len;
	} else {
		/*
		 * Set up to load plsz worth
		 * starting at the needed page.
		 */
		while (pp->p_offset != off) {
			/* XXX - Do we need this assert? */
			ASSERT(pp->p_next->p_offset !=
			    pp->p_offset);
			/*
			 * Remove page from the i/o list,
			 * release the i/o and the page lock.
			 */
			ppcur = pp;
			page_sub(&pp, ppcur);
			page_io_unlock(ppcur);
			page_unlock(ppcur);
		}
		sz = plsz;
	}

	/*
	 * Initialize the page list array.
	 */
	ppp = pl;
	do {
		ppcur = pp;
		*ppp++ = ppcur;
		page_sub(&pp, ppcur);
		page_io_unlock(ppcur);
		if (rw != S_CREATE)
			page_downgrade(ppcur);
		sz -= PAGESIZE;
	} while (sz > 0 && pp != NULL);
	*ppp = NULL;		/* terminate list */

	/*
	 * Now free the remaining pages that weren't
	 * loaded in the page list.
	 */
	while (pp != NULL) {
		ppcur = pp;
		page_sub(&pp, ppcur);
		page_io_unlock(ppcur);
		page_unlock(ppcur);
	}
}
