/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)fifosubr.c	1.28	92/09/08 SMI"	/* SVr4.0 1.38	*/
/*
 * The routines defined in this file are supporting routines for FIFOFS
 * file sytem type.
 */
#include "sys/types.h"
#include "sys/param.h"
#include "sys/systm.h"
#include "sys/debug.h"
#include "sys/errno.h"
#include "sys/time.h"
#include "sys/kmem.h"
#include "sys/inline.h"
#include "sys/file.h"
#include "sys/proc.h"
#include "sys/stat.h"
#include "sys/sysmacros.h"
#include "sys/var.h"
#include "sys/vfs.h"
#include "sys/vnode.h"
#include "sys/mode.h"
#include "sys/signal.h"
#include "sys/user.h"
#include "sys/uio.h"
#include "sys/fs/fifonode.h"
#include "sys/stream.h"
#include "sys/strsubr.h"
#include "sys/stropts.h"
#include "sys/cmn_err.h"
#include "fs/fs_subr.h"

#ifndef BUILD_STATIC

/*
 * This is the loadable module wrapper.
 */
#include <sys/modctl.h>

extern struct vfsops fifovfsops;
extern fifoinit();

static struct vfssw vfw = {
	"fifofs",
	fifoinit,
	&fifovfsops,
	0
};

/*
 * Module linkage information for the kernel.
 */
extern struct mod_ops mod_fsops;

static struct modlfs modlfs = {
	&mod_fsops, "filesystem for fifo", &vfw
};

static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modlfs, NULL
};

static int module_keepcnt = 1;	/* ==0 means the module is unloadable */

_init()
{
	return (mod_install(&modlinkage));
}

_info(modinfop)
	struct modinfo *modinfop;
{
	return (mod_info(&modlinkage, modinfop));
}

#endif BUILD_STATIC


/*
 * Define routines/data structures within this file.
 */
struct	fifonode	*fifoalloc;
dev_t	fifodev;
struct	vfs	*fifovfsp;
int	fifofstype;
int	fifoinit(), fifo_stropen(), makepipe();
ulong		fifogetid();
void		fifoinsert(),	fiforemove(),	fifo_flush();
struct vnode	*fifovp();
static struct	fifonode 	*fifofind();

/*
 * Declare external routines/variables.
 */
extern void	fifo_rwlock(),	fifo_rwunlock(),	freemsg();
extern struct	vnodeops	fifo_vnodeops;
extern int	stropen(),	fifo_close(),	closef();

struct vfsops fifovfsops = {
	fs_nosys,	/* mount */
	fs_nosys,	/* umount */
	fs_nosys,	/* root */
	fs_nosys,	/* statvfs */
	fs_sync,
	fs_nosys,	/* vget */
	fs_nosys,	/* mountroot */
	fs_nosys	/* swapvp */
};

kmutex_t ftable_lock;
static kmutex_t fino_lock;

/*
 * Save file system type/index, initialize vfs operations vector, get
 * unique device number for FIFOFS and initialize the FIFOFS hash.
 * Create and initialize a "generic" vfs pointer that will be placed
 * in the v_vfsp field of each pipes vnode.
 */
int
fifoinit(vswp, fstype)
	register struct vfssw *vswp;
	int fstype;
{
#if 0
	register dev_t dev;
	extern dev_t getudev();
#else
	register int dev;
#endif

	fifofstype = fstype;
	vswp->vsw_vfsops = &fifovfsops;
	if ((dev = getudev()) == -1) {
		cmn_err(CE_WARN, "fifoinit: can't get unique device number");
		dev = 0;
	}
	fifodev = makedevice(dev, 0);
	fifoalloc = NULL;

	fifovfsp = (struct vfs *)kmem_zalloc(sizeof (struct vfs), KM_SLEEP);
	fifovfsp->vfs_next = NULL;
	fifovfsp->vfs_op = &fifovfsops;
	fifovfsp->vfs_vnodecovered = NULL;
	fifovfsp->vfs_flag = 0;
	fifovfsp->vfs_bsize = 1024;
	fifovfsp->vfs_fstype = fifofstype;
	fifovfsp->vfs_fsid.val[0] = fifodev;
	fifovfsp->vfs_fsid.val[1] = fifofstype;
	fifovfsp->vfs_data = NULL;
	fifovfsp->vfs_dev = fifodev;
	fifovfsp->vfs_bcount = 0;
	mutex_init(&ftable_lock, "fnode table lock", MUTEX_DEFAULT, DEFAULT_WT);
	mutex_init(&fino_lock, "fifo_ino lock", MUTEX_DEFAULT, DEFAULT_WT);
	return (0);
}

