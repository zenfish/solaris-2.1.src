/*
 *		PROPRIETARY NOTICE (Combined)
 *
 * This source code is unpublished proprietary information
 * constituting, or derived under license from AT&T's Unix(r) System V.
 *
 *
 *
 *		Copyright Notice
 *
 * Notice of copyright on this source code product does not indicate
 * publication.
 *
 *	(c) 1986, 1987, 1988, 1989, 1990, 1991, 1992  Sun Microsystems, Inc.
 *	(c) 1983, 1984, 1985, 1986, 1987, 1988, 1989  AT&T.
 *		All rights reserved.
 */

#pragma ident	"@(#)nfs_vnops.c	1.44	92/10/16 SMI"
/* SVr4.0 1.40 */

#include <sys/param.h>
#include <sys/types.h>
#include <sys/systm.h>
#include <sys/cred.h>
#include <sys/proc.h>
#include <sys/user.h>
#include <sys/time.h>
#include <sys/vnode.h>
#include <sys/vfs.h>
#include <sys/file.h>
#include <sys/uio.h>
#include <sys/buf.h>
#include <sys/mman.h>
#include <sys/tiuser.h>
#include <sys/pathname.h>
#include <sys/dirent.h>
#include <sys/conf.h>
#include <sys/debug.h>
#include <sys/unistd.h>
#include <sys/vmsystm.h>
#include <sys/fcntl.h>
#include <sys/flock.h>
#include <sys/swap.h>
#include <sys/errno.h>
#include <sys/sysmacros.h>
#include <sys/disp.h>
#include <sys/kmem.h>
#include <sys/cmn_err.h>
#include <sys/vtrace.h>
#include <sys/pathconf.h>

#include <rpc/types.h>
#include <rpc/auth.h>
#include <rpc/clnt.h>
#include <rpc/xdr.h>
#include <nfs/nfs.h>
#include <nfs/nfs_clnt.h>
#include <nfs/rnode.h>

#include <vm/hat.h>
#include <vm/as.h>
#include <vm/page.h>
#include <vm/pvn.h>
#include <vm/seg.h>
#include <vm/seg_map.h>
#include <vm/seg_vn.h>
#include <vm/rm.h>
#include <sys/dnlc.h>

#include "fs/fs_subr.h"

#include "klm/lockmgr.h"

extern struct vnode *makenfsnode(fhandle_t *, struct nfsfattr *, struct vfs *);
extern vnode_t	*dnlc_lookup(vnode_t *, register char *, cred_t *);
extern char	*newname(void);
extern int	setdirgid(struct vnode *, cred_t *);
extern u_int	setdirmode(struct vnode *, u_int);

STATIC int	rwvp(register struct vnode *, register struct uio *,
			enum uio_rw, int, cred_t *);
STATIC int	writerp(rnode_t *, caddr_t, int, struct uio *);
STATIC int	nfs_writelbn(register struct rnode *, struct page *, u_int,
			u_int, int);
STATIC int	nfswrite(struct vnode *, caddr_t, u_int, long, cred_t *);
STATIC void	printfhandle(caddr_t);
STATIC int	nfsread(struct vnode *, caddr_t, u_int, long, long *, cred_t *,
			struct vattr *);
STATIC int	do_nfsrename(struct vnode *, char *, struct vnode *, char *,
			cred_t *);
STATIC int	nfs_bio(register struct buf *);
STATIC int	nfs_pathconf(struct vnode *, int, u_long *, struct cred *);
int		nfs_lockrelease(struct vnode *, int, offset_t, cred_t *);
int		nfs_putpages(struct vnode *, offset_t, u_int, int, cred_t *);

extern int	nfs_getattr_otw(struct vnode *, struct vattr *, cred_t *);
extern int	cleanlocks(struct vnode*, pid_t, sysid_t);
extern int	kzero(caddr_t, size_t);
extern void	dnlc_purge_vp(register vnode_t *);
extern int	nfs_validate_caches(struct vnode *, cred_t *);
extern void	bp_mapin(register struct buf *);
extern void	bp_mapout(register struct buf *);
extern int	rfscall(register mntinfo_t *, int, xdrproc_t, caddr_t,
			xdrproc_t, caddr_t, cred_t *, int *);
extern int	nfsgetattr(struct vnode *, struct vattr *, cred_t *);
extern void	pvn_vpzero(register struct vnode *, register u_int, u_int);

extern	kmutex_t	nfs_rtable_lock;
extern	kmutex_t	nfs_flock_lock;
extern	int		basyncnt;

/*
 * Asynchronous I/O parameters.  nfs_async_threads is the high-water mark
 * for the demand-based allocation of async threads per-mount.  The
 * nfs_async_timeout is the amount of time a thread will live after it
 * becomes idle, unless new I/O requests are received before the thread
 * dies.  See nfs_async_putpage and nfs_async_start.
 */
#define	NFS_ASYNC_TIMEOUT	(60 * 1 * HZ)	/* 1 minute */
static int nfs_async_timeout = -1;		/* uninitialized */
static int nfs_async_threads = 8;

/*
 * Do close to open consistency checking on all filesystems.
 * If this boolean is false, CTO checking can be selectively
 * turned off by setting actimeo to -1 at mount time.
 */
int nfs_cto = 1;

/*
 * Error flags used to pass information about certain special errors
 * back from nfs_bio() to nfs_getapage() (yuck).
 */
#define	NFS_CACHEINVALERR	-99
#define	NFS_EOF			-98

#define	ISVDEV(t) ((t == VBLK) || (t == VCHR) || (t == VFIFO) || (t == VXNAM))

/*
 * These are the vnode ops routines which implement the vnode interface to
 * the networked file system.  These routines just take their parameters,
 * make them look networkish by putting the right info into interface structs,
 * and then calling the appropriate remote routine(s) to do the work.
 *
 * Note on directory name lookup cacheing:  If we detect a stale fhandle,
 * we purge the directory cache relative to that vnode.  This way, the
 * user won't get burned by the cache repeatedly.  See <nfs/rnode.h> for
 * more details on rnode locking.
 */

STATIC	int	nfs_open(register struct vnode **, int, cred_t *);
STATIC	int	nfs_close(struct vnode *, int, int, offset_t, cred_t *);
STATIC	int	nfs_read(struct vnode *, struct uio *, int, cred_t *);
STATIC	int	nfs_write(struct vnode *, struct uio *, int, cred_t *);
STATIC	int	nfs_ioctl(struct vnode *, int, int, int, cred_t *, int *);
STATIC	int	nfs_getattr(struct vnode *, struct vattr *, int, cred_t *);
STATIC	int	nfs_setattr(register struct vnode *, register struct vattr *,
			int, cred_t *);
STATIC	int	nfs_access(struct vnode *, int, int, cred_t *);
STATIC	int	nfs_lookup(struct vnode *, char *, struct vnode **,
			struct pathname *, int, struct vnode *, cred_t *);
STATIC	int	nfs_create(struct vnode *, char *, struct vattr *, enum vcexcl,
			int, struct vnode **, cred_t *);
STATIC	int	nfs_remove(struct vnode *, char *, cred_t *);
STATIC	int	nfs_link(struct vnode *, struct vnode *, char *, cred_t *);
STATIC	int	nfs_rename(struct vnode *, char *, struct vnode *,
			char *, cred_t *);
STATIC	int	nfs_mkdir(struct vnode *, char *, register struct vattr *,
			struct vnode **, cred_t *);
STATIC	int	nfs_rmdir(struct vnode *, char *, struct vnode *, cred_t *);
STATIC	int	nfs_readdir(struct vnode *, register struct uio *,
			cred_t *, int *);
STATIC	int	nfs_symlink(struct vnode *, char *, struct vattr *, char *,
			cred_t *);
STATIC	int	nfs_readlink(struct vnode *, struct uio *, cred_t *);
	int	nfs_fsync(struct vnode *, cred_t *);
STATIC	void	nfs_inactive(register struct vnode *, cred_t *);
STATIC	int	nfs_fid(struct vnode *, struct fid **);
STATIC	void	nfs_rwlock(struct vnode *, int);
STATIC	void	nfs_rwunlock(struct vnode *, int);
STATIC	int	nfs_seek(struct vnode *, offset_t, offset_t *);
STATIC	int	nfs_cmp(struct vnode *, struct vnode *);
STATIC	int	nfs_frlock(struct vnode *, int, struct flock *, int, offset_t,
			cred_t *);
STATIC	int	nfs_space(struct vnode *, int, struct flock *, int,
			offset_t, cred_t *);
STATIC	int	nfs_realvp(struct vnode *, struct vnode **);
STATIC	int	nfs_getpage(struct vnode *, offset_t, u_int, u_int *,
			struct page *[], u_int, struct seg *, caddr_t,
			enum seg_rw, cred_t *);
STATIC	int	nfs_getapage(struct vnode *, u_int, u_int, u_int *,
			struct page *[], u_int, struct seg *, caddr_t,
			enum seg_rw, cred_t *);
STATIC	void	nfs_readahead(struct vnode *, u_int, caddr_t, struct seg *);
STATIC	void	nfs_async_readahead(struct vnode *, u_int, struct seg *,
			caddr_t, cred_t *);
	int	nfs_putpage(struct vnode *, offset_t, u_int, int, cred_t *);
	int	nfs_putapage(struct vnode *, page_t *, u_int *, u_int *,
			int, cred_t *);
static	int	nfs_async_putpage(struct vnode *, offset_t, u_int,
			int, cred_t *);
	void	nfs_async_start(register struct vfs *);
	void	nfs_async_stop(register struct vfs *);
STATIC	int	nfs_map(struct vnode *, offset_t, struct as *, caddr_t *,
			u_int, u_int, u_int, u_int, cred_t *);
STATIC	int	nfs_addmap(struct vnode *, offset_t, struct as *, caddr_t,
			u_int, u_int, u_int, u_int, cred_t *);
STATIC	int	nfs_delmap(struct vnode *, offset_t, struct as *, caddr_t,
			u_int, u_int, u_int, u_int, cred_t *);

extern int	nfs_dump(struct vnode *, caddr_t, int, int);
extern int	convoff(struct vnode *, struct flock *, int, off_t);

struct vnodeops nfs_vnodeops = {
	nfs_open,
	nfs_close,
	nfs_read,
	nfs_write,
	nfs_ioctl,
	fs_setfl,
	nfs_getattr,
	nfs_setattr,
	nfs_access,
	nfs_lookup,
	nfs_create,
	nfs_remove,
	nfs_link,
	nfs_rename,
	nfs_mkdir,
	nfs_rmdir,
	nfs_readdir,
	nfs_symlink,
	nfs_readlink,
	nfs_fsync,
	nfs_inactive,
	nfs_fid,
	nfs_rwlock,
	nfs_rwunlock,
	nfs_seek,
	nfs_cmp,
	nfs_frlock,
	nfs_space,
	nfs_realvp,
	nfs_getpage,
	nfs_putpage,
	nfs_map,
	nfs_addmap,
	nfs_delmap,
	fs_poll,
	nfs_dump,
	nfs_pathconf,
};

struct vnodeops *
nfs_getvnodeops()
{
	return (&nfs_vnodeops);
}

/* ARGSUSED */
STATIC int
nfs_open(vpp, flag, cr)
	register struct vnode **vpp;
	int flag;
	cred_t *cr;
{
	int error = 0;
	struct vattr va;
	rnode_t *rp = VTOR(*vpp);

	mutex_enter(&rp->r_statelock);
	if (((*vpp)->v_flag & VISSWAP) && (rp->r_cred != kcred)) {
		if (rp->r_cred)
			crfree(rp->r_cred);
		rp->r_cred = kcred;
		crhold(kcred);
	}
	mutex_exit(&rp->r_statelock);

	/*
	 * if close-to-open consistancy checking is turned off
	 * we can avoid the over the wire getattr.  Otherwise,
	 * Force a call to the server to get fresh attributes
	 * and to check caches. This is required for close-to-open
	 * consistency.
	 */
	if (nfs_cto || !VTOMI(*vpp)->mi_nocto)
		error = nfs_getattr_otw(*vpp, &va, cr);

	if (error == ESTALE) {
		ttolwp(curthread)->lwp_eosys = RESTARTSYS;
	}

	/*
	 * For bug 1097593:
	 *
	 * Track outstanding opens so that we know when to free the
	 * credential on the rnode. We cannot use the vnode reference
	 * count because it can be nonzero even if the file is not
	 * open (e.g. the dnlc). This fix allows us to recover when root
	 * tries to read a file owned by some other user, with mode 0600.
	 * If the server maps root to nobody, then the read fails. However,
	 * root's cred is stuck onto the rnode, and when the file's owner
	 * attempts to read, it to gets an error. Removing the cred at
	 * open time works around this problem. Of course, the preferred
	 * fix would be a protocol enhancement to check for access.
	 */
	if (error == 0) {

		/*
		 * If ...
		 *	there were no outstanding opens before now;
		 * 	the file is NOT a swap device;
		 *	there was a cred on this rnode; and
		 *	there are no outstanding pages,
		 * then we should remove the cred. It is possible
		 * the previous cred did not have the same access to
		 * the file that this user does.
		 */
		mutex_enter(&rp->r_statelock);
		if (rp->r_opencnt++ == 0 && ((*vpp)->v_flag & VISSWAP) == 0 &&
				rp->r_cred && (*vpp)->v_pages == NULL) {
			cr = rp->r_cred;
			rp->r_cred = NULL;
			crfree(cr);
		}
		mutex_exit(&rp->r_statelock);
	}
	return (error);
}

