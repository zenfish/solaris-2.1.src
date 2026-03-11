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
 * 	(c) 1986, 1987, 1988, 1989  Sun Microsystems, Inc
 * 	(c) 1983, 1984, 1985, 1986, 1987, 1988, 1989  AT&T.
 *			All rights reserved.
 *
 */

#ident	"@(#)vncalls.c	1.47	92/08/11 SMI"	/* SVr4 1.103	*/
/*
 * System call routines for operations on files.  These manipulate
 * the global and per-process file table entries which refer to
 * vnodes, the system generic file abstraction.
 *
 * Many operations take a path name.  After preparing arguments, a
 * typical operation may proceed with:
 *
 *	error = lookupname(name, seg, followlink, &dvp, &vp);
 *
 * where "name" is the path name operated on, "seg" is UIO_USERSPACE
 * or UIO_SYSSPACE to indicate the address space in which the path
 * name resides, "followlink" specifies whether to follow symbolic
 * links, "dvp" is a pointer to a vnode for the directory containing
 * "name", and "vp" is a pointer to a vnode for "name".  (Both "dvp"
 * and "vp" are filled in by lookupname()).  "error" is zero for a
 * successful lookup, or a non-zero errno (from <sys/errno.h>) if an
 * error occurred.  This paradigm, in which routines return error
 * numbers to their callers and other information is returned via
 * reference parameters, now appears in many places in the kernel.
 *
 * lookupname() fetches the path name string into an internal buffer
 * using pn_get() (pathname.c) and extracts each component of the path
 * by iterative application of the file system-specific VOP_LOOKUP
 * operation until the final vnode and/or its parent are found.
 * (There is provision for multiple-component lookup as well.)  If
 * either of the addresses for dvp or vp are NULL, lookupname() assumes
 * that the caller is not interested in that vnode.  Once a vnode has
 * been found, a vnode operation (e.g. VOP_OPEN, VOP_READ) may be
 * applied to it.
 *
 * With few exceptions (made only for reasons of backward compatibility)
 * operations on vnodes are atomic, so that in general vnodes are not
 * locked at this level, and vnode locking occurs at lower levels (either
 * locally, or, perhaps, on a remote machine.  (The exceptions make use
 * of the VOP_RWLOCK and VOP_RWUNLOCK operations, and include VOP_READ,
 * VOP_WRITE, and VOP_READDIR).  In addition permission checking is
 * generally done by the specific filesystem, via its VOP_ACCESS
 * operation.  The upper (vnode) layer performs checks involving file
 * types (e.g. VREG, VDIR), since the type is static over the life of
 * the vnode.
 */

#include <sys/param.h>
#include <sys/types.h>
#include <sys/sysmacros.h>
#include <sys/cred.h>
#include <sys/user.h>
#include <sys/dirent.h>
#include <sys/systm.h>
#include <sys/errno.h>
#include <sys/time.h>
#include <sys/fcntl.h>
#include <sys/pathname.h>
#include <sys/stat.h>
#include <sys/ttold.h>
#include <sys/var.h>
#include <sys/vfs.h>
#include <sys/vnode.h>
#include <sys/file.h>
#include <sys/mode.h>
#include <sys/proc.h>
#include <sys/cpuvar.h>
#include <sys/uio.h>
#include <sys/ioreq.h>
#include <sys/poll.h>
#include <sys/kmem.h>
#include <sys/filio.h>

/* #ifdef MERGE */
#include <sys/locking.h>
/* #endif MERGE */

#include <sys/mkdev.h>
#include <sys/time.h>
#include <sys/unistd.h>
#include <sys/debug.h>

/*
 * Open a file.
 */
struct opena {
	char	*fname;
	int	fmode;
	int	cmode;
};

static int	copen(char *, int, int, rval_t *);

int
open(uap, rvp)
	register struct opena *uap;
	rval_t *rvp;
{
	return (copen(uap->fname, (int)(uap->fmode-FOPEN), uap->cmode, rvp));
}

/*
 * Create a file.
 */
struct creata {
	char	*fname;
	int	cmode;
};

int
creat(uap, rvp)
	register struct creata *uap;
	rval_t *rvp;
{
	return (copen(uap->fname, FWRITE|FCREAT|FTRUNC, uap->cmode, rvp));
}

/*
 * Common code for open() and creat().  Check permissions, allocate
 * an open file structure, and call the device open routine (if any).
 */
static int
copen(fname, filemode, createmode, rvp)
	char *fname;
	int filemode;
	int createmode;
	rval_t *rvp;
{
	vnode_t *vp;
	file_t *fp;
	register int error;
	int fd, dupfd;
	enum vtype type;

	if ((filemode & (FREAD|FWRITE)) == 0)
		return (EINVAL);

	if ((filemode & (FNONBLOCK|FNDELAY)) == (FNONBLOCK|FNDELAY))
		filemode &= ~FNDELAY;

	if (error = falloc((vnode_t *)NULL, filemode & FMASK, &fp, &fd))
		return (error);

	/*
	 * Last arg is a don't-care term if !(filemode & FCREAT).
	 */
	error = vn_open(fname, UIO_USERSPACE, filemode,
	    (int)((createmode & MODEMASK) & ~u.u_cmask), &vp, CRCREAT);
	if (error) {
		setf(fd, NULLFP);
		unfalloc(fp);
		return (error);
	}
#ifdef C2_AUDIT
	if (audit_active)
		audit_copen(fd, fp, vp);
#endif /* C2_AUDIT */
	if (vp->v_flag & VDUP) {
		/*
		 * Special handling for /dev/fd.  Give up the file pointer
		 * and dup the indicated file descriptor (in v_rdev).  This
		 * is ugly, but I've seen worse.
		 */
		unfalloc(fp);
		dupfd = getminor(vp->v_rdev);
		type = vp->v_type;
		mutex_enter(&vp->v_lock);
		vp->v_flag &= ~VDUP;
		mutex_exit(&vp->v_lock);
		VN_RELE(vp);
		if (type != VCHR)
			return (EINVAL);
		if (error = getf(dupfd, &fp)) {
			setf(fd, NULLFP);
			return (error);
		}
		mutex_enter(&fp->f_tlock);
		fp->f_count++;
		mutex_exit(&fp->f_tlock);
		setf(fd, fp);
		releasef(fp);
		rvp->r_val1 = fd;
	} else {
		fp->f_vnode = vp;
		mutex_exit(&fp->f_tlock);

		/*
		 * We must now fill in the slot falloc reserved.
		 */
		setf(fd, fp);
		rvp->r_val1 = fd;
	}

	return (error);
}

/*
 * Close a file.
 */
struct closea {
	int	fdes;
};

/* ARGSUSED */
int
close(uap, rvp)
	register struct closea *uap;
	rval_t *rvp;
{
	file_t *fp;
	register int error;

	if (error = getandset(uap->fdes, &fp))
		return (error);
	error = closef(fp);
	return (error);
}

/*
 * Read and write.
 */
struct rwa {
	int fdes;
	char *cbuf;
	unsigned count;
	off_t offset;
};

/*
 * Readv and writev.
 */
struct rwva {
	int fdes;
	struct iovec *iovp;
	int iovcnt;
};


static int	rw(struct rwa *, rval_t *, int);
static int	rwv(struct rwva *, rval_t *, int);
static int	rdwr(file_t *, uio_t *, rval_t *, int);

int
read(uap, rvp)
	struct rwa *uap;
	rval_t *rvp;
{
	return (rw(uap, rvp, FREAD));
}

int
write(uap, rvp)
	struct rwa *uap;
	rval_t *rvp;
{
	return (rw(uap, rvp, FWRITE));
}

int
readv(uap, rvp)
	struct rwva *uap;
	rval_t *rvp;
{
	return (rwv(uap, rvp, FREAD));
}

int
writev(uap, rvp)
	struct rwva *uap;
	rval_t *rvp;
{
	return (rwv(uap, rvp, FWRITE));
}

int
pread(uap, rvp)
	struct rwa *uap;
	rval_t *rvp;
{
	return (rw(uap, rvp, FREAD | FOFFSET));
}

int
pwrite(uap, rvp)
	struct rwa *uap;
	rval_t *rvp;
{
	return (rw(uap, rvp, FWRITE | FOFFSET));
}

#define	DEF_READV_MAX 16
static int
rw(uap, rvp, mode)
	struct rwa *uap;
	rval_t *rvp;
	register int mode;
{
	struct uio auio;
	struct iovec aiov;
	file_t *fp;
	int error;

	if (error = getf(uap->fdes, &fp))
		return (error);
	if ((fp->f_flag & mode) == 0) {
		releasef(fp);
		return (EBADF);
	}
	if (mode & FREAD) {
		CPU_STAT_ADD_K(CPU, cpu_sysinfo.sysread, 1);
	} else {
		CPU_STAT_ADD_K(CPU, cpu_sysinfo.syswrite, 1);
	}

	aiov.iov_base = (caddr_t)uap->cbuf;
	aiov.iov_len = uap->count;
	auio.uio_iov = &aiov;
	auio.uio_iovcnt = 1;
	if (mode & FOFFSET) {
		auio._uio_offset._p._u = 0;
		auio._uio_offset._p._l = uap->offset;
	}
	error = rdwr(fp, &auio, rvp, mode);
	releasef(fp);
	return (error);
}

