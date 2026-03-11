/*
 *  		PROPRIETARY NOTICE (Combined)
 *
 *  This source code is unpublished proprietary information
 *  constituting, or derived under license from AT&T's Unix(r) System V.
 *
 *
 *
 *		Copyright Notice
 *
 *  Notice of copyright on this source code product does not indicate
 *  publication.
 *
 *  	(c) 1986, 1987, 1988, 1989, 1990, 1991  Sun Microsystems, Inc.
 *  	(c) 1983, 1984, 1985, 1986, 1987, 1988, 1989  AT&T.
 *		All rights reserved.
 */

#pragma ident	"@(#)nfs_client.c	1.18	92/08/14 SMI" /* SVr4.0 1.1 */

#include <sys/param.h>
#include <sys/types.h>
#include <sys/systm.h>
#include <sys/thread.h>
#include <sys/t_lock.h>
#include <sys/time.h>
#include <sys/vnode.h>
#include <sys/vfs.h>
#include <sys/errno.h>
#include <sys/buf.h>
#include <sys/stat.h>
#include <sys/cred.h>
#include <sys/kmem.h>
#include <sys/debug.h>
#include <vm/pvn.h>
#include <rpc/types.h>
#include <rpc/xdr.h>
#include <rpc/auth.h>
#include <rpc/clnt.h>
#include <sys/tiuser.h>
#include <sys/sysmacros.h>
#include <nfs/nfs.h>
#include <nfs/nfs_clnt.h>
#include <nfs/rnode.h>

static	void	set_attrcache_time(struct vnode *);
int		nfsgetattr(struct vnode *, struct vattr *, cred_t *);

extern void	dnlc_purge_vp(register vnode_t *vp);
extern int	rfscall(register mntinfo_t *, int, xdrproc_t, caddr_t,
			xdrproc_t, caddr_t, cred_t *, int *);
extern int	vfs_fixedmajor(struct vfs *);
extern int	nfs_subrinit();
extern int	nfs_vfsinit();

/*
 * Attributes caching:
 *
 * Attributes are cached in the rnode in struct vattr form.
 * There is a time associated with the cached attributes (r_attrtime)
 * which tells whether the attributes are valid. The time is initialized
 * to the difference between current time and the modify time of the vnode
 * when new attributes are cached. This allows the attributes for
 * files that have changed recently to be timed out sooner than for files
 * that have not changed for a long time. There are minimum and maximum
 * timeout values that can be set per mount point.
 */

/*
 * Validate caches by checking cached attributes. If they have timed out
 * get the attributes from the server and compare mtimes. If mtimes are
 * different purge all caches for this vnode.
 */
nfs_validate_caches(vp, cr)
	struct vnode *vp;
	cred_t *cr;
{
	struct vattr va;

	return (nfsgetattr(vp, &va, cr));
}

void
nfs_purge_caches(vp)
	struct vnode *vp;
{
	rnode_t *rp;

	rp = VTOR(vp);
	INVAL_ATTRCACHE(vp);
	dnlc_purge_vp(vp);
	if (vp->v_pages != NULL) {
		VN_HOLD(vp);
		mutex_enter(&rp->r_statelock);
		if (rp->r_cred == NULL) {
			rp->r_cred = CRED();
			crhold(rp->r_cred);
		}
		rp->r_flags &= ~REOF;
		mutex_exit(&rp->r_statelock);
		(void) VOP_PUTPAGE(vp, (offset_t) 0, 0, B_INVAL, rp->r_cred);
		VN_RELE(vp);
	}
}

void
nfs_cache_check(vp, mtime, fsize)
	struct vnode *vp;
	timestruc_t mtime;
	u_long fsize;
{
	rnode_t *rp;

	rp = VTOR(vp);
	mutex_enter(&rp->r_statelock);
	if (!CACHE_VALID(rp, mtime, fsize)) {
		mutex_exit(&rp->r_statelock);
		nfs_purge_caches(vp);
	} else
		mutex_exit(&rp->r_statelock);
}

/*
 * Set attributes cache for given vnode using nfsattr.
 */
void
nfs_attrcache(vp, na)
	struct vnode *vp;
	struct nfsfattr *na;
{
	struct vattr va;
	rnode_t *rp;

