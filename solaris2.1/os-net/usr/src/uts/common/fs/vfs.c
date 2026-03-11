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
 * 	(c) 1986,1987,1988,1989  Sun Microsystems, Inc
 * 	(c) 1983,1984,1985,1986,1987,1988,1989  AT&T.
 *		All rights reserved.
 *
 */

#pragma ident	"@(#)vfs.c	1.30	92/07/14 SMI"	/* SVr4 1.42	*/

#include <sys/types.h>
#include <sys/t_lock.h>
#include <sys/param.h>
#include <sys/errno.h>
#include <sys/user.h>
#include <sys/fstyp.h>
#include <sys/kmem.h>
#include <sys/systm.h>
#include <sys/proc.h>
#include <sys/mount.h>
#include <sys/vfs.h>
#include <sys/statvfs.h>
#include <sys/statfs.h>
#include <sys/cred.h>
#include <sys/vnode.h>
#include <sys/dnlc.h>
#include <sys/file.h>
#include <sys/time.h>
#include <sys/cmn_err.h>
#include <sys/buf.h>
#include <sys/swap.h>
#include <sys/debug.h>

#include <vm/page.h>

/*
 * VFS global data.
 */
vnode_t *rootdir;		/* pointer to root vnode. */

static struct vfs root;
struct vfs *rootvfs = &root;	/* pointer to root vfs; head of VFS list. */

/*
 * System calls.
 */

/*
 * "struct mounta" defined in sys/vfs.h.
 */