static int
rwv(uap, rvp, mode)
	struct rwva *uap;
	rval_t *rvp;
	register int mode;
{
	file_t *fp;
	int error;
	struct uio auio;
	struct iovec aiov[DEF_READV_MAX];	/* XXX don't hard-code size */

	if (error = getf(uap->fdes, &fp))
		return (error);
	if ((fp->f_flag & mode) == 0) {
		releasef(fp);
		return (EBADF);
	}
	if (mode == FREAD) {
		CPU_STAT_ADD_K(CPU, cpu_sysinfo.sysread, 1);
	} else {
		CPU_STAT_ADD_K(CPU, cpu_sysinfo.syswrite, 1);
	}

	if (uap->iovcnt <= 0 || uap->iovcnt > sizeof (aiov)/sizeof (aiov[0])) {
		releasef(fp);
		return (EINVAL);
	}
	auio.uio_iov = aiov;
	auio.uio_iovcnt = uap->iovcnt;
	if (copyin((caddr_t)uap->iovp, (caddr_t)aiov,
	    (unsigned)(uap->iovcnt * sizeof (struct iovec)))) {
		releasef(fp);
		return (EFAULT);
	}
	error = rdwr(fp, &auio, rvp, mode);
	releasef(fp);
	return (error);
}

/*
 * Common code for read and write calls: check permissions, set base,
 * count, and offset, and switch out to VOP_READ or VOP_WRITE code.
 */
static int
rdwr(fp, uio, rvp, mode)
	file_t *fp;
	register struct uio *uio;
	rval_t *rvp;
	register int mode;
{
	register vnode_t	*vp;
	iovec_t			*iovp;
	int			ioflag;
	int			count;
	int			i;
	register int		error;
	klwp_t			*lwp;

	uio->uio_resid = 0;
	iovp = uio->uio_iov;
	for (i = 0; i < uio->uio_iovcnt; i++) {
		if (iovp->iov_len < 0)
			return (EINVAL);
		uio->uio_resid += iovp->iov_len;
		if (uio->uio_resid < 0)
			return (EINVAL);
		iovp++;
	}
	ASSERT(fp->f_refcnt > 0);
	vp = fp->f_vnode;
	count = uio->uio_resid;
	if ((mode & FOFFSET) == 0)
		uio->uio_loffset = fp->f_offset;
	uio->uio_segflg = UIO_USERSPACE;
	uio->uio_limit = u.u_rlimit[RLIMIT_FSIZE].rlim_cur;
	ioflag = 0;
	uio->uio_fmode = fp->f_flag;
	if (uio->uio_fmode & FAPPEND)
		ioflag |= IO_APPEND;
	if (uio->uio_fmode & FSYNC)
		ioflag |= IO_SYNC;
	VOP_RWLOCK(vp, mode & FREAD ? 0 : 1);
	if (mode & FREAD)
		error = VOP_READ(vp, uio, ioflag, fp->f_cred);
	else
		error = VOP_WRITE(vp, uio, ioflag, fp->f_cred);
	VOP_RWUNLOCK(vp, mode & FREAD ? 0 : 1);

	if (error == EINTR && uio->uio_resid != count)
		error = 0;

	rvp->r_val1 = count - uio->uio_resid;

	if ((lwp = ttolwp(curthread)) != NULL)
		lwp->lwp_ru.ioch += (unsigned)rvp->r_val1;

	if ((mode & FOFFSET) == 0) {
		if (vp->v_type == VFIFO)	/* Backward compatibility */
			fp->f_offset = rvp->r_val1;
		else
			fp->f_offset = uio->uio_loffset;
	}

	if (mode & FREAD) {
		CPU_STAT_ADD_K(CPU, cpu_sysinfo.readch, (unsigned)rvp->r_val1);
		if (vp->v_vfsp != NULL) {
			mutex_enter(&vfstlock);
			vp->v_vfsp->vfs_bcount +=
			    rvp->r_val1 / vp->v_vfsp->vfs_bsize;
			mutex_exit(&vfstlock);
		}

	} else {
		CPU_STAT_ADD_K(CPU, cpu_sysinfo.writech, (unsigned)rvp->r_val1);
		if (vp->v_vfsp != NULL) {
			mutex_enter(&vfstlock);
			vp->v_vfsp->vfs_bcount +=
			    rvp->r_val1 / vp->v_vfsp->vfs_bsize;
			mutex_exit(&vfstlock);
		}
	}
	return (error);
}

/*
 * Change current working directory (".").
 */
struct chdira {
	char *fname;
};

static int	chdirec(vnode_t *, vnode_t **);

/* ARGSUSED */
int
chdir(uap, rvp)
	struct chdira *uap;
	rval_t *rvp;
{
	vnode_t *vp;
	register int  error;

	if (error = lookupname(uap->fname, UIO_USERSPACE,
	    FOLLOW, NULLVPP, &vp))
		return (error);

	return (chdirec(vp, &u.u_cdir));
}

/*
 * File-descriptor based version of 'chdir'.
 */
struct fchdira {
	int  fd;
};

/* ARGSUSED */
int
fchdir(uap, rvp)
	struct fchdira *uap;
	rval_t *rvp;
{
	file_t *fp;
	vnode_t *vp;
	register int error;

	if (error = getf(uap->fd, &fp))
		return (error);
#ifdef C2_AUDIT
	if (fp->f_flag & FREVOKED) {
		releasef(fp);
		return (EBADF);
	}
#endif /* C2_AUDIT */
	vp = fp->f_vnode;
	VN_HOLD(vp);
	releasef(fp);
	return (chdirec(vp, &u.u_cdir));
}

/*
 * Change notion of root ("/") directory.
 */
/* ARGSUSED */
int
chroot(uap, rvp)
	struct chdira *uap;
	rval_t *rvp;
{
	vnode_t *vp;
	register int 	error;

	if (error = lookupname(uap->fname, UIO_USERSPACE,
	    FOLLOW, NULLVPP, &vp))
		return (error);

	return (chdirec(vp, &u.u_rdir));
}

/*
 *	++++++++++++++++++++++++
 *	++  SunOS4.1 Buyback  ++
 *	++++++++++++++++++++++++
 * Change root directory with a user given fd
 */
/* ARGSUSED */
int
fchroot(uap, rvp)
	struct	fchdira	*uap;
	rval_t		*rvp;
{
	vnode_t	*vp;
	file_t	*fp;
	register	int	error;

	if (error = getf(uap->fd, &fp))
		return (error);
#ifdef C2_AUDIT
	if (fp->f_flag & FREVOKED) {
		releasef(fp);
		return (EBADF);
	}
#endif /* C2_AUDIT */
	VN_HOLD(vp = fp->f_vnode);
	releasef(fp);
	return (chdirec(vp, &u.u_rdir));
}

/*
 * Chdirec() takes as an argument a vnode pointer and a vpp as an
 * out parameter.  If the vnode passed in corresponds to a
 * directory for which the user has execute permission, then
 * vpp, if it is non-NULL, is updated to point to the vnode
 * passed in.
 */
static int
chdirec(vp, vpp)
	vnode_t *vp;
	vnode_t **vpp;
{
	register int error;

	if (vp->v_type != VDIR) {
		error = ENOTDIR;
		goto bad;
	}
	if (error = VOP_ACCESS(vp, VEXEC, 0, CRED()))
		goto bad;

        /*
	 * Special chroot semantics:
	 * chroot is allowed if root or if the target is really
	 * a loopback mount of the root as determined by comparing
	 * dev and inode numbers
	 */
	if (vpp == &u.u_rdir) {
		struct vattr tattr;
		struct vattr rattr;

		if (error = VOP_GETATTR(vp, &tattr, 0, CRED())) {
			VN_RELE(vp);
			return (error);
		}

		if (error = VOP_GETATTR(rootdir, &rattr, 0, CRED())) {
			VN_RELE(vp);
			return (error);
		}

		if ((tattr.va_fsid != rattr.va_fsid ||
		    tattr.va_nodeid != rattr.va_nodeid) && !suser(CRED())) {
			VN_RELE(vp);
			return (EPERM);
		}
	}

	if (*vpp)
		VN_RELE(*vpp);
#ifdef C2_AUDIT
	if (audit_active)	/* update abs cwd/root path see c2audit.c */
		audit_chdirec(vp, vpp);
#endif
	*vpp = vp;
	return (0);

bad:
	VN_RELE(vp);
	return (error);
}

/*
 * Create a special file, a regular file, or a FIFO.
 */

struct mknoda {
	char	*fname;		/* pathname passed by user */
	mode_t	fmode;		/* mode of pathname */
	dev_t	dev;		/* device number - b/c specials only */
};

