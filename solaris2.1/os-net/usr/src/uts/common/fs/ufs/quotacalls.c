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
 *		Copyright Notice
 *
 * Notice of copyright on this source code product does not indicate
 * publication.
 *
 * 	(c) 1986,1987,1988,1989  Sun Microsystems, Inc
 * 	(c) 1983,1984,1985,1986,1987,1988,1989  AT&T.
 *		All rights reserved.
 *
 */

#ident	"@(#)quotacalls.c	1.35	92/09/09 SMI"

/*
 * Quota system calls.
 */
#ifdef QUOTA
#include <sys/types.h>
#include <sys/t_lock.h>
#include <sys/param.h>
#include <sys/time.h>
#include <sys/systm.h>
#include <sys/signal.h>
#include <sys/cred.h>
#include <sys/proc.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/vfs.h>
#include <sys/vnode.h>
#include <sys/uio.h>
#include <sys/fs/ufs_fs.h>
#include <sys/fs/ufs_inode.h>
#include <sys/fs/ufs_quota.h>
#include <sys/errno.h>
#include <sys/debug.h>
#include <sys/cmn_err.h>

static int opendq();
static int setquota();
static int getquota();

/*
 * Sys call to allow users to find out
 * their current position wrt quota's
 * and to allow super users to alter it.
 */
static int quotas_initialized = 0;


/*ARGSUSED*/
int
quotactl(vp, arg, cr)
	struct vnode *vp;
	int arg;
	struct cred *cr;
{
	struct quotctl quot;
	struct ufsvfs *ufsvfsp;
	register int error = 0;

	if (copyin((caddr_t)arg, (caddr_t)&quot, sizeof (struct quotctl)))
		return (EFAULT);
	if (quot.uid < 0)
		quot.uid = cr->cr_ruid;
	if (quot.op == Q_SYNC && vp == NULL) {
		ufsvfsp = NULL;
	} else if (quot.op != Q_ALLSYNC) {
		ufsvfsp = (struct ufsvfs *)(vp->v_vfsp->vfs_data);
	}
	switch (quot.op) {

	case Q_QUOTAON:
		rw_enter(&dq_rwlock, RW_WRITER);
		if (quotas_initialized == 0) {
			qtinit2();
			quotas_initialized = 1;
		}
		rw_exit(&dq_rwlock);
		error = opendq(ufsvfsp, quot.addr, cr);
		break;

	case Q_QUOTAOFF:
		error = closedq(ufsvfsp, cr);
		break;

	case Q_SETQUOTA:
	case Q_SETQLIM:
		error = setquota(quot.op, (uid_t)quot.uid, ufsvfsp,
		    quot.addr, cr);
		break;

	case Q_GETQUOTA:
		error = getquota((uid_t)quot.uid, ufsvfsp, quot.addr, cr);
		break;

	case Q_SYNC:
		error = qsync(ufsvfsp);
		break;

	case Q_ALLSYNC:
		(void) qsync(NULL);
		break;

	default:
		error = EINVAL;
		break;
	}
	return (error);
}

/*
 * Set the quota file up for a particular file system.
 * Called as the result of a setquota system call.
 */
static int
opendq(ufsvfsp, addr, cr)
	register struct ufsvfs *ufsvfsp;
	caddr_t addr;			/* quota file */
	struct cred *cr;
{
	struct vnode *vp;
	struct dquot *dqp;
	int error;

	if (!suser(cr))
		return (EPERM);
	error =
	    lookupname(addr, UIO_USERSPACE, FOLLOW, (struct vnode **)NULL,
	    &vp);
	if (error)
		return (error);
	if ((struct ufsvfs *)(vp->v_vfsp->vfs_data) != ufsvfsp ||
	    vp->v_type != VREG) {
		VN_RELE(vp);
		return (EACCES);
	}
	rw_enter(&dq_rwlock, RW_READER);
	if (ufsvfsp->vfs_qflags & MQ_ENABLED) {
		rw_exit(&dq_rwlock);
		/*
		 * closedq checks MQ_ENABLED again so there is no race here.
		 */
		(void) closedq(ufsvfsp, cr);
	} else
		rw_exit(&dq_rwlock);
	if (!rw_tryenter(&dq_rwlock, RW_WRITER)) {
		/*
		 * open/close in progress or open already happened and
		 * somebody has read lock.
		 */
		VN_RELE(vp);
		return (EBUSY);
	} else if (ufsvfsp->vfs_qinod != NULL) {
		/*
		 * close in progress or open already happened.
		 */
		rw_exit(&dq_rwlock);
		VN_RELE(vp);
		return (EBUSY);
	}
	ufsvfsp->vfs_qinod = VTOI(vp);
	/*
	 * The file system time limits are in the super user dquot.
	 * The time limits set the relative time the other users
	 * can be over quota for this file system.
	 * If it is zero a default is used (see quota.h).
	 */
	error = getdiskquota((uid_t)0, ufsvfsp, 1, &dqp);
	if (error == 0) {
		mutex_enter(&dqp->dq_lock);
		ufsvfsp->vfs_btimelimit =
		    (dqp->dq_btimelimit? dqp->dq_btimelimit: DQ_BTIMELIMIT);
		ufsvfsp->vfs_ftimelimit =
		    (dqp->dq_ftimelimit? dqp->dq_ftimelimit: DQ_FTIMELIMIT);
		dqput(dqp);
		mutex_exit(&dqp->dq_lock);
		ufsvfsp->vfs_qflags = MQ_ENABLED;	/* enable quotas */
	} else {
		/*
		 * Some sort of I/O error on the quota file.
		 */
		irele(ufsvfsp->vfs_qinod);
		ufsvfsp->vfs_qinod = NULL;
	}
	rw_exit(&dq_rwlock);
	return (error);
}