/* ARGSUSED */
int
mount(uap, rvp)
	register struct mounta *uap;
	rval_t *rvp;
{
	vnode_t *vp = NULL;
	register struct vfs *vfsp;
	struct vfssw *vswp;
	struct vfsops *vfsops;
	register int error;
	int remount = 0, ovflags;

	/*
	 * Resolve second path name (mount point).
	 */
	if (error = lookupname(uap->dir, UIO_USERSPACE, FOLLOW, NULLVPP, &vp))
		return (error);

	if (vn_vfslock(vp)) {
		VN_RELE(vp);
		return (EBUSY);
	}
	if (vp->v_vfsmountedhere != NULL) {
		vn_vfsunlock(vp);
		VN_RELE(vp);
		return (EBUSY);
	}
	if (vp->v_flag & VNOMOUNT) {
		vn_vfsunlock(vp);
		VN_RELE(vp);
		return (EINVAL);
	}

	/*
	 * Backward compatibility: require the user program to
	 * supply a flag indicating a new-style mount, otherwise
	 * assume the fstype of the root file system and zero
	 * values for dataptr and datalen.  MS_FSS indicates an
	 * SVR3 4-argument mount; MS_DATA is the preferred way
	 * and indicates a 6-argument mount.
	 */
	if (uap->flags & (MS_DATA|MS_FSS)) {
		u_int n, fstype;
		char fsname[FSTYPSZ];

		/*
		 * Even funnier: we want a user-supplied fstype name here,
		 * but for backward compatibility we have to accept a
		 * number if one is provided.  The heuristic used is to
		 * assume that a "pointer" with a numeric value of less
		 * than 256 is really an int.
		 */
		if ((fstype = (u_int)uap->fstype) < 256) {
			if (fstype == 0 || fstype >= nfstype ||
			    !ALLOCATED_VFSSW(&vfssw[fstype])) {
				vn_vfsunlock(vp);
				VN_RELE(vp);
				return (EINVAL);
			}
			strcpy(fsname, vfssw[fstype].vsw_name);
		} else if (error = copyinstr(uap->fstype, fsname,
		    FSTYPSZ, &n)) {
			if (error == ENAMETOOLONG)
				error = EINVAL;
			vn_vfsunlock(vp);
			VN_RELE(vp);
			return (error);
		}
		if ((vswp = vfs_getvfssw(fsname)) == NULL) { /* Locks vfssw */
			vn_vfsunlock(vp);
			VN_RELE(vp);
			return (EINVAL);
		} else
			vfsops = vswp->vsw_vfsops;
	} else {
		vfsops = rootvfs->vfs_op;
		RLOCK_VFSSW();
	}

	/* vfssw was implicitly locked in vfs_getvfssw or explicitly here */
	ASSERT(VFSSW_LOCKED());

	if ((uap->flags & MS_DATA) == 0) {
		uap->dataptr = NULL;
		uap->datalen = 0;
	}

	/*
	 * If this is a remount we don't want to create a new VFS.
	 * Instead we pass the existing one with a remount flag.
	 */
	if (uap->flags & MS_REMOUNT) {
		remount = 1;
		/*
		 * Confirm that the vfsp associated with the mount point
		 * has already been mounted on.
		 */
		if ((vp->v_flag & VROOT) == 0) {
			vn_vfsunlock(vp);
			VN_RELE(vp);
			RUNLOCK_VFSSW();
			return (ENOENT);
		}
		/*
		 * Disallow making file systems read-only.  Ignore other flags.
		 */
		if (uap->flags & MS_RDONLY) {
			vn_vfsunlock(vp);
			VN_RELE(vp);
			RUNLOCK_VFSSW();
			return (EINVAL);
		}
		vfsp = vp->v_vfsp;
		ovflags = vfsp->vfs_flag;
		vfsp->vfs_flag |= VFS_REMOUNT;
		vfsp->vfs_flag &= ~VFS_RDONLY;

	} else {
		if ((vfsp =
		    (vfs_t *)kmem_alloc(sizeof (vfs_t), KM_SLEEP)) == NULL) {
			vn_vfsunlock(vp);
			VN_RELE(vp);
			RUNLOCK_VFSSW();
			return (EBUSY);
		}
		VFS_INIT(vfsp, vfsops, (caddr_t) NULL);
	}

	/*
	 * Lock the vfs so that lookuppn() will not venture into the
	 * covered vnode's subtree.
	 */
	if (error = vfs_lock(vfsp)) {
		vn_vfsunlock(vp);
		VN_RELE(vp);
		if (!remount)
			kmem_free((caddr_t) vfsp, sizeof (struct vfs));
		RUNLOCK_VFSSW();
		return (error);
	}

	dnlc_purge_vp(vp);

	error = VFS_MOUNT(vfsp, vp, uap, CRED());
	if (error) {
		vfs_unlock(vfsp);
		if (remount)
			vfsp->vfs_flag = ovflags;
		else
			kmem_free((caddr_t) vfsp, sizeof (struct vfs));
		vn_vfsunlock(vp);
		VN_RELE(vp);
	} else {
		if (remount) {
			vfsp->vfs_flag &= ~VFS_REMOUNT;
			vn_vfsunlock(vp);
			VN_RELE(vp);
		} else {
			vfs_add(vp, vfsp, uap->flags);
			vp->v_vfsp->vfs_nsubmounts++;
			vn_vfsunlock(vp);
		}
		vfs_unlock(vfsp);
	}
	RUNLOCK_VFSSW();

	return (error);
}

struct umounta {
	char	*pathp;
};

/* ARGSUSED */
int
umount(uap, rvp)
	struct umounta *uap;
	rval_t *rvp;
{
	vnode_t *fsrootvp;
	register struct vfs *vfsp;
	register int error;

	/*
	 * Lookup user-supplied name.
	 */
	if (error = lookupname(uap->pathp, UIO_USERSPACE, FOLLOW,
	    NULLVPP, &fsrootvp))
		return (error);
	/*
	 * Find the vfs to be unmounted.  The caller may have specified
	 * either the directory mount point (preferred) or else (for a
	 * disk-based file system) the block device which was mounted.
	 * Check to see which it is; if it's the device, search the VFS
	 * list to find the associated vfs entry.
	 */
	if (fsrootvp->v_flag & VROOT)
		vfsp = fsrootvp->v_vfsp;
	else if (fsrootvp->v_type == VBLK) {
		vfsp = vfs_devsearch(fsrootvp->v_rdev);
	} else
		vfsp = NULL;

	if (vfsp == NULL) {
		VN_RELE(fsrootvp);
		return (EINVAL);
	}
	/*
	 * The vn_vfsunlock will be done in dounmount.  Also note that I have
	 * to do this lock before I call VN_RELE.  If I waited until after
	 * the VN_RELE another unmount could have happened and vfsp would
	 * be pointing at garbage.
	 */
	if (vn_vfslock(vfsp->vfs_vnodecovered)) {
		VN_RELE(fsrootvp);
		return (EBUSY);
	}
	VN_RELE(fsrootvp);
	/*
	 * Perform the unmount.
	 */
	error = dounmount(vfsp, CRED());
	return (error);
}