/* ARGSUSED */
int
mknod(uap, rvp)
	register struct mknoda *uap;
	rval_t *rvp;
{
	vnode_t *vp;
	mode_t fmode = uap->fmode;
	dev_t dev = uap->dev;
	struct vattr vattr;
	int error;
	enum create why;

	/*
	 * Zero type is equivalent to a regular file.
	 */
	if ((fmode & S_IFMT) == 0)
		fmode |= S_IFREG;

	/*
	 * Must be the super-user unless making a FIFO node.
	 */
	if (((fmode & S_IFMT) != S_IFIFO) &&
	/* #ifdef MERGE */
	    ((fmode & S_IFMT) != S_IFNAM) &&
	/* #endif MERGE */
	    !suser(CRED()))
		return (EPERM);
	/*
	 * Set up desired attributes and vn_create the file.
	 */
	vattr.va_type = IFTOVT(fmode);
	vattr.va_mode = (fmode & MODEMASK) & ~u.u_cmask;
	vattr.va_mask = AT_TYPE|AT_MODE;
	if (vattr.va_type == VCHR || vattr.va_type == VBLK ||
	    vattr.va_type == VXNAM) {
		if (vattr.va_type != VXNAM) {
			if (dev == (dev_t)NODEV ||
			    (getemajor(dev)) == (dev_t)NODEV)
				return (EINVAL);
			else
				vattr.va_rdev = dev;
		} else {
			/* dev is in old format */
			if ((emajor(dev)) == (dev_t)NODEV ||
			    dev == (dev_t)NODEV)
				return (EINVAL);
			else
				vattr.va_rdev = expdev(dev);
		}
		vattr.va_mask |= AT_RDEV;
	}
	if ((fmode & S_IFMT) == S_IFDIR)
		why = CRMKDIR;
	else
		why = CRMKNOD;
	if ((error = vn_create(uap->fname, UIO_USERSPACE,
	    &vattr, EXCL, 0, &vp, why)) == 0)
		VN_RELE(vp);
	return (error);
}

/*
 * Make a directory.
 */
struct mkdira {
	char *dname;
	int dmode;
};

/* ARGSUSED */
int
mkdir(uap, rvp)
	register struct mkdira *uap;
	rval_t *rvp;
{
	vnode_t *vp;
	struct vattr vattr;
	int error;

	vattr.va_type = VDIR;
	vattr.va_mode = (uap->dmode & PERMMASK) & ~u.u_cmask;
	vattr.va_mask = AT_TYPE|AT_MODE;
	if ((error = vn_create(uap->dname, UIO_USERSPACE, &vattr,
	    EXCL, 0, &vp, CRMKDIR)) == 0)
		VN_RELE(vp);
	return (error);
}

/*
 * Make a hard link.
 */
struct linka {
	char	*from;
	char	*to;
};

/* ARGSUSED */
int
link(uap, rvp)
	register struct linka *uap;
	rval_t *rvp;
{
	return (vn_link(uap->from, uap->to, UIO_USERSPACE));
}

/*
 * Rename or move an existing file.
 */
struct renamea {
	char	*from;
	char	*to;
};

/* ARGSUSED */
int
rename(uap, rvp)
	struct renamea *uap;
	rval_t *rvp;
{
	return (vn_rename(uap->from, uap->to, UIO_USERSPACE));
}

/*
 * Create a symbolic link.  Similar to link or rename except target
 * name is passed as string argument, not converted to vnode reference.
 */
struct symlinka {
	char	*target;
	char	*linkname;
};

/* ARGSUSED */
int
symlink(uap, rvp)
	register struct symlinka *uap;
	rval_t *rvp;
{
	vnode_t *dvp;
	struct vattr vattr;
	struct pathname tpn;
	struct pathname lpn;
	int error;

	if (error = pn_get(uap->linkname, UIO_USERSPACE, &lpn))
		return (error);
	if (error = lookuppn(&lpn, NO_FOLLOW, &dvp, NULLVPP)) {
		pn_free(&lpn);
		return (error);
	}
	if (dvp->v_vfsp->vfs_flag & VFS_RDONLY) {
		error = EROFS;
		goto out;
	}
	if ((error = pn_get(uap->target, UIO_USERSPACE, &tpn)) == 0) {
		vattr.va_type = VLNK;
		vattr.va_mode = 0777;
		vattr.va_mask = AT_TYPE|AT_MODE;
		error = VOP_SYMLINK(dvp, lpn.pn_path, &vattr,
		    tpn.pn_path, CRED());
		pn_free(&tpn);
	}
out:
	pn_free(&lpn);
	VN_RELE(dvp);
	return (error);
}

/*
 * Unlink (i.e. delete) a file.
 */
struct unlinka {
	char	*fname;
};

/* ARGSUSED */
int
unlink(uap, rvp)
	struct unlinka *uap;
	rval_t *rvp;
{
	return (vn_remove(uap->fname, UIO_USERSPACE, RMFILE));
}

/*
 * Remove a directory.
 */
struct rmdira {
	char *dname;
};

/* ARGSUSED */
int
rmdir(uap, rvp)
	struct rmdira *uap;
	rval_t *rvp;
{
	return (vn_remove(uap->dname, UIO_USERSPACE, RMDIRECTORY));
}

/*
 * Get directory entries in a file system-independent format.
 */
struct getdentsa {
	int fd;
	char *buf;
	int count;
};

int
getdents(uap, rvp)
	struct getdentsa *uap;
	rval_t *rvp;
{
	register vnode_t *vp;
	file_t *fp;
	struct uio auio;
	struct iovec aiov;
	register int error;
	int sink;

	if (uap->count < sizeof (struct dirent))
		return (EINVAL);

	if (error = getf(uap->fd, &fp))
		return (error);
#ifdef C2_AUDIT
	if (fp->f_flag & FREVOKED) {
		releasef(fp);
		return (EBADF);
	}
#endif /* C2_AUDIT */
	vp = fp->f_vnode;
	if (vp->v_type != VDIR) {
		releasef(fp);
		return (ENOTDIR);
	}
	aiov.iov_base = uap->buf;
	aiov.iov_len = uap->count;
	auio.uio_iov = &aiov;
	auio.uio_iovcnt = 1;
	auio.uio_loffset = fp->f_offset;
	auio.uio_segflg = UIO_USERSPACE;
	auio.uio_resid = uap->count;
	auio.uio_fmode = 0;
	VOP_RWLOCK(vp, 0);
	error = VOP_READDIR(vp, &auio, fp->f_cred, &sink);
	VOP_RWUNLOCK(vp, 0);
	if (error) {
		releasef(fp);
		return (error);
	}
	rvp->r_val1 = uap->count - auio.uio_resid;
	fp->f_offset = auio.uio_loffset;
	releasef(fp);
	return (0);
}

/*
 * Seek on file.
 */
static int
lseek_common(fdes, off, sbase, rvp, long_offset)
	int fdes;
	offset_t off;
	int sbase;
	rval_t *rvp;
	int long_offset;
{
	file_t *fp;
	register vnode_t *vp;
	struct vattr vattr;
	register int error;
	offset_t new_off, old_off;

	if (error = getf(fdes, &fp))
		return (error);
#ifdef C2_AUDIT
	if (fp->f_flag & FREVOKED) {
		releasef(fp);
		return (EBADF);
	}
#endif /* C2_AUDIT */
	vp = fp->f_vnode;
	new_off = off;
	if (sbase == 1) {
		new_off += fp->f_offset;
	} else if (sbase == 2) {
		vattr.va_mask = AT_SIZE;
		if (error = VOP_GETATTR(vp, &vattr, 0, fp->f_cred)) {
			releasef(fp);
			return (error);
		}
		new_off += vattr.va_size;
	} else if (sbase != 0) {
		releasef(fp);
		return (EINVAL);
	}

	old_off = fp->f_offset;
	if ((error = VOP_SEEK(vp, old_off, &new_off)) == 0) {
		fp->f_offset = new_off;
		if (long_offset)
			rvp->r_offset = new_off;
		else
			rvp->r_off = (off_t)new_off;
	}
	releasef(fp);
	return (error);
}

struct lseeka {
	int	fdes;
	off_t	off;
	int	sbase;
};

int
lseek(uap, rvp)
	register struct lseeka *uap;
	rval_t *rvp;
{
	offset_t new_off;

	new_off = uap->off;
	if (uap->sbase == 0)
		new_off &= (u_int)(-1);
	return (lseek_common(uap->fdes, new_off, uap->sbase, rvp, 0));
}

struct llseeka {
	int	fdes;
	long	offhi;	/* XXX Can't use offset_t because compiler */
	u_long	offlo;	/* XXX aligns it on doubleword boundary */
	int	sbase;
};

int
llseek(uap, rvp)
	register struct llseeka *uap;
	rval_t *rvp;
{
	offset_t offset = ((offset_t)uap->offhi << 32) | uap->offlo;
	return (lseek_common(uap->fdes, offset, uap->sbase, rvp, 1));
}


/*
 * Determine accessibility of file.
 */
struct accessa {
	char	*fname;
	int	fmode;
};

#define	E_OK	010	/* use effective ids */
#define	R_OK	004
#define	W_OK	002
#define	X_OK	001

/* ARGSUSED */
int
access(uap, rvp)
	register struct accessa *uap;
	rval_t *rvp;
{
	vnode_t *vp;
	register cred_t *tmpcr;
	register int error, mode, eok;
	register cred_t *cr;

	if (uap->fmode & ~(E_OK|R_OK|W_OK|X_OK))
		return (EINVAL);

	mode = ((uap->fmode & (R_OK|W_OK|X_OK)) << 6);
	eok = (uap->fmode & E_OK);

	if (eok)
		tmpcr = CRED();
	else {
		cr = CRED();
		tmpcr = crdup(cr);
		tmpcr->cr_uid = cr->cr_ruid;
		tmpcr->cr_gid = cr->cr_rgid;
		tmpcr->cr_ruid = cr->cr_uid;
		tmpcr->cr_rgid = cr->cr_gid;
	}

	if (error = lookupname(uap->fname, UIO_USERSPACE,
	    FOLLOW, NULLVPP, &vp)) {
		if (!eok)
			crfree(tmpcr);
		return (error);
	}

	if (mode)
		error = VOP_ACCESS(vp, mode, 0, tmpcr);

	if (!eok)
		crfree(tmpcr);
	VN_RELE(vp);
	return (error);
}