/* ARGSUSED */
STATIC int
nfs_close(vp, flag, count, offset, cr)
	struct vnode *vp;
	int flag;
	int count;
	offset_t offset;
	cred_t *cr;
{
	register rnode_t *rp;
	int error = 0;

	/*
	 * Release all System-V style record locks, if any
	 * we need to release the locks irrespect of the count.
	 */
	if (VTOMI(vp)->mi_llock) {
		cleanlocks(vp, ttoproc(curthread)->p_epid,
		    ttoproc(curthread)->p_sysid);
	} else
		(void) nfs_lockrelease(vp, flag, offset, cr);

	if (count > 1)
		return (0);

	rp = VTOR(vp);

	/*
	 * If the file is an unlinked file, then flush the lookup
	 * cache so that nfs_inactive will be called if this is
	 * the last reference.  Otherwise, if close-to-open
	 * consistancy is turned on and the file was open
	 * for writing or we had an asynchronous write error, we
	 * force the "sync on close" semantic by calling nfs_putpage.
	 */
	if (rp->r_unldvp != NULL || rp->r_error) {
		if (!(IS_SWAPVP(vp)))
			(void) nfs_putpage(vp, (offset_t) 0, 0, B_INVAL, cr);
		dnlc_purge_vp(vp);
		error = rp->r_error;
		rp->r_error = 0;
	} else if ((nfs_cto || !VTOMI(vp)->mi_nocto) && (flag & FWRITE)) {
		if (!(IS_SWAPVP(vp)))
			error = nfs_putpage(vp, (offset_t) 0, 0, 0, cr);
		if (rp->r_error) {
			if (!(IS_SWAPVP(vp))) {
				(void) nfs_putpage(vp, (offset_t) 0, 0,
				    B_INVAL, cr);
			}
			dnlc_purge_vp(vp);
			error = rp->r_error;
			rp->r_error = 0;
		}
	}

	/*
	 * Remove this open reference.
	 */
	mutex_enter(&rp->r_statelock);
	rp->r_opencnt--;
	mutex_exit(&rp->r_statelock);

	return (error);
}

/* ARGSUSED */
STATIC int
nfs_read(vp, uiop, ioflag, cr)
	struct vnode *vp;
	struct uio *uiop;
	int ioflag;
	cred_t *cr;
{
	rnode_t *rp = VTOR(vp);

	ASSERT(RW_READ_HELD(&rp->r_rwlock));

	if (vp->v_type != VREG)
		return (EISDIR);

	mutex_enter(&rp->r_statelock);
	if (rp->r_cred == NULL) {
		crhold(cr);
		rp->r_cred = cr;
	}
	mutex_exit(&rp->r_statelock);

	/* Fix for 1045993 */
	/* Do an OTW getattr if file is locked */
	if (vp->v_flag & VNOCACHE) {
		struct vattr	va;
		int	error = 0;

		error = nfs_getattr_otw(vp, &va, cr);
		if (error)
			return (error);
	}
	return (rwvp(vp, uiop, UIO_READ, ioflag, cr));
}

/*ARGSUSED*/
STATIC int
nfs_write(vp, uiop, ioflag, cr)
	struct vnode *vp;
	struct uio *uiop;
	int ioflag;
	cred_t *cr;
{
	int error = 0;
	rnode_t *rp = VTOR(vp);

	ASSERT(RW_WRITE_HELD(&rp->r_rwlock));

	if (vp->v_type != VREG)
		return (EISDIR);

	mutex_enter(&rp->r_statelock);
	crhold(cr);
	if (rp->r_cred)
		crfree(rp->r_cred);
	rp->r_cred = cr;
	mutex_exit(&rp->r_statelock);

	/* Fix for 1045993 */
	/* Do an OTW getattr if file is locked */
	if (vp->v_flag & VNOCACHE) {
		struct vattr	va;

		error = nfs_getattr_otw(vp, &va, cr);
		if (error)
			return (error);
	}

	if (ioflag & IO_APPEND) {
		struct vattr va;

		error = nfs_getattr(vp, &va, 0, cr);
		if (error == 0)
			uiop->uio_offset = va.va_size;
	}

	if (error == 0)
		error = rwvp(vp, uiop, UIO_WRITE, ioflag, cr);
	return (error);
}


STATIC int
rwvp(vp, uio, rw, ioflag, cr)
	register struct vnode *vp;
	register struct uio *uio;
	enum uio_rw rw;
	int ioflag;
	cred_t *cr;
{
	rnode_t *rp = VTOR(vp);
	u_int off;
	caddr_t base;
	u_int flags;
	int remainder;
	register int n, on;
	int error = 0;
	int eof = 0;
	int resid = uio->uio_resid;
	long offset = uio->uio_offset;

	ASSERT(rw == UIO_READ || rw == UIO_WRITE);

	if (uio->uio_resid == 0)
		return (0);

	ASSERT(uio->uio_loffset <= MAXOFF_T);
	off = uio->uio_offset + uio->uio_resid;
	if (uio->uio_offset < 0) {
		return (EINVAL);
	}
	remainder = 0;
	if (rw == UIO_WRITE && vp->v_type == VREG &&
	    uio->uio_offset + uio->uio_resid > uio->uio_limit) {
		remainder = uio->uio_offset + uio->uio_resid - uio->uio_limit;
		uio->uio_resid = uio->uio_limit - uio->uio_offset;
		if (uio->uio_resid <= 0) {
			uio->uio_resid += remainder;
			tsignal(curthread, SIGXFSZ);
			return (EFBIG);
		}
	}

	do {
		off = uio->uio_offset & MAXBMASK; /* mapping offset */
		on = uio->uio_offset & MAXBOFFSET; /* Relative offset */
		n = MIN(MAXBSIZE - on, uio->uio_resid);

		if (rw == UIO_READ) {
			int diff;

			if (!(vp->v_flag & VNOCACHE) && page_exists(vp, off))
				(void) nfs_validate_caches(vp, cr);

			diff = rp->r_size - uio->uio_offset;
			if (diff <= 0) {
				break;
			}
			if (diff < n) {
				n = diff;
				eof = 1;
			}
		} else {    /* UIO_WRITE */

			/*
			 * Keep returning errors on rnode until
			 * rnode goes away.
			 */
			error = rp->r_error;
			/*
			 * Fix to make writes to the middle of a file
			 * succeed if the remote filesystem is full. Hack
			 * also in place in nfs_bio(). - 1030884
			 */
			if (error && !(error == ENOSPC &&
			    rp->r_attr.va_size >= off + n)) {
				break;
			}
			/*
			 * Fix bug 1053679,
			 * For file locking:  bypass VM to retain consistency
			 * in case only part of the file is locked and we don't
			 * want to write a whole page.
			 *
			 * XXX: size of the kmem_alloc may affect performance
			*/
			if (vp->v_flag & VNOCACHE) {
				caddr_t buf;
				int count, org_offset;
				int bufsize = MIN(uio->uio_resid, PAGESIZE);

				buf = (caddr_t) kmem_alloc(bufsize, KM_SLEEP);
				while ((uio->uio_resid > 0) && (!error)) {
					count = MIN(uio->uio_resid, PAGESIZE);
					org_offset = (int) uio->uio_offset;
					error = uiomove(buf, count, UIO_WRITE,
						uio);
					rp->r_error = error = nfswrite(vp, buf,
						(u_int)org_offset,
						(long)count, rp->r_cred);
				}
				kmem_free(buf, bufsize);
				break;
			}
		}

		/*
		 * Since we don't know here when writerp will call
		 * segmap_pagecreate, we ask segmap_getmapflt to prefault
		 * only when rw == UIO_READ.
		 */
		base = segmap_getmapflt(segkmap, vp, off + on, (u_int)n,
			rw == UIO_READ, S_READ);

		if (rw == UIO_READ)
			error = uiomove(base + on, n, UIO_READ, uio);
		else
			error = writerp(rp, (base + on), n, uio);

		if (error == 0) {
			flags = 0;
			if (rw == UIO_WRITE) {
				/*
				 * Invalidate if entry is not to be cached.
				 */
				if (vp->v_flag & VNOCACHE) {
					flags = SM_WRITE | SM_INVAL;
				} else {
					mutex_enter(&rp->r_statelock);
					rp->r_flags |= RDIRTY;
					mutex_exit(&rp->r_statelock);
					if (n + on == MAXBSIZE ||
					    IS_SWAPVP(vp)) {
						/*
						 * Have written a whole block.
						 * Start an asynchronous write
						 * and mark the buffer to
						 * indicate that it won't be
						 * needed again soon.
						 */
						flags = SM_WRITE | SM_ASYNC |
						    SM_DONTNEED;
					}
				}
				if (ioflag & IO_SYNC) {
					flags &= ~SM_ASYNC;
					flags |= SM_WRITE;
				}
			} else {
				if (vp->v_flag & VNOCACHE) {
					flags = SM_INVAL;
				} else {
					/*
					 * If read a whole block or read to eof,
					 * won't need this buffer again soon.
					 */
					if (n + on == MAXBSIZE ||
					    uio->uio_offset == rp->r_size)
						flags = SM_DONTNEED;
				}
			}
			error = segmap_release(segkmap, base, flags);
		} else {
			(void) segmap_release(segkmap, base, 0);
		}
	} while (error == 0 && uio->uio_resid > 0 && !eof);

	if (error == EINTR && rw == UIO_WRITE && (ioflag & IO_SYNC)) {
		uio->uio_resid = resid;
		uio->uio_offset = offset;
	} else
		uio->uio_resid += remainder;

	return (error);
}

STATIC int
writerp(rp, base, tcount, uio)
	rnode_t *rp;
	caddr_t base;		/* base address kernel addr space */
	int tcount;		/* Total bytes to move - < MAXBSIZE */
	struct uio *uio;
{
	int pagecreate;
	register int n;
	register int saved_n;
	register caddr_t saved_base;
	register int offset;
	int error;
	int sm_error;

	ASSERT(tcount <= MAXBSIZE && tcount <= uio->uio_resid);
	ASSERT(((u_int)base & MAXBOFFSET) + tcount <= MAXBSIZE);

	/*
	 * Move bytes in at most PAGESIZE chunks. We must avoid
	 * spanning pages in uiomove() because page faults may cause
	 * the cache to be invalidated out from under us. The r_size is not
	 * updated until after the uiomove. If we push the last page of a
	 * file before r_size is correct, we will lose the data written past
	 * the current (and invalid) r_size.
	 */
	do {
		offset = uio->uio_offset;
		pagecreate = 0;

		/*
		 * n is the number of bytes required to satisfy the request
		 *   or the number of bytes to fill out the page.
		 */
		n = MIN((PAGESIZE - ((u_int)base & PAGEOFFSET)), tcount);

		/*
		 * Check to see if we can skip reading in the page
		 * and just allocate the memory.  We can do this
		 * if we are going to rewrite the entire mapping
		 * or if we are going to write to or beyond the current
		 * end of file from the beginning of the mapping.
		 *
		 * The read of r_size is atomic (no lock needed).
		 */
		if (((u_int)base & PAGEOFFSET) == 0 && (n == PAGESIZE ||
		    ((offset + n) >= rp->r_size))) {

			/*
			 * The last argument tells segmap_pagecreate() to
			 * always lock the page, as opposed to sometimes
			 * returning with the page locked. This way we avoid a
			 * fault on the ensuing uiomove(), but also
			 * more importantly (to fix bug 1094402) we can
			 * call segmap_fault() to unlock the page in all
			 * cases. An alternative would be to modify
			 * segmap_pagecreate() to tell us when it is
			 * locking a page, but that's a fairly major
			 * interface change.
			 */
			segmap_pagecreate(segkmap, base, (u_int)n, 1);
			pagecreate = 1;
			saved_base = base;
			saved_n = n;
		}

		error = uiomove(base, n, UIO_WRITE, uio);
		n = uio->uio_offset - offset; /* n = # of bytes written */
		base += n;
		tcount -= n;
		/*
		 * If we created pages w/o initializing them completely,
		 * we need to zero the part that wasn't set up.
		 * This happens on a most EOF write cases and if
		 * we had some sort of error during the uiomove.
		 */
		if (pagecreate) {
			if ((uio->uio_offset & PAGEOFFSET) || n == 0) {
				(void) kzero(base, (u_int)(PAGESIZE - n));
			}

			/*
			 * For bug 1094402: segmap_pagecreate locks page.
			 * Unlock it.
			 */
			sm_error = segmap_fault(kas.a_hat, segkmap,
				saved_base, saved_n, F_SOFTUNLOCK, S_WRITE);

			if (error == 0)
				error = sm_error;
		}

		/*
		 * r_size is the maximum number of
		 * bytes known to be in the file.
		 * Make sure it is at least as high as the
		 * last byte we just wrote into the buffer.
		 */
		mutex_enter(&rp->r_statelock);
		if (rp->r_size < uio->uio_offset)
			rp->r_size = uio->uio_offset;
		mutex_exit(&rp->r_statelock);

	} while (tcount > 0 && error == 0);

	return (error);
}



/*
 * Flags are composed of {B_ASYNC, B_INVAL, B_FREE, B_DONTNEED}
 */
STATIC int
nfs_writelbn(rp, pp, off, len, flags)
	register struct rnode *rp;
	struct page *pp;
	u_int off;
	u_int len;
	int flags;
{
	register struct buf *bp;
	int error;

	bp = pageio_setup(pp, len, RTOV(rp), B_WRITE | flags);
	if (bp == NULL)
		return (ENOMEM);

	/*
	 * pageio_setup should have set b_addr to 0.  This
	 * is correct since we want to do I/O on a page
	 * boundary.  bp_mapin will use this addr to calculate
	 * an offset, and then set b_addr to the kernel virtual
	 * address it allocated for us.
	 */
	ASSERT(bp->b_un.b_addr == 0);

	bp->b_edev = 0;
	bp->b_dev = 0;
	bp->b_blkno = btodb(off);
	bp_mapin(bp);

	error = nfs_bio(bp);
	bp_mapout(bp);
	pageio_done(bp);

	return (error);
}

