/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)fifovnops.c	1.2	90/11/28 SMI"	/* SVr4.0 1.52	*/
/*
 * FIFOFS file system vnode operations.  This file system
 * type supports STREAMS-based pipes and FIFOs.
 */
#include "sys/types.h"
#include "sys/param.h"
#include "sys/systm.h"
#include "sys/sysmacros.h"
#include "sys/cred.h"
#include "sys/errno.h"
#include "sys/time.h"
#include "sys/file.h"
#include "sys/fcntl.h"
#include "sys/flock.h"
#include "sys/kmem.h"
#include "sys/uio.h"
#include "sys/vfs.h"
#include "sys/vnode.h"
#include "sys/signal.h"
#include "sys/user.h"
#include "sys/fs/fifonode.h"
#include "sys/conf.h"
#include "sys/stream.h"
#include "sys/strsubr.h"
#include "sys/stropts.h"
#include "sys/proc.h"
#include "fs/fs_subr.h"

/*
 * Define the routines/data structures used in this file.
 */
int	fifo_open(),	fifo_close(),	fifo_read(),	fifo_write();
int	fifo_getattr(),	fifo_setattr(),	fifo_realvp(),	fifo_access();
int	fifo_fid(),	fifo_fsync(),	fifo_seek();
int	fifo_ioctl(),	fifo_poll();
void	fifo_inactive(),		fifo_rwlock(),	fifo_rwunlock();

/*
 * Define the routines/data structures external to this file.
 */
extern	int	strwrite(),	strread(),	strioctl(),	strpoll();
extern	int	strclose(),	strclean(),	putnextctl();
extern	int	fifo_stropen(),	nm_unmountall();
extern	dev_t	fifodev;
extern	void	fifo_flush(),	fiforemove();
extern	void	fifo_cleanup(),	runqueues();
extern  int	cleanlocks();

extern struct qinit stwdata;
extern struct qinit strdata;
extern char qrunflag;
extern kmutex_t ftable_lock;

struct  streamtab fifoinfo = { &strdata, &stwdata, NULL, NULL };

struct vnodeops fifo_vnodeops = {
	fifo_open,
	fifo_close,
	fifo_read,
	fifo_write,
	fifo_ioctl,
	fs_setfl,
	fifo_getattr,
	fifo_setattr,
	fifo_access,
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
	fifo_fsync,
	fifo_inactive,
	fifo_fid,
	fifo_rwlock,
	fifo_rwunlock,
	fifo_seek,
	fs_cmp,
	fs_frlock,
	fs_nosys,	/* space */
	fifo_realvp,
	fs_nosys,	/* getpage */
	fs_nosys,	/* putpage */
	fs_nosys,	/* mmap */
	fs_nosys,	/* addmap */
	fs_nosys,	/* delmap */
	fifo_poll,
	fs_nosys,	/* dump */
	fs_pathconf
};

/*
 * Return the fifoinfo structure.
 */
struct streamtab *
fifo_getinfo()
{
	return (&fifoinfo);
}

/*
 * Open and stream a FIFO.
 * If this is the first open of the file (FIFO is not streaming),
 * initialize the fifonode and attach a stream to the vnode.
 */
int
fifo_open(vpp, flag, crp)
	struct vnode **vpp;
	int flag;
	struct cred *crp;
{
	struct vnode *vp = *vpp;
	register struct fifonode *fnp = VTOF(vp);
	register int error = 0;
	int firstopen = 0;
	struct fifolock *fn_lock = fnp->fn_lock;

	flag &= ~FCREAT;		/* paranoia */
	mutex_enter(&fn_lock->flk_lock);
	if ((flag & FREAD) && (fnp->fn_rcnt++ == 0))
		cv_broadcast(&fnp->fn_rcnt_cv);