/*
 * Get file attribute information through a file name or a file descriptor.
 */
struct statarg {
	char *fname;
	struct stat *sb;
};

static int	cstat(vnode_t *, struct stat *, struct cred *);

/* ARGSUSED */
int
stat(uap, rvp)
	register struct statarg *uap;
	rval_t *rvp;
{
	vnode_t *vp;
	register int error;

	if (error = lookupname(uap->fname, UIO_USERSPACE,
	    FOLLOW, NULLVPP, &vp))
		return (error);

	error = cstat(vp, uap->sb, CRED());
	VN_RELE(vp);
	return (error);
}

/* ARGSUSED */
int
lstat(uap, rvp)
	register struct statarg *uap;
	rval_t *rvp;
{
	vnode_t *vp;
	register int error;

	if (error = lookupname(uap->fname, UIO_USERSPACE,
	    NO_FOLLOW, NULLVPP, &vp))
		return (error);
	error = cstat(vp, uap->sb, CRED());
	VN_RELE(vp);
	return (error);
}

struct fstatarg {
	int	fdes;
	struct stat *sb;
};

/* ARGSUSED */
int
fstat(uap, rvp)
	register struct fstatarg *uap;
	rval_t *rvp;
{
	file_t *fp;
	register int error;

	if (error = getf(uap->fdes, &fp))
		return (error);
#ifdef C2_AUDIT
	if (fp->f_flag & FREVOKED) {
		releasef(fp);
		return (EBADF);
	}
#endif /* C2_AUDIT */

	error = cstat(fp->f_vnode, uap->sb, fp->f_cred);

	releasef(fp);
	return (error);
}

/*
 * Common code for stat(), lstat(), and fstat().
 * Was: xcstat, Common code for xstat(), lxstat(), and fxstat().
 */
static int
cstat(vp, ubp, cr)
	register vnode_t *vp;
	struct stat *ubp;
	struct cred *cr;
{
	struct stat sb;
	struct vattr vattr;
	register int error;
	register struct vfssw *vswp;

	vattr.va_mask = AT_STAT | AT_NBLOCKS | AT_BLKSIZE | AT_SIZE;
	if (error = VOP_GETATTR(vp, &vattr, 0, cr))
		return (error);

	struct_zero((caddr_t)&sb, sizeof (sb));

	sb.st_mode = VTTOIF(vattr.va_type) | vattr.va_mode;
	sb.st_uid = vattr.va_uid;
	sb.st_gid = vattr.va_gid;
	sb.st_dev = vattr.va_fsid;
	sb.st_ino = vattr.va_nodeid;
	sb.st_nlink = vattr.va_nlink;
	sb.st_size = vattr.va_size;
	sb.st_atime = vattr.va_atime;
	sb.st_mtime = vattr.va_mtime;
	sb.st_ctime = vattr.va_ctime;
	sb.st_rdev = vattr.va_rdev;
	sb.st_blksize = vattr.va_blksize;
	sb.st_blocks = vattr.va_nblocks;
	if (vp->v_vfsp) {
		vswp = &vfssw[vp->v_vfsp->vfs_fstype];
		if (vswp->vsw_name && *vswp->vsw_name)
			strcpy(sb.st_fstype, vswp->vsw_name);

	}
	if (copyout((caddr_t)&sb, (caddr_t)ubp, sizeof (sb)))
		error = EFAULT;
	return (error);
}

static int	cpathconf(vnode_t *, int, rval_t *, struct cred *);

/* fpathconf/pathconf interfaces */

struct fpathconfa {
	int	fdes;
	int	name;
};

/* ARGSUSED */
int
fpathconf(uap, rvp)
	register struct fpathconfa *uap;
	rval_t *rvp;
{
	file_t *fp;
	register int error;

	if (error = getf(uap->fdes, &fp))
		return (error);
#ifdef C2_AUDIT
	if (fp->f_flag & FREVOKED) {
		releasef(fp);
		return (EBADF);
	}
#endif /* C2_AUDIT */
	error = cpathconf(fp->f_vnode, uap->name, rvp, fp->f_cred);
	releasef(fp);
	return (error);
}

struct pathconfa {
	char	*fname;
	int	name;
};

/* ARGSUSED */
int
pathconf(uap, rvp)
	register struct pathconfa *uap;
	rval_t *rvp;
{
	vnode_t *vp;
	register int error;

	if (error = lookupname(uap->fname, UIO_USERSPACE,
	    FOLLOW, NULLVPP, &vp))
		return (error);
	error = cpathconf(vp, uap->name, rvp, CRED());
	VN_RELE(vp);
	return (error);
}
/*
 * Common code for pathconf(), fpathconf() system calls
 */
static int
cpathconf(vp, cmd, rvp, cr)
	register vnode_t *vp;
	int cmd;
	rval_t *rvp;
	struct cred *cr;
{
	register int error;
	u_long val;

	if ((error = VOP_PATHCONF(vp, cmd, &val, cr)) == 0)
		rvp->r_val1 = val;
	return (error);
}

/*
 * Read the contents of a symbolic link.
 */
struct readlinka {
	char	*name;
	char	*buf;
	int	count;
};

int
readlink(uap, rvp)
	register struct readlinka *uap;
	rval_t *rvp;
{
	vnode_t *vp;
	struct iovec aiov;
	struct uio auio;
	int error;

	if (error = lookupname(uap->name, UIO_USERSPACE,
	    NO_FOLLOW, NULLVPP, &vp))
		return (error);

	if (vp->v_type != VLNK) {
		error = EINVAL;
		goto out;
	}
	aiov.iov_base = uap->buf;
	aiov.iov_len = uap->count;
	auio.uio_iov = &aiov;
	auio.uio_iovcnt = 1;
	auio.uio_loffset = 0;
	auio.uio_segflg = UIO_USERSPACE;
	auio.uio_resid = uap->count;
	error = VOP_READLINK(vp, &auio, CRED());
out:
	VN_RELE(vp);
	rvp->r_val1 = uap->count - auio.uio_resid;
	return (error);
}

int	namesetattr(char *, enum symfollow, vattr_t *, int);
int	fdsetattr(int, vattr_t *);

/*
 * Change mode of file given path name.
 */
struct chmoda {
	char	*fname;
	int	fmode;
};

/* ARGSUSED */
int
chmod(uap, rvp)
	register struct chmoda *uap;
	rval_t *rvp;
{
	struct vattr vattr;

	vattr.va_mode = uap->fmode & MODEMASK;
	vattr.va_mask = AT_MODE;
	return (namesetattr(uap->fname, FOLLOW, &vattr, 0));
}

/*
 * Change mode of file given file descriptor.
 */
struct fchmoda {
	int	fd;
	int	fmode;
};

/* ARGSUSED */
int
fchmod(uap, rvp)
	register struct fchmoda *uap;
	rval_t *rvp;
{
	struct vattr vattr;

	vattr.va_mode = uap->fmode & MODEMASK;
	vattr.va_mask = AT_MODE;
	return (fdsetattr(uap->fd, &vattr));
}

/*
 * Change ownership of file given file name.
 */
struct chowna {
	char	*fname;
	int	uid;
	int	gid;
};

/* ARGSUSED */
int
chown(uap, rvp)
	register struct chowna *uap;
	rval_t *rvp;
{
	struct vattr vattr;

	if (uap->uid < (uid_t)-1 || uap->uid > MAXUID ||
	    uap->gid < (gid_t)-1 || uap->gid > MAXUID)
		return (EINVAL);
	vattr.va_uid = uap->uid;
	vattr.va_gid = uap->gid;
	vattr.va_mask = 0;
	if (vattr.va_uid != (uid_t)-1)
		vattr.va_mask |= AT_UID;
	if (vattr.va_gid != (gid_t)-1)
		vattr.va_mask |= AT_GID;
	return (namesetattr(uap->fname, FOLLOW, &vattr, 0));
}

/* ARGSUSED */
int
lchown(uap, rvp)
	register struct chowna *uap;
	rval_t *rvp;
{
	struct vattr vattr;

	if (uap->uid < (uid_t)-1 || uap->uid > MAXUID ||
	    uap->gid < (gid_t)-1 || uap->gid > MAXUID)
		return (EINVAL);
	vattr.va_uid = uap->uid;
	vattr.va_gid = uap->gid;
	vattr.va_mask = 0;
	if (vattr.va_uid != (uid_t)-1)
		vattr.va_mask |= AT_UID;
	if (vattr.va_gid != (gid_t)-1)
		vattr.va_mask |= AT_GID;
	return (namesetattr(uap->fname, NO_FOLLOW, &vattr, 0));
}

/*
 * Change ownership of file given file descriptor.
 */
struct fchowna {
	int	fd;
	int	uid;
	int	gid;
};

