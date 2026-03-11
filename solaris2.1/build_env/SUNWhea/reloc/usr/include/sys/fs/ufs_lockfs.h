/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#ifndef _SYS_FS_UFS_LOCKFS_H
#define	_SYS_FS_UFS_LOCKFS_H

#pragma ident	"@(#)ufs_lockfs.h	1.9	92/07/30 SMI"

#include <sys/lockfs.h>

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * Sun ufs file system locking (lockfs)
 *
 * ufs file system supports the following lock types:
 * 	unlock		- releasing existing locks, or do a file system flush
 *	name lock	- no delete, no rename
 *	write lock	- no update to file system, including delete
 *	delete lock	- no delete, rename is allowed
 *	hard lock	- no update, no access, cannot be unlocked
 *			- for supporting forcible umount
 *
 * ufs_vnodeops(es) that conflict with the above file system lock types
 *	will get either suspended, or get a EAGAIN error,
 *	or get an EIO error if the file sytem is hard locked.
 *
 * There are exceptions.
 *	The following ufs_vnops do not obey the locking protocol:
 *	ufs_close, ufs_putpage, ufs_inactive, ufs_addmap, ufs_delmap,
 *	ufs_rwlock, ufs_rwunlock.
 *
 * ul_vnops_cnt will get increment by 1 when a ufs vnodeops is entered;
 * it will be decremented by 1 when a ufs_vnodeops is exited.
 * A file system is in a quiescent state if ufs_vnops_cnt is zero.
 *
 */

/*
 * ul_flag
 */
#define	ULOCKFS_BUSY	0x00000001	/* ul_fs_lock is being set */
#define	ULOCKFS_NOIACC	0x00000004	/* don't keep access times */
#define	ULOCKFS_NOIDEL	0x00000008	/* don't free deleted files */
#define	ULOCKFS_FUMOUNT	0x00000010	/* forcibly unmounting */
#define	ULOCKFS_WANT	0x00000020	/* waiting for ul_vnops_cnt_cv */

#define	ULOCKFS_IS_BUSY(LF)	((LF)->ul_flag & ULOCKFS_BUSY)
#define	ULOCKFS_IS_NOIACC(LF)	((LF)->ul_flag & ULOCKFS_NOIACC)
#define	ULOCKFS_IS_NOIDEL(LF)	((LF)->ul_flag & ULOCKFS_NOIDEL)

#define	ULOCKFS_CLR_BUSY(LF)	((LF)->ul_flag &= ~ULOCKFS_BUSY)

#define	ULOCKFS_SET_BUSY(LF)	((LF)->ul_flag |= ULOCKFS_BUSY)

/*
 * ul_fs_mod
 */
#define	ULOCKFS_SET_MOD(LF)	((LF)->ul_fs_mod = 1)
#define	ULOCKFS_CLR_MOD(LF)	((LF)->ul_fs_mod = 0)
#define	ULOCKFS_IS_MOD(LF)	((LF)->ul_fs_mod)

/*
 * ul_fs_lock
 *
 * softlock will temporarily block most ufs_vnodeops.
 * it is used so that a waiting lockfs command will not be starved
 */
#define	ULOCKFS_ULOCK    ((1 << LOCKFS_ULOCK))	/* unlock */
#define	ULOCKFS_WLOCK    ((1 << LOCKFS_WLOCK))	/* write  lock */
#define	ULOCKFS_NLOCK    ((1 << LOCKFS_NLOCK))	/* name   lock */
#define	ULOCKFS_DLOCK    ((1 << LOCKFS_DLOCK))	/* delete lock */
#define	ULOCKFS_HLOCK    ((1 << LOCKFS_HLOCK))	/* hard   lock */
#define	ULOCKFS_SLOCK    0x80000000		/* soft   lock */

#define	ULOCKFS_IS_WLOCK(LF)	((LF)->ul_fs_lock & ULOCKFS_WLOCK)
#define	ULOCKFS_IS_HLOCK(LF)	((LF)->ul_fs_lock & ULOCKFS_HLOCK)
#define	ULOCKFS_IS_ULOCK(LF)	((LF)->ul_fs_lock & ULOCKFS_ULOCK)
#define	ULOCKFS_IS_NLOCK(LF)	((LF)->ul_fs_lock & ULOCKFS_NLOCK)
#define	ULOCKFS_IS_DLOCK(LF)	((LF)->ul_fs_lock & ULOCKFS_DLOCK)
#define	ULOCKFS_IS_SLOCK(LF)	((LF)->ul_fs_lock & ULOCKFS_SLOCK)

#define	ULOCKFS_SET_SLOCK(LF)	((LF)->ul_fs_lock |= ULOCKFS_SLOCK)
#define	ULOCKFS_CLR_SLOCK(LF)	((LF)->ul_fs_lock &= ~ULOCKFS_SLOCK)

#define	ULOCKFS_OPEN_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK)
#define	ULOCKFS_CLOSE_MASK	0
#define	ULOCKFS_READ_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK)
#define	ULOCKFS_WRITE_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK | ULOCKFS_WLOCK)
#define	ULOCKFS_GETATTR_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK)
#define	ULOCKFS_SETATTR_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK | ULOCKFS_WLOCK)
#define	ULOCKFS_ACCESS_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK)
#define	ULOCKFS_LOOKUP_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK)
#define	ULOCKFS_CREATE_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK | ULOCKFS_WLOCK)
#define	ULOCKFS_REMOVE_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK |	\
	ULOCKFS_WLOCK | ULOCKFS_NLOCK | ULOCKFS_DLOCK)