int
dounmount(vfsp, cr)
	register struct vfs *vfsp;
	register cred_t *cr;
{
	register vnode_t *coveredvp;
	int error;

	/*
	 * Get covered vnode.
	 */
	coveredvp = vfsp->vfs_vnodecovered;
	ASSERT(coveredvp->v_flag & VVFSLOCK);

	/*
	 * Purge all dnlc entries for this vfs.
	 */
	dnlc_purge_vfsp(vfsp, 0);

	VFS_SYNC(vfsp, 0, cr);

	/*
	 * Lock vnode to maintain fs status quo during unmount.  This
	 * has to be done after the sync because ufs_update tries to aquire
	 * the vfs_lock.
	 */
	if (error = vfs_lock(vfsp)) {
		vn_vfsunlock(coveredvp);
		return (error);
	}

	if (error = VFS_UNMOUNT(vfsp, cr)) {
		vn_vfsunlock(coveredvp);
		vfs_unlock(vfsp);
	} else {
		--coveredvp->v_vfsp->vfs_nsubmounts;
		ASSERT(vfsp->vfs_nsubmounts == 0);
		vfs_remove(vfsp);
		vn_vfsunlock(coveredvp);
		kmem_free((caddr_t)vfsp, (u_int)sizeof (*vfsp));
		VN_RELE(coveredvp);
	}
	return (error);
}

/*
 * Update every mounted file system.  We call the vfs_sync operation of
 * each file system type, passing it a NULL vfsp to indicate that all
 * mounted file systems of that type should be updated.
 */
void
sync()
{
	register int i;

	for (i = 1; i < nfstype; i++) {
		RLOCK_VFSSW();
		if (vfssw[i].vsw_vfsops) {
		    (void) (*vfssw[i].vsw_vfsops->vfs_sync)(NULL, 0, CRED());
		}
		RUNLOCK_VFSSW();
	}
}

/* ARGSUSED */
int
syssync(uap, rvp)
	char *uap;
	rval_t *rvp;
{
	sync();
	return (0);
}

/*
 * Get file system statistics (statvfs and fstatvfs).
 */

struct statvfsa {
	char	*fname;
	struct	statvfs *sbp;
};

#if defined(__STDC__)
static int	cstatvfs(struct vfs *, struct statvfs *);
#else
static int	cstatvfs();
#endif


/* ARGSUSED */
int
statvfs(uap, rvp)
	register struct statvfsa *uap;
	rval_t *rvp;
{
	vnode_t *vp;
	register int error;

	if (error = lookupname(uap->fname, UIO_USERSPACE,
	    FOLLOW, NULLVPP, &vp))
		return (error);
	error = cstatvfs(vp->v_vfsp, uap->sbp);
	VN_RELE(vp);
	return (error);
}

struct fstatvfsa {
	int	fdes;
	struct	statvfs *sbp;
};

/* ARGSUSED */
int
fstatvfs(uap, rvp)
	register struct fstatvfsa *uap;
	rval_t *rvp;
{
	struct file *fp;
	register int error;

	if (error = getf(uap->fdes, &fp))
		return (error);
	error  = cstatvfs(fp->f_vnode->v_vfsp, uap->sbp);
	releasef(fp);
	return (error);
}

/*
 * Common routine for statvfs and fstatvfs.
 */
static int
cstatvfs(vfsp, ubp)
	register struct vfs *vfsp;
	struct statvfs *ubp;
{
	struct statvfs ds;
	register int error;

	struct_zero((caddr_t)&ds, sizeof (ds));
	if ((error = VFS_STATVFS(vfsp, &ds)) == 0 &&
	    copyout((caddr_t)&ds, (caddr_t)ubp, sizeof (ds)))
		error = EFAULT;
	return (error);
}