/* ARGSUSED */
int
fchown(uap, rvp)
	register struct fchowna *uap;
	rval_t *rvp;
{
	struct vattr vattr;

	if (uap->uid < (uid_t)-1 || uap->uid > MAXUID ||
	    uap->gid < (gid_t)-1 || uap->gid > MAXUID)
		return (EINVAL);
	vattr.va_uid = uap->uid;
	vattr.va_gid = uap->gid;
	vattr.va_mask = 0;
	if (vattr.va_uid != (uid_t)-1)
		vattr.va_mask |= AT_UID;
	if (vattr.va_gid != (gid_t)-1)
		vattr.va_mask |= AT_GID;
	return (fdsetattr(uap->fd, &vattr));
}

/* #ifdef MERGE */
/*
 * Change file size.
 */
struct chsizea {
	int fdes;
	int size;
};

/* ARGSUSED */
chsize(uap, rvp)
	register struct chsizea *uap;
	rval_t *rvp;
{
	register vnode_t *vp;
	int error;
	file_t *fp;
	struct flock bf;
	int flag;
	offset_t offset;

	if (uap->size < 0L || uap->size > u.u_rlimit[RLIMIT_FSIZE].rlim_cur) {
		tsignal(curthread, SIGXFSZ);
		return (EFBIG);
	}
	if (error = getf(uap->fdes, &fp))
		return (error);
#ifdef C2_AUDIT
	if (fp->f_flag & FREVOKED) {
		releasef(fp);
		return (EBADF);
	}
#endif /* C2_AUDIT */
	flag = fp->f_flag;
	if ((flag & FWRITE) == 0) {
		releasef(fp);
		return (EBADF);
	}
	vp = fp->f_vnode;
	if (vp->v_type != VREG) {
		releasef(fp);
		return (EINVAL);	/* could have better error */
	}
	bf.l_whence = 0;
	bf.l_start = uap->size;
	bf.l_type = F_WRLCK;
	bf.l_len = 0;
	offset = fp->f_offset;
	error = VOP_SPACE(vp, F_FREESP, &bf, flag, offset,
	    fp->f_cred);
	releasef(fp);
	return (error);
}

/*
 * Read check.
 */
struct rdchka {
	int fdes;
};

/* ARGSUSED */
rdchk(uap, rvp)
	register struct rdchka *uap;
	rval_t *rvp;
{
	register vnode_t *vp;
	file_t *fp;
	vattr_t vattr;
	register int error;
	int flag;

	if (error = getf(uap->fdes, &fp))
		return (error);
	flag = fp->f_flag;
	if ((flag & FREAD) == 0) {
		releasef(fp);
		return (EBADF);
	}
	vp = fp->f_vnode;
	if (vp->v_type == VCHR)
		error = spec_rdchk(vp, fp->f_cred, &rvp->r_val1);
	else if (vp->v_type == VFIFO) {
		vattr.va_mask = AT_SIZE;
		if (error = VOP_GETATTR(vp, &vattr, 0, fp->f_cred)) {
			releasef(fp);
			return (error);
		}
		if (vattr.va_size > 0 || fifo_rdchk(vp) <= 0 ||
		    fp->f_flag & (FNDELAY|FNONBLOCK))
			rvp->r_val1 = 1;
		else
			rvp->r_val1 = 0;
	} else
		rvp->r_val1 = 1;

	releasef(fp);
	return (error);
}

/*
 * XENIX locking() system call.  Locking() is a system call subtype called
 * through the cxenix sysent entry.
 *
 * The following is a summary of how locking() calls map onto fcntl():
 *
 *	locking() 	new fcntl()	acts like fcntl()	with flock
 *	'mode'		'cmd'			'cmd'		'l_type'
 *	---------	-----------	-----------------	-------------
 *
 *	LK_UNLCK	F_LK_UNLCK	F_SETLK			F_UNLCK
 *	LK_LOCK		F_LK_LOCK	F_SETLKW		F_WRLCK
 *	LK_NBLCK	F_LK_NBLCK	F_SETLK			F_WRLCK
 *	LK_RLCK		F_LK_RLCK	F_SETLKW		F_RDLCK
 *	LK_NBRLCK	F_LK_NBRLCK	F_SETLW			F_RDLCK
 *
 */
struct lockinga {
	int  fdes;
	int  mode;
	long size;
};

/* ARGSUSED */
int
locking(uap, rvp)
	struct lockinga *uap;
	rval_t *rvp;
{
	file_t *fp;
	struct flock bf;
	register int error, cmd;
	int flag;
	offset_t offset;

	if (error = getf(uap->fdes, &fp))
		return (error);
#ifdef C2_AUDIT
	if (fp->f_flag & FREVOKED) {
		releasef(fp);
		return (EBADF);
	}
#endif /* C2_AUDIT */

	/*
	 * Map the locking() mode onto the fcntl() cmd.
	 */
	switch (uap->mode) {
	case LK_UNLCK:
		cmd = F_SETLK;
		bf.l_type = F_UNLCK;
		break;
	case LK_LOCK:
		cmd = F_SETLKW;
		bf.l_type = F_WRLCK;
		break;
	case LK_NBLCK:
		cmd = F_SETLK;
		bf.l_type = F_WRLCK;
		break;
	case LK_RLCK:
		cmd = F_SETLKW;
		bf.l_type = F_RDLCK;
		break;
	case LK_NBRLCK:
		cmd = F_SETLK;
		bf.l_type = F_RDLCK;
		break;
	default:
		releasef(fp);
		return (EINVAL);
	}

	bf.l_whence = 1;
	if (uap->size < 0) {
		bf.l_start = uap->size;
		bf.l_len = -(uap->size);
	} else {
		bf.l_start = 0L;
		bf.l_len = uap->size;
	}

	flag = fp->f_flag;
	offset = fp->f_offset;
	error = VOP_FRLOCK(fp->f_vnode, cmd, &bf, flag,
	    offset, fp->f_cred);

	if (error == 0 && uap->mode != LK_UNLCK) {
		struct vnode *vp = fp->f_vnode;

		mutex_enter(&vp->v_lock);
		vp->v_flag |= VXLOCKED;
		mutex_exit(&vp->v_lock);
	}

	releasef(fp);
	return (error);
}
/* #endif MERGE */

/*
 * Set access/modify times on named file.
 */
struct utimea {
	char	*fname;
	time_t	*tptr;
};

/* ARGSUSED */
int
utime(uap, rvp)
	register struct utimea *uap;
	rval_t *rvp;
{
	time_t tv[2];
	struct vattr vattr;
	int flags = 0;

	if (uap->tptr != NULL) {
		if (copyin((caddr_t)uap->tptr, (caddr_t)tv, sizeof (tv)))
			return (EFAULT);
		flags |= ATTR_UTIME;
	} else {
		tv[0] = hrestime.tv_sec;
		tv[1] = hrestime.tv_sec;
	}
	vattr.va_atime.tv_sec = tv[0];
	vattr.va_atime.tv_nsec = 0;
	vattr.va_mtime.tv_sec = tv[1];
	vattr.va_mtime.tv_nsec = 0;
	vattr.va_mask = AT_ATIME|AT_MTIME;
	return (namesetattr(uap->fname, FOLLOW, &vattr, flags));
}

/*
 *	++++++++++++++++++++++++
 *	++  SunOS4.1 Buyback  ++
 *	++++++++++++++++++++++++
 * Set access/modify time on named file, with hi res timer
 */

/* ARGSUSED */
int
utimes(uap, rvp)
	register struct utimea *uap;
	rval_t *rvp;
{
	struct timeval tv[2];
	struct vattr vattr;
	int flags = 0;

	if (uap->tptr != NULL) {
		if (copyin((caddr_t)uap->tptr, (caddr_t)tv, sizeof (tv)))
			return (EFAULT);
		if (tv[0].tv_usec < 0 || tv[0].tv_usec >= 1000000 ||
		    tv[1].tv_usec < 0 || tv[1].tv_usec >= 1000000)
			return (EINVAL);
		/*
		 * SVr4's vattr.va_atime is timestruct_t
		 * SunOS4.x uses timeval
		 */
		vattr.va_atime.tv_sec = tv[0].tv_sec;
		vattr.va_atime.tv_nsec = tv[0].tv_usec*1000;
		vattr.va_mtime.tv_sec = tv[1].tv_sec;
		vattr.va_mtime.tv_nsec = tv[1].tv_usec*1000;
		flags |= ATTR_UTIME;
	} else {
		vattr.va_atime = hrestime;
		vattr.va_mtime = hrestime;
	}
	vattr.va_mask = AT_ATIME | AT_MTIME;
	return (namesetattr(uap->fname, FOLLOW, &vattr, flags));
}

/*
 * Common routine for modifying attributes of named files.
 */
int
namesetattr(fnamep, followlink, vap, flags)
	char *fnamep;
	enum symfollow followlink;
	struct vattr *vap;
	int flags;
{
	vnode_t *vp;
	register int error;

	if (error = lookupname(fnamep, UIO_USERSPACE, followlink,
	    NULLVPP, &vp))
		return (error);
	if (vp->v_vfsp->vfs_flag & VFS_RDONLY)
		error = EROFS;
	else
		error = VOP_SETATTR(vp, vap, flags, CRED());
	VN_RELE(vp);
	return (error);
}

/*
 * Common routine for modifying attributes of files referenced
 * by descriptor.
 */