	if (flag & FWRITE) {
		if ((flag & (FNDELAY|FNONBLOCK)) && fnp->fn_rcnt == 0) {
			mutex_exit(&fn_lock->flk_lock);
			return (ENXIO);
		}
		if (fnp->fn_wcnt++ == 0)
			cv_broadcast(&fnp->fn_wcnt_cv);
	}
	if (flag & FREAD) {
		while (fnp->fn_wcnt == 0) {
			if (flag & (FNDELAY|FNONBLOCK))
				goto str;
			if (!cv_wait_sig(&fnp->fn_wcnt_cv,
			    &fn_lock->flk_lock)) {
				fifo_cleanup(*vpp, flag & FMASK);
				mutex_exit(&fn_lock->flk_lock);
				return (EINTR);
			}
		}
	}
	if (flag & FWRITE) {
		while (fnp->fn_rcnt == 0)
			if (!cv_wait_sig(&fnp->fn_rcnt_cv,
			    &fn_lock->flk_lock)) {
				fifo_cleanup(*vpp, flag & FMASK);
				mutex_exit(&fn_lock->flk_lock);
				return (EINTR);
			}
	}
str:
	mutex_exit(&fn_lock->flk_lock);
	/*
	 * fifo_stropen will take care of twisting the queues on the first
	 * open.  The 1 being passed in means twist the queues on the first
	 * open.
	 */
	if (error = fifo_stropen(vpp, flag, crp, 1)) {
		mutex_enter(&fn_lock->flk_lock);
		fifo_cleanup(*vpp, flag & FMASK);
		mutex_exit(&fn_lock->flk_lock);
	}
	return (error);
}

/*
 * Close down a stream.
 * Call cleanlocks() and strclean() on every close.
 * If last close (count is <= 1 and vnode reference
 * count is 1), call strclose() to close down the
 * stream.
 * If closing a pipe, send hangup message and force
 * the other end to be unmounted.
 */
/*ARGSUSED*/
int
fifo_close(vp, flag, count, offset, crp)
	struct vnode *vp;
	int flag;
	int count;
	offset_t offset;
	struct cred *crp;
{
	register struct fifonode *fnp = VTOF(vp);
	register int error = 0;
	int do_nmunmount = 0;
	struct vnode *fn_mate;
	struct fifolock *fn_lock = fnp->fn_lock;
	struct stdata *stp;
	queue_t	*mate;
	int sendsig = 0;

	/*
	 * if pipe/FIFO is not streaming, a previous open
	 * may have been interrupted.
	 */
	if (!vp->v_stream)
		return (0);
	/*
	 * clean locks and clear events.
	 */
	cleanlocks(vp, ttoproc(curthread)->p_epid, ttoproc(curthread)->p_sysid);
	strclean(vp);
	/*
	 * If a file still has the pipe/FIFO open, return.
	 */
	if ((unsigned) count > 1)
		return (0);

	stp = FTOV(fnp)->v_stream;
	mutex_enter(&fn_lock->flk_lock);
	mutex_enter(&stp->sd_lock);
	/*
	 * Wake up any sleeping readers/writers.
	 */
	if (flag & FREAD) {
		fnp->fn_rcnt--;
		cv_broadcast(&vp->v_stream->sd_wrq->q_wait);
	}
	if (flag & FWRITE) {
		fnp->fn_wcnt--;
		if (fnp->fn_wcnt == 0)
			sendsig = 1;
		cv_broadcast(&(RD(vp->v_stream->sd_wrq)->q_wait));
	}
	mutex_exit(&stp->sd_lock);
	/*
	 * if it is last writer to go, signal the reader that might
	 * be stuck in poll().
	 */
	if (sendsig && fnp->fn_rcnt > 0) {
		enterq(vp->v_stream->sd_wrq);
		putnextctl(vp->v_stream->sd_wrq, M_HANGUP);
		qenable(vp->v_stream->sd_wrq->q_next);
		leaveq(vp->v_stream->sd_wrq);
	}
	fnp->fn_open--;
	if (fnp->fn_open > 0) {
		mutex_exit(&fn_lock->flk_lock);
		return (0);
	}
	/*
	 * If no more readers and writers, tear down the stream, send
	 * hangup message to other side and force an unmount of
	 * other end.
	 */
	if ((fnp->fn_flag & ISPIPE) && fnp->fn_mate) {
		enterq(vp->v_stream->sd_wrq);

		/*
		 * find stream on mate side and keep it safe from pushes
		 * and pops for a while
		 */
		mate = (fnp->fn_mate)->v_stream->sd_wrq;
		ASSERT(mate != NULL);
		enterq(mate);
		putnextctl(vp->v_stream->sd_wrq, M_HANGUP);
		qenable(vp->v_stream->sd_wrq->q_next);
		leaveq(vp->v_stream->sd_wrq);
		VTOF(fnp->fn_mate)->fn_mate = NULL;
		if ((fnp->fn_mate)->v_stream->sd_flag & STRMOUNT) {
			/*
			 * I must hold it since I am going to release it
			 * after dropping fn_lock->flk_lock.
			 */
			VN_HOLD(fn_mate = fnp->fn_mate);
			do_nmunmount = 1;
		}
		error = strclose(vp, flag, crp);
		leaveq(mate);
	} else {
		error = strclose(vp, flag, crp);
	}
	cv_broadcast(&fnp->fn_unique_cv);
	fnp->fn_mate = NULL;
	mutex_exit(&fn_lock->flk_lock);
	if (do_nmunmount) {
		(void) nm_unmountall(fn_mate, crp);
		VN_RELE(fn_mate);
	}
	return (error);
}