/*
 * statfs(2) and fstatfs(2) have been replaced by statvfs(2) and
 * fstatvfs(2) and will be removed from the system in a near-future
 * release.
 */
struct statfsa {
	char	*fname;
	struct	statfs *sbp;
	int	len;
	int	fstyp;
};

#if defined(__STDC__)
static int	cstatfs(struct vfs *, struct statfs *, int);
#else
static int	cstatfs();
#endif

/* ARGSUSED */
int
statfs(uap, rvp)
	register struct statfsa *uap;
	rval_t *rvp;
{
	vnode_t *vp;
	register int error;

	if (error = lookupname(uap->fname, UIO_USERSPACE,
	    FOLLOW, NULLVPP, &vp))
		return (error);
	if (uap->fstyp != 0)
		error = EINVAL;
	else
		error = cstatfs(vp->v_vfsp, uap->sbp, uap->len);
	VN_RELE(vp);
	return (error);
}

struct fstatfsa {
	int	fdes;
	struct	statfs *sbp;
	int	len;
	int	fstyp;
};

/* ARGSUSED */
int
fstatfs(uap, rvp)
	register struct fstatfsa *uap;
	rval_t *rvp;
{
	struct file *fp;
	register int error;

	if (uap->fstyp != 0)
		return (EINVAL);
	if (error = getf(uap->fdes, &fp))
		return (error);
	error =  cstatfs(fp->f_vnode->v_vfsp, uap->sbp, uap->len);
	releasef(fp);
	return (error);
}

/*
 * Common routine for fstatfs and statfs.
 */
static int
cstatfs(vfsp, sbp, len)
	register struct vfs *vfsp;
	struct statfs *sbp;
	int len;
{
	struct statfs sfs;
	struct statvfs svfs;
	register int error, i;
	char *cp, *cp2;
	register struct vfssw *vswp;

	if (len < 0 || len > sizeof (struct statfs))
		return (EINVAL);
	if (error = VFS_STATVFS(vfsp, &svfs))
		return (error);

	/*
	 * Map statvfs fields into the old statfs structure.
	 */
	struct_zero((caddr_t)&sfs, sizeof (sfs));
	sfs.f_bsize = svfs.f_bsize;
	sfs.f_frsize = (svfs.f_frsize == svfs.f_bsize) ? 0 : svfs.f_frsize;
	sfs.f_blocks = svfs.f_blocks * (svfs.f_frsize/512);
	sfs.f_bfree = svfs.f_bfree * (svfs.f_frsize/512);
	sfs.f_files = svfs.f_files;
	sfs.f_ffree = svfs.f_ffree;

	cp = svfs.f_fstr;
	cp2 = sfs.f_fname;
	i = 0;
	while (i++ < sizeof (sfs.f_fname))
		if (*cp != '\0')
			*cp2++ = *cp++;
		else
			*cp2++ = '\0';
	while (*cp != '\0' &&
	    i++ < (sizeof (svfs.f_fstr) - sizeof (sfs.f_fpack)))
		cp++;
	cp++;
	cp2 = sfs.f_fpack;
	i = 0;
	while (i++ < sizeof (sfs.f_fpack))
		if (*cp != '\0')
			*cp2++ = *cp++;
		else
			*cp2++ = '\0';
	if ((vswp = vfs_getvfssw(svfs.f_basetype)) == NULL) {
		sfs.f_fstyp = 0;
	} else {
		sfs.f_fstyp = vswp - vfssw;
		RUNLOCK_VFSSW();
	}

	if (copyout((caddr_t)&sfs, (caddr_t)sbp, len))
		return (EFAULT);

	return (0);
}

/*
 * System call to map fstype numbers to names, and vice versa.
 */
struct fsa {
	int	opcode;
};

struct	fsinda {
	int	opcode;
	char	*fsname;
};

struct fstypa {
	int opcode;
	int index;
	char *cbuf;
};

static int sysfsind(), sysfstyp();