/*
 * Write to file.  Writes to remote server in largest size
 * chunks that the server can handle.  Write is synchronous.
 */
STATIC int
nfswrite(vp, base, offset, count, cr)
	struct vnode *vp;
	caddr_t base;
	u_int offset;
	long count;
	cred_t *cr;
{
	mntinfo_t *mi;
	struct nfswriteargs wa;
	struct nfsattrstat *ns;
	int error;
	int tsize;
	int douprintf;

	mi = VTOMI(vp);
	ns = (struct nfsattrstat *)kmem_alloc(sizeof (*ns), KM_SLEEP);
	douprintf = 1;

	/*
	 * Temporarily invalidate attr cache since we know mtime will change
	 */
	INVAL_ATTRCACHE(vp);

	do {
		tsize = MIN(mi->mi_curwrite, count);
		wa.wa_data = base;
		wa.wa_fhandle = *VTOFH(vp);
		wa.wa_begoff = offset;
		wa.wa_totcount = tsize;
		wa.wa_count = tsize;
		wa.wa_offset = offset;
		error = rfscall(mi, RFS_WRITE, xdr_writeargs, (caddr_t)&wa,
				xdr_attrstat, (caddr_t)ns, cr, &douprintf);
		if (error == ENFS_TRYAGAIN) {
			error = 0;
			continue;
		}
		if (!error) {
			error = geterrno(ns->ns_status);
			/*
			 * Can't check for stale fhandle and purge caches
			 * here because pages are held by nfs_getpage.
			 */
		}
		count -= tsize;
		base += tsize;
		offset += tsize;
	} while (!error && count);

	if (!error) {
		nfs_attrcache(vp, &ns->ns_attr);
	} else {
		/*
		 * Since we invalidated the cache above without first
		 * purging cached pages we have to put it back in the
		 * "timed-out" state.
		 */
		PURGE_ATTRCACHE(vp);
	}
	kmem_free((caddr_t)ns, sizeof (*ns));
	switch (error) {
	case 0:
#ifndef	SYSV
	case EDQUOT:
#endif
	case EINTR:
		break;

	case ENOSPC:
		printf("NFS write error: on host %s remote file system full\n",
			VTOMI(vp)->mi_hostname);
		break;

	default:
		printf("NFS write error %d on host %s fh ",
		    error, mi->mi_hostname);
		printfhandle((caddr_t)VTOFH(vp));
		printf("\n");
		break;
	}
	return (error);
}

/*
 * Print a file handle
 */
STATIC void
printfhandle(fh)
	caddr_t fh;
{
	int i;
	int fhint[NFS_FHSIZE / sizeof (int)];

	bcopy(fh, (caddr_t)fhint, sizeof (fhint));
	for (i = 0; i < (sizeof (fhint) / sizeof (int)); i++)
		printf("%x ", fhint[i]);
}

/*
 * Read from a file.  Reads data in largest chunks our interface can handle.
 */
STATIC int
nfsread(vp, base, offset, count, residp, cr, vap)
	struct vnode *vp;
	caddr_t base;
	u_int offset;
	long count;
	long *residp;
	cred_t *cr;
	struct vattr *vap;
{
	mntinfo_t *mi;
	struct nfsreadargs ra;
	struct nfsrdresult rr;
	register int tsize;
	int error;
	int douprintf;

	mi = VTOMI(vp);
	douprintf = 1;
	do {
		do {
			tsize = MIN(mi->mi_curread, count);
			rr.rr_data = base;
			ra.ra_fhandle = *VTOFH(vp);
			ra.ra_offset = offset;
			ra.ra_totcount = tsize;
			ra.ra_count = tsize;
			error = rfscall(mi, RFS_READ, xdr_readargs,
					(caddr_t)&ra, xdr_rdresult,
					(caddr_t)&rr, cr, &douprintf);
		} while (error == ENFS_TRYAGAIN);

		if (!error) {
			error = geterrno(rr.rr_status);
			/*
			 * Can't purge caches here because pages are held by
			 * nfs_getpage.
			 */
		}
		if (!error) {
			count -= rr.rr_count;
			base += rr.rr_count;
			offset += rr.rr_count;
		}
	} while (!error && count && rr.rr_count == tsize);

	*residp = count;

	if (!error)
		nattr_to_vattr(vp, &rr.rr_attr, vap);

	return (error);
}

/*ARGSUSED*/
STATIC int
nfs_ioctl(vp, com, arg, flag, cr, rvalp)
	struct vnode *vp;
	int com;
	int arg;
	int flag;
	cred_t *cr;
	int *rvalp;
{
	return (ENOTTY);
}

/*ARGSUSED*/
STATIC int
nfs_getattr(vp, vap, flags, cr)
	struct vnode *vp;
	struct vattr *vap;
	int flags;
	cred_t *cr;
{
	if (VTOR(vp)->r_flags & RDIRTY) {
		/*
		 * Since we know we have pages which are dirty because
		 * we went thru rwvp for writing, we sync pages so the
		 * mod time is right.  Note that if a page which is mapped
		 * in user land is modified, the page will not be flushed
		 * until the next sync or appropriate fsync or msync operation.
		 */
		(void) nfs_putpage(vp, (offset_t) 0, 0, 0, cr);
	}
	return (nfsgetattr(vp, vap, cr));
}

STATIC int
nfs_setattr(vp, vap, flags, cr)
	register struct vnode *vp;
	register struct vattr *vap;
	cred_t *cr;
	int flags;
{
	int error;
	long mask = vap->va_mask;
	struct nfssaargs args;
	struct nfsattrstat *ns;
	int douprintf;

	ns = (struct nfsattrstat *)kmem_alloc(sizeof (*ns), KM_SLEEP);
	if (mask & AT_NOSET) {
		/* (AT_NLINK|AT_RDEV|AT_FSID|AT_NODEID|AT_TYPE */
		/* |AT_BLKSIZE|AT_NBLOCKS)) { */
		error = EINVAL;
	} else {
		rnode_t *rp;

		rp = VTOR(vp);
		if (vp->v_type != VCHR) {
			if (mask & AT_SIZE) {
				pvn_vpzero(vp, (u_int)vap->va_size,
					(u_int)(PAGESIZE -
					(vap->va_size & PAGEOFFSET)));
				rp->r_size = vap->va_size;
				(void) pvn_vplist_dirty(vp, (u_int)vap->va_size,
					nfs_putapage,
					B_INVAL | B_TRUNC, CRED());
			}
			rp->r_error = nfs_putpage(vp, (offset_t) 0, 0, 0, cr);
		}

		/*
		 * Allow SysV-compatible option to set access and
		 * modified times if root, owner, or write access.
		 *
		 * XXX - For now, va_mtime.tv_nsec == -1 flags this.
		 *
		 * XXX - Until an NFS Protocol Revision, this may be
		 *	simulated by setting the client time in the
		 *	tv_sec field of the access and modified times
		 *	and setting the tv_nsec field of the modified
		 *	time to an invalid value (1, 000, 000, 000).  This
		 *	may be detected by servers modified to do the
		 *	right thing, but will not be disastrous on
		 *	unmodified servers.
		 * XXX - 1, 000, 000, 000 is actually a valid nsec value, but
		 *	the protocol says otherwise. This value will be
		 *	scaled to usec's before being sent over the wire.
		 */
		if ((mask & AT_MTIME) && !(flags & ATTR_UTIME)) {
			vap->va_atime.tv_sec = hrestime.tv_sec;
			vap->va_atime.tv_nsec = hrestime.tv_nsec;
			vap->va_mtime.tv_sec = hrestime.tv_sec;
			vap->va_mtime.tv_nsec = 1000000000;
		} else
			vap->va_mtime.tv_nsec = 0;

		/*
		 * Make sure we only set the right fields.
		 * Set if: AT_ATIME not set and
		 *	AT_MTIME set and ATTR_UTIME not set.
		 */
		if (!(mask&AT_ATIME) &&
		    (!(mask&AT_MTIME) || (flags&ATTR_UTIME)))
			vap->va_atime.tv_sec = vap->va_atime.tv_nsec = -1;
		else
			vap->va_mask |= AT_ATIME;
		if (!(mask&AT_MTIME))
			vap->va_mtime.tv_sec = vap->va_mtime.tv_nsec = -1;

		vattr_to_sattr(vap, &args.saa_sa);
		args.saa_fh = *VTOFH(vp);
		douprintf = 1;
		error = rfscall(VTOMI(vp), RFS_SETATTR, xdr_saargs,
		    (caddr_t)&args, xdr_attrstat, (caddr_t)ns, cr, &douprintf);
		if (error == 0) {
			error = geterrno(ns->ns_status);
			if (error == 0) {
				timestruc_t	mtime;
				mtime.tv_sec  = ns->ns_attr.na_mtime.tv_sec;
				mtime.tv_nsec =
				    ns->ns_attr.na_mtime.tv_usec * 1000;
				nfs_cache_check(vp, mtime, ns->ns_attr.na_size);
				nfs_attrcache(vp, &ns->ns_attr);
			} else {
				PURGE_ATTRCACHE(vp);
				PURGE_STALE_FH(error, vp);
			}
		} else
			PURGE_ATTRCACHE(vp);

	}
	kmem_free((caddr_t)ns, sizeof (*ns));
	return (error);
}

/* ARGSUSED */
STATIC int
nfs_access(vp, mode, flags, cr)
	struct vnode *vp;
	int mode;
	int flags;
	cred_t *cr;
{
	struct vattr va;
	gid_t *gp;
	int error;

	error = nfsgetattr(vp, &va, cr);
	if (error)
		return (error);

	/*
	 * If you're the super-user,
	 * you always get access.
	 */
	if (cr->cr_uid == 0)
		return (0);

	/*
	 * Access check is based on only
	 * one of owner, group, public.
	 * If not owner, then check group.
	 * If not a member of the group,
	 * then check public access.
	 */
	if (cr->cr_uid != va.va_uid) {
		mode >>= 3;
		if (cr->cr_gid == va.va_gid)
			goto found;
		gp = cr->cr_groups;
		for (; gp < &cr->cr_groups[cr->cr_ngroups]; gp++)
			if (va.va_gid == *gp)
				goto found;
		mode >>= 3;
	}
found:
	if ((va.va_mode & mode) == mode)
		return (0);

	return (EACCES);
}

STATIC int
nfs_readlink(vp, uiop, cr)
	struct vnode *vp;
	struct uio *uiop;
	cred_t *cr;
{
	int error;
	struct nfsrdlnres rl;
	int douprintf;

	if (vp->v_type != VLNK)
		return (ENXIO);
	rl.rl_data = (char *)kmem_alloc(NFS_MAXPATHLEN, KM_SLEEP);
	douprintf = 1;
	error = rfscall(VTOMI(vp), RFS_READLINK, xdr_fhandle,
			(caddr_t)VTOFH(vp), xdr_rdlnres, (caddr_t)&rl, cr,
			&douprintf);
	if (!error) {
		error = geterrno(rl.rl_status);
		if (!error) {
			error = uiomove(rl.rl_data, (int)rl.rl_count,
			    UIO_READ, uiop);
		} else
			PURGE_STALE_FH(error, vp);
	}
	kmem_free((caddr_t)rl.rl_data, NFS_MAXPATHLEN);
	return (error);
}

int
nfs_fsync(vp, cr)
	struct vnode *vp;
	cred_t *cr;
{
	int error;

	if (!(IS_SWAPVP(vp)))
		error = nfs_putpage(vp, (offset_t) 0, 0, 0, cr);
	VTOR(vp)->r_error = error;
	return (error);
}

/*
 * Weirdness: if the file was removed while it was open it got renamed
 * (by nfs_remove) instead.  Here we remove the renamed file.
 */