/*
 * Provide a shadow for a vnode. If vp already has a shadow in the hash list,
 * return its shadow. Otherwise, create a vnode to shadow vp, hash the
 * new vnode and return its pointer to the caller.
 */
struct vnode *
fifovp(vp, crp)
	struct vnode *vp;
	struct cred *crp;
{
	register struct fifonode *fnp;
	register struct vnode *newvp;
	struct vattr va;

	mutex_enter(&ftable_lock);
	if ((fnp = fifofind(vp)) == NULL) {
		/*
		 * I am holding ftable_lock during this call to kmem_zalloc.
		 * Since only named pipes use this routine I don't expect
		 * it to cause a performance problem.
		 */
		fnp = (struct fifonode *)kmem_zalloc(sizeof (struct fifonode),
			KM_SLEEP);
		fnp->fn_lock =
		    (struct fifolock *)kmem_zalloc(sizeof (struct fifolock),
		    KM_SLEEP);

		mutex_init(&fnp->fn_lock->flk_lock, "per fnode lock",
		    MUTEX_DEFAULT, DEFAULT_WT);
		fnp->fn_lock->flk_ref = 1;
		/*
		 * initialize the times from vp.
		 */
		va.va_mask = AT_TIMES;
		if (vp && VOP_GETATTR(vp, &va, 0, crp) == 0) {
			fnp->fn_atime = va.va_atime.tv_sec;
			fnp->fn_mtime = va.va_mtime.tv_sec;
			fnp->fn_ctime = va.va_ctime.tv_sec;
		}
		fnp->fn_realvp = vp;
		newvp = FTOV(fnp);
		mutex_init(&newvp->v_lock, "fifo v_lock", MUTEX_DEFAULT,
		    DEFAULT_WT);
		newvp->v_op = &fifo_vnodeops;
		newvp->v_count = 1;
		newvp->v_data = (caddr_t)fnp;
		if (vp != NULL) {	/* hold as long as shadow is active */
			VN_HOLD(vp);
			newvp->v_type = VFIFO;
			newvp->v_vfsp = vp->v_vfsp;
			newvp->v_rdev = vp->v_rdev;
		}
		fifoinsert(fnp);
	}
	mutex_exit(&ftable_lock);
	return (FTOV(fnp));
}

/*
 * Create a pipe end by...
 * allocating a vnode-fifonode pair, initializing the fifonode,
 * setting the ISPIPE flag in the fifonode and assigning a unique
 * ino to the fifonode.  Both ends of the pipe are created.  This
 * routine used to just create one end.  It makes it easier to
 * deal with the fifolock structure that they share by creating
 * both ends of the pipe at the same time along with the shared
 * fifolock rather than creating two pipe ends and the fifolock
 * one at a time.
 */
int
makepipe(vp1, vp2)
	struct vnode **vp1;
	struct vnode **vp2;
{
	register struct fifonode *fnp1;
	register struct fifonode *fnp2;
	register struct vnode *newvp1;
	register struct vnode *newvp2;

	fnp1 = (struct fifonode *)kmem_zalloc(sizeof (struct fifonode),
	    KM_SLEEP);
	fnp1->fn_rcnt = fnp1->fn_wcnt = 1;
	fnp1->fn_atime = fnp1->fn_mtime = fnp1->fn_ctime = hrestime.tv_sec;
	fnp1->fn_flag |= ISPIPE;

	fnp2 = (struct fifonode *)kmem_zalloc(sizeof (struct fifonode),
	    KM_SLEEP);
	fnp2->fn_rcnt = fnp2->fn_wcnt = 1;
	fnp2->fn_atime = fnp2->fn_mtime = fnp2->fn_ctime = hrestime.tv_sec;
	fnp2->fn_flag |= ISPIPE;

	fnp1->fn_lock = (struct fifolock *)kmem_zalloc(sizeof (struct fifolock),
	    KM_SLEEP);
	mutex_init(&fnp1->fn_lock->flk_lock, "fnode lock", MUTEX_DEFAULT,
	    DEFAULT_WT);
	fnp2->fn_lock = fnp1->fn_lock;
	fnp1->fn_lock->flk_ref = 2;