/*
 * Read from a pipe or FIFO.
 * return 0 if....
 *    (1) user read request is 0 or no stream
 *    (2) broken pipe with no data
 *    (3) write-only FIFO with no data
 *    (4) no data and delay flags set.
 * While there is no data to read....
 *   -  if the NDELAY/NONBLOCK flag is set, return 0/EAGAIN.
 *   -  unlock the fifonode and sleep waiting for a writer.
 *   -  if a pipe and it has a mate, sleep waiting for its mate
 *	to write.
 */
/*ARGSUSED*/
int
fifo_read(vp, uiop, ioflag, crp)
	struct vnode *vp;
	struct uio *uiop;
	int ioflag;
	struct cred *crp;
{
	register struct fifonode *fnp = VTOF(vp);
	register int error = 0;
	struct fifolock *fn_lock = fnp->fn_lock;
	struct stdata *stp = FTOV(fnp)->v_stream;

	/*
	 * The lock is set by a call to VOP_RWLOCK in the vnode layer.
	 * Note that streams locking is not needed here because nobody
	 * can touch the stream as long as I am holding fn_lock.
	 */
	ASSERT(MUTEX_HELD(&fn_lock->flk_lock));
	if (uiop->uio_resid == 0 || !vp->v_stream)
		return (0);
	do {
		mutex_enter(&stp->sd_lock);
		if (RD(vp->v_stream->sd_wrq)->q_first == NULL) {
			if ((fnp->fn_flag & ISPIPE) && (!fnp->fn_mate)) {
				mutex_exit(&stp->sd_lock);
				return (0);
			}
			if (!(fnp->fn_flag & ISPIPE) && (fnp->fn_wcnt == 0)) {
				mutex_exit(&stp->sd_lock);
				return (0);
			}
			if (uiop->uio_fmode & FNDELAY) {
				mutex_exit(&stp->sd_lock);
				return (0);
			}
			if (uiop->uio_fmode & FNONBLOCK) {
				mutex_exit(&stp->sd_lock);
				return (EAGAIN);
			}
			vp->v_stream->sd_flag |= RSLEEP;
			mutex_exit(&fn_lock->flk_lock);
			if (!cv_wait_sig(&(RD(vp->v_stream->sd_wrq)->q_wait),
			    &stp->sd_lock)) {
				mutex_exit(&stp->sd_lock);
				mutex_enter(&fn_lock->flk_lock);
				return (EINTR);
			}
			mutex_exit(&stp->sd_lock);
			mutex_enter(&fn_lock->flk_lock);
		} else
			mutex_exit(&stp->sd_lock);
		error = strread(vp, uiop, crp);
	} while (error == ESTRPIPE);
	if (error == 0) {
		if (fnp->fn_realvp) {
			struct vattr va;

			va.va_mask = AT_ATIME;
			va.va_atime = hrestime;
			VOP_SETATTR(fnp->fn_realvp, &va, 0, crp);
		} else {
			fnp->fn_atime = hrestime.tv_sec;
			if (fnp->fn_mate)
				VTOF(fnp->fn_mate)->fn_atime = hrestime.tv_sec;
		}
	}
	mutex_enter(&stp->sd_lock);
	cv_broadcast(&vp->v_stream->sd_wrq->q_wait);
	mutex_exit(&stp->sd_lock);
	return (error);
}