/*
 * Close off disk quotas for a file system.
 */
int
closedq(ufsvfsp, cr)
	register struct ufsvfs *ufsvfsp;
	register struct cred *cr;
{
	register struct dquot *dqp;
	register struct inode *ip;
	register struct inode *qip;
	register union  ihead *ih;
	extern krwlock_t icache_lock;

	if (!suser(cr))
		return (EPERM);
	rw_enter(&dq_rwlock, RW_WRITER);
	if ((ufsvfsp->vfs_qflags & MQ_ENABLED) == 0) {
		rw_exit(&dq_rwlock);
		return (0);
	}
	qip = ufsvfsp->vfs_qinod;
	ASSERT(qip != NULL);
	ufsvfsp->vfs_qflags = 0;	/* disable quotas */
	rw_exit(&dq_rwlock);
	/*
	 * Run down the inode table and release all dquots assciated with
	 * inodes on this filesystem.
	 */
	rw_enter(&icache_lock, RW_WRITER);
	for (ih = ihead; ih < &ihead[INOHSZ]; ih++) {
		for (ip = ih->ih_chain[0];
		    ip != (struct inode *)ih; ip = ip->i_forw)
		{
			rw_enter(&ip->i_contents, RW_WRITER);
			dqp = ip->i_dquot;
			if (dqp != NULL && dqp->dq_ufsvfsp == ufsvfsp) {
				ip->i_dquot = NULL;
				rw_exit(&ip->i_contents);
				/*
				 * Since I cleared i_dquot and the MQ_ENABLED
				 * was cleared earlier, no thread can change
				 * this dq's identity so there is not a race
				 * between exit of i_contents and the enter
				 * here.
				 */
				mutex_enter(&dqp->dq_lock);
				dqput(dqp);
				mutex_exit(&dqp->dq_lock);
			} else
				rw_exit(&ip->i_contents);
		}
	}
	rw_exit(&icache_lock);
	/*
	 * Run down the dquot table and clean and invalidate the
	 * dquots for this file system.
	 */
	for (dqp = dquot; dqp < dquotNDQUOT; dqp++) {
		mutex_enter(&dqp->dq_lock);
		if (dqp->dq_ufsvfsp == ufsvfsp) {
			if (dqp->dq_flags & DQ_MOD)
				dqupdate(dqp);
			/*
			 * dqinval will release the dqp->dq_lock because
			 * it needs to acquire the dq_cachelock.
			 */
			dqinval(dqp);
		} else
			mutex_exit(&dqp->dq_lock);
	}
	/*
	 * Sync and release the quota file inode.
	 */
	rw_enter(&qip->i_contents, RW_WRITER);
	(void) ufs_syncip(qip, 0, I_SYNC);
	rw_exit(&qip->i_contents);
	ufs_iput(qip);
	ufsvfsp->vfs_qinod = NULL;
	return (0);
}

/*
 * Set various fields of the dqblk according to the command.
 * Q_SETQUOTA - assign an entire dqblk structure.
 * Q_SETQLIM - assign a dqblk structure except for the usage.
 */
static int
setquota(cmd, uid, ufsvfsp, addr, cr)
	int cmd;
	uid_t uid;
	struct ufsvfs *ufsvfsp;
	caddr_t addr;
	struct cred *cr;
{
	register struct dquot *dqp;
	struct dquot *xdqp;
	struct dqblk newlim;
	int error;