	newvp1 = FTOV(fnp1);
	mutex_init(&newvp1->v_lock, "fifo v_lock", MUTEX_DEFAULT, DEFAULT_WT);
	newvp2 = FTOV(fnp2);
	mutex_init(&newvp2->v_lock, "fifo v_lock", MUTEX_DEFAULT, DEFAULT_WT);
	newvp1->v_count = newvp2->v_count = 1;
	newvp1->v_op = newvp2->v_op = &fifo_vnodeops;
	newvp1->v_vfsp = newvp2->v_vfsp = fifovfsp;
	newvp1->v_type = newvp2->v_type = VFIFO;
	newvp1->v_rdev = newvp2->v_rdev = fifodev;
	newvp1->v_data = (caddr_t)fnp1;
	newvp2->v_data = (caddr_t)fnp2;

	*vp1 = newvp1;
	*vp2 = newvp2;
	return (0);
}

/*
 * Attempt to establish a unique pipe id.  Only un-named pipes use this
 * routine.
 */
ulong
fifogetid()
{
	static ulong fifo_ino = 0;
	ulong fino;

	mutex_enter(&fino_lock);
	fino = fifo_ino++;
	mutex_exit(&fino_lock);
	return (fino);
}

#define	FIFOHIWAT	(9 * 1024)
#define	FIFOLOWAT	(2 * 1024)

/*
 * Stream a pipe/FIFO.
 * The FIFOPASS flag is used when CONNLD is pushed on the stream.
 * If the flag is set, a new vnode is being passed to the upper
 * layer file system as the vnode representing an open request.
 * In that case, this process will block until the FIFOPASS flag
 * has been turned off.
 *
 * After returning from stropen, if the FIFOPASS flag has been set,
 * CONNLD is on the pipe and has placed a new vnode in the
 * fn_unique field of the fifonode. In that case, return the new
 * vnode to the upper layer and release the current vnode.
 */