/*
 * send SIGPIPE and return EPIPE if ...
 *   (1) broken pipe
 *   (2) FIFO is not open for reading
 * return 0 if...
 *   (1) no stream
 *   (2) user request is 0 and STRSNDZERO is not set
 * While the stream is flow controlled....
 *   -  if the NDELAY/NONBLOCK flag is set, return 0/EAGAIN.
 *   -  unlock the fifonode and sleep waiting for a reader.
 *   -  if a pipe and it has a mate, sleep waiting for its mate
 *	to read.
 */
/*ARGSUSED*/
int
fifo_write(vp, uiop, ioflag, crp)
	struct vnode *vp;
	struct uio *uiop;
	int ioflag;
	struct cred *crp;
{
	register struct fifonode *fnp = VTOF(vp);
	register int error = 0;
	register int write_size = uiop->uio_resid;
	struct fifolock *fn_lock = fnp->fn_lock;
	struct stdata *stp = FTOV(fnp)->v_stream;

	uiop->uio_loffset = 0;
	if (!vp->v_stream)
		return (0);
	/*
	 * The lock is set by a call to VOP_RWLOCK in the vnode layer.
	 * Note that streams locking is not needed here because nobody
	 * can touch the stream as long as I am holding fn_lock.
	 */
	ASSERT(MUTEX_HELD(&fn_lock->flk_lock));
	if (fnp->fn_rcnt == 0 || (!fnp->fn_mate && fnp->fn_flag & ISPIPE)) {
		tsignal(curthread, SIGPIPE);
		return (EPIPE);
	}
	if ((write_size == 0) && !(vp->v_stream->sd_flag & STRSNDZERO))
			return (0);

	while ((error = strwrite(vp, uiop, crp)) == ESTRPIPE) {
		if (uiop->uio_fmode & FNDELAY)
			return (0);
		if (uiop->uio_fmode & FNONBLOCK) {
			if (uiop->uio_resid < write_size)
				return (0);
			else
				return (EAGAIN);
		}
		if (fnp->fn_rcnt == 0 ||
		    (!fnp->fn_mate && fnp->fn_flag & ISPIPE)) {
			tsignal(curthread, SIGPIPE);
			return (EPIPE);
		}
		mutex_enter(&stp->sd_lock);
		mutex_exit(&fn_lock->flk_lock);
		vp->v_stream->sd_flag |= WSLEEP;
		if (!cv_wait_sig(&vp->v_stream->sd_wrq->q_wait,
		    &stp->sd_lock)) {
			mutex_exit(&stp->sd_lock);
			mutex_enter(&fn_lock->flk_lock);
			return (EINTR);
		}
		mutex_exit(&stp->sd_lock);
		mutex_enter(&fn_lock->flk_lock);
	}
	if (error == 0) {
		if (fnp->fn_realvp) {
			struct vattr va;

			va.va_mask = AT_MTIME;
			va.va_mtime = hrestime;
			VOP_SETATTR(fnp->fn_realvp, &va, 0, crp);
		} else {
			fnp->fn_mtime = fnp->fn_ctime = hrestime.tv_sec;
			if (fnp->fn_mate) {
				VTOF(fnp->fn_mate)->fn_mtime = hrestime.tv_sec;
				VTOF(fnp->fn_mate)->fn_ctime = hrestime.tv_sec;
			}
		}
	}
	mutex_enter(&stp->sd_lock);
	cv_broadcast(&(RD(vp->v_stream->sd_wrq)->q_wait));
	mutex_exit(&stp->sd_lock);
	return (error);
}