	if (vp->v_flag & VNOCACHE) {
		return;
	}

	nattr_to_vattr(vp, na, &va);
	rp = VTOR(vp);
	mutex_enter(&rp->r_statelock);
	rp->r_attr = va;
	set_attrcache_time(vp);
	mutex_exit(&rp->r_statelock);
}

/*
 * Set attributes cache for given vnode using vnode attributes.
 */
void
nfs_attrcache_va(vp, va)
	struct vnode *vp;
	struct vattr *va;
{
	rnode_t *rp;

	if (vp->v_flag & VNOCACHE) {
		return;
	}

	rp = VTOR(vp);
	mutex_enter(&rp->r_statelock);
	rp->r_attr = *va;
	vp->v_type = va->va_type;
	set_attrcache_time(vp);
	mutex_exit(&rp->r_statelock);
}

static void
set_attrcache_time(vp)
	struct vnode *vp;
{
	rnode_t *rp;
	mntinfo_t *mi;
	int delta;

	rp = VTOR(vp);
	rp = VTOR(vp);
	mi = VTOMI(vp);

	rp->r_attrtime.tv_sec = hrestime.tv_sec;
	rp->r_attrtime.tv_usec = 0;
	/*
	 * Delta is the number of seconds that we will cache
	 * attributes of the file.  It is based on the number of seconds
	 * since the last change (i.e. files that changed recently
	 * are likely to change soon), but there is a minimum and
	 * a maximum for regular files and for directories.
	 */
	delta = (hrestime.tv_sec - rp->r_attr.va_mtime.tv_sec) >> 4;
	if (vp->v_type == VDIR) {
		if (delta < mi->mi_acdirmin) {
			delta = mi->mi_acdirmin;
		} else if (delta > mi->mi_acdirmax) {
			delta = mi->mi_acdirmax;
		}
	} else {
		if (delta < mi->mi_acregmin) {
			delta = mi->mi_acregmin;
		} else if (delta > mi->mi_acregmax) {
			delta = mi->mi_acregmax;
		}
	}
	rp->r_attrtime.tv_sec += delta;
}

/*
 * Fill in attribute from the cache. If valid return 1 otherwise 0;
 */
int
nfs_getattr_cache(vp, vap)
	struct vnode *vp;
	struct vattr *vap;
{
	rnode_t *rp;

	rp = VTOR(vp);
	mutex_enter(&rp->r_statelock);
	if (hrestime.tv_sec < rp->r_attrtime.tv_sec) {
		/*
		 * Cached attributes are valid
		 */
		*vap = rp->r_attr;
		mutex_exit(&rp->r_statelock);
		return (1);
	}
	mutex_exit(&rp->r_statelock);
	return (0);
}

/*
 * Get attributes over-the-wire and update attributes cache
 * if no error occurred in the over-the-wire operation.
 * Return 0 if successful, otherwise error.
 */
int
nfs_getattr_otw(vp, vap, cr)
	struct vnode *vp;
	struct vattr *vap;
	cred_t *cr;
{
	int error;
	struct nfsattrstat *ns;
	int douprintf;

	ns = (struct nfsattrstat *)kmem_alloc(sizeof (*ns), KM_SLEEP);
	douprintf = 1;

	error = rfscall(VTOMI(vp), RFS_GETATTR, xdr_fhandle,
			(caddr_t)VTOFH(vp), xdr_attrstat, (caddr_t)ns, cr,
			&douprintf);

	if (error == 0) {
		error = geterrno(ns->ns_status);
		if (error == 0) {
			nattr_to_vattr(vp, &ns->ns_attr, vap);
			nfs_cache_check(vp, vap->va_mtime, vap->va_size);
			nfs_attrcache_va(vp, vap);
		} else {
			PURGE_STALE_FH(error, vp);
		}
	}
	kmem_free((caddr_t)ns, sizeof (*ns));

	return (error);
}

/*
 * Return either cached ot remote attributes. If get remote attr
 * use them to check and invalidate caches, then cache the new attributes.
 */
int
nfsgetattr(vp, vap, cr)
	struct vnode *vp;
	struct vattr *vap;
	cred_t *cr;
{
	int error;

	/*
	 * If we've got cached attributes, we're done, otherwise go
	 * to the server to get attributes, which will update the cache
	 * in the process.
	 */
	if (nfs_getattr_cache(vp, vap))
		error = 0;
	else
		error = nfs_getattr_otw(vp, vap, cr);

	/* Return the client's view of file size */
	vap->va_size = VTOR(vp)->r_size;

	return (error);
}