int
sysfs(uap, rvp)
	register struct fsa *uap;
	rval_t *rvp;
{
	int error;

	switch (uap->opcode) {
	case GETFSIND:
		error = sysfsind((struct fsinda *) uap, rvp);
		break;
	case GETFSTYP:
		error = sysfstyp((struct fstypa *) uap, rvp);
		break;
	case GETNFSTYP:
		/*
		 * Return number of fstypes configured in the system.
		 */
		rvp->r_val1 = nfstype - 1;
		error = 0;
		break;
	default:
		error = EINVAL;
	}

	return (error);
}

static int
sysfsind(uap, rvp)
	register struct	fsinda *uap;
	rval_t *rvp;
{
	/*
	 * Translate fs identifier to an index into the vfssw structure.
	 */
	register struct vfssw *vswp;
	char fsbuf[FSTYPSZ];
	int error;
	u_int len = 0;

	error = copyinstr(uap->fsname, fsbuf, FSTYPSZ, &len);
	if (error == ENOENT)		/* XXX */
		error = EINVAL;		/* XXX */
	if (len == 1)	/* Includes null byte */
		error = EINVAL;
	if (error)
		return (error);
	/*
	 * Search the vfssw table for the fs identifier
	 * and return the index.
	 */
	if ((vswp = vfs_getvfssw(fsbuf)) != NULL) {
		rvp->r_val1 = vswp - vfssw;
		RUNLOCK_VFSSW();
		return (0);
	}

	return (EINVAL);
}

/* ARGSUSED */
static int
sysfstyp(uap, rvp)
	register struct fstypa *uap;
	rval_t *rvp;
{
	/*
	 * Translate fstype index into an fs identifier.
	 */
	register char *src;
	register int index;
	register struct vfssw *vswp;
	char *osrc;
	int error = 0;

	if ((index = uap->index) <= 0 || index >= nfstype)
		return (EINVAL);
	RLOCK_VFSSW();
	vswp = &vfssw[index];

	osrc = src = vswp->vsw_name;
	while (*src++)
		;

	if (copyout(osrc, uap->cbuf, src - osrc))
		error = EFAULT;
	RUNLOCK_VFSSW();
	return (error);
}

/*
 * External routines.
 */
kmutex_t vfslist;	/* lock for accessing the vfs linked list */
kmutex_t vfstlock;	/* temp lock for accessing vfs_bcount and vfs_flag */
krwlock_t vfssw_lock;	/* lock accesses to vfssw */

/*
 * vfs_mountroot is called by main() to mount the root filesystem.
 */
void
vfs_mountroot()
{
	extern int rootconf();
	extern modrootloaded;

	/*
	 * First, initialize the mutex's used by vfs.
	 */
	mutex_init(&vfslist, "vfs list lock", MUTEX_DEFAULT, NULL);
	mutex_init(&vfstlock, "vfs temp lock", MUTEX_DEFAULT, NULL);
	rw_init(&vfssw_lock, "vfssw lock", RW_DEFAULT, NULL);

	/*
	 * Call machine-dependent routine "rootconf" to choose a root
	 * file system type.
	 */
	if (rootconf())
		cmn_err(CE_PANIC, "vfs_mountroot: cannot mount root");
	/*
	 * Get vnode for '/'.  Set up rootdir, u.u_rdir and u.u_cdir
	 * to point to it.  These are used by lookuppn() so that it
	 * knows where to start from ('/' or '.').
	 */
	if (VFS_ROOT(rootvfs, &rootdir))
		cmn_err(CE_PANIC, "vfs_mountroot: no root vnode");
	u.u_cdir = rootdir;
	VN_HOLD(u.u_cdir);
	u.u_rdir = NULL;
	/*
	 * Notify the module code that it can begin using the
	 * root filesystem instead of the boot program's services.
	 */
	modrootloaded = 1;
}

/*
 * vfs_add is called by a specific filesystem's mount routine to add
 * the new vfs into the vfs list and to cover the mounted-on vnode.
 * The vfs should already have been locked by the caller.
 *
 * coveredvp is zero if this is the root.
 */