int
fdsetattr(fd, vap)
	int fd;
	struct vattr *vap;
{
	file_t *fp;
	register vnode_t *vp;
	register int error;

	if ((error = getf(fd, &fp)) == 0) {
#ifdef C2_AUDIT
		if (fp->f_flag & FREVOKED) {
			releasef(fp);
			return (EBADF);
		}
#endif /* C2_AUDIT */
		vp = fp->f_vnode;
		if (vp->v_vfsp->vfs_flag & VFS_RDONLY) {
			releasef(fp);
			return (EROFS);
		}
		error = VOP_SETATTR(vp, vap, 0, CRED());
		releasef(fp);
	}
	return (error);
}

/*
 * Flush output pending for file.
 */
struct fsynca {
	int fd;
};

/* ARGSUSED */
int
fsync(uap, rvp)
	struct fsynca *uap;
	rval_t *rvp;
{
	file_t *fp;
	register int error;

	if ((error = getf(uap->fd, &fp)) == 0) {
#ifdef C2_AUDIT
		if (fp->f_flag & FREVOKED) {
			releasef(fp);
			return (EBADF);
		}
#endif /* C2_AUDIT */
		error = VOP_FSYNC(fp->f_vnode, fp->f_cred);
		releasef(fp);
	}
	return (error);
}

/*
 * File control.
 */

struct fcntla {
	int fdes;
	int cmd;
	int arg;
};

int
fcntl(uap, rvp)
	register struct fcntla *uap;
	rval_t *rvp;
{
	file_t *fp;
	register int i, error;
	vnode_t *vp;
	offset_t offset;
	int flag, fd;
	struct flock bf;
	struct o_flock obf;
	char flags;

	if (error = getf(uap->fdes, &fp))
		return (error);
#ifdef C2_AUDIT
	if (fp->f_flag & FREVOKED) {
		releasef(fp);
		return (EBADF);
	}
#endif /* C2_AUDIT */
	vp = fp->f_vnode;
	flag = fp->f_flag;
	offset = fp->f_offset;

	switch (uap->cmd) {

	case F_DUPFD:
		if ((i = uap->arg) < 0 ||
		    i >= u.u_rlimit[RLIMIT_NOFILE].rlim_cur)
			error = EINVAL;
		else
			if ((error = ufalloc(i, &fd)) == 0) {
				setf(fd, fp);
				flags = getpof(fd);
				flags = flags & ~FCLOSEXEC;
				setpof(fd, flags);
				mutex_enter(&fp->f_tlock);
				fp->f_count++;
				mutex_exit(&fp->f_tlock);
				rvp->r_val1 = fd;
				break;
			}
		break;

	case F_GETFD:
		rvp->r_val1 = getpof(uap->fdes);
		break;

	case F_SETFD:
		(void) setpof(uap->fdes, (char)uap->arg);
		break;

	case F_GETFL:
		mutex_enter(&fp->f_tlock);
		rvp->r_val1 = fp->f_flag+FOPEN;
		mutex_exit(&fp->f_tlock);
		break;

	case F_SETFL:
		if ((uap->arg & (FNONBLOCK|FNDELAY)) == (FNONBLOCK|FNDELAY))
			uap->arg &= ~FNDELAY;
		if ((error = VOP_SETFL(vp, flag, uap->arg, fp->f_cred)) == 0) {
			uap->arg &= FMASK;
			mutex_enter(&fp->f_tlock);
			fp->f_flag &= (FREAD|FWRITE);
			fp->f_flag |= (uap->arg-FOPEN) & ~(FREAD|FWRITE);
			mutex_exit(&fp->f_tlock);
		}
		break;

	case F_GETLK:
	case F_O_GETLK:
	case F_SETLK:
	case F_SETLKW:
		/*
		 * Copy in input fields only.
		 */
		if (copyin((caddr_t)uap->arg, (caddr_t)&bf, sizeof (obf))) {
			error = EFAULT;
			break;
		}
		if (error =
		    VOP_FRLOCK(vp, uap->cmd, &bf, flag, offset, fp->f_cred)) {
			break;
		}

		/*
		 * If command is GETLK and no lock is found, only
		 * the type field is changed.
		 */
		if ((uap->cmd == F_O_GETLK || uap->cmd == F_GETLK) &&
		    bf.l_type == F_UNLCK) {
			if (copyout((caddr_t)&bf.l_type,
			    (caddr_t)&((struct flock *)uap->arg)->l_type,
			    sizeof (bf.l_type)))
				error = EFAULT;
			break;
		}

		if (uap->cmd == F_O_GETLK) {
			/*
			 * Return an SVR3 flock structure to the user.
			 */
			obf.l_type = bf.l_type;
			obf.l_whence = bf.l_whence;
			obf.l_start = bf.l_start;
			obf.l_len = bf.l_len;
			if (bf.l_sysid > SHRT_MAX || bf.l_pid > SHRT_MAX) {
				/*
				 * One or both values for the above fields
				 * is too large to store in an SVR3 flock
				 * structure.
				 */
				error = EOVERFLOW;
				break;
			}
			obf.l_sysid = (short) bf.l_sysid;
			obf.l_pid = (o_pid_t) bf.l_pid;
			if (copyout((caddr_t)&obf, (caddr_t)uap->arg,
			    sizeof (obf)))
				error = EFAULT;
		} else if (uap->cmd == F_GETLK) {
			/*
			 * Copy out SVR4 flock.
			 */
			int i;

			for (i = 0; i < 4; i++)
				bf.pad[i] = 0;
			if (copyout((caddr_t)&bf, (caddr_t)uap->arg,
			    sizeof (bf)))
				error = EFAULT;
		}
		break;

	case F_RGETLK:
	case F_RSETLK:
	case F_RSETLKW:
		/*
		 * EFT only interface, applications cannot use
		 * this interface when _STYPES is defined.
		 * This interface supports an expanded
		 * flock struct--see fcntl.h.
		 */
		if (copyin((caddr_t)uap->arg, (caddr_t)&bf, sizeof (bf))) {
			error = EFAULT;
			break;
		}

		if (error =
		    VOP_FRLOCK(vp, uap->cmd, &bf, flag, offset, fp->f_cred)) {
			break;
		}

		if (copyout((caddr_t)&bf, (caddr_t)uap->arg, sizeof (bf)))
			error = EFAULT;
		break;

	case F_CHKFL:
		/*
		 * This is for internal use only, to allow the vnode layer
		 * to validate a flags setting before applying it.  User
		 * programs can't issue it.
		 */
		error = EINVAL;
		break;

	case F_ALLOCSP:
	case F_FREESP:
		if ((flag & FWRITE) == 0)
			error = EBADF;
		else if (vp->v_type != VREG)
			error = EINVAL;
		/*
		 * For compatibility we overlay an SVR3 flock on an SVR4
		 * flock.  This works because the input field offsets
		 * in "struct flock" were preserved.
		 */
		else if (copyin((caddr_t)uap->arg, (caddr_t)&bf, sizeof (obf)))
			error = EFAULT;
		else
			error = VOP_SPACE(vp, uap->cmd, &bf, flag, offset,
			    fp->f_cred);
		break;

#ifdef C2_AUDIT
	case F_REVOKE:
		error = audit_c2_revoke(uap, rvp);
		break;
#endif /* C2_AUDIT */

	default:
		error = EINVAL;
		break;
	}

	releasef(fp);
	return (error);
}

/*
 * Duplicate a file descriptor.
 */
struct dupa {
	int	fdes;
};

int
dup(uap, rvp)
	register struct dupa *uap;
	rval_t *rvp;
{
	file_t *fp;
	register int error;
	int fd;

	if (error = getf(uap->fdes, &fp))
		return (error);
	if (error = ufalloc(0, &fd)) {
		releasef(fp);
		return (error);
	}
	setf(fd, fp);
	mutex_enter(&fp->f_tlock);
	fp->f_count++;
	mutex_exit(&fp->f_tlock);
	releasef(fp);
	rvp->r_val1 = fd;
	return (0);
}

/*
 * I/O control.
 */
struct ioctla {
	int fdes;
	int cmd;
	int arg;
};