#define	ULOCKFS_LINK_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK | ULOCKFS_WLOCK)
#define	ULOCKFS_RENAME_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK |	\
	ULOCKFS_WLOCK | ULOCKFS_NLOCK)
#define	ULOCKFS_MKDIR_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK | ULOCKFS_WLOCK)
#define	ULOCKFS_RMDIR_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK |	\
	ULOCKFS_WLOCK | ULOCKFS_NLOCK | ULOCKFS_DLOCK)
#define	ULOCKFS_READDIR_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK)
#define	ULOCKFS_SYMLINK_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK | ULOCKFS_WLOCK)
#define	ULOCKFS_READLINK_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK)
#define	ULOCKFS_FSYNC_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK)
#define	ULOCKFS_INACTIVE_MASK	0
#define	ULOCKFS_FID_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK)
#define	ULOCKFS_RWLOCK_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK)
#define	ULOCKFS_RWUNLOCK_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK)
#define	ULOCKFS_SEEK_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK)
#define	ULOCKFS_FRLOCK_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK)
#define	ULOCKFS_SPACE_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK | ULOCKFS_WLOCK)
/* GETPAGE breaks up into two masks */
#define	ULOCKFS_GETREAD_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK)
#define	ULOCKFS_GETWRITE_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK | ULOCKFS_WLOCK)
#define	ULOCKFS_PUTPAGE_MASK	0
#define	ULOCKFS_MAP_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK)
#define	ULOCKFS_ADDMAP_MASK	0
#define	ULOCKFS_DELMAP_MASK	0
#define	ULOCKFS_FIOAI_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK)
#define	ULOCKFS_FIODUTIMES_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK | ULOCKFS_WLOCK)
#define	ULOCKFS_FIODIO_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK | ULOCKFS_WLOCK)
#define	ULOCKFS_FIODIOS_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK)
#define	ULOCKFS_PATHCONF_MASK	(ULOCKFS_HLOCK | ULOCKFS_SLOCK)

struct ulockfs {
	u_long		ul_flag;	/* flags */
	u_long		ul_fs_lock;	/* current file system lock state */
	u_long		ul_fs_mod;	/* for test; fs was modified */
	struct vfs	*ul_vfsp;
	u_long		ul_vnops_cnt;	/*
					 * no. of active ufs vnops outstanding
					 */
	kmutex_t	ul_lock;	/*
					 * mutex for protecting ulockfs
					 * structure
					 */
	kcondvar_t 	ul_vnops_cnt_cv;
	struct lockfs	ul_lockfs;	/* ioctl lock struct */
};

#define	VTOUL(VP)	((struct ulockfs *) &			\
		((struct ufsvfs *) ((VP)->v_vfsp->vfs_data))	\
		->vfs_ulockfs)
#define	ITOUL(IP)	((struct ulockfs *) &((IP)->i_ufsvfs->vfs_ulockfs))

#define	T_DONTPEND	TRESERVED1	/* Do not suspend, if blocked */
#define	T_DONTBLOCK	TRESERVED2	/* Ignore locking protocol */
#define	T_WOULDBLOCK	TRESERVED3	/* ufs request would be suspended */

#if defined(_KERNEL) && defined(__STDC__)

extern	int	ufs_lockfs_fumount(struct vfs *);
extern	int	ufs_quiesce(struct ulockfs *);
extern	int	ufs_flush(struct vfs *);
extern	int	ufs_fiolfs(struct vnode *, struct lockfs *);
extern	int	ufs_fiolfss(struct vnode *, struct lockfs *);
extern	int	ufs_fioffs(struct vnode *, char *, struct cred *);
extern	int	ufs_lockfs_begin(struct ulockfs *, u_long);
extern	void	ufs_lockfs_end(struct ulockfs *);
extern	int	ufs_lockfs_vp_begin(struct vnode *, u_long,
	struct ulockfs **);
extern	int	ufs_lockfs_getpage_begin(struct vnode *, struct seg *, int,
	struct ulockfs **, u_int *);
extern	void	ufs_lockfs_vp_end(struct ulockfs *);

#endif	/* defined(_KERNEL) && defined(__STDC__) */
/*
 * lockfs wrapper
 */
#define	ULOCKFS(VP, VMASK, VOPCALL)				\
{								\
	struct ulockfs	*ulp;					\
	int		error;					\
								\
	/* file system has been forcibly unmounted */		\
	if (VTOI(VP)->i_ufsvfs == NULL)				\
		return (EIO);					\
	if (curthread->t_flag & T_DONTBLOCK)			\
		return (VOPCALL);				\
	ulp = VTOUL(VP);					\
								\
	if (error = ufs_lockfs_begin(ulp, VMASK))		\
		return (error);					\
	error = (VOPCALL);					\
	ufs_lockfs_end(ulp);				\
								\
	return (error);						\
}

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_FS_UFS_LOCKFS_H */