/*
 * Handle I_FLUSH and I_RECVFD request.  All other request are
 * directly sent to the stream head.
 */
fifo_ioctl(vp, cmd, arg, mode, cr, rvalp)
	register struct vnode *vp;
	int cmd;
	int arg;
	int mode;
	struct cred *cr;
	int *rvalp;
{
	register struct stdata *stp = vp->v_stream;
	register struct fifonode *fnp = VTOF(vp);
	register int error = 0;
	caddr_t wakeadr;
	struct fifolock *fn_lock = fnp->fn_lock;
	queue_t	*mate;
	int copyflag;

	switch (cmd) {

	default:
		mutex_enter(&fn_lock->flk_lock);
		if (fnp->fn_flag & ISPIPE && fnp->fn_mate) {
			claimq(mate = fnp->fn_mate->v_stream->sd_wrq);
		} else
			mate = NULL;
		mutex_exit(&fn_lock->flk_lock);
		error = strioctl(vp, cmd, arg, mode, U_TO_K, cr, rvalp);
		if (mate)
			releaseq(mate);
		return (error);

	case I_FLUSH:
		stp = vp->v_stream;
		if (arg & ~FLUSHRW)
			return (EINVAL);
		/*
		 * Must hold the flk_lock to prevent another thread
		 * from closing the other side while I am flushing.
		 */
		mutex_enter(&fn_lock->flk_lock);
		/*
		 * If there are modules on the stream, pass
		 * the flush request to the stream head.
		 */
		enterq(stp->sd_wrq);
		if (stp->sd_wrq->q_next &&
			stp->sd_wrq->q_next->q_qinfo != &strdata) {
				error = strioctl(vp, cmd, arg, mode, U_TO_K,
				    cr, rvalp);
				leaveq(stp->sd_wrq);
				mutex_exit(&fn_lock->flk_lock);
				return (error);
		}
		/*
		 * flush the queues.
		 */
		if (arg & FLUSHR) {
			(void) fifo_flush(RD(stp->sd_wrq));
			mutex_enter(&stp->sd_lock);
			cv_broadcast(&vp->v_stream->sd_wrq->q_wait);
			mutex_exit(&stp->sd_lock);
		}
		if ((arg & FLUSHW) && (stp->sd_wrq->q_next)) {
			(void) fifo_flush(stp->sd_wrq->q_next);
			if (fnp->fn_flag & ISPIPE && fnp->fn_mate)
				stp = fnp->fn_mate->v_stream;
			mutex_enter(&stp->sd_lock);
			cv_broadcast(&stp->sd_wrq->q_wait);
			mutex_exit(&stp->sd_lock);
		}
		leaveq(stp->sd_wrq);
		mutex_exit(&fn_lock->flk_lock);
		/*
		 * run the queues
		 */
		if (qready())
			runqueues();
		break;

	/*
	 * The FIFOSEND flag is set to inform other processes that a file
	 * descriptor is pending at the stream head of this pipe.
	 * process has completed processing the file descriptor.
	 *
	 * The FIFOSEND flag is set by CONNLD when it is about to
	 * block waiting for the server to receive the file
	 * descriptor.
	 */
	case I_E_RECVFD:
	case I_RECVFD:
		copyflag = U_TO_K;
		/*
		 * Yecch, why should fifo's know about RFS....
		 */
		if (RF_SERVER())
			copyflag = K_TO_K;
		if ((error = strioctl(vp, cmd, arg, mode, copyflag, cr,
		    rvalp)) == 0) {
			mutex_enter(&fn_lock->flk_lock);
			if (fnp->fn_flag & FIFOSEND) {
				fnp->fn_flag &= ~FIFOSEND;
				cv_broadcast(&fnp->fn_unique_cv);
			}
			mutex_exit(&fn_lock->flk_lock);
		}
		break;
	}
	return (error);
}

/*
 * If shadowing a vnode (FIFOs), apply the VOP_GETATTR to the shadowed
 * vnode to Obtain the node information. If not shadowing (pipes), obtain
 * the node information from the credentials structure.
 */