void
vfs_add(coveredvp, vfsp, mflag)
	register vnode_t *coveredvp;
	register struct vfs *vfsp;
	int mflag;
{
	ASSERT(vfsp->vfs_flag & VFS_REF);
	if (coveredvp != NULL) {
		mutex_enter(&vfslist);
		vfsp->vfs_next = rootvfs->vfs_next;
		rootvfs->vfs_next = vfsp;
		mutex_exit(&vfslist);
		ASSERT(coveredvp->v_flag & VVFSLOCK);
		coveredvp->v_vfsmountedhere = vfsp;
	} else {
		/*
		 * This is the root of the whole world.  This is only
		 * called from mount root so no locking is needed.
		 */
		mutex_enter(&vfslist);
		vfsp->vfs_next = rootvfs->vfs_next;
		rootvfs = vfsp;
		mutex_exit(&vfslist);
	}
	vfsp->vfs_vnodecovered = coveredvp;

	if (mflag & MS_RDONLY)
		vfsp->vfs_flag |= VFS_RDONLY;
	else
		vfsp->vfs_flag &= ~VFS_RDONLY;

	if (mflag & MS_NOSUID)
		vfsp->vfs_flag |= VFS_NOSUID;
	else
		vfsp->vfs_flag &= ~VFS_NOSUID;
}

/*
 * Remove a vfs from the vfs list, and destroy pointers to it.
 * Should be called by filesystem "unmount" code after it determines
 * that an unmount is legal but before it destroys the vfs.
 */
void
vfs_remove(vfsp)
	register struct vfs *vfsp;
{
	register struct vfs *tvfsp;
	register vnode_t *vp;

	ASSERT(vfsp->vfs_flag & VFS_REF);

	/*
	 * Can't unmount root.  Should never happen because fs will
	 * be busy.
	 */
	if (vfsp == rootvfs)
		cmn_err(CE_PANIC, "vfs_remove: unmounting root");

	mutex_enter(&vfslist);
	for (tvfsp = rootvfs; tvfsp != NULL; tvfsp = tvfsp->vfs_next) {
		if (tvfsp->vfs_next == vfsp) {
			/*
			 * Remove vfs from list, unmount covered vp.
			 */
			tvfsp->vfs_next = vfsp->vfs_next;
			mutex_exit(&vfslist);
			vp = vfsp->vfs_vnodecovered;
			ASSERT(vp->v_flag & VVFSLOCK);
			vp->v_vfsmountedhere = NULL;
			/*
			 * Release lock and wakeup anybody waiting.
			 */
			vfs_unlock(vfsp);
			return;
		}
	}
	mutex_exit(&vfslist);
	/*
	 * Can't find vfs to remove.
	 */
	cmn_err(CE_PANIC, "vfs_remove: vfs not found");
}

/*
 * Lock a filesystem to prevent access to it while mounting
 * and unmounting.  Returns error if already referenced.
 */
int
vfs_lock(vfsp)
	register struct vfs *vfsp;
{
	mutex_enter(&vfstlock);
	if (vfsp->vfs_flag & VFS_REF) {
		mutex_exit(&vfstlock);
		return (EBUSY);
	}
	vfsp->vfs_flag |= VFS_REF;
	mutex_exit(&vfstlock);
	return (0);
}

/*
 * Unlock a locked filesystem.
 */
void
vfs_unlock(vfsp)
	register struct vfs *vfsp;
{
	if (!(vfsp->vfs_flag & VFS_REF))
		cmn_err(CE_PANIC, "vfs_unlock: Not referenced");
	mutex_enter(&vfstlock);
	vfsp->vfs_flag &= ~VFS_REF;
	mutex_exit(&vfstlock);
}

struct vfs *
getvfs(fsid)
	fsid_t *fsid;
{
	register struct vfs *vfsp;

	mutex_enter(&vfslist);
	for (vfsp = rootvfs; vfsp; vfsp = vfsp->vfs_next) {
		if (vfsp->vfs_fsid.val[0] == fsid->val[0] &&
		    vfsp->vfs_fsid.val[1] == fsid->val[1]) {
			break;
		}
	}
	mutex_exit(&vfslist);
	return (vfsp);
}