STATIC void
nfs_inactive(vp, cr)
	register struct vnode *vp;
	cred_t *cr;
{
	register rnode_t *rp = VTOR(vp);
	int error = 0;
	int got_lock;

redo:
	/*
	 * Make sure no one reclaimed the rnode before we put
	 * it on the freelist.  We keep our 'hold' on the vnode
	 * from vn_rele until we are ready to put the rnode
	 * back on the freelist.
	 */
	mutex_enter(&vp->v_lock);
	ASSERT(vp->v_count > 0);
	if (vp->v_count > 1) {
		vp->v_count--;	/* release our hold from vn_rele */
		mutex_exit(&vp->v_lock);
		return;
	}
	mutex_exit(&vp->v_lock);

	if (rp->r_unldvp != NULL) {
		register vnode_t *unldvp;
		register char *unlname;
		register cred_t *unlcred;
		struct nfsdiropargs da;
		enum nfsstat status;
		int douprintf;

		/*
		 * Save the vnode pointer for the directory where the
		 * unlinked-open file got renamed, then set it to NULL
		 * to prevent another thread from getting here before
		 * we're done with the remove.  While we have the
		 * statelock, make local copies of the pertinent rnode
		 * fields.  If we weren't to do this in an atomic way, the
		 * the unl* fields could become inconsistent with respect
		 * to each other due to a race condition between this
		 * code and nfs_remove().  See bug report 1034328.
		 */
		mutex_enter(&rp->r_statelock);
		unldvp = rp->r_unldvp;
		rp->r_unldvp = NULL;
		unlname = rp->r_unlname;
		rp->r_unlname = NULL;
		unlcred = rp->r_unlcred;
		rp->r_unlcred = NULL;
		rp->r_flags &= ~RDIRTY;
		mutex_exit(&rp->r_statelock);

		/* toss all pages */
		if (vp->v_type != VCHR) {
			(void) pvn_vplist_dirty(vp, 0, nfs_putapage,
			    B_INVAL | B_TRUNC, CRED());
		}

		/*
		 * Do the remove operation on the renamed file
		 */
		setdiropargs(&da, unlname, unldvp);
		douprintf = 1;
		error = rfscall(VTOMI(unldvp), RFS_REMOVE,
		    xdr_diropargs, (caddr_t)&da,
		    xdr_enum, (caddr_t)&status, unlcred, &douprintf);
		if (error == 0)
			error = geterrno(status);

		/*
		 * Release stuff held for the remove
		 */
		VN_RELE(unldvp);
		kmem_free((caddr_t)unlname, NFS_MAXNAMLEN);
		crfree(unlcred);
	} else {
		/*
		 * RACTIVE is used to avoid unnecessary synchronous
		 * putpages at the end of nfs_inactive, which can be
		 * very expensive.  RACTIVE is set in rfind() when an
		 * rnode is activated following an open or an mmap,
		 * and then cleared in rfree().  RACTIVE won't be set
		 * in a case such as when the fsflush daemon puts a
		 * VN_HOLD on an NFS vnode before flushing a page
		 * associated with that vnode.
		 */
		if ((rp->r_flags & RACTIVE) && (vp->v_pages != NULL)) {
			if (rp->r_error) {
				(void) nfs_putpage(vp, (offset_t) 0, 0,
				    B_INVAL, cr);
				rp->r_error = 0;
			} else {
				(void) nfs_putpage(vp, (offset_t) 0, 0,
				    0, cr);
				if (rp->r_error) {
					(void) nfs_putpage(vp, (offset_t) 0,
					    0, B_INVAL, cr);
					rp->r_error = 0;
				}
			}
		}
	}

	/*
	 * Check to be sure that the rnode has not been grabbed before
	 * freeing it.
	 */
	got_lock = ((vp->v_pages == NULL) && mutex_tryenter(&nfs_rtable_lock));
	mutex_enter(&vp->v_lock);
	ASSERT(vp->v_count > 0);
	if (vp->v_count == 1) {
		if (rp->r_unldvp != NULL) {
			if (got_lock)
				mutex_exit(&nfs_rtable_lock);
			mutex_exit(&vp->v_lock);
			goto redo;
		}
		if (got_lock) {
		 	/*
			 * Check to make sure that this rnode has
			 * no outstanding async requests.
			 */
			ASSERT(rp->r_iocnt == 0);
			rp_rmhash(rp);
			mutex_exit(&nfs_rtable_lock);
			got_lock = 0;
		}
		vp->v_count--;		/* release our "hold" from vn_rele */
		mutex_exit(&vp->v_lock);
		rfree(rp);
	} else {
		vp->v_count--;		/* release our "hold" from vn_rele */
		mutex_exit(&vp->v_lock);
	}
	if (got_lock)
		mutex_exit(&nfs_rtable_lock);
}


int nfs_dnlc = 1;	/* use dnlc */

/*
 * Remote file system operations having to do with directory manipulation.
 */

/* ARGSUSED */
STATIC int
nfs_lookup(dvp, nm, vpp, pnp, flags, rdir, cr)
	struct vnode	*dvp;
	char		*nm;
	struct vnode	**vpp;
	struct pathname	*pnp;
	int		flags;
	struct vnode	*rdir;
	cred_t		*cr;
{
	int error;
	struct nfsdiropargs da;
	struct nfsdiropres *dr;
	int douprintf;

	/*
	 * If lookup is for ".", just return dvp.  Don't need
	 * to send it over the wire or look it up in the dnlc.
	 */
	if (strcmp(nm, ".") == 0) {
		VN_HOLD(dvp);
		*vpp = dvp;
	} else {
		/*
		 * Before checking dnlc, validate caches
		 * I have moved this piece of code checking the attribute
		 * cache in here 'cause the reason for checking that here
		 * seems to be to remove the dnlc entry if the attributes are
		 * stale. We don't need to check caches in the other case,
		 * since in that case we ignore the dnlc and just return dvp.
		 */
		error = nfs_validate_caches(dvp, cr);
		if (error)
			return (error);

		*vpp = (struct vnode *)dnlc_lookup(dvp, nm, cr);
	}
	if (*vpp) {
		/*
		 *	Make sure we can search this directory (after the
		 *	fact).  It's done here because over the wire lookups
		 *	verify permissions on the server.  VOP_ACCESS will
		 *	one day go over the wire, so let's use it sparingly.
		 */
		error = VOP_ACCESS(dvp, VEXEC, 0, cr);
		if (error) {
			VN_RELE(*vpp);
			return (error);
		}
	} else {
		dr = (struct  nfsdiropres *)kmem_alloc(sizeof (*dr), KM_SLEEP);
		setdiropargs(&da, nm, dvp);
		douprintf = 1;
		error = rfscall(VTOMI(dvp), RFS_LOOKUP, xdr_diropargs,
				(caddr_t)&da, xdr_diropres, (caddr_t)dr, cr,
				&douprintf);
		if (error == 0) {
			error = geterrno(dr->dr_status);
			PURGE_STALE_FH(error, dvp);
		}
		if (error == 0) {
			*vpp = makenfsnode(&dr->dr_fhandle,
			    &dr->dr_attr, dvp->v_vfsp);
			if (nfs_dnlc && (VTOMI(*vpp)->mi_noac == 0)) {
				dnlc_enter(dvp, nm, *vpp, cr);
			}
		} else
			*vpp = (struct vnode *)0;

		kmem_free((caddr_t)dr, sizeof (*dr));
	}

	/*
	 * If vnode is a device create special vnode
	 */
	if (!error && ISVDEV((*vpp)->v_type)) {
		struct vnode *newvp;

		newvp = specvp(*vpp, (*vpp)->v_rdev, (*vpp)->v_type, cr);
		VN_RELE(*vpp);
		*vpp = newvp;
	}
	return (error);
}

/*ARGSUSED*/
STATIC int
nfs_create(dvp, nm, va, exclusive, mode, vpp, cr)
	struct vnode *dvp;
	char *nm;
	struct vattr *va;
	enum vcexcl exclusive;
	int mode;
	struct vnode **vpp;
	cred_t *cr;
{
	int error;
	struct nfscreatargs args;
	struct nfsdiropres *dr;
	int douprintf;
	int file_exist = 0; /* Fix for bug 1065361 */

	/*
	 * This is buggy: there is a race between the lookup and the
	 * create.  We should send the exclusive flag over the wire.
	 *
	 * Fix for bug 1065361,
	 * We need to know if the file exists to determine
	 * whether to use new or old gid.
	 */
	error = nfs_lookup(dvp, nm, vpp, (struct pathname *) NULL,
		0, (struct vnode *) NULL, cr);
	if (!error) {
		if (exclusive == EXCL) {
			VN_RELE(*vpp);
			return (EEXIST);
		}
		VN_RELE(*vpp);	/* bug 1070654 */
		file_exist = 1;
	}
	*vpp = (struct vnode *)0;

	dr = (struct  nfsdiropres *)kmem_alloc(sizeof (*dr), KM_SLEEP);
	setdiropargs(&args.ca_da, nm, dvp);

	/*
	 * Decide what the group-id of the created file should be.
	 * Set it in attribute list as advisory...then do a setattr
	 * if the server didn't get it right the first time.
	 */
	va->va_gid = (short) setdirgid(dvp, cr);
	va->va_mask |= AT_GID;
	/*
	 * This is a completely gross hack to make mknod
	 * work over the wire until we can wack the protocol
	 */
#define	IFCHR		0020000		/* character special */
#define	IFBLK		0060000		/* block special */
#define	IFSOCK		0140000		/* socket */
	if (va->va_type == VCHR) {
		va->va_mode |= IFCHR;
		va->va_size = (u_long)va->va_rdev;
		va->va_mask |= AT_MODE|AT_SIZE;
	} else if (va->va_type == VBLK) {
		va->va_mode |= IFBLK;
		va->va_size = (u_long)va->va_rdev;
		va->va_mask |= AT_MODE|AT_SIZE;
	} else if (va->va_type == VFIFO) {
		va->va_mode |= IFCHR;		/* xtra kludge for namedpipe */
		va->va_size = (u_long)NFS_FIFO_DEV;	/* blech */
		va->va_mask |= AT_MODE|AT_SIZE;
#ifndef	SYSV
	/*
	 *	System V doesn't believe in these, even on other machines'
	 *	file systems - fix this.
	 *	XXX
	 */
	} else if (va->va_type == VSOCK) {
		va->va_mode |= IFSOCK;
#endif
	}

	vattr_to_sattr(va, &args.ca_sa);
	if (nm && *nm)
		dnlc_remove(dvp, nm);
	douprintf = 1;
	error = rfscall(VTOMI(dvp), RFS_CREATE, xdr_creatargs, (caddr_t)&args,
			xdr_diropres, (caddr_t)dr, cr, &douprintf);
	PURGE_ATTRCACHE(dvp);	/* mod time changed */
	if (!error) {
		error = geterrno(dr->dr_status);
		if (!error) {
			short gid;

			*vpp = makenfsnode(&dr->dr_fhandle, &dr->dr_attr,
			    dvp->v_vfsp);
			if (va->va_size == 0) {
				rnode_t *rp;

				rp = VTOR(*vpp);
				rp->r_size = 0;
				if (((*vpp)->v_pages != NULL) &&
				    ((*vpp)->v_type != VCHR)) {
					rp->r_error = 0;
					mutex_enter(&rp->r_statelock);
					rp->r_flags &= ~RDIRTY;
					mutex_exit(&rp->r_statelock);

					(void) pvn_vplist_dirty(*vpp, 0,
						nfs_putapage, B_INVAL|B_TRUNC,
						CRED());
				}
			}
			if (nfs_dnlc && nm && *nm &&
			    (VTOMI(*vpp)->mi_noac == 0)) {
				dnlc_enter(dvp, nm, *vpp, cr);
			}

			/*
			 * Make sure the gid was set correctly.
			 * If not, try to set it (but don't lose
			 * any sleep over it).
			 *
			 * Fix bug 1065361: This should apply to new file.
			 */
			gid = va->va_gid;
			nattr_to_vattr(*vpp, &dr->dr_attr, va);
			if ((gid != va->va_gid) && (!file_exist)) {
				struct vattr vattr;

				vattr.va_mask = AT_GID;
				vattr.va_gid = gid;
				(void) nfs_setattr(*vpp, &vattr, 0, cr);
				va->va_gid = vattr.va_gid;
			}

			/*
			 * If vnode is a device create special vnode
			 */
			if (ISVDEV((*vpp)->v_type)) {
				struct vnode *newvp;

				newvp = specvp(*vpp, (*vpp)->v_rdev,
				    (*vpp)->v_type, cr);
				VN_RELE(*vpp);
				*vpp = newvp;
			}
		} else
			PURGE_STALE_FH(error, dvp);
	}
	kmem_free((caddr_t)dr, sizeof (*dr));
	return (error);
}

/*
 * Weirdness: if the vnode to be removed is open
 * we rename it instead of removing it and nfs_inactive
 * will remove the new name.
 */
STATIC int
nfs_remove(dvp, nm, cr)
	struct vnode *dvp;
	char *nm;
	cred_t *cr;
{
	int error;
	struct nfsdiropargs da;
	enum nfsstat status;
	struct vnode *vp;
	struct vnode *oldvp;
	struct vnode *realvp;
	char *tmpname;
	int douprintf;

	status = NFS_OK;
	error = nfs_lookup(dvp, nm, &vp, (struct pathname *) NULL, 0,
	    (struct vnode *) NULL, cr);

	if (error == 0 && vp != NULL)
		if (vp->v_type == VDIR && !suser(cr)) {
			VN_RELE(vp);
			return (EPERM);
		}

	/*
	 * Lookup may have returned a non-nfs vnode!
	 * get the real vnode.
	 */
	if (error == 0 && VOP_REALVP(vp, &realvp) == 0) {
		oldvp = vp;
		vp = realvp;
	} else
		oldvp = NULL;

	if (error == 0 && vp != NULL) {
		rnode_t *rp;
		struct vnode *realdvp;

		if (VOP_REALVP(dvp, &realdvp) == 0)	/* XXX - needed? chs */
			dvp = realdvp;			/* XXX - needed? chs */

		/*
		 * We need to flush the name cache so we can
		 * check the real reference count on the vnode
		 */
		dnlc_purge_vp(vp);

		rp = VTOR(vp);
		ASSERT(vp->v_count > 0);
		if ((vp->v_count > 1) && rp->r_unldvp == NULL) {
			tmpname = newname();
			error = do_nfsrename(dvp, nm, dvp, tmpname, cr);
			if (error)
				kmem_free((caddr_t)tmpname, NFS_MAXNAMLEN);
			else {
				VN_HOLD(dvp);
				mutex_enter(&rp->r_statelock);
				rp->r_unldvp = dvp;
				rp->r_unlname = tmpname;
				if (rp->r_unlcred != NULL)
					crfree(rp->r_unlcred);
				crhold(cr);
				rp->r_unlcred = cr;
				mutex_exit(&rp->r_statelock);
			}
		} else {
			mutex_enter(&rp->r_statelock);
			rp->r_flags &= ~RDIRTY;
			mutex_exit(&rp->r_statelock);

			/*
			 * Toss all pages
			 */
			if (vp->v_type != VCHR) {
				(void) pvn_vplist_dirty(vp, 0, nfs_putapage,
					B_INVAL | B_TRUNC, CRED());
			}

			setdiropargs(&da, nm, dvp);
			douprintf = 1;
			error = rfscall(VTOMI(dvp), RFS_REMOVE, xdr_diropargs,
					(caddr_t)&da, xdr_enum,
					(caddr_t)&status, cr, &douprintf);
			PURGE_ATTRCACHE(dvp);	/* mod time changed */
			PURGE_ATTRCACHE(vp);	/* link count changed */
			PURGE_STALE_FH(error ? error : geterrno(status), dvp);
		}
		if (oldvp) {
			VN_RELE(oldvp);
		} else {
			VN_RELE(vp);
		}
	}
	if (error == 0)
		error = geterrno(status);

	return (error);
}