int
ioctl(uap, rvp)
	register struct ioctla *uap;
	rval_t *rvp;
{
	file_t *fp;
	register int error;
	register vnode_t *vp;
	struct vattr vattr;
	offset_t offset;
	int flag;

	if (error = getf(uap->fdes, &fp))
		return (error);
#ifdef C2_AUDIT
	ASSERT(fp->f_count >= 1);
	if (fp->f_flag & FREVOKED) {
		releasef(fp);
		return (EBADF);
	}
#endif /* C2_AUDIT */
	vp = fp->f_vnode;

	if (vp->v_type == VREG || vp->v_type == VDIR) {
		/*
		 * Handle these two ioctls for regular files and
		 * directories.  All others will usually be failed
		 * with ENOTTY by the VFS-dependent code.  System V
		 * always failed all ioctls on regular files, but SunOS
		 * supported these.
		 */
		switch (uap->cmd) {
		case FIONREAD:
			if (error = VOP_GETATTR(vp, &vattr, 0, fp->f_cred)) {
				releasef(fp);
				return (error);
			}
			offset = vattr.va_size - fp->f_offset;
			if (copyout((caddr_t)&offset, (caddr_t)uap->arg,
			    sizeof (int))) {
				releasef(fp);
				return (EFAULT);
			}
			releasef(fp);
			return (0);

		case FIONBIO:
			if (copyin((caddr_t)uap->arg, (caddr_t)&flag,
			    sizeof (int))) {
				releasef(fp);
				return (EFAULT);
			}
			mutex_enter(&fp->f_tlock);
			if (flag)
				fp->f_flag |= FNDELAY;
			else
				fp->f_flag &= ~FNDELAY;
			mutex_exit(&fp->f_tlock);
			releasef(fp);
			return (0);

		default:
			break;
		}
	}
	flag = fp->f_flag;
	error = VOP_IOCTL(fp->f_vnode, uap->cmd, uap->arg,
	    flag, fp->f_cred, &rvp->r_val1);
	if (error == 0) {
		switch (uap->cmd) {
		case FIONBIO:
			if (copyin((caddr_t)uap->arg, (caddr_t)&flag,
			    sizeof (int))) {
				releasef(fp);
				return (EFAULT);		/* XXX */
			}
			mutex_enter(&fp->f_tlock);
			if (flag)
				fp->f_flag |= FNDELAY;
			else
				fp->f_flag &= ~FNDELAY;
			mutex_exit(&fp->f_tlock);
			break;

		default:
			break;
	    }
	}
	releasef(fp);
	return (error);
}

/*
 * Compatibility service routine for folks with character drivers that
 * (a) use BSD-style ioctls and (b) want us to do all the
 * copyin/copyout stuff for them.
 */
static struct bsd_compat_ioctltab *
bsd_compat_ioctltab_lookup(cmd, xxioctl_tab)
	int cmd;
	struct bsd_compat_ioctltab *xxioctl_tab;
{
	struct bsd_compat_ioctltab *p;

	if (xxioctl_tab == NULL)
		return (NULL);

	for (p = xxioctl_tab;
	    p->cmd != 0 || p->flag != 0 || p->size != 0; p++) {
		if (p->cmd == cmd)
			return (p);
	}

	/* Didn't find it */
	return (NULL);
}

int
bsd_compat_ioctl(dev, cmd, arg, mode, cr, rvalp, xxioctl, xxioctl_tab)
	dev_t dev;
	int cmd;
	int arg;
	int mode;
	struct cred *cr;
	int *rvalp;
	int (*xxioctl)();
	struct bsd_compat_ioctltab *xxioctl_tab;
{
	register u_int size;
	int data[howmany(IOCPARM_MASK/2, sizeof (int))];
	register caddr_t iocparm;
	register int error = 0;
	struct bsd_compat_ioctltab *p;
	int com;
	label_t	saveq;

	saveq = ttolwp(curthread)->lwp_qsav; /* In case we goto done: */

	if ((p = bsd_compat_ioctltab_lookup(cmd, xxioctl_tab)) != NULL) {
		size = p->size;
		com = p->flag;
	} else {
		/*
		 * Interpret high order word to find
		 * amount of data to be copied to/from the
		 * user's address space.
		 */
		size = (cmd >> 16) && IOCPARM_MASK;
		com = cmd & (IOC_INOUT|IOC_VOID);
	}

	if (size <= sizeof (data))
		/*
		 * If size is less than IOCPARM_MASK/2, use data[]
		 * to avoid overheads from kmem_alloc and kmem_free.
		 */
		iocparm = (caddr_t)data;
	else {
		/*
		 * Note that with the use of ioctl_tab, size is not
		 * limited by IOCPARM_MASK, so we eliminate the SunOS
		 * 4.x check of
		 *	if (size <= IOCPARM_MASK)
		 *
		 * Get space from kmem_alloc if parameter size is more
		 * than IOCPARM_MASK / 2 to avoid kernel stack overflow.
		 */
		iocparm = kmem_alloc(size, KM_SLEEP);
	}
	if (com&IOC_IN) {
		if (size == sizeof (int) && arg == NULL)
			*(int *)iocparm = 0;
		else if (size != 0) {
			if (copyin((caddr_t)arg, iocparm, size) != 0)
				error = EFAULT;
			if (error)
				goto done;
		} else
			*(caddr_t *)iocparm = (caddr_t)arg;
	} else if ((com&IOC_OUT) && size)
		/*
		 * Zero the buffer on the stack so the user
		 * always gets back something deterministic.
		 */
		bzero(iocparm, size);
	else if (com&IOC_VOID)
		*(caddr_t *)iocparm = (caddr_t)arg;

	/*
	 * Do a setjmp to catch signals in MT-unsafe drivers.
	 */
	if (setjmp(&ttolwp(curthread)->lwp_qsav)) {
		error = EINTR;
		goto done;
	} else
		error = (*xxioctl)(dev, cmd, arg, mode, cr, rvalp);
	/*
	 * Copy any data to user, size was
	 * already set and checked above.
	 */
	if (error == 0) {
		if ((com&IOC_OUT) && size)
			if (copyout(iocparm, (caddr_t)arg, size) != 0)
				error = EFAULT;
	}
done:
	if (iocparm != (caddr_t)data)
		kmem_free(iocparm, size);

	ttolwp(curthread)->lwp_qsav = saveq;
	return (error);
}

/*
 * Old stty and gtty.  (Still.)
 */
struct sgttya {
	int	fdes;
	int	arg;
};

int
stty(uap, rvp)
	register struct sgttya *uap;
	rval_t *rvp;
{
	struct ioctla na;

	na.fdes = uap->fdes;
	na.cmd = TIOCSETP;
	na.arg = uap->arg;
	return (ioctl(&na, rvp));
}

int
gtty(uap, rvp)
	register struct sgttya *uap;
	rval_t *rvp;
{
	struct ioctla na;

	na.fdes = uap->fdes;
	na.cmd = TIOCGETP;
	na.arg = uap->arg;
	return (ioctl(&na, rvp));
}

/*
 * Special version of getf() for single-threaded procs doing a poll().
 * This a temporary performance hack, not a permanent solution.
 * This should go away once we have the new, improved getf() routine in Mars.
 */

static int
single_thread_getf(int fd, struct file **fpp)
{
	register struct ufchunk *ufp;
	register struct file *fp;
	register struct user *up;

	if (fd < 0)
		return (EBADF);

	up = PTOU(curproc);
	/*
	 * Most commonly fd will be small -- optimize this case.  Note
	 * that code elsewhere must guarantee (up->u_nofiles >= NFPCHUNK).
	 */
	if (fd < NFPCHUNK) {
		if ((fp = up->u_flist.uf_ofile[fd]) == NULLFP)
			return (EBADF);
		*fpp = fp;
		return (0);
	}

	if (fd >= up->u_nofiles)
		return (EBADF);

	ufp = &up->u_flist;
	do  {
		fd -= NFPCHUNK;
		ufp = ufp->uf_next;
	} while (fd >= NFPCHUNK);

	if ((fp = ufp->uf_ofile[fd]) == NULLFP)
		return (EBADF);

	*fpp = fp;
	return (0);
}

/*
 * Poll file descriptors for interesting events.
 */
kcondvar_t pollwait_cv;

struct polla {
	struct pollfd *fdp;
	unsigned long nfds;
	long	timo;
};