/*
 * Search the vfs list for a specified device.  Returns a pointer to it
 * or NULL if no suitable entry is found.
 */
struct vfs *
vfs_devsearch(dev)
	dev_t dev;
{
	register struct vfs *vfsp;

	mutex_enter(&vfslist);
	for (vfsp = rootvfs; vfsp != NULL; vfsp = vfsp->vfs_next)
		if (vfsp->vfs_dev == dev)
			break;
	mutex_exit(&vfslist);
	return (vfsp);
}

/*
 * Search the vfs list for a specified vfsops.
 */

struct vfs *
vfs_opssearch(struct vfsops *ops)
{
	register struct vfs *vfsp;

	mutex_enter(&vfslist);
	for (vfsp = rootvfs; vfsp != NULL; vfsp = vfsp->vfs_next)
		if (vfsp->vfs_op == ops)
			break;
	mutex_exit(&vfslist);
	return (vfsp);
}

/*
 * Allocate an entry in vfssw for a file system type
 */

struct vfssw *
allocate_vfssw(char *type)
{
	register struct vfssw *vswp;

	ASSERT(VFSSW_LOCKED());
	for (vswp = &vfssw[1]; vswp < &vfssw[nfstype]; vswp++)
		if (!ALLOCATED_VFSSW(vswp)) {
			vswp->vsw_name =
			    (char *)kmem_alloc(strlen(type) + 1, KM_SLEEP);
			strcpy(vswp->vsw_name, type);
			return (vswp);
		}
	return (NULL);
}

/*
 * Impose additional layer of translation between vfstype names
 * and module names in the filesystem.
 */
static char *
vfs_to_modname(char *vfstype)
{
	if (strcmp(vfstype, "proc") == 0) {
		vfstype = "procfs";
	} else if (strcmp(vfstype, "fd") == 0) {
		vfstype = "fdfs";
	}

	return (vfstype);
}

/*
 * Find a vfssw entry given a file system type name.
 * Try to autoload the filesystem if it's not found.
 * If it's installed, return the vfssw locked to prevent unloading.
 */
struct vfssw *
vfs_getvfssw(type)
	register char *type;
{
	extern struct vfssw *vfs_getvfsswbyname(char *);
	register struct vfssw *vswp;
	register char	*modname;
	extern int modrootloaded;

	RLOCK_VFSSW();
	if ((vswp = vfs_getvfsswbyname(type)) == NULL)
		if ((vswp = allocate_vfssw(type)) == NULL) {
			RUNLOCK_VFSSW();
			return (NULL);
		}

	modname = vfs_to_modname(type);

	/*
	 * Try to load the filesystem.
	 */
	while (!VFS_INSTALLED(vswp)) {
		RUNLOCK_VFSSW();
		if (modrootloaded) {
			if (modload("fs", modname) == -1)
				return (NULL);
			RLOCK_VFSSW();
		} else {
			if (modloadonly("fs", modname) == -1) {
				return (NULL);
			} else {
				RLOCK_VFSSW();
				break;
			}
		}
	}

	return (vswp);
}

/*
 * Find a vfssw entry given a file system type name.
 */
struct vfssw *
vfs_getvfsswbyname(type)
	register char *type;
{
	register int i;

	ASSERT(VFSSW_LOCKED());
	if (type == NULL || *type == '\0')
		return (NULL);

	for (i = 1; i < nfstype; i++)
		if (strcmp(type, vfssw[i].vsw_name) == 0)
			return (&vfssw[i]);

	return (NULL);
}

/*
 * "sync" all file systems, and return only when all writes have been
 * completed.  For use by the reboot code; it's verbose.
 */

struct buf *bufchain; /* XXX: Is this required ? */
extern struct buf *bclnlist;
extern kcondvar_t cleanup_cv;