STATIC int
nfs_link(tdvp, svp, tnm, cr)
	struct vnode *tdvp;
	struct vnode *svp;
	char *tnm;
	cred_t *cr;
{
	register int error;
	struct nfslinkargs args;
	enum nfsstat status;
	struct vnode *realvp;
	int douprintf;

	if (VOP_REALVP(svp, &realvp) == 0)
		svp = realvp;

	args.la_from = *VTOFH(svp);
	setdiropargs(&args.la_to, tnm, tdvp);
	douprintf = 1;
	error = rfscall(VTOMI(svp), RFS_LINK, xdr_linkargs, (caddr_t)&args,
			xdr_enum, (caddr_t)&status, cr, &douprintf);
	PURGE_ATTRCACHE(tdvp);	/* mod time changed */
	PURGE_ATTRCACHE(svp);	/* link count changed */
	if (!error) {
		error = geterrno(status);
		PURGE_STALE_FH(error, svp);
		PURGE_STALE_FH(error, tdvp);
	}
	return (error);
}


STATIC int
nfs_rename(odvp, onm, ndvp, nnm, cr)
	struct vnode *odvp;
	char *onm;
	struct vnode *ndvp;
	char *nnm;
	cred_t *cr;
{
	struct vnode *realvp;

	if (VOP_REALVP(ndvp, &realvp) == 0)
		ndvp = realvp;

	return (do_nfsrename(odvp, onm, ndvp, nnm, cr));
}

/*
 * do_nfsrename does the real work of renaming in NFS.
 * The caller should already have locked the rnode.
 */

STATIC int
do_nfsrename(odvp, onm, ndvp, nnm, cr)
	struct vnode *odvp;
	char *onm;
	struct vnode *ndvp;
	char *nnm;
	cred_t *cr;
{
	int error;
	enum nfsstat status;
	struct nfsrnmargs args;
	int douprintf;

	if (!strcmp(onm, ".") || !strcmp(onm, "..") || !strcmp(nnm, ".") ||
	    !strcmp (nnm, "..")) {
		error = EINVAL;
	} else {
		dnlc_remove(odvp, onm);
		dnlc_remove(ndvp, nnm);
		setdiropargs(&args.rna_from, onm, odvp);
		setdiropargs(&args.rna_to, nnm, ndvp);
		douprintf = 1;
		error = rfscall(VTOMI(odvp), RFS_RENAME, xdr_rnmargs,
				(caddr_t)&args, xdr_enum, (caddr_t)&status,
				cr, &douprintf);
		PURGE_ATTRCACHE(odvp);	/* mod time changed */
		PURGE_ATTRCACHE(ndvp);	/* mod time changed */
		if (!error) {
			error = geterrno(status);
			PURGE_STALE_FH(error, odvp);
			PURGE_STALE_FH(error, ndvp);
		}
	}

	return (error);
}

STATIC int
nfs_mkdir(dvp, nm, va, vpp, cr)
	struct vnode *dvp;
	char *nm;
	register struct vattr *va;
	struct vnode **vpp;
	cred_t *cr;
{
	int error;
	struct nfscreatargs args;
	struct nfsdiropres *dr;
	int douprintf;

	dr = (struct  nfsdiropres *)kmem_alloc(sizeof (*dr), KM_SLEEP);
	setdiropargs(&args.ca_da, nm, dvp);

	/*
	 * Decide what the group-id and set-gid bit of the created directory
	 * should be.  May have to do a setattr to get the gid right.
	 */
	va->va_gid = (short) setdirgid(dvp, cr);
	va->va_mode = (u_short) setdirmode(dvp, va->va_mode);
	va->va_mask |= AT_MODE|AT_GID;

	vattr_to_sattr(va, &args.ca_sa);
	dnlc_remove(dvp, nm);
	douprintf = 1;
	error = rfscall(VTOMI(dvp), RFS_MKDIR, xdr_creatargs, (caddr_t)&args,
			xdr_diropres, (caddr_t)dr, cr, &douprintf);
	PURGE_ATTRCACHE(dvp);	/* mod time changed */
	if (!error) {
		error = geterrno(dr->dr_status);
		PURGE_STALE_FH(error, dvp);
	}
	if (!error) {
		short gid;

		/*
		 * The attributes returned by RFS_MKDIR are now correct and
		 * may be safely used by the clients.
		 */
		*vpp = makenfsnode(&dr->dr_fhandle, &dr->dr_attr, dvp->v_vfsp);
		PURGE_ATTRCACHE(*vpp);

		if (nfs_dnlc && (VTOMI(*vpp)->mi_noac == 0))
			dnlc_enter(dvp, nm, *vpp, cr);

		/*
		 * Make sure the gid was set correctly.
		 * If not, try to set it (but don't lose
		 * any sleep over it).
		 */
		gid = va->va_gid;
		nattr_to_vattr(*vpp, &dr->dr_attr, va);
		if (gid != va->va_gid) {
			va->va_mask = AT_GID;
			va->va_gid = gid;
			(void) nfs_setattr(*vpp, va, 0, cr);
		}
	} else
		*vpp = (struct vnode *)0;

	kmem_free((caddr_t)dr, sizeof (*dr));

	return (error);
}

STATIC int
nfs_rmdir(dvp, nm, cdir, cr)
	struct vnode *dvp;
	char *nm;
	struct vnode *cdir;
	cred_t *cr;
{
	int error;
	enum nfsstat status;
	struct nfsdiropargs da;
	struct vnode *vp;
	int douprintf;

	/*
	 *	Attempt to prevent a rmdir(".") from succeeding
	 */
	if (error = VOP_LOOKUP(dvp, nm, &vp, (struct pathname *) 0, 0,
	    (struct vnode *) 0, cr))
		return (error);
	else {
		if (VN_CMP(vp, cdir)) {
			VN_RELE(vp);
			return (EINVAL);
		} else
			VN_RELE(vp);
	}

	setdiropargs(&da, nm, dvp);
	dnlc_purge_vp(dvp);
	douprintf = 1;
	error = rfscall(VTOMI(dvp), RFS_RMDIR, xdr_diropargs, (caddr_t)&da,
			xdr_enum, (caddr_t)&status, cr, &douprintf);
	PURGE_ATTRCACHE(dvp);	/* mod time changed */
	if (!error) {
		error = geterrno(status);
		if (error == NFSERR_NOTEMPTY)
			error = NFSERR_EXIST;
		PURGE_STALE_FH(error, dvp);
	}
	return (error);
}

STATIC int
nfs_symlink(dvp, lnm, tva, tnm, cr)
	struct vnode *dvp;
	char *lnm;
	struct vattr *tva;
	char *tnm;
	cred_t *cr;
{
	int error;
	struct nfsslargs args;
	enum nfsstat status;
	int douprintf;

	setdiropargs(&args.sla_from, lnm, dvp);
	vattr_to_sattr(tva, &args.sla_sa);
	args.sla_tnm = tnm;
	douprintf = 1;
	error = rfscall(VTOMI(dvp), RFS_SYMLINK, xdr_slargs, (caddr_t)&args,
			xdr_enum, (caddr_t)&status, cr, &douprintf);
	PURGE_ATTRCACHE(dvp);	/* mod time changed */
	if (!error) {
		error = geterrno(status);
		PURGE_STALE_FH(error, dvp);
	}

	return (error);
}

/*
 * Read directory entries.
 * There are some weird things to look out for here.  The uio_offset
 * field is either 0 or it is the offset returned from a previous
 * readdir.  It is an opaque value used by the server to find the
 * correct directory block to read. The count field is the number
 * of blocks to read on the server.  This is advisory only, the server
 * may return only one block's worth of entries.  Entries may be compressed
 * on the server.
 */
STATIC int
nfs_readdir(vp, uiop, cr, eofp)
	struct vnode *vp;
	register struct uio *uiop;
	cred_t *cr;
	int *eofp;
{
	struct iovec *iovp;
	struct nfsrddirargs rda;
	struct nfsrddirres  rd;
	rnode_t *rp;
	mntinfo_t *mi;
	unsigned alloc_count, count;
	int error = 0;
	int douprintf;

	if (eofp)
		*eofp = 0;
	rp = VTOR(vp);
	mutex_enter(&rp->r_statelock);
	if ((rp->r_size == (u_long) uiop->uio_offset) &&
	    (rp->r_flags & REOF) && (hrestime.tv_sec < rp->r_attrtime.tv_sec)) {
		mutex_exit(&rp->r_statelock);
		if (eofp)
			*eofp = 1;
		return (0);
	} else
		mutex_exit(&rp->r_statelock);

	iovp = uiop->uio_iov;
	alloc_count = count = iovp->iov_len;

	/*
	 *	UGLINESS: SunOS 3.2 servers apparently cannot always handle an
	 *	RFS_READDIR request with rda_count set to more than 0x400. So
	 *	we reduce the request size here purely for compatibility.
	 */
	if (count > 0x400)
		count = 0x400;

	mi = VTOMI(vp);

	/*
	 * XXX We should do some kind of test for count >= DEV_BSIZE
	 */
	if (uiop->uio_iovcnt != 1)
		return (EINVAL);

	rda.rda_offset = uiop->uio_offset;
	rd.rd_entries = (struct dirent *)kmem_alloc(alloc_count, KM_SLEEP);
	rda.rda_fh = *VTOFH(vp);
	douprintf = 1;
	do {
		count = MIN(count, mi->mi_curread);
		rda.rda_count = count;
		rd.rd_size = count;
		error = rfscall(mi, RFS_READDIR, xdr_rddirargs, (caddr_t)&rda,
				xdr_getrddirres, (caddr_t)&rd, cr, &douprintf);
	} while (error == ENFS_TRYAGAIN);

	if (!error) {
		error = geterrno(rd.rd_status);
		PURGE_STALE_FH(error, vp);
	}
	if (!error) {
		/*
		 * move dir entries to user land
		 */
		if (rd.rd_size) {
			error = uiomove((caddr_t)rd.rd_entries,
			    (long)rd.rd_size, UIO_READ, uiop);
			rda.rda_offset = rd.rd_offset;
			uiop->uio_offset = rd.rd_offset;
		}
		if (rd.rd_eof) {
			mutex_enter(&rp->r_statelock);
			rp->r_flags |= REOF;
			mutex_exit(&rp->r_statelock);
			rp->r_size = uiop->uio_offset;
			if (!error && eofp)
				*eofp = 1;
		}
	}
	kmem_free((caddr_t)rd.rd_entries, alloc_count);

	return (error);
}

STATIC int
nfs_bio(bp)
	register struct buf *bp;
{
	register rnode_t *rp = VTOR(bp->b_vp);
	struct vattr va;
	long count;
	int error;
	int read = bp->b_flags & B_READ;

	if (read) {
		error = bp->b_error = nfsread(bp->b_vp, bp->b_un.b_addr,
		    (u_int)dbtob(bp->b_blkno), (long)bp->b_bcount,
		    (long *)&bp->b_resid, rp->r_cred, &va);
		if (!error) {
			if (bp->b_resid) {
				/*
				 * Didn't get it all because we hit EOF,
				 * zero all the memory beyond the EOF.
				 */
				/* bzero(rdaddr + */
				bzero(bp->b_un.b_addr +
				    (bp->b_bcount - bp->b_resid),
				    (u_int)bp->b_resid);
			}
			if (bp->b_resid == bp->b_bcount &&
			    dbtob(bp->b_blkno) >= rp->r_size) {
				/*
				 * We didn't read anything at all as we are
				 * past EOF.  Return an error indicator back
				 * but don't destroy the pages (yet).
				 */
				error = NFS_EOF;
			}
		}
	} else {
		/*
		 * If the write fails all future writes will get
		 * an error until the file is closed or munmapped.
		 */
		/*
		 * Fix to make writes to the middle of a file succeed
		 * if the remote filesystem is full. Fix also in place in
		 * rwvp(). - 1030884
		 */
		if (rp->r_error == 0 || rp->r_error == ENOSPC) {
			count = MIN(bp->b_bcount, rp->r_size -
			    dbtob(bp->b_blkno));
			if (count < 0)
				cmn_err(CE_PANIC, "nfs_bio: write count < 0");
			if (rp->r_error == ENOSPC &&
			    (count + dbtob(bp->b_blkno) > rp->r_attr.va_size)) {
				error = bp->b_error = rp->r_error;
			} else {
				rp->r_error = error = bp->b_error =
					nfswrite(bp->b_vp, bp->b_un.b_addr,
					    (u_int)dbtob(bp->b_blkno), count,
						rp->r_cred);
			}
		} else
			error = bp->b_error = rp->r_error;
	}

	if (!error && read) {
		mutex_enter(&rp->r_statelock);
		if (!CACHE_VALID(rp, va.va_mtime, va.va_size)) {
			mutex_exit(&rp->r_statelock);
			/*
			 * read, if cache is not valid mark this bp
			 * with an error so it will be freed by pvn_done
			 * and return a special error, NFS_CACHEINVALERR,
			 * so caller can flush caches and re-do the operation.
			 */
			error = NFS_CACHEINVALERR;
			bp->b_error = EINVAL;
		} else {
			mutex_exit(&rp->r_statelock);
			nfs_attrcache_va(RTOV(rp), &va);
		}
	}

	if (error != 0 && error != NFS_EOF)
		bp->b_flags |= B_ERROR;

	return (error);
}