int
poll(uap, rvp)
	register struct polla *uap;
	rval_t *rvp;
{
	register int i;
	register fdcnt = 0;
	struct pollfd *pollp = NULL;
	struct pollfd parray[NFPCHUNK];
	time_t t;
	int nfds;
	int rem;
	int id;
	int psize;
	int dsize;
	file_t *fp;
	struct pollhead *php;
	struct pollhead *savehp = NULL;
	struct polldat *darray;
	struct polldat *curdat;
	int error = 0;
	int ibmt, getf_error;
	proc_t *p = ttoproc(curthread);
	extern time_t lbolt;

	nfds = uap->nfds;
	if (nfds < 0 || nfds > u.u_nofiles)
		return (EINVAL);
	t = lbolt;

	ibmt = (p->p_lwptotal > 1);		/* am I multi-threaded? */

	/*
	 * Allocate space for the pollfd array and space for the
	 * polldat structures used by polladd().  Then copy in
	 * the pollfd array from user space.
	 *
	 * NOTE:  The optimization that we apply to pollfds (allocating
	 * a small number of pollfds on the stack to avoid a kmem_alloc)
	 * cannot be applied to the polldats.  When one of the polled events
	 * finally occurs, the thread doing the pollwakeup ("pollee") grabs
	 * poll_lock and updates the poller's polldat info.  If the poller's
	 * stack is swapped out at the time, the pollee will take a page fault
	 * while holding poll_lock, which can lead to deadlock.
	 *
	 * In the future, we should look at sticking a couple of polldats
	 * in the thread structure, or keeping a cache.
	 */
	if (nfds != 0) {
		psize = nfds * sizeof (struct pollfd);
		dsize = nfds * sizeof (struct polldat);
		if ((darray = kmem_alloc(dsize, KM_NOSLEEP)) == NULL)
			return (EAGAIN);
		if (nfds <= NFPCHUNK)
			pollp = parray;
		else if ((pollp = kmem_alloc(psize, KM_NOSLEEP)) == NULL) {
			kmem_free((caddr_t)darray, dsize);
			return (EAGAIN);
		}
		if (copyin((caddr_t)uap->fdp, (caddr_t)pollp, psize)) {
			error = EFAULT;
			goto pollout1;
		}

		/*
		 * Chain the polldat array together.
		 */
		if (nfds > 1) {
			darray[nfds - 1].pd_chain = darray;
			darray[nfds - 1].pd_headp = NULL;
			for (i = 0; i < nfds - 1; i++) {
				darray[i].pd_chain = &darray[i+1];
				darray[i].pd_headp = NULL;
			}
		} else {
			darray[0].pd_chain = darray;
			darray[0].pd_headp = NULL;
		}
		curdat = darray;
	}

	/*
	 * Retry scan of fds until an event is found or until the
	 * timeout is reached.
	 */
	mutex_enter(&poll_lock);
retry:

	/*
	 * Polling the fds is a relatively long process.  Set up the
	 * T_INPOLL flag so that we can see if something happened
	 * to an fd after we checked it but before we go to sleep.
	 */
	curthread->t_pollflag = T_INPOLL;
	if (savehp) {			/* clean up from last iteration */
		polldel(savehp, --curdat);
		savehp = NULL;
	}
	curdat = darray;
	php = NULL;
	for (i = 0; i < nfds; i++) {
		if (pollp[i].fd < 0)
			pollp[i].revents = 0;
		else {
			getf_error = ibmt ? getf(pollp[i].fd, &fp) :
				single_thread_getf(pollp[i].fd, &fp);
			if (getf_error)
				pollp[i].revents = POLLNVAL;
			else {
#ifdef C2_AUDIT
				if (fp->f_flag & FREVOKED) {
					if (ibmt)
						releasef(fp);
					error = EBADF;
					goto pollout;
				}
#endif /* C2_AUDIT */
				php = NULL;
				error = VOP_POLL(fp->f_vnode, pollp[i].events,
				    fdcnt, &pollp[i].revents, &php);
				if (ibmt)
					releasef(fp);
				if (error)
					goto pollout;
			}
		}
		if (pollp[i].revents)
			fdcnt++;
		else if (fdcnt == 0 && php) {
			polladd(php, pollp[i].events, pollrun,
			    (long)curthread, curdat++);
			savehp = php;
		}
	}
	if (fdcnt)
		goto pollout;

	/*
	 * If you get here, the poll of fds was unsuccessful.
	 * First make sure your timeout hasn't been reached.
	 * If not then sleep and wait until some fd becomes
	 * readable, writeable, or gets an exception.
	 */
	rem = uap->timo < 0 ? 1 : uap->timo - ((lbolt - t)*1000)/HZ;
	if (rem <= 0)
		goto pollout;


	/*
	 * If anything has happened on an fd since it was checked, it will
	 * have turned off T_INPOLL.  Check this and rescan if so.
	 */
	if (!(curthread->t_pollflag & T_INPOLL)) {
		goto retry;
	}
	curthread->t_pollflag &= ~T_INPOLL;

	if (uap->timo > 0) {
		/*
		 * Turn rem into milliseconds and round up.
		 */
		rem = ((rem/1000) * HZ) + ((((rem%1000) * HZ) + 999) / 1000);
		curthread->t_pollflag |= T_POLLTIME;
		id = timeout((void(*)())polltime, (caddr_t)curthread, rem);
	}

	/*
	 * The sleep will usually be awakened either by this poll's timeout
	 * (which will have cleared T_POLLTIME), or by the pollwakeup function
	 * called from either the VFS, the driver, or the stream head.
	 */
	if (!cv_wait_sig(&pollwait_cv, &poll_lock)) {
		curthread->t_pollflag = 0;
		if (savehp)
			polldel(savehp, --curdat);
		mutex_exit(&poll_lock);
		if (uap->timo > 0)
			untimeout(id);
		error = EINTR;
		goto pollout1;
	}

	/*
	 * If T_POLLTIME is still set, you were awakened because an event
	 * occurred (data arrived, can write now, or exceptional condition).
	 * If so go back up and poll fds again. Otherwise, you've timed
	 * out so you will fall through and return.
	 */
	if (uap->timo > 0) {
		if (curthread->t_pollflag & T_POLLTIME) {
			mutex_exit(&poll_lock);
			untimeout(id);
			mutex_enter(&poll_lock);
			goto retry;
		}
	} else {
		goto retry;
	}

pollout:
	/*
	 * Poll cleanup code.
	 */
	curthread->t_pollflag = 0;
	if (savehp)
		polldel(savehp, --curdat);
	mutex_exit(&poll_lock);

pollout1:
	if (error == 0) {
		/*
		 * Copy out the events and return the fdcnt to the user.
		 */
		rvp->r_val1 = fdcnt;
		if (nfds != 0)
			if (copyout((caddr_t)pollp, (caddr_t)uap->fdp, psize))
				error = EFAULT;
	}
	if (nfds != 0) {
		kmem_free((caddr_t)darray, dsize);
		if (pollp != parray)
			kmem_free((caddr_t)pollp, psize);
	}
	return (error);
}

/*
 * This function is placed in the callout table to time out a process
 * waiting on poll.  If the poll completes, this function is removed
 * from the table.  Its argument is a flag to the caller indicating a
 * timeout occurred.
 */
void
polltime(t)
	register kthread_t *t;
{
	mutex_enter(&poll_lock);
	if (t->t_wchan == (caddr_t)&pollwait_cv && t->t_wchan0 == 0) {
		setrun(t);
		t->t_pollflag &= ~T_POLLTIME;
	}
	mutex_exit(&poll_lock);
}

/*
 * This function is called to inform a process that
 * an event being polled for has occurred.
 */
void
pollrun(t)
	register kthread_t *t;
{
	ASSERT(MUTEX_HELD(&poll_lock));

	if (t->t_wchan == (caddr_t)&pollwait_cv && t->t_wchan0 == 0) {
		setrun(t);
	}
	t->t_pollflag &= ~T_INPOLL;
}

int pollcoll = 0;	/* collision counter (temporary) */

/*
 * This function allocates a polldat structure, fills in the given
 * data, and places it on the given pollhead list.  This routine MUST
 * be called at splhi() to avoid races.
 */
void
polladd(php, events, fn, arg, pdp)
	register struct pollhead *php;
	int events;
	void (*fn)();
	long arg;
	register struct polldat *pdp;
{
	ASSERT(MUTEX_HELD(&poll_lock));
	pdp->pd_events = events;
	pdp->pd_fn = fn;
	pdp->pd_arg = arg;
	if (php->ph_list) {
		pdp->pd_next = php->ph_list;
		php->ph_list->pd_prev = pdp;
		if (php->ph_events & events)
			pollcoll++;
	} else {
		pdp->pd_next = NULL;
	}
	pdp->pd_prev = (struct polldat *)php;
	pdp->pd_headp = php;
	php->ph_list = pdp;
	php->ph_events |= events;
}

/*
 * This function frees all the polldat structures related by
 * the sibling chain pointer.  These were all the polldats
 * allocated as the result of one poll system call.  Because
 * of race conditions, pdp may not be on php's list.
 */
void
polldel(php, pdp)
	register struct pollhead *php;
	register struct polldat *pdp;
{
	register struct polldat *p;
	register struct polldat *startp;

	ASSERT(MUTEX_HELD(&poll_lock));
	for (p = php->ph_list; p; p = p->pd_next) {
		if (p == pdp) {
			startp = p;
			do {
				if (p->pd_headp != NULL) {
					if (p->pd_next)
						p->pd_next->pd_prev =
						    p->pd_prev;
					p->pd_prev->pd_next = p->pd_next;

					/*
					 * Recalculate the events on the list.
					 * The list is short - trust me.
					 * Note reuse of pdp here.
					 */
					p->pd_headp->ph_events = 0;
					for (pdp = p->pd_headp->ph_list;
					    pdp; pdp = pdp->pd_next)
						p->pd_headp->ph_events |=
						    pdp->pd_events;
					p->pd_next = NULL;
					p->pd_prev = NULL;
					p->pd_headp = NULL;
				}
				p = p->pd_chain;
			} while (p != startp);
			return;
		}
	}
}

/*
 * XXX - Transitional cruft: remove at end of idr-3.0
 */

struct xstatarg {
	int version;
	char *fname;
	struct stat *sb;
};

/* ARGSUSED */
int
xstat(uap, rvp)
	register struct xstatarg *uap;
	rval_t *rvp;
{
	return (stat((struct statarg *)((char *)uap +
	    sizeof (int)), rvp));
}

/* ARGSUSED */
int
lxstat(uap, rvp)
	register struct xstatarg *uap;
	rval_t *rvp;
{
	return (lstat((struct statarg *)((char *)uap + sizeof (int)), rvp));
}

struct xfstatarg {
	int	version;
	int	fdes;
	struct stat *sb;
};

/* ARGSUSED */
int
fxstat(uap, rvp)
	register struct xfstatarg *uap;
	rval_t *rvp;
{
	return (fstat((struct fstatarg *)((char *)uap + sizeof (int)), rvp));
}

struct xmknoda {
	int	version;
	char	*fname;		/* pathname passed by user */
	mode_t	fmode;		/* mode of pathname */
	dev_t	dev;		/* device number - b/c specials only */
};

/* ARGSUSED */
int
xmknod(uap, rvp)
	register struct xmknoda *uap;
	rval_t *rvp;
{
	return (mknod((struct mknoda *)((char *)uap + sizeof (int)), rvp));
}