void
vfs_syncall()
{
	register struct buf *bp;
	int iter;
	int nppbusy, nbpbusy;
	struct page *pp;
	int s;
	extern modrootloaded;

	/* root fs not mounted, don't sync.  We don't need double panic */
	if (!modrootloaded)
		return;

	printf("syncing file systems... ");
	/*
	 * XXX - do we need to have a way to have sync
	 * force the writeback in the case of keep'ed pages?
	 */
	sync();
	for (iter = 0; iter < 20; iter++) {

		nbpbusy = 0;
		for (bp = bufchain; bp != (struct buf *)0;
		    bp = bp->b_chain) {
			if ((bp->b_flags & (B_BUSY|B_INVAL)) == B_BUSY)
				nbpbusy++;
		}
		nppbusy = 0;

		/*
		 * Acquire the "page_idlock" and the "page_freelock"
		 * before examining each page.
		 */
		if (!panicstr) {
			page_idlock_enter(SE_SHARED);
			page_freelock_enter();
		}

		pp = epages;
		while (--pp >= pages) {
			/*
			 * XXX - What about pages going out?
			 */
			if (!pp->p_free && pp->p_vnode != NULL &&
			    PP_ISMOD(pp) && !IS_SWAPVP(pp->p_vnode))
				nppbusy++;
		}

		if (!panicstr) {
			page_freelock_exit();
			page_idlock_exit();
		}

		if (nbpbusy == 0 && nppbusy == 0)
			break;
		if (nbpbusy != 0)
			printf("[%d] ", nbpbusy);
		if (nppbusy != 0)
			printf("%d ", nppbusy);
		DELAY(36000 * iter);
		cv_signal(&cleanup_cv);
	}
	printf("done\n");
}

/*
 * Map VFS flags to statvfs flags.  These shouldn't really be separate
 * flags at all.
 */
u_long
vf_to_stf(vf)
	u_long vf;
{
	u_long stf = 0;

	if (vf & VFS_RDONLY)
		stf |= ST_RDONLY;
	if (vf & VFS_NOSUID)
		stf |= ST_NOSUID;
	if (vf & VFS_NOTRUNC)
		stf |= ST_NOTRUNC;

	return (stf);
}

/*
 * Entries for (illegal) fstype 0.
 */
static int
vfsstray()
{
	cmn_err(CE_PANIC, "stray vfs operation");
	/* NOTREACHED */
}


struct vfsops vfs_strayops = {
	vfsstray,
	vfsstray,
	vfsstray,
	vfsstray,
	vfsstray,
	vfsstray,
	vfsstray,
	vfsstray
};

/*
 * Called from startup() to initialize all loaded vfs's
 */
void
vfsinit(void)
{
	register int i;

	/*
	 * fstype 0 is (arbitrarily) invalid.
	 */
	vfssw[0].vsw_vfsops = &vfs_strayops;
	vfssw[0].vsw_name = "BADVFS";

	/*
	 * Call all the init routines.
	 */
	/*
	 * A mixture of loadable and non-loadable filesystems
	 * is tricky to support, because of contention over exactly
	 * when the filesystems vsw_init() routine should be
	 * run on the rootfs -- at this point in the boot sequence, the
	 * rootfs module has  been loaded into the table, but its _init()
	 * routine and the vsw_init() routine have yet to be called - this
	 * will happen when we actually do the proper modload() in rootconf().
	 *
	 * So we use the following heuristic.  For each name in the
	 * switch with a non-nil init routine, we look for a module
	 * of the appropriate name - if it exists, we infer that
	 * the loadable module code has either already vsw_init()-ed
	 * it, or will vsw_init() soon.  If it can't be found there, then
	 * we infer this is a statically configured filesystem so we get on
	 * and call its vsw_init() routine directly.
	 *
	 * Sigh.  There's got to be a better way to do this.
	 */
	ASSERT(VFSSW_LOCKED());		/* the root fs */
	RUNLOCK_VFSSW();
	for (i = 1; i < nfstype; i++) {
		RLOCK_VFSSW();
		if (vfssw[i].vsw_init) {
			struct modctl *mod_find_by_filename(char *, char *);
			char *modname;

			modname = vfs_to_modname(vfssw[i].vsw_name);
			/*
			 * XXX	Should probably hold the mod_lock here
			 */
			if (!mod_find_by_filename("fs", modname))
				(*vfssw[i].vsw_init)(&vfssw[i], i);
		}
		RUNLOCK_VFSSW();
	}
	RLOCK_VFSSW();
}