int
fifo_stropen(vpp, flag, crp, do_twist)
	struct vnode **vpp;
	int flag;
	struct cred *crp;
	int do_twist;
{
	register error = 0;
	register struct vnode *oldvp = *vpp;
	struct fifonode *fnp = VTOF(*vpp);
	struct stdata *stp;
	dev_t pdev = 0;
	int firstopen = 0;
	struct fifolock *fn_lock;

	fn_lock = fnp->fn_lock;
	mutex_enter(&fn_lock->flk_lock);
	/*
	 * If this is the first open of a named pipe (do_twist will be non-zero)
	 * we will need to twist the queues.  Note that FIFOPASS will not be
	 * set for named pipes so the vnode won't get switched.
	 */
	if (oldvp->v_stream == NULL)
		firstopen = 1;
	else {
		/*
		 * This ugly bit of code grabbed from stropen is to fix a bug
		 * with pipes and connld.  connld drops the flk_lock to
		 * allow the receiver to receive the fd.  If another thread
		 * comes in and tries to open the fifo it would have blocked
		 * in stropen because STWOPEN was set.  Unfortunately it
		 * was blocking holding flk_lock so the system deadlocked.
		 * This is the same code as in stropen but we drop flk_lock.
		 * XXX The fifos know much too much about streams.  This
		 * bit of code adds to the problem.
		 */
		stp = oldvp->v_stream;
		while (stp->sd_flag & (STWOPEN|STRCLOSE|STRPLUMB)) {
			if (flag & (FNDELAY|FNONBLOCK)) {
				mutex_exit(&fn_lock->flk_lock);
				return (EAGAIN);
			}
			mutex_enter(&stp->sd_lock);
			mutex_exit(&fn_lock->flk_lock);
			if (!cv_wait_sig(&stp->sd_monitor, &stp->sd_lock)) {
				mutex_exit(&stp->sd_lock);
				return (EINTR);
			}
			mutex_exit(&stp->sd_lock);
			mutex_enter(&fn_lock->flk_lock);
			/*
			 * Check again because it may have been closed when we
			 * dropped the fifo lock.
			 */
			if (oldvp->v_stream == NULL) {
				firstopen = 1;
				break;
			}
			stp = oldvp->v_stream;
		}
	}

	/*
	 * This used to call fifo_rwlock if the FIFOPASS bit was set because
	 * it could end up sleeping in stropen.  This no longer needs to be
	 * done because we are holding fn_lock (which replaces FIFOLOCK).
	 */
	if ((error = stropen(oldvp, &pdev, flag, crp)) != 0) {
		ASSERT(fnp->fn_open != 0 || oldvp->v_stream == NULL);
		mutex_exit(&fn_lock->flk_lock);
		return (error);
	}

	fnp->fn_open++;

	/*
	 * If the vnode was switched (connld on the pipe), return the
	 * new vnode (in fn_unique field) to the upper layer and
	 * release the old/original one.
	 * I release the fn_lock before calling fifo_close.  This
	 * is not a problem since I switched vnodes.  Actually I
	 * really don't need to re-enter the lock but I do because
	 * fifo_stropen is called locked so the caller expects it to
	 * return locked.
	 */
	if (fnp->fn_flag & FIFOPASS) {
		*vpp = fnp->fn_unique;

		/*
		 * I don't think we need to enter v_lock here.  vpp is
		 * a new vnode that is only referenced by fnp->fn_unique
		 * at this point.
		 */
		mutex_enter(&(*vpp)->v_lock);
		fnp->fn_unique->v_flag |= VNOMAP;
		mutex_exit(&(*vpp)->v_lock);

		fnp->fn_flag &= ~FIFOPASS;
		mutex_exit(&fn_lock->flk_lock);
		(void) fifo_close(oldvp, flag, 0, (offset_t)0, crp);
		VN_RELE(oldvp);
		/*
		 * Now hold the fn_lock of the new node.
		 */
		fnp = VTOF(*vpp);
		fn_lock = fnp->fn_lock;
		mutex_enter(&fn_lock->flk_lock);
	}
	/*
	 * Set up the stream head in order to maintain compatibility.
	 * Check the hi-water, low-water and packet sizes to ensure
	 * the user can at least write PIPE_BUF bytes to the stream
	 * head and that a message at least PIPE_BUF bytes can be
	 * packaged and placed on the stream head's read queue
	 * (atomic writes).
	 */
	stp = (*vpp)->v_stream;
	mutex_enter(&stp->sd_lock);
	stp->sd_flag |= OLDNDELAY;
	mutex_exit(&stp->sd_lock);
	mutex_enter(QLOCK(RD(stp->sd_wrq)));
	RD(stp->sd_wrq)->q_hiwat = FIFOHIWAT;
	if (RD(stp->sd_wrq)->q_maxpsz < PIPE_BUF)
		RD(stp->sd_wrq)->q_maxpsz = PIPE_BUF;
	RD(stp->sd_wrq)->q_lowat = FIFOLOWAT;
	if (RD(stp->sd_wrq)->q_minpsz > PIPE_BUF)
		RD(stp->sd_wrq)->q_minpsz = PIPE_BUF;
	/* Performance concern, cache these values at the stream head */
	stp->sd_qn_maxpsz = RD(stp->sd_wrq)->q_maxpsz;
	stp->sd_qn_minpsz = RD(stp->sd_wrq)->q_minpsz;
	mutex_exit(QLOCK(RD(stp->sd_wrq)));
	if (do_twist && firstopen)
		(*vpp)->v_stream->sd_wrq->q_next = RD((*vpp)->v_stream->sd_wrq);
	mutex_exit(&fn_lock->flk_lock);
	return (0);
}

/*
 * Clean up the state of a FIFO and/or mounted pipe in the
 * event that a fifo_open() was interrupted while the
 * process was blocked.
 */
void
fifo_cleanup(vp, flag)
	struct vnode *vp;
	int flag;
{
	register struct fifonode *fnp = VTOF(vp);

	ASSERT(MUTEX_HELD(&fnp->fn_lock->flk_lock));

	cleanlocks(vp, curproc->p_epid, curproc->p_sysid);
	if (flag & FREAD) {
		fnp->fn_rcnt--;
		cv_broadcast(&fnp->fn_wcnt_cv);
	}
	if (flag & FWRITE) {
		fnp->fn_wcnt--;
		cv_broadcast(&fnp->fn_rcnt_cv);
	}
}


/*
 * Insert a fifonode-vnode pair onto the fifoalloc hash list.
 */
void
fifoinsert(fnp)
	struct fifonode *fnp;
{
	/*
	 * I don't need to hold fn_lock since I am holding ftable_lock and
	 * this routine is only called after I have kmem_alloced a fnode.
	 */
	ASSERT(MUTEX_HELD(&ftable_lock));
	fnp->fn_backp = NULL;
	fnp->fn_nextp = fifoalloc;
	fifoalloc = fnp;
	if (fnp->fn_nextp)
		fnp->fn_nextp->fn_backp = fnp;
}