	if (!suser(cr))
		return (EPERM);
	rw_enter(&dq_rwlock, RW_WRITER);
	if ((ufsvfsp->vfs_qflags & MQ_ENABLED) == 0) {
		rw_exit(&dq_rwlock);
		return (ESRCH);
	}
	if (copyin(addr, (caddr_t)&newlim, sizeof (struct dqblk)) != 0) {
		rw_exit(&dq_rwlock);
		return (EFAULT);
	}
	error = getdiskquota(uid, ufsvfsp, 0, &xdqp);
	if (error) {
		rw_exit(&dq_rwlock);
		return (error);
	}
	dqp = xdqp;
	/*
	 * Don't change disk usage on Q_SETQLIM
	 */
	mutex_enter(&dqp->dq_lock);
	if (cmd == Q_SETQLIM) {
		newlim.dqb_curblocks = dqp->dq_curblocks;
		newlim.dqb_curfiles = dqp->dq_curfiles;
	}
	dqp->dq_dqb = newlim;
	if (uid == 0) {
		/*
		 * Timelimits for the super user set the relative time
		 * the other users can be over quota for this file system.
		 * If it is zero a default is used (see quota.h).
		 */
		ufsvfsp->vfs_btimelimit =
		    newlim.dqb_btimelimit? newlim.dqb_btimelimit: DQ_BTIMELIMIT;
		ufsvfsp->vfs_ftimelimit =
		    newlim.dqb_ftimelimit? newlim.dqb_ftimelimit: DQ_FTIMELIMIT;
	} else {
		/*
		 * If the user is now over quota, start the timelimit.
		 * The user will not be warned.
		 */
		if (dqp->dq_curblocks >= dqp->dq_bsoftlimit &&
		    dqp->dq_bsoftlimit && dqp->dq_btimelimit == 0)
			dqp->dq_btimelimit = (u_long)hrestime.tv_sec +
			    ufsvfsp->vfs_btimelimit;
		else
			dqp->dq_btimelimit = 0;
		if (dqp->dq_curfiles >= dqp->dq_fsoftlimit &&
		    dqp->dq_fsoftlimit && dqp->dq_ftimelimit == 0)
			dqp->dq_ftimelimit = (u_long)hrestime.tv_sec +
			    (u_long)ufsvfsp->vfs_ftimelimit;
		else
			dqp->dq_ftimelimit = 0;
		dqp->dq_flags &= ~(DQ_BLKS|DQ_FILES);
	}
	rw_exit(&dq_rwlock);
	dqp->dq_flags |= DQ_MOD;
	dqupdate(dqp);
	dqput(dqp);
	mutex_exit(&dqp->dq_lock);
	return (0);
}

/*
 * Q_GETQUOTA - return current values in a dqblk structure.
 */
static int
getquota(uid, ufsvfsp, addr, cr)
	uid_t uid;
	struct ufsvfs *ufsvfsp;
	caddr_t addr;
	struct cred *cr;
{
	register struct dquot *dqp;
	struct dquot *xdqp;
	int error;

	if (uid != cr->cr_ruid && !suser(cr))
		return (EPERM);
	rw_enter(&dq_rwlock, RW_WRITER);
	if ((ufsvfsp->vfs_qflags & MQ_ENABLED) == 0) {
		rw_exit(&dq_rwlock);
		return (ESRCH);
	}
	error = getdiskquota(uid, ufsvfsp, 0, &xdqp);
	if (error) {
		rw_exit(&dq_rwlock);
		return (error);
	}
	dqp = xdqp;
	mutex_enter(&dqp->dq_lock);
	if (dqp->dq_fhardlimit == 0 && dqp->dq_fsoftlimit == 0 &&
	    dqp->dq_bhardlimit == 0 && dqp->dq_bsoftlimit == 0) {
		error = ESRCH;
	} else {
		error = (copyout((caddr_t)&dqp->dq_dqb, addr,
		    sizeof (struct dqblk)) != 0) ? EFAULT : 0;
	}
	rw_exit(&dq_rwlock);
	dqput(dqp);
	mutex_exit(&dqp->dq_lock);
	return (error);
}

/*
 * Q_SYNC - sync quota files to disk.
 */
int
qsync(ufsvfsp)
	register struct ufsvfs *ufsvfsp;
{
	register struct dquot *dqp;

	if (!quotas_initialized)
		return (ESRCH);
	rw_enter(&dq_rwlock, RW_WRITER);
	if (ufsvfsp != NULL && (ufsvfsp->vfs_qflags & MQ_ENABLED) == 0) {
		rw_exit(&dq_rwlock);
		return (ESRCH);
	}
	for (dqp = dquot; dqp < dquotNDQUOT; dqp++) {
		if (mutex_tryenter(&dqp->dq_lock)) {
			if ((dqp->dq_flags & DQ_MOD) &&
			    (ufsvfsp == NULL || dqp->dq_ufsvfsp == ufsvfsp) &&
			    (dqp->dq_ufsvfsp->vfs_qflags & MQ_ENABLED))
				dqupdate(dqp);
			mutex_exit(&dqp->dq_lock);
		}
	}
	rw_exit(&dq_rwlock);
	return (0);
}

#ifdef notneeded
static int
fdevtoufsvfsp(fdev, ufsvfspp)
	char *fdev;
	struct ufsvfs **ufsvfspp;
{
	struct vnode *vp;
	dev_t dev;
	int error;

	error =
	    lookupname(fdev, UIO_USERSPACE, FOLLOW, (struct vnode **)NULL,
	    &vp);
	if (error)
		return (error);
	if (vp->v_type != VBLK) {
		VN_RELE(vp);
		return (ENOTBLK);
	}
	dev = vp->v_rdev;
	VN_RELE(vp);
	*mpp = getmp(dev);
	if (*mpp == NULL)
		return (ENODEV);
	else
		return (0);
}
#endif
#endif QUOTA