/* ARGSUSED */
STATIC int
nfs_fid(vp, fidpp)
	struct vnode *vp;
	struct fid **fidpp;
{
	return (ENOSYS);
}

STATIC void
nfs_rwlock(vp, write_lock)
	struct vnode *vp;
	int write_lock;
{
	rnode_t *rp = VTOR(vp);

	if (write_lock)
		rw_enter(&rp->r_rwlock, RW_WRITER);
	else
		rw_enter(&rp->r_rwlock, RW_READER);
}

/* ARGSUSED */
STATIC void
nfs_rwunlock(vp, write_lock)
	struct vnode *vp;
	int write_lock;
{
	rnode_t *rp = VTOR(vp);

	rw_exit(&rp->r_rwlock);
}

/* ARGSUSED */
STATIC int
nfs_seek(vp, ooff, noffp)
	struct vnode *vp;
	offset_t ooff;
	offset_t *noffp;
{
	return ((*noffp < 0 || *noffp > MAXOFF_T) ? EINVAL : 0);
}

int nfs_nra = 1;	/* number of pages to read ahead */
int nfs_lostpage;	/* number of times we lost original page */

void
nfs_setra(ra)
	int ra;
{
	nfs_nra = ra;
}


/*
 * Return all the pages from [off..off+len) in file
 */
STATIC int
nfs_getpage(vp, off, len, protp, pl, plsz, seg, addr, rw, cr)
	struct vnode *vp;
	offset_t off;
	u_int len;
	u_int *protp;
	struct page *pl[];
	u_int plsz;
	struct seg *seg;
	caddr_t addr;
	enum seg_rw rw;
	cred_t *cr;
{
	rnode_t *rp = VTOR(vp);
	int error;

	if (vp->v_flag & VNOMAP)
		return (ENOSYS);

	if (protp != NULL)
		*protp = PROT_ALL;

	mutex_enter(&rp->r_statelock);
	if (rp->r_cred == NULL) {
		crhold(cr);
		rp->r_cred = cr;
	}
	mutex_exit(&rp->r_statelock);

	/*
	 * Now valididate that the caches are up to date.
	 */
	(void) nfs_validate_caches(vp, rp->r_cred);

retry:
	/*
	 * If we are getting called as a side effect of an nfs_write()
	 * operation the local file size might not be extended yet.
	 * In this case we want to be able to return pages of zeroes.
	 */
	if ((u_int)off + len > rp->r_size + PAGEOFFSET && seg != segkmap)
		return (EFAULT);		/* beyond EOF */

	if (len <= PAGESIZE)
		error = nfs_getapage(vp, (u_int)off, len, protp, pl, plsz,
		    seg, addr, rw, cr);
	else
		error = pvn_getpages(nfs_getapage, vp, (u_int)off, len, protp,
		    pl, plsz, seg, addr, rw, cr);

	switch (error) {
	case NFS_CACHEINVALERR:
	case NFS_EOF:
		nfs_purge_caches(vp);
		goto retry;
	case ESTALE:
		PURGE_STALE_FH(error, vp);
	}

	return (error);
}

/*
 * Called from pvn_getpages or nfs_getpage to get a particular page.
 */
/*ARGSUSED*/
STATIC int
nfs_getapage(vp, off, len, protp, pl, plsz, seg, addr, rw, cr)
	struct vnode *vp;
	u_int off;
	u_int len;
	u_int *protp;
	struct page *pl[];
	u_int plsz;
	struct seg *seg;
	caddr_t addr;
	enum seg_rw rw;
	cred_t *cr;
{
	register rnode_t *rp;
	register u_int bsize;
	struct buf *bp;
	struct page *pp;
	daddr_t lbn;
	u_int io_off, io_len;
	u_int blksize, blkoff;
	int error;
	int readahead;
	int pagefound;

	rp = VTOR(vp);
	bsize = MAX(vp->v_vfsp->vfs_bsize, PAGESIZE);

reread:
	bp = NULL;
	pp = NULL;
	pagefound = 0;

	if (pl != NULL)
		pl[0] = NULL;

	error = 0;
	lbn = off / bsize;
	blkoff = lbn * bsize;

	/*
	 * We only do one readahead regardless of what the nfs_nra field is.
	 */
	if (!(vp->v_flag & VNOCACHE) && (rp->r_nextr == off || off == 0))
		readahead = nfs_nra;
	else
		readahead = 0;

	/*
	 * Queueing up the readahead before doing the synchronous read
	 * results in a significant increase in read thruput because of the
	 * increased parallelism between the async threads and the process
	 * context
	 *
	 * We call nfs_async_readahead() to queue up the request for async
	 * readahead only when the faulting offset is a MAXBSIZE multiple,
	 * this is to avoid queueing up a request twice, the second time
	 * when we fault on offset + PAGESIZE.
	 *
	 * Note that we use segkmap as the segment to do the pvn_read_kluster,
	 * instead of the segment that we got the fault in. When the readahead
	 * is scheduled, the faulting process may not even be in existence, so
	 * we use a segment that we know will always be there.
	 */
	if (readahead > 0 && blkoff + bsize < rp->r_size &&
	    (off & (MAXBSIZE - 1)) == 0 && rw != S_CREATE) {
		nfs_async_readahead(vp, blkoff + bsize, seg,
			addr + (blkoff + bsize - off), cr);
	}

again:
	if ((pagefound = page_exists(vp, off)) == 0) {
		if (pl == NULL) {
			nfs_async_readahead(vp, blkoff, seg, addr, cr);
		} else if (rw == S_CREATE) {
			/*
			 * Block for this page is not allocated, or the offset
			 * is beyond the current allocation size, or we're
			 * allocating a swap slot and the page was not found,
			 * so allocate it and return a zero page.
			 */
			if ((pp = page_create(vp, off,
			    PAGESIZE, PG_WAIT)) == NULL) {
				cmn_err(CE_PANIC, "nfs_getapage: page_create");
			}
			io_len = PAGESIZE;
			rp->r_nextr = off + PAGESIZE;
		} else {
			/*
			 * Need to go to server to get a block
			 */
			mutex_enter(&rp->r_statelock);
			if (blkoff < rp->r_size &&
			    blkoff + bsize > rp->r_size) {
				/*
				 * If less than a block left in
				 * file read less than a block.
				 */
				if (rp->r_size <= off) {
					/*
					 * Trying to access beyond EOF,
					 * set up to get at least one page.
					 */
					blksize = off + PAGESIZE - blkoff;
				} else {
					blksize = rp->r_size - blkoff;
				}
			} else
				blksize = bsize;
			mutex_exit(&rp->r_statelock);

			pp = pvn_read_kluster(vp, off, seg, addr, &io_off,
			    &io_len, blkoff, blksize, 0);

			/*
			 * Some other thread has entered the page,
			 * so just use it.
			 */
			if (pp == NULL) {
				goto again;
			}

			/*
			 * Now round the request size up to page boundaries.
			 * This ensures that the entire page will be
			 * initialized to zeroes if EOF is encountered.
			 */
			io_len = ptob(btopr(io_len));

			bp = pageio_setup(pp, io_len, vp, B_READ);

			/*
			 * pageio_setup should have set b_addr to 0.  This
			 * is correct since we want to do I/O on a page
			 * boundary.  bp_mapin will use this addr to calculate
			 * an offset, and then set b_addr to the kernel virtual
			 * address it allocated for us.
			 */
			ASSERT(bp->b_un.b_addr == 0);

			bp->b_blkno = btodb(io_off);
			bp->b_dev = 0;
			bp->b_edev = 0;
			bp_mapin(bp);

			/*
			 * If doing a write beyond what we believe is EOF,
			 * don't bother trying to read the pages from the
			 * server, we'll just zero the pages here.  We
			 * don't check that the rw flag is S_WRITE here
			 * because some implementations may attempt a
			 * read access to the buffer before copying data.
			 */
			if (io_off >= rp->r_size && seg == segkmap)
				bzero(bp->b_un.b_addr, io_len);
			else
				error = nfs_bio(bp);

			/*
			 * Unmap the buffer before freeing it.
			 */
			bp_mapout(bp);
			pageio_done(bp);

			if (error == NFS_EOF) {
				/*
				 * If doing a write system call just return
				 * zeroed pages, else user tried to get pages
				 * beyond EOF, return error.  We don't check
				 * that the rw flag is S_WRITE here because
				 * some implementations may attempt a read
				 * access to the buffer before copying data.
				 */
				if (seg == segkmap)
					error = 0;
				else
					error = EFAULT;
			}

			rp->r_nextr = io_off + io_len;
		}
	}

out:
	if (pl == NULL)
		return (error);

	if (error) {
		if (pp != NULL)
			pvn_read_done(pp, B_ERROR);
		return (error);
	}

	if (pagefound != 0) {
		se_t se = (rw == S_CREATE ? SE_EXCL : SE_SHARED);

		/*
		 * Page exists in the cache, acquire the appropriate lock.
		 * If this fails, drop the readers lock on the rnode and
		 * start all over again.
		 */

		if ((pp = page_lookup(vp, off, se)) == NULL) {
			nfs_lostpage++;
			goto reread;
		}
		pl[0] = pp;
		pl[1] = NULL;
		rp->r_nextr = off + PAGESIZE;
		return (0);
	}

	if (pp != NULL)
		pvn_plist_init(pp, pl, plsz, off, io_len, rw);

	return (error);
}

STATIC void
nfs_readahead(vp, blkoff, addr, seg)
	vnode_t *vp;
	u_int blkoff;
	caddr_t addr;
	struct seg *seg;
{
	struct page *pp;
	u_int io_off, io_len;
	struct buf *bp;
	register u_int bsize, blksize;
	register rnode_t *rp = VTOR(vp);

	bsize = MAX(vp->v_vfsp->vfs_bsize, PAGESIZE);

	mutex_enter(&rp->r_statelock);
	if (blkoff < rp->r_size && blkoff + bsize > rp->r_size) {
		/*
		 * If less than a block left in file read less
		 * than a block.
		 */
		blksize = rp->r_size - blkoff;
	} else
		blksize = bsize;
	mutex_exit(&rp->r_statelock);

	pp = pvn_read_kluster(vp, blkoff, segkmap, addr, &io_off, &io_len,
				blkoff, blksize, 1);
	/*
	 * The isra flag passed to the kluster function is 1, we may have
	 * gotten a return value of NULL for a variety of reasons (# of free
	 * pages < minfree, someone entered the page on the vnode etc). In all
	 * cases, we want to punt on the readahead.
	 */
	if (pp == NULL)
		return;

	/*
	 * Now round the request size up to page boundaries.
	 * This ensures that the entire page will be
	 * initialized to zeroes if EOF is encountered.
	 */
	io_len = ptob(btopr(io_len));

	bp = pageio_setup(pp, io_len, vp, B_READ);
	/*
	 * pageio_setup should have set b_addr to 0.  This is correct since
	 * we want to do I/O on a page boundary. bp_mapin() will use this addr
	 * to calculate an offset, and then set b_addr to the kernel virtual
	 * address it allocated for us.
	 */
	ASSERT(bp->b_un.b_addr == 0);
	bp->b_dev = 0;
	bp->b_edev = 0;
	bp->b_blkno = btodb(io_off);
	bp_mapin(bp);

	/*
	 * If doing a write beyond what we believe is EOF, don't bother trying
	 * to read the pages from the server, we'll just zero the pages here.
	 * We don't check that the rw flag is S_WRITE here because some
	 * implementations may attempt a read access to the buffer before
	 * copying data.
	 */
	if (io_off >= rp->r_size && seg == segkmap) {
		bzero(bp->b_un.b_addr, io_len);
	} else {
		(void) nfs_bio(bp);
	}

	/*
	 * Unmap the buffer before freeing it.
	 */
	bp_mapout(bp);
	pvn_read_done(bp->b_pages, bp->b_flags);
	pageio_done(bp);
}

static	int	nfs_async_count = 0;	/* number of pending async reqs */
static	int	nfs_maxasynccount = 100;	/* max number of async reqs */
/*
 * nfs_async_readahead() gets called from nfs_getapage().
 * We queue up the necessary information to do a readahead in the async queue
 * and return.
 * We punt on doing the read ahead if we run out of memory trying to allocate
 * an async buffer, can't create an async thread or if an unmount is in
 * progress.
 */