int
fifo_getattr(vp, vap, flags, crp)
	struct vnode *vp;
	struct vattr *vap;
	int flags;
	struct cred *crp;
{
	register int error = 0;
	register struct fifonode *fnp = VTOF(vp);
	struct queue *qp;
	struct qband *bandp;
	struct fifolock *fn_lock = fnp->fn_lock;

	if (fnp->fn_realvp) {
		/*
		 * for FIFOs or mounted pipes
		 */
		if (error = VOP_GETATTR(fnp->fn_realvp, vap, flags, crp))
			return (error);
		mutex_enter(&fn_lock->flk_lock);
	} else {
		/*
		 * for non-attached/ordinary pipes
		 */
		vap->va_mode = 0;
		mutex_enter(&fn_lock->flk_lock);
		vap->va_atime.tv_sec = fnp->fn_atime;
		vap->va_atime.tv_nsec = 0;
		vap->va_mtime.tv_sec = fnp->fn_mtime;
		vap->va_mtime.tv_nsec = 0;
		vap->va_ctime.tv_sec = fnp->fn_ctime;
		vap->va_ctime.tv_nsec = 0;
		vap->va_uid = crp->cr_uid;
		vap->va_gid = crp->cr_gid;
		vap->va_nlink = 0;
		vap->va_fsid = fifodev;
		vap->va_nodeid = fnp->fn_ino;
		vap->va_rdev = 0;
	}
	vap->va_type = VFIFO;
	vap->va_blksize = PIPE_BUF;
	/*
	 * Size is number of un-read bytes at the stream head and
	 * nblocks is the unread bytes expressed in blocks.
	 */
	if (vp->v_stream) {
		qp = RD(vp->v_stream->sd_wrq);
		if (qp->q_nband == 0)
			vap->va_size = qp->q_count;
		else {
			mutex_enter(QLOCK(qp));
			for (vap->va_size = qp->q_count, bandp = qp->q_bandp;
				bandp; bandp = bandp->qb_next)
						vap->va_size += bandp->qb_count;
			mutex_exit(QLOCK(qp));
		}
		vap->va_nblocks = btod(vap->va_size);
	} else {
		vap->va_size = 0;
		vap->va_nblocks = 0;
	}
	mutex_exit(&fn_lock->flk_lock);
	vap->va_vcode = 0;
	return (0);
}

/*
 * If shadowing a vnode, apply the VOP_SETATTR to it.
 * Otherwise, set the time and return 0.
 */
int
fifo_setattr(vp, vap, flags, crp)
	struct vnode *vp;
	register struct vattr *vap;
	int flags;
	struct cred *crp;
{
	register struct fifonode *fnp = VTOF(vp);
	register int error = 0;
	struct fifolock *fn_lock = fnp->fn_lock;

	if (fnp->fn_realvp)
		error = VOP_SETATTR(fnp->fn_realvp, vap, flags, crp);
	else {
		mutex_enter(&fn_lock->flk_lock);
		if (vap->va_mask & AT_ATIME)
			fnp->fn_atime = vap->va_atime.tv_sec;
		if (vap->va_mask & AT_MTIME) {
			fnp->fn_mtime = vap->va_mtime.tv_sec;
			fnp->fn_ctime = hrestime.tv_sec;
		}
		mutex_exit(&fn_lock->flk_lock);
	}
	return (error);
}

/*
 * If shadowing a vnode, apply VOP_ACCESS to it.
 * Otherwise, return 0 (allow all access).
 */
int
fifo_access(vp, mode, flags, crp)
	struct vnode *vp;
	int mode;
	int flags;
	struct cred *crp;
{

	if (VTOF(vp)->fn_realvp)
		return (VOP_ACCESS(VTOF(vp)->fn_realvp, mode, flags, crp));
	else
		return (0);
}

/*
 * If shadowing a vnode, apply the VOP_FSYNC to it.
 * Otherwise, return 0.
 */