void
nattr_to_vattr(vp, na, vap)
	register struct vnode *vp;
	register struct nfsfattr *na;
	register struct vattr *vap;
{
	rnode_t *rp;

	rp = VTOR(vp);
	vap->va_type = (enum vtype)na->na_type;
	vap->va_mode = na->na_mode;
	vap->va_uid = na->na_uid == -2 ? UID_NOBODY : na->na_uid;
	vap->va_gid = na->na_gid == -2 ? UID_NOBODY : na->na_gid;
	vap->va_fsid =
	    makedevice(vfs_fixedmajor(vp->v_vfsp), VTOMI(vp)->mi_mntno);
	vap->va_nodeid = na->na_nodeid;
	vap->va_nlink = na->na_nlink;
	vap->va_size = na->na_size;	/* keep for cache validation */
	mutex_enter(&rp->r_statelock);
	/*
	 * The real criteria for updating r_size should be if the
	 * file has grown on the server or if the client has not
	 * modified the file.
	 */
	if (rp->r_size < na->na_size ||
	    ((rp->r_flags & RDIRTY) == 0 && rp->r_iocnt == 0)) {
		rp->r_size = na->na_size; /* Client's view of file size */
	}
	mutex_exit(&rp->r_statelock);
	vap->va_atime.tv_sec  = na->na_atime.tv_sec;
	vap->va_atime.tv_nsec = na->na_atime.tv_usec*1000;
	vap->va_mtime.tv_sec  = na->na_mtime.tv_sec;
	vap->va_mtime.tv_nsec = na->na_mtime.tv_usec*1000;
	vap->va_ctime.tv_sec  = na->na_ctime.tv_sec;
	vap->va_ctime.tv_nsec = na->na_ctime.tv_usec*1000;
	/*
	 * Shannon's law - uncompress the received dev_t
	 * if the top half of is zero indicating a response
	 * from an `older style' OS. Except for when it is a
	 * `new style' OS sending the maj device of zero,
	 * in which case the algorithm still works because the
	 * fact that it is a new style server
	 * is hidden by the minor device not being greater
	 * than 255 (a requirement in this case).
	 */
	if ((na->na_rdev & 0xffff0000) == 0)
		vap->va_rdev = expdev(na->na_rdev);
	else
		vap->va_rdev = na->na_rdev;

	vap->va_nblocks = na->na_blocks;
	switch (na->na_type) {

	case NFBLK:
		vap->va_blksize = DEV_BSIZE;
		break;

	case NFCHR:
		vap->va_blksize = MAXBSIZE;
		break;

	default:
		vap->va_blksize = na->na_blocksize;
		break;
	}
	/*
	 * This bit of ugliness is a *TEMPORARY* hack to preserve the
	 * over-the-wire protocols for named-pipe vnodes.  It remaps the
	 * special over-the-wire type to the VFIFO type. (see note in nfs.h)
	 *
	 * BUYER BEWARE:
	 *  If you are porting the NFS to a non-SUN server, you probably
	 *  don't want to include the following block of code.  The
	 *  over-the-wire special file types will be changing with the
	 *  NFS Protocol Revision.
	 */
	if (NA_ISFIFO(na)) {
		vap->va_type = VFIFO;
		vap->va_mode = (vap->va_mode & ~S_IFMT) | S_IFIFO;
		vap->va_rdev = 0;
		vap->va_blksize = na->na_blocksize;
	}
}

/*
 * NFS Client initialization routine.  This routine should only be called
 * once.  It performs the following tasks:
 *	- Initalize all global locks
 * 	- Call sub-initialization routines (localize access to variables)
 */
int
nfs_clntinit()
{
	static boolean_t nfs_clntup = B_FALSE;	/* XXX - paranoid */
	int error;

	ASSERT(nfs_clntup == B_FALSE);

	error = nfs_subrinit();
	if (error != 0)
		return (error);

	error = nfs_vfsinit();
	if (error != 0)
		return (error);

	nfs_clntup = B_TRUE;
	return (0);
}