STATIC void
nfs_async_readahead(vp, blkoff, seg, addr, cr)
	struct vnode *vp;
	u_int blkoff;
	struct seg *seg;
	caddr_t addr;
	cred_t *cr;
{
	mntinfo_t *mi = VTOMI(vp);
	struct nfs_async_reqs *args;

	if (mi->mi_flag & NFS_UNMOUNT_INPROGRESS)
		return;
	/*
	 * If addr falls in a different segment, don't bother doing readahead.
	 */
	if (addr >= seg->s_base + seg->s_size)
		return;
	/*
	 * If we can't allocate a request structure, punt on the readahead.
	 */
	if ((args = (struct nfs_async_reqs *)
	    kmem_zalloc(sizeof (*args), KM_NOSLEEP)) == NULL)
		return;
	/*
	 * If asyncio has been disabled, don't bother readahead.
	 */
	if (nfs_async_threads == 0)
		return;
        /*
	 * If there are too many pending async requests already, just return.
	 */
	if (nfs_async_count > nfs_maxasynccount)
		return;
        /*
	 * Check if we can/should create an async thread.
	 * If we should but can't create a thread, punt on the readahead.
	 */
	mutex_enter(&mi->mi_async_lock);
	if (mi->mi_rthreads < (u_short) nfs_async_threads) {
		if (thread_create(NULL, NULL, nfs_async_start,
		    (caddr_t)vp->v_vfsp, 0, &p0, TS_RUN, 60) == NULL) {
			mutex_exit(&mi->mi_async_lock);
			kmem_free((caddr_t)args, sizeof (*args));
			return;
		}
		mi->mi_rthreads++;
	}
	args->a_rw = NFS_READ_AHEAD;
	VN_HOLD(vp);
	args->a_vp = vp;
        /*
	 * Hold the credentials structure.
	 */
	ASSERT(cr != NULL);
	crhold(cr);
	args->a_cred = cr;
	args->a_nfs_blkoff = blkoff;
	args->a_nfs_seg = seg;
	args->a_nfs_addr = addr;
        /*
	 * Link request structure into the async list and
	 * wakeup async thread to do the i/o.
	 */
	if (mi->mi_async_reqs == NULL) {
		mi->mi_async_reqs = args;
		mi->mi_async_tail = args;
	} else {
		mi->mi_async_tail->a_next = args;
		mi->mi_async_tail = args;
	}
	nfs_async_count++;
	cv_signal(&mi->mi_async_reqs_cv);
	mutex_exit(&mi->mi_async_lock);
}

/*
 * Flags are composed of {B_INVAL, B_FREE, B_DONTNEED, B_FORCE}
 * If len == 0, do from off to EOF.
 *
 * The normal cases should be len == 0 & off == 0 (entire vp list),
 * len == MAXBSIZE (from segmap_release actions), and len == PAGESIZE
 * (from pageout).
 */
int
nfs_putpage(vp, off, len, flags, cr)
	struct vnode *vp;
	offset_t off;
	u_int len;
	int flags;
	cred_t *cr;
{
	int error = 0;

	ASSERT(vp->v_count != 0);
	ASSERT(cr != NULL);

	/*
	 * XXX - Why should this check be made here?
	 */
	if (vp->v_flag & VNOMAP)
		return (ENOSYS);

	if (len == 0 && (flags & B_INVAL) == 0 &&
	    (vp->v_vfsp->vfs_flag & VFS_RDONLY))
		return (0);

	/*
	 * If this rnode is on the free list, then don't queue it up
	 * for async I/O.  Otherwise, we'll have an rnode that's sitting
	 * on the free list and has a non-zero reference count.  The
	 * assumption being that rnodes on the free list have no dirty
	 * pages and are not held.  -- 1071726
	 */
	if ((VTOR(vp)->r_freef != NULL) || (VTOR(vp)->r_freeb != NULL))
		return (0);

	/*
	 * Queue up all async requests since they are now
	 * handled by async daemon(s).
	 */
	if (flags & B_ASYNC)
		error = nfs_async_putpage(vp, off, len, flags, cr);
	else
		error = nfs_putpages(vp, off, len, flags, cr);

	return (error);
}

nfs_putpages(vp, off, len, flags, cr)
	struct vnode *vp;
	offset_t off;
	u_int len;
	int flags;
	cred_t *cr;
{
	register rnode_t *rp;
	register struct page *pp;
	register u_int eoff;
	u_int io_off;
	u_int io_len = 0;
	int error = 0;

	/*
	 * Acquire the readers/write rnode lock before locking
	 * any pages in this rnode.  If we locked the page
	 * first (here) and then the rnode (in nfs_putapage), we'd
	 * create a potential deadlock situation with other code
	 * (nfs_getapage) that locks the rnode first, then the page.
	 * The rnode lock is held during i/o.  Normally only the
	 * readers version of the rnode lock is held, so other
	 * processes can access the file at the same time.  When
	 * doing putpage operations that apply to the entire file
	 * (i.e., len == 0), the write version of the rnode is held
	 * to make sure only one such operation is going on at any
	 * instant.
	 */
	rp = VTOR(vp);

	if (vp->v_pages == NULL || (vp->v_type == VCHR)) {
			/*
			 * Fix bug 1047557,
			 * The reason this condition is taken out
			 * is because it's possible that the rnode
			 * doesn't have the attributes up to date.
			 * Thus old pages might not be deleted.
			 */
			/* || (off >= rp->r_size)) */
		return (0);
	}

again:
	if (len == 0) {
		/*
		 * Search the entire vp list for pages >= off, and flush
		 * the dirty pages.
		 */
		error = pvn_vplist_dirty(vp, (u_int)off, nfs_putapage,
		    flags, cr);
	} else {
		/*
		 * Do a range from [off...off + len) looking for pages
		 * to deal with.
		 */
		eoff = (u_int)off + len;
		for (io_off = (u_int)off; io_off < eoff && io_off < rp->r_size;
		    io_off += io_len) {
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
				error = nfs_putapage(vp, pp, &io_off, &io_len,
				    flags, cr);
				if (error != 0)
					break;
				/*
				 * "io_off" and "io_len" are returned as
				 * the range of pages we actually wrote.
				 * This allows us to skip ahead more quickly
				 * since several pages may've been dealt
				 * with by this iteration of the loop.
				 */
			}
		}
	}

	if (error == 0 && off == 0 && (len == 0 || len >= rp->r_size)) {
		mutex_enter(&rp->r_statelock);
		rp->r_flags &= ~RDIRTY;
		mutex_exit(&rp->r_statelock);
	}

	return (error);
}

/*
 * Write out a single page, possibly klustering adjacent dirty pages.
 */
int
nfs_putapage(vp, pp, offp, lenp, flags, cr)
	struct vnode *vp;
	page_t *pp;
	u_int *offp, *lenp;		/* return values */
	int flags;
	cred_t *cr;
{
	register rnode_t *rp;
	u_int io_off, io_len;
	u_int lbn, lbn_off;
	u_int bsize;
	int error;

	rp = VTOR(vp);
	ASSERT(!(vp->v_vfsp->vfs_flag & VFS_RDONLY));
	ASSERT(pp != NULL);
	ASSERT(cr != NULL);

	bsize = MAX(vp->v_vfsp->vfs_bsize, PAGESIZE);
	lbn = pp->p_offset / bsize;
	lbn_off = lbn * bsize;

	/*
	 * Find a kluster that fits in one block, or in
	 * one page if pages are bigger than blocks.  If
	 * there is less file space allocated than a whole
	 * page, we'll shorten the i/o request below.
	 */
	pp = pvn_write_kluster(vp, pp, &io_off, &io_len, lbn_off,
	    roundup(bsize, PAGESIZE), flags);

	/*
	 * pvn_write_kluster shouldn't have returned a page with offset
	 * behind the original page we were given.  Verify that.
	 */
	ASSERT((pp->p_offset/bsize) >= lbn);

	/*
	 * Destroy read ahead value (since we are really going to write)
	 * and save credentials for async writes.
	 */
	rp->r_nextr = 0;
	mutex_enter(&rp->r_statelock);
	if (rp->r_cred == NULL) {
		crhold(cr);
		rp->r_cred = cr;
	}
	mutex_exit(&rp->r_statelock);

	/*
	 * Now pp will have the list of kept dirty pages marked for
	 * write back.  It will also handle invalidation and freeing
	 * of pages that are not dirty.  Check for page length rounding
	 * problems.
	 */
	if (io_off + io_len > lbn_off + bsize) {
		ASSERT((io_off+io_len) - (lbn_off+bsize) < PAGESIZE);
		io_len = lbn_off + bsize - io_off;
	}

	error = nfs_writelbn(rp, pp, io_off, io_len, flags);
	pvn_write_done(pp, ((error) ? B_ERROR : 0) | B_WRITE | flags);

	if (offp)
		*offp = io_off;
	if (lenp)
		*lenp = io_len;
	return (error);
}

static int
nfs_async_putpage(vp, off, len, flags, cr)
	struct vnode *vp;
	offset_t off;
	u_int len;
	int flags;
	cred_t *cr;
{
	mntinfo_t *mi;
	struct nfs_async_reqs *args;

	ASSERT(flags & B_ASYNC);
	ASSERT(vp->v_vfsp != NULL);

	mi = VTOMI(vp);

	/*
	 * Make a synchronous request if this file system is being unmounted.
	 */
	if (mi->mi_flag & NFS_UNMOUNT_INPROGRESS) {
		flags &= ~B_ASYNC;
		return (nfs_putpages(vp, off, len, flags, cr));
	}

	/*
	 * If asyncio has been disabled, then make a synchronous request.
	 */
	if (nfs_async_threads == 0) {
		flags &= ~B_ASYNC;
		return (nfs_putpages(vp, off, len, flags, cr));
	}

	/*
	 * If there are too many pending async requests already,
	 * do it synchronously.
	 */
	if (nfs_async_count > nfs_maxasynccount) {
		flags &= ~B_ASYNC;
		return (nfs_putpages(vp, off, len, flags, cr));
	}

	/*
	 * If we can't allocate a request structure, do the putpage
	 * operation synchronously in this thread's context.
	 */
	if ((args = (struct nfs_async_reqs *)
	    kmem_alloc(sizeof (*args), KM_NOSLEEP)) == NULL) {
		flags &= ~B_ASYNC;
		return (nfs_putpages(vp, off, len, flags, cr));
	}

	/*
	 * Check if we can/should create an async thread.
	 * If we should but can't create a thread, do the I/O synchronously.
	 */
	mutex_enter(&mi->mi_async_lock);
	if (mi->mi_rthreads < (u_short) nfs_async_threads) {
		if (thread_create(NULL, NULL, nfs_async_start,
		    (caddr_t) vp->v_vfsp, 0, &p0, TS_RUN, 60) == NULL) {
			mutex_exit(&mi->mi_async_lock);
			kmem_free((caddr_t) args, sizeof (*args));
			flags &= ~B_ASYNC;
			return (nfs_putpages(vp, off, len, flags, cr));
		    }
		    mi->mi_rthreads++;
	}

	/*
	 * Prevent the vnode from being freed since this
	 * is an async request.
	 */
	VN_HOLD(vp);
	args->a_rw = NFS_WRITE_BEHIND;
	args->a_vp = vp;
	args->a_nfs_off = off;
	args->a_nfs_len = len;
	args->a_nfs_flags = (flags & ~B_ASYNC);
	args->a_next = NULL;

	/*
	 * Hold the credentials structure.
	 */
	ASSERT(cr != NULL);
	crhold(cr);
	args->a_cred = cr;

	/*
	 * Link request structure into the async list and
	 * wakeup async thread to do the i/o.
	 */
	if (mi->mi_async_reqs == NULL) {
		mi->mi_async_reqs = args;
		mi->mi_async_tail = args;
	} else {
		mi->mi_async_tail->a_next = args;
		mi->mi_async_tail = args;
	}
	nfs_async_count++;

	(VTOR(vp))->r_iocnt++;
	cv_signal(&mi->mi_async_reqs_cv);
	mutex_exit(&mi->mi_async_lock);
	return (0);
}

void
nfs_async_start(vfsp)
	register struct vfs *vfsp;
{
	struct nfs_async_reqs *args;
	mntinfo_t *mi = VFTOMI(vfsp);
	int time_left = 1;

	/*
	 * Dynamic initialization of nfs_async_timeout to allow nfs to be
	 * built in an implementation independent manner.
	 */
	if (nfs_async_timeout == -1)
		nfs_async_timeout = NFS_ASYNC_TIMEOUT;

	for (;;) {
		mutex_enter(&mi->mi_async_lock);
		while ((args = mi->mi_async_reqs) == NULL) {
			/*
			 * Wakeup thread waiting to unmount the file
			 * system only if all async threads are inactive.
			 *
			 * If we've timed-out and there's nothing to do,
			 * then get rid of this thread.
			 */
			if (mi->mi_flag & NFS_UNMOUNT_INPROGRESS ||
			    time_left <= 0) {
				if (--mi->mi_rthreads == 0)
					cv_signal(&mi->mi_flag_cv);
				mutex_exit(&mi->mi_async_lock);
				thread_exit();
				/* NOTREACHED */
			}
			time_left = cv_timedwait(&mi->mi_async_reqs_cv,
			    &mi->mi_async_lock, nfs_async_timeout + lbolt);
		}
		mi->mi_async_reqs = args->a_next;
		nfs_async_count--;
		mutex_exit(&mi->mi_async_lock);

		/*
		 * Obtain arguments from the async request structure.
		 */
		if (args->a_rw == NFS_READ_AHEAD &&
		    ((mi->mi_flag & NFS_UNMOUNT_INPROGRESS) == 0)) {
			nfs_readahead(args->a_vp, args->a_nfs_blkoff,
					args->a_nfs_addr, args->a_nfs_seg);
		} else if (args->a_rw == NFS_WRITE_BEHIND) {
			ASSERT((args->a_nfs_flags & B_ASYNC) == 0);
			(void) nfs_putpage(args->a_vp, args->a_nfs_off,
					args->a_nfs_len, args->a_nfs_flags,
					args->a_cred);
		}

		if (args->a_rw == NFS_WRITE_BEHIND) {
			mutex_enter(&mi->mi_async_lock);
			(VTOR(args->a_vp))->r_iocnt--;
			mutex_exit(&mi->mi_async_lock);
		}

		/*
		 * Now, release the vnode and free the credentials
		 * structure.
		 */
		VN_RELE(args->a_vp);
		crfree(args->a_cred);
		kmem_free((caddr_t)args, sizeof (*args));
	}
}