int
fifo_fsync(vp, crp)
	struct vnode *vp;
	struct cred *crp;
{
	if (VTOF(vp)->fn_realvp)
		return (VOP_FSYNC(VTOF(vp)->fn_realvp, crp));
	else
		return (0);
}

/*
 * Called when the upper level no longer holds references to the
 * vnode. Sync the file system and free the fifonode.
 */
void
fifo_inactive(vp, crp)
	struct vnode *vp;
	struct cred *crp;
{
	register struct fifonode *fnp = VTOF(vp);
	struct fifolock *fn_lock = fnp->fn_lock;

	mutex_enter(&ftable_lock);
	mutex_enter(&vp->v_lock);
	ASSERT(vp->v_count >= 1);
	if (--vp->v_count != 0) {
		/*
		 * Somebody accessed the fifo before we got a chance to
		 * remove it.  They will remove it when they do a vn_rele.
		 */
		mutex_exit(&vp->v_lock);
		mutex_exit(&ftable_lock);
		return;
	}
	mutex_exit(&vp->v_lock);

	mutex_enter(&fn_lock->flk_lock);
	if (--fnp->fn_lock->flk_ref == 0) {
		/*
		 * Call mutex_exit even though I am going to kmem_free the
		 * lock because there may be additional resources allocated
		 * back when I called mutex_init.  Since ref count is zero
		 * there is no race between the exit and kmem_free.
		 */
		mutex_exit(&fn_lock->flk_lock);
		mutex_destroy(&fn_lock->flk_lock);
		kmem_free((caddr_t)fn_lock, sizeof (struct fifolock));
	} else
		mutex_exit(&fn_lock->flk_lock);
	if (fnp->fn_realvp) {
		(void) fiforemove(fnp);
		mutex_exit(&ftable_lock);

		(void) fifo_fsync(vp, crp);
		VN_RELE(fnp->fn_realvp);
	} else
		mutex_exit(&ftable_lock);
	mutex_destroy(&vp->v_lock);
	kmem_free((caddr_t)fnp, sizeof (struct fifonode));
}

/*
 * If shadowing a vnode, apply the VOP_FID to it.
 * Otherwise, return EINVAL.
 */
int
fifo_fid(vp, fidfnp)
	struct vnode *vp;
	struct fid **fidfnp;
{
	if (VTOF(vp)->fn_realvp)
		return (VOP_FID(VTOF(vp)->fn_realvp, fidfnp));
	else
		return (EINVAL);
}

/*
 * Lock a fifonode.
 */
void
fifo_rwlock(vp)
	struct vnode *vp;
{
	register struct fifolock *fn_lock = VTOF(vp)->fn_lock;

	mutex_enter(&fn_lock->flk_lock);
}

/*
 * Unlock a fifonode.
 */
void
fifo_rwunlock(vp)
	struct vnode *vp;
{
	register struct fifolock *fn_lock = VTOF(vp)->fn_lock;

	mutex_exit(&fn_lock->flk_lock);
}

/*
 * Return error since seeks are not allowed on pipes.
 */
/*ARGSUSED*/
int
fifo_seek(vp, ooff, noffp)
	struct vnode *vp;
	offset_t ooff;
	offset_t *noffp;
{
	return (ESPIPE);
}

/*
 * If there is a realvp associated with vp, return it.
 */
int
fifo_realvp(vp, vpp)
	register struct vnode *vp;
	register struct vnode **vpp;
{
	register struct fifonode *fnp = VTOF(vp);
	struct vnode *rvp;

	if ((vp = fnp->fn_realvp) != NULL)
		if (VOP_REALVP(vp, &rvp) == 0)
			vp = rvp;
	*vpp = vp;
	return (0);
}

/*
 * Poll for interesting events on a stream pipe
 */
int
fifo_poll(vp, events, anyyet, reventsp, phpp)
	vnode_t *vp;
	short events;
	int anyyet;
	short *reventsp;
	struct pollhead **phpp;
{
	if (!vp->v_stream)
		return (EINVAL);
	return (strpoll(vp->v_stream, events, anyyet, reventsp, phpp));
}