/*
 * Find a fifonode-vnode pair on the fifoalloc hash list.
 * vp is a vnode to be shadowed. If it's on the hash list,
 * it already has a shadow, therefore return its corresponding
 * fifonode.
 * Since this routine is used for FIFOs, a reference needs to be created
 * on the FIFOs vnode.
 */
static struct fifonode *
fifofind(vp)
	struct vnode *vp;
{
	register struct fifonode *fnode;

	ASSERT(MUTEX_HELD(&ftable_lock));
	for (fnode = fifoalloc;  fnode;  fnode = fnode->fn_nextp)
		if (fnode->fn_realvp == vp) {
			VN_HOLD(FTOV(fnode));
			return (fnode);
		}
	return (NULL);
}

/*
 * Remove a fifonode-vnode pair from the fifoalloc hash list.
 * This routine is called from the fifo_inactive() routine when a
 * FIFO is being released.
 * If the link to be removed is the only link, set fifoalloc to NULL.
 */
void
fiforemove(fnp)
	struct fifonode *fnp;
{
	register struct fifonode *fnode;

	ASSERT(MUTEX_HELD(&ftable_lock));
	if (fifoalloc != NULL && fifoalloc == fnp &&
		!fifoalloc->fn_nextp && !fifoalloc->fn_backp)
			fifoalloc = NULL;

	for (fnode = fifoalloc;  fnode;  fnode = fnode->fn_nextp)
		if (fnode == fnp) {
			if (fnp == fifoalloc)
				fifoalloc = fnp->fn_nextp;
			if (fnode->fn_nextp)
				fnode->fn_nextp->fn_backp = fnode->fn_backp;
			if (fnode->fn_backp)
				fnode->fn_backp->fn_nextp = fnode->fn_nextp;
			break;
		}
}

/*
 * Flush "all" messages on qp.
 * If pending PASSFD messages on the queue, close the file.
 * If flow control has been lifted, enable the queues.
 */
void
fifo_flush(qp)
register queue_t *qp;
{
	mblk_t *mp, *tmp;
	int wantw;
	queue_t *nq;

	mutex_enter(QLOCK(qp));
	wantw = qp->q_flag & QWANTW;
	mp = qp->q_first;
	qp->q_first = qp->q_last = NULL;
	qp->q_count = 0;
	qp->q_flag &= ~(QFULL | QWANTW);
	mutex_exit(QLOCK(qp));
	while (mp) {
		tmp = mp->b_next;
		if (mp->b_datap->db_type == M_PASSFP) {
			file_t *fp = ((struct strrecvfd *)mp->b_rptr)->f.fp;

			mutex_enter(&fp->f_tlock);
			fp->f_refcnt++;
			mutex_exit(&fp->f_tlock);
			closef(fp);
		}
		freemsg(mp);
		mp = tmp;
	}

	/*
	 * Only data messages can be queued on the
	 * stream head read queue.  We just flushed
	 * the queue, so there is no need to check
	 * if q_count < q_lowat.
	 */
	if (wantw) {
		queue_t	*mate = NULL;

		/* find nearest back queue with service proc */
		for (nq = backq(qp); nq && !nq->q_qinfo->qi_srvp;
		    nq = backq(nq)) {
			if (mate == NULL && STREAM(nq) != STREAM(qp)) {
				enterq(nq);
				mate = nq;
			}
		}
		if (nq) {
			qenable(nq);
		}
		if (mate)
			leaveq(mate);
	}
}

/*
 * XENIX rdchk support.  No MT locking has been done for any of the
 * XENIX support.
 */
int
fifo_rdchk(vp)
struct vnode *vp;
{
#ifdef XENIX_MERGE
	struct fifonode *fnp = VTOF(vp);

	if (vp->v_type != VFIFO || vp->v_op != &fifo_vnodeops)
		return (0);

	if (fnp->fn_flag & ISPIPE)
		/*
		 * If it's a pipe and the other end is still open,
		 * return 1. Otherwise, return 0.
		 */
		if (fnp->fn_mate)
			return (1);
		else
			return (0);
	else
		/*
		 * For non-pipe FIFO, return number of writers.
		 */
		return (fnp->fn_wcnt);
#else  /* XENIX_MERGE */
	return (ENOSYS);	/* not supported */
#endif /* XENIX_MERGE */
}