void
nfs_async_stop(vfsp)
	register struct vfs *vfsp;
{
	mntinfo_t *mi = VFTOMI(vfsp);

	/*
	 * Wait for all outstanding putpage operations to complete.
	 */
	mutex_enter(&mi->mi_async_lock);
	mi->mi_flag = NFS_UNMOUNT_INPROGRESS;
	cv_broadcast(&mi->mi_async_reqs_cv);
	while (mi->mi_rthreads != 0)
		cv_wait(&mi->mi_flag_cv, &mi->mi_async_lock);
	mutex_exit(&mi->mi_async_lock);
}


STATIC int
nfs_map(vp, off, as, addrp, len, prot, maxprot, flags, cr)
	struct vnode *vp;
	offset_t off;
	struct as *as;
	caddr_t *addrp;
	u_int len;
	u_int prot, maxprot;
	u_int flags;
	cred_t *cr;
{
	struct segvn_crargs vn_a;
	int error;

	if (vp->v_flag & VNOMAP)
		return (ENOSYS);

	if ((int)off < 0 || (int)(off + len) < 0)
		return (EINVAL);

	if (vp->v_type != VREG)
		return (ENODEV);

	/*
	 * Check to see if the vnode is currently marked as not cachable.
	 * If so, we have to refuse the map request as this violates the
	 * don't cache attribute.
	 */
	if (vp->v_flag & VNOCACHE)
		return (EIO);

	/*
	 * If file is being locked, disallow mapping.
	 */
	if (vp->v_filocks != NULL)
		return (EAGAIN);

	as_rangelock(as);
	if ((flags & MAP_FIXED) == 0) {
		map_addr(addrp, len, (off_t)off, 1);
		if (*addrp == NULL) {
			as_rangeunlock(as);
			return (ENOMEM);
		}
	} else {
		/*
		 * User specified address - blow away any previous mappings
		 */
		(void) as_unmap(as, *addrp, len);
	}

	vn_a.vp = vp;
	vn_a.offset = (u_int)off;
	vn_a.type = flags & MAP_TYPE;
	vn_a.prot = (u_char)prot;
	vn_a.maxprot = (u_char)maxprot;
	vn_a.cred = cr;
	vn_a.amp = NULL;

	error = as_map(as, *addrp, len, segvn_create, (caddr_t)&vn_a);
	as_rangeunlock(as);
	return (error);
}

/*ARGSUSED*/
STATIC int
nfs_addmap(vp, off, as, addr, len, prot, maxprot, flags, cr)
	struct vnode *vp;
	offset_t off;
	struct as *as;
	caddr_t addr;
	u_int len;
	u_int prot, maxprot;
	u_int flags;
	cred_t *cr;
{
	if (vp->v_flag & VNOMAP)
		return (ENOSYS);

	/* do nothing - nfs does not keep mapping counts */
	return (0);
}

STATIC int
nfs_cmp(vp1, vp2)
	struct vnode *vp1, *vp2;
{
	return (vp1 == vp2);
}

STATIC int
nfs_frlock(vp, cmd, bfp, flag, offset, cr)
	struct vnode *vp;
	int cmd;
	struct flock *bfp;
	int flag;
	offset_t offset;
	cred_t *cr;
{
	int error;
	lockhandle_t lh;
	short whence;
	struct filock	*new;
	struct filock	*insrtp;
	struct filock	*ptr;
	off_t		tmp_l_end;

	if ((cmd != F_GETLK) && (cmd != F_SETLK) && (cmd != F_SETLKW))
		return (EINVAL);

	switch (bfp->l_type) {
		case F_RDLCK:
			if (!((cmd == F_GETLK) || (cmd == F_RGETLK)) &&
				!(flag & FREAD)) {
					return (EBADF);
			}
			break;

		case F_WRLCK:
			if (!((cmd == F_GETLK) || (cmd == F_RGETLK)) &&
				!(flag & FWRITE)) {
					return (EBADF);
			}
			break;

		case F_UNLCK:
			break;

		default:
			return (EINVAL);
	}
	if (VTOMI(vp)->mi_llock) {
		switch (cmd) {
			case F_RGETLK:
				cmd = F_GETLK;
				break;
			case F_RSETLK:
				cmd = F_SETLK;
				break;
			case F_RSETLKW:
				cmd = F_SETLKW;
				break;
			default:
				break;
		}
		return (fs_frlock(vp, cmd, bfp, flag, offset, cr));
	}

	/*
	 * If we are setting a lock mark the vnode VNOCACHE so the page
	 * cache does not give inconsistent results on locked files shared
	 * between clients.  The VNOCACHE flag is never turned off as long
	 * as the vnode is active because it is hard to figure out when the
	 * last lock is gone.
	 * XXX - what if some already has the vnode mapped in?
	 */
	if ((bfp->l_type != F_UNLCK) && (cmd != F_GETLK)) {
		vp->v_flag |= VNOCACHE;
		error = nfs_putpage(vp, (offset_t) 0, 0, B_INVAL, cr);
		PURGE_ATTRCACHE(vp);
		VTOR(vp)->r_error = error;
	}

	/* Convert start to be relative to beginning of file */
	whence = bfp->l_whence;
	if (error = convoff(vp, bfp, 0, (off_t)offset))
		return (error);

	/* Convert l_len to be the end of the rec lock l_end */
	if (bfp->l_len < 0) {
		bfp->l_start += bfp->l_len;	/* adjust start point */
		bfp->l_len = -(bfp->l_len);	/* absolute value */
	}

	tmp_l_end = bfp->l_start + bfp->l_len - 1;

	/* check for validity */
	if ((bfp->l_start < 0) ||		/* chk for arith. overflow */
	    (bfp->l_len && (bfp->l_start > tmp_l_end)))
		return (EINVAL);

	lh.lh_vp = vp;
	lh.lh_servername = VTOMI(vp)->mi_hostname;
	bcopy((caddr_t)VTOFH(vp), (caddr_t)&lh.lh_id, sizeof (fhandle_t));

	error = klm_lockctl(&lh, bfp, cmd, cr, curproc->p_pid);

	/* Restore l_len */
	if (bfp->l_end == MAXEND)
		bfp->l_len = 0;

	/*
	 * we want to keep track of locking activies on the client side,
	 * so as to do appropriate unlock calls during a close()
	 */
	if ((!error) && (cmd == F_SETLK || cmd == F_SETLKW)) {
		mutex_enter(&nfs_flock_lock);

		/*
		 * filock is ordered in the v_filocks list in ascending
		 * order by unique pid.
		 */
		insrtp = NULL;
		ptr = vp->v_filocks;

		/*
		 * try to find the filock for this pid in the list, and set
		 * the insrtp where a new filock may be inserted if bfp is
		 * a new lock.
		 */
		while (ptr != NULL) {
			/* look for the insertion point */
			if (curproc->p_pid > ptr->set.l_pid)
				insrtp = ptr;
			if (curproc->p_pid == ptr->set.l_pid)
				break;
			else
				ptr = ptr->next;
		}

		if (bfp->l_type != F_UNLCK) {
			if (ptr == NULL) {
				/*
				 * if this is a new lock,
				 * ie. an filock doesn't exist for this pid
				 * create one and add it to the list at the
				 * location after insrtp.
				 */
				if ((new = (filock_t *)
			kmem_zalloc(sizeof (filock_t), KM_NOSLEEP)) == NULL) {
					mutex_exit(&nfs_flock_lock);
					return (error);
				}
				new->set.l_pid = curproc->p_pid;
				new->set.l_sysid = bfp->l_sysid;
				new->set.l_start = bfp->l_start;
							/* store end pt */
				new->set.l_end = (bfp->l_len == 0) ?
							0 : tmp_l_end;
				if (insrtp == NULL) {
					new->next = vp->v_filocks;
					if (new->next != NULL)
						new->next->prev = new;
					vp->v_filocks = new;
				} else {
					new->next = insrtp->next;
					if (insrtp->next != NULL)
						insrtp->next->prev = new;
					insrtp->next = new;
				}
				new->prev = insrtp;
			} else {
				/*
				 * if there is an filock, update the
				 * l_start & l_end so that it covers
				 * the region of new lock bfp
				 */
				if (bfp->l_start < ptr->set.l_start)
					ptr->set.l_start = bfp->l_start;
				if (bfp->l_len == 0)
					ptr->set.l_end = 0;
				else if (tmp_l_end > ptr->set.l_end)
					ptr->set.l_end = tmp_l_end;
			}
		} else {
			if (ptr != NULL) {
				/*
				 * we only want to remove the filock
				 * for this pid iff the unlock covers
				 * the whole region of the filock in
				 * the list
				 */
				if ((bfp->l_start <= ptr->set.l_start) &&
				    ((bfp->l_len == 0) ||
					(tmp_l_end >= ptr->set.l_end))) {
					if (ptr->prev != NULL)
						ptr->prev->next = ptr->next;
					else
						vp->v_filocks = ptr->next;
					if (ptr->next != NULL)
						ptr->next->prev = ptr->prev;

					kmem_free((caddr_t)ptr,
							sizeof (filock_t));
				}
			}
		}
		mutex_exit(&nfs_flock_lock);
	}

	/* XXX do we need to reset l_start if l_len was < 0? */

	(void) convoff(vp, bfp, whence, (off_t)offset);

	return (error);
}

/*
 * Free storage space associated with the specified vnode.  The portion
 * to be freed is specified by bfp->l_start and bfp->l_len (already
 * normalized to a "whence" of 0).
 *
 * This is an experimental facility whose continued existence is not
 * guaranteed.  Currently, we only support the special case
 * of l_len == 0, meaning free to end of file.
 */
/* ARGSUSED */
STATIC int
nfs_space(vp, cmd, bfp, flag, offset, cr)
	struct vnode *vp;
	int cmd;
	struct flock *bfp;
	int flag;
	offset_t offset;
	cred_t *cr;
{
	int error;

	ASSERT(vp->v_type == VREG);
	if (cmd != F_FREESP)
		return (EINVAL);

	if ((error = convoff(vp, bfp, 0, (off_t)offset)) == 0) {
		ASSERT(bfp->l_start >= 0);
		if (bfp->l_len == 0) {
			struct vattr va;

			va.va_size = bfp->l_start;
			va.va_mask = AT_SIZE;
			error = nfs_setattr(vp, &va, 0, cr);
		} else
			error = EINVAL;
	}

	return (error);
}

/*ARGSUSED*/
STATIC int
nfs_realvp(vp, vpp)
	struct vnode *vp;
	struct vnode **vpp;
{
	return (EINVAL);
}

/*ARGSUSED*/
STATIC int
nfs_delmap(vp, off, as, addr, len, prot, maxprot, flags, cr)
	struct vnode *vp;
	offset_t off;
	struct as *as;
	caddr_t addr;
	u_int len;
	u_int prot, maxprot;
	u_int flags;
	cred_t *cr;
{
	if (vp->v_flag & VNOMAP)
		return (ENOSYS);

	/* nothing to do here - nfs_map doesn't keep reference counts (yet?) */
	return (0);
}

/*
 * Search u.u_flist for this vnode, and if it's locked unlock it.
 */
int
nfs_lockrelease(vp, flag, offset, cr)
	struct vnode *vp;
	int flag;
	offset_t offset;
	cred_t *cr;
{
	struct flock ld;
	struct filock *ptr;

	/*
	 * Only do extra work if the process has done record-locking.
	 */
	mutex_enter(&nfs_flock_lock);
	ptr = vp->v_filocks;
	while (ptr != NULL) {
		if (curproc->p_pid == ptr->set.l_pid)
			break;
		else
			ptr = ptr->next;
	}

	if (ptr != NULL) {
		/*
		 * If 'locked' is set, release any locks that this process
		 * is holding on this file.
		 */
		if (ptr->prev != NULL)
			ptr->prev->next = ptr->next;
		else
			vp->v_filocks = ptr->next;
		if (ptr->next != NULL)
			ptr->next->prev = ptr->prev;

		kmem_free((caddr_t)ptr, sizeof (filock_t));

		ld.l_type = F_UNLCK;	/* set to unlock entire file */
		ld.l_whence = 0;	/* unlock from start of file */
		ld.l_start = 0;
		ld.l_len = 0;		/* do entire file */
		mutex_exit(&nfs_flock_lock);
		return (nfs_frlock(vp, F_SETLK, &ld, flag, offset, cr));
	}

	mutex_exit(&nfs_flock_lock);
	return (0);
}

/*ARGSUSED*/
static int
nfs_pathconf(vp, cmd, valp, cr)
	struct vnode *vp;
	int cmd;
	u_long *valp;
	struct cred *cr;
{
	register int error = 0;

	/*
	 * This looks a little weird because it's written in a general
	 * manner but we make use of only one case.  If cntl() ever gets
	 * widely used, the outer switch will make more sense.
	 */

	switch (cmd) {

	case _PC_LINK_MAX:
	case _PC_NAME_MAX:
	case _PC_PATH_MAX:
	case _PC_CHOWN_RESTRICTED:
	case _PC_NO_TRUNC: {
		struct mntinfo *mi;
		struct pathcnf *pc;

		if (!(mi = VTOMI(vp)) || !(pc = mi->mi_pathconf))
			return (EINVAL);
		error = _PC_ISSET(cmd, pc->pc_mask);    /* error or bool */
		switch (cmd) {
		case _PC_LINK_MAX:
			*valp = pc->pc_link_max;
			break;
		case _PC_NAME_MAX:
			*valp = pc->pc_name_max;
			break;
		case _PC_PATH_MAX:
			*valp = pc->pc_path_max;
			break;
		case _PC_CHOWN_RESTRICTED:
			*valp = error;	/* see above */
			break;
		case _PC_NO_TRUNC:
			*valp = error;	/* see above */
			break;
		}
		return (error ? EINVAL : 0);
	    }
	default:
		return (EINVAL);
	}
}
