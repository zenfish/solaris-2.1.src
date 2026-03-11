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
 * 	(c) 1986, 1987, 1988, 1989, 1990, 1991  Sun Microsystems, Inc
 * 	(c) 1983, 1984, 1985, 1986, 1987, 1988, 1989  AT&T.
 *		All rights reserved.
 *
 */

#pragma ident	"@(#)specsubr.c	1.31	92/08/26 SMI"
/*	From:	SVr4.0	"fs:fs/specfs/specsubr.c	1.42"	*/

#include <sys/types.h>
#include <sys/t_lock.h>
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/buf.h>
#include <sys/conf.h>
#include <sys/cred.h>
#include <sys/kmem.h>
#include <sys/sysmacros.h>
#include <sys/vfs.h>
#include <sys/vnode.h>
#include <sys/fs/snode.h>
#include <sys/debug.h>
#include <sys/errno.h>
#include <sys/time.h>
#include <sys/file.h>
#include <sys/open.h>
#include <sys/user.h>
/* #ifdef MERGE */
#include <sys/termios.h>
#include <sys/stream.h>
#include <sys/strsubr.h>
/* #endif MERGE */
#include <sys/esunddi.h>

static int specfstype;
static dev_t specdev;
static int spec_freeincr = 4;
struct snode *spec_freelist;		/* For fast pre-allocation of snodes */
/*
 * Mutex to protect above freelist
 */
extern kmutex_t spec_kmemlock;

struct vnode *commonvp(dev_t, vtype_t);
int device_close(struct vnode *, int, struct cred *);

static struct snode *sfind(dev_t, vtype_t, struct vnode *);
static struct vnode *get_cvp(dev_t, vtype_t, struct snode *, int *);
static void sinsert(struct snode *);

extern struct vfsops spec_vfsops;

/*
 * Return a shadow special vnode for the given dev.
 * If no snode exists for this dev create one and put it
 * in a table hashed by <dev, realvp>.  If the snode for
 * this dev is already in the table return it (ref count is
 * incremented by sfind).  The snode will be flushed from the
 * table when spec_inactive calls sdelete.
 *
 * The fsid is inherited from the real vnode so that clones
 * can be found.
 *
 */
struct vnode *
specvp(vp, dev, type, cr)
	struct vnode *vp;
	dev_t dev;
	vtype_t type;
	struct cred *cr;
{
	register struct snode *sp;
	register struct snode *nsp;
	register struct snode *csp;
	register struct snode *tcsp;
	register struct vnode *svp;
	extern struct vnode *fifovp();
#ifdef XNAMFS
	extern struct vnode *xnamvp();
#endif /* XNAMFS */
	struct vattr va;
	int	rc;
	int	used_csp = 0;		/* Did we use pre-allocated csp */

	if (vp == NULL)
		return (NULL);
	if (vp->v_type == VFIFO)
		return (fifovp(vp, cr));

#ifdef XNAMFS
	if (vp->v_type == VXNAM)
		return (xnamvp(vp, cr));
#endif /* XNAMFS */

	ASSERT(vp->v_type == type);
	ASSERT(vp->v_rdev == dev);

	/*
	 * Pre-allocate snodes before holding any locks in case we block
	 */
	mutex_enter(&spec_kmemlock);
	nsp = (struct snode *)kmem_fast_zalloc((caddr_t *)&spec_freelist,
	    sizeof (*spec_freelist), spec_freeincr, KM_SLEEP);
	csp = (struct snode *)kmem_fast_zalloc((caddr_t *)&spec_freelist,
	    sizeof (*spec_freelist), spec_freeincr, KM_SLEEP);
	mutex_exit(&spec_kmemlock);

	/*
	 * Get the time attributes outside of the stable lock since
	 * this operation may block. Unfortunately, it may not have
	 * been required if the snode is in the cache.
	 */
	va.va_mask = AT_TIMES;
	rc = VOP_GETATTR(vp, &va, 0, cr);	/* XXX may block! */

	mutex_enter(&stable_lock);
	if ((sp = sfind(dev, type, vp)) == NULL) {
		struct vnode *cvp;

		sp = nsp;	/* Use pre-allocated snode */
		mutex_init(&sp->s_lock, "snode.s_lock", MUTEX_DEFAULT, NULL);
		svp = STOV(sp);
		mutex_init(&svp->v_lock, "specfs v_lock", MUTEX_DEFAULT, NULL);
		svp->v_op = spec_getvnodeops();

		/*
		 * Init the times in the snode to those in the vnode.
		 */
		if (rc == 0) {
			sp->s_atime = va.va_atime.tv_sec;
			sp->s_mtime = va.va_mtime.tv_sec;
			sp->s_ctime = va.va_ctime.tv_sec;
			sp->s_fsid = va.va_fsid;
		} else {
			sp->s_fsid = specdev;
		}
		sp->s_realvp = vp;
		sp->s_dev = dev;

		VN_HOLD(vp);
		svp->v_rdev = dev;
		svp->v_count = 1;
		svp->v_data = (caddr_t)sp;
		svp->v_type = type;
		svp->v_vfsp = vp->v_vfsp;
		if (type == VBLK || type == VCHR) {
			cvp = get_cvp(dev, type, csp, &used_csp);
			svp->v_stream = cvp->v_stream;

			sp->s_commonvp = cvp;
			tcsp = VTOS(cvp);

			/* Atomic update. No lock needed */
			sp->s_size = tcsp->s_size;
		}
		sinsert(sp);
		mutex_exit(&stable_lock);
		if (used_csp == 0) {
			/* Didn't use pre-allocated snode so free it */
			mutex_enter(&spec_kmemlock);
			kmem_fast_free((caddr_t *)&spec_freelist, (caddr_t)csp);
			mutex_exit(&spec_kmemlock);
		}
	} else {
		mutex_exit(&stable_lock);
		/* free unused snode memory */
		mutex_enter(&spec_kmemlock);
		kmem_fast_free((caddr_t *)&spec_freelist, (caddr_t)nsp);
		kmem_fast_free((caddr_t *)&spec_freelist, (caddr_t)csp);
		mutex_exit(&spec_kmemlock);
	}
	return (STOV(sp));
}

/*
 * Return a special vnode for the given dev; no vnode is supplied
 * for it to shadow.  Always create a new snode and put it in the
 * table hashed by <dev, NULL>.  The snode will be flushed from the
 * table when spec_inactive() calls sdelete().
 *
 * N.B. Assumes caller takes on responsibility of making sure no one
 * else is creating a snode for (dev, type) at this time.
 */
struct vnode *
makespecvp(dev, type)
	register dev_t dev;
	register vtype_t type;
{
	register struct snode *sp;
	register struct snode *csp;
	register struct vnode *svp;
	struct vnode *cvp;
	long size;

	mutex_enter(&spec_kmemlock);
	sp = (struct snode *)kmem_fast_zalloc((caddr_t *)&spec_freelist,
	    sizeof (*spec_freelist), spec_freeincr, KM_SLEEP);
	mutex_exit(&spec_kmemlock);

	mutex_init(&sp->s_lock, "snode.s_lock", MUTEX_DEFAULT, NULL);
	svp = STOV(sp);
	mutex_init(&svp->v_lock, "specfs v_lock", MUTEX_DEFAULT, NULL);
	cvp = commonvp(dev, type);

	svp->v_op = spec_getvnodeops();
	svp->v_type = type;
	svp->v_rdev = dev;
	svp->v_count = 1;
	svp->v_data = (caddr_t)sp;
	svp->v_vfsp = NULL;
	svp->v_stream = cvp->v_stream;
	csp = VTOS(cvp);

	size = csp->s_size;

	sp->s_atime = hrestime.tv_sec;
	sp->s_mtime = hrestime.tv_sec;
	sp->s_ctime = hrestime.tv_sec;
	sp->s_fsid = specdev;
	sp->s_realvp = NULL;
	sp->s_dev = dev;
	sp->s_commonvp = cvp;
	sp->s_size = size;

	mutex_enter(&stable_lock);
	sinsert(sp);
	mutex_exit(&stable_lock);

	return (svp);
}

/*
 * Find a special vnode that refers to the given device
 * of the given type.  Never return a "common" vnode.
 * Return NULL if a special vnode does not exist.
 * HOLD the vnode before returning it.
 */
struct vnode *
specfind(dev, type)
	dev_t dev;
	vtype_t type;
{
	register struct snode *st;
	register struct vnode *nvp;

	mutex_enter(&stable_lock);
	st = stable[STABLEHASH(dev)];
	while (st != NULL) {
		if (st->s_dev == dev) {
			nvp = STOV(st);
			if (nvp->v_type == type && st->s_commonvp != nvp) {
				VN_HOLD(nvp);
				mutex_exit(&stable_lock);
				return (nvp);
			}
		}
		st = st->s_next;
	}
	mutex_exit(&stable_lock);
	return (NULL);
}

/*
 * Check to see if a device is still in use, given the snode.  The
 * device may still be in use if someone has it open either through
 * the same snode or a different snode, or if someone has it mapped.
 * If it is still open, return 1, otherwise return 0.
 */
int
stillreferenced(dev, type)
	dev_t dev;
	vtype_t type;
{
	register struct snode *sp, *csp;
	register struct vnode *vp, *cvp;

	if ((vp = specfind(dev, type)) == NULL)
		return (0);
	sp = VTOS(vp);
	cvp = sp->s_commonvp;
	csp = VTOS(cvp);

	if (csp->s_count > 0) {		/* another snode exists */
		VN_RELE(vp);
		return (1);
	}
	if (csp->s_mapcnt > 0) {	/* mappings to device exist */
		VN_RELE(vp);
		return (1);
	}
	VN_RELE(vp);
	return (0);
}

/*
 * Check to see if there is an snode in the table referring to a given device
 * other than the one the vnode provided is associated with.  If so, return
 * it.
 */
struct vnode *
other_specvp(vp)
	register struct vnode *vp;
{
	struct snode *sp;
	register dev_t dev;
	register struct snode *st;
	register struct vnode *nvp;

	sp = VTOS(vp);
	dev = sp->s_dev;

	mutex_enter(&stable_lock);
	st = stable[STABLEHASH(dev)];
	while (st != NULL) {
		if (st->s_dev == dev && (nvp = STOV(st)) != vp &&
		    nvp->v_type == vp->v_type) {
			mutex_exit(&stable_lock);
			return (nvp);
		}
		st = st->s_next;
	}
	mutex_exit(&stable_lock);
	return (NULL);
}

/*
 * Given a device vnode, return the common
 * vnode associated with it.
 */
struct vnode *
common_specvp(vp)
	register struct vnode *vp;
{
	register struct snode *sp;

	if ((vp->v_type != VBLK) && (vp->v_type != VCHR) ||
	    vp->v_op != spec_getvnodeops())
		return (vp);
	sp = VTOS(vp);
	return (sp->s_commonvp);
}

/*
 * Returns a special vnode for the given dev.  The vnode is the
 * one which is "common" to all the snodes which represent the
 * same device.
 * Similar to commonvp() but doesn't acquire the stable_lock, and
 * may use a pre-allocated snode provided by caller.
 */
static struct vnode *
get_cvp(dev, type, nsp, used_nsp)
	dev_t dev;
	vtype_t type;
	struct snode *nsp;	/* pre-allocated snode */
	int	*used_nsp;	/* flag indicating if we use nsp */
{
	register unsigned int maj;
	register int dev_size;

	register struct snode *sp;
	register struct vnode *svp;

	ASSERT(MUTEX_HELD(&stable_lock));
	if ((sp = sfind(dev, type, NULL)) == NULL) {
		sp = nsp;		/* Use pre-allocated snode */
		*used_nsp = 1;		/* return value */
		mutex_init(&sp->s_lock, "snode.s_lock", MUTEX_DEFAULT, NULL);
		svp = STOV(sp);
		mutex_init(&svp->v_lock, "specfs v_lock", MUTEX_DEFAULT, NULL);
		svp->v_op = spec_getvnodeops();
		sp->s_realvp = NULL;
		sp->s_dev = dev;
		sp->s_fsid = specdev;
		svp->v_rdev = dev;
		svp->v_count = 1;
		svp->v_data = (caddr_t)sp;
		svp->v_type = type;
		svp->v_vfsp = NULL;
		sp->s_commonvp = STOV(sp); /* points to itself */
		if ((type == VBLK || type == VCHR) && getmajor(dev) < devcnt) {
			if (type == VBLK) {
				register int dev_size;

				dev_size = bdev_size(dev);
				if (dev_size == -1 ||
				    dev_size > btodb(MAXOFF_T))
					sp->s_size = UNKNOWN_SIZE;
				else
					sp->s_size = dtob(dev_size);
			} else {
				/*
				 * Regular VCHR devices can export a
				 * "size" property which we look up here.
				 * However, "size" makes no sense for STREAMS,
				 * and cdev_size always returns zero for them.
				 * Also, cdev_size() will not force a driver
				 * to load, and will return zero if it isn't
				 * already loaded.
				 */
				sp->s_size = cdev_size(dev);
			}
		}
		sinsert(sp);
	} else
		*used_nsp = 0;
	return (STOV(sp));
}

/*
 * Returns a special vnode for the given dev.  The vnode is the
 * one which is "common" to all the snodes which represent the
 * same device.  For use ONLY by SPECFS.
 */

struct vnode *
commonvp(dev, type)
	dev_t dev;
	vtype_t type;
{
	register struct snode *sp;
	register struct snode *nsp;
	register struct vnode *svp;
	register unsigned int maj;

	/* Pre-allocate snode in case we might block */
	mutex_enter(&spec_kmemlock);
	nsp = (struct snode *)kmem_fast_zalloc((caddr_t *)&spec_freelist,
	    sizeof (*spec_freelist), spec_freeincr, KM_SLEEP);
	mutex_exit(&spec_kmemlock);

	mutex_enter(&stable_lock);
	if ((sp = sfind(dev, type, NULL)) == NULL) {
		sp = nsp;		/* Use pre-alloced snode */
		mutex_init(&sp->s_lock, "snode.s_lock", MUTEX_DEFAULT, NULL);
		svp = STOV(sp);
		svp->v_op = spec_getvnodeops();
		mutex_init(&svp->v_lock, "specfs v_lock", MUTEX_DEFAULT, NULL);

		sp->s_realvp = NULL;
		sp->s_dev = dev;
		sp->s_fsid = specdev;
		svp->v_rdev = dev;
		svp->v_count = 1;
		svp->v_data = (caddr_t)sp;
		svp->v_type = type;
		svp->v_vfsp = NULL;
		sp->s_commonvp = STOV(sp); /* points to itself */
		maj = getmajor(dev);
		if ((type == VBLK || type == VCHR) && maj < devcnt) {
			if (type == VBLK) {
				register int dev_size;

				dev_size = bdev_size(dev);
				if (dev_size == -1 ||
				    dev_size > btodb(MAXOFF_T))
					sp->s_size = UNKNOWN_SIZE;
				else
					sp->s_size = dtob(dev_size);
			} else {
				/*
				 * Regular VCHR devices can export a
				 * "size" property which we look up here.
				 * However, "size" makes no sense for STREAMS,
				 * and cdev_size always returns zero for them.
				 * Also, cdev_size() will not force a driver
				 * to load, and will return zero if it isn't
				 * already loaded.
				 */
				sp->s_size = cdev_size(dev);
			}
		}
		sinsert(sp);
		mutex_exit(&stable_lock);
	} else {
		mutex_exit(&stable_lock);
		/* Didn't need the pre-allocated snode */
		mutex_enter(&spec_kmemlock);
		kmem_fast_free((caddr_t *)&spec_freelist, (caddr_t)nsp);
		mutex_exit(&spec_kmemlock);
	}
	return (STOV(sp));
}

/*
 * Snode lookup stuff.
 * These routines maintain a table of snodes hashed by dev so
 * that the snode for an dev can be found if it already exists.
 */

struct snode *stable[STABLESIZE];
kmutex_t	stable_lock;

/*
 * Put a snode in the table.
 */
static void
sinsert(sp)
	struct snode *sp;
{
	ASSERT(MUTEX_HELD(&stable_lock));
	sp->s_next = stable[STABLEHASH(sp->s_dev)];
	stable[STABLEHASH(sp->s_dev)] = sp;
	return;
}

/*
 * Remove an snode from the hash table.
 * The realvp is not released here because spec_inactive() still
 * needs it to do a spec_fsync().
 */
void
sdelete(sp)
	struct snode *sp;
{
	struct snode *st;
	struct snode *stprev = NULL;

	ASSERT(MUTEX_HELD(&stable_lock));
	st = stable[STABLEHASH(sp->s_dev)];
	while (st != NULL) {
		if (st == sp) {
			if (stprev == NULL)
				stable[STABLEHASH(sp->s_dev)] = st->s_next;
			else
				stprev->s_next = st->s_next;
			break;
		}
		stprev = st;
		st = st->s_next;
	}
	return;
}

/*
 * Lookup an snode by <dev, type, vp>.
 * ONLY looks for snodes with non-NULL s_realvp members and
 * common snodes (with s_commonvp poining to its vnode).
 *
 * If vp is NULL, only return commonvp. Otherwise return
 * shadow vp with both shadow and common vp's VN_HELD.
 */
static struct snode *
sfind(dev, type, vp)
	dev_t dev;
	vtype_t type;
	struct vnode *vp;
{
	register struct snode *st;
	register struct vnode *svp;

	ASSERT(MUTEX_HELD(&stable_lock));
	st = stable[STABLEHASH(dev)];
	while (st != NULL) {
		svp = STOV(st);
		if (st->s_dev == dev && svp->v_type == type &&
		    VN_CMP(st->s_realvp, vp) &&
		    (vp != NULL || st->s_commonvp == svp)) {
			VN_HOLD(svp);
			return (st);
		}
		st = st->s_next;
	}
	return (NULL);
}

/*
 * Mark the accessed, updated, or changed times in an snode
 * with the current time.
 */
void
smark(sp, flag)
	register struct snode *sp;
	register int flag;
{
	time_t t = hrestime.tv_sec;

	mutex_enter(&sp->s_lock);
	sp->s_flag |= flag;
	if (flag & SACC)
		sp->s_atime = t;
	if (flag & SUPD)
		sp->s_mtime = t;
	if (flag & SCHG)
		sp->s_ctime = t;
	mutex_exit(&sp->s_lock);
}

/*
 * Compute the blocksize for a given block device.  If the device is
 * currently mounted, use the block size of the file system, otherwise
 * (for compatibility with such things as old tapes) use 512.  Note that
 * SVR3 mistakenly used 1024 in the latter case.
 */
int
bdevbsize(dev)
	register dev_t dev;
{
	register struct vfs *vfsp;

	if ((vfsp = vfs_devsearch(dev)) == NULL)
		return (512);
	return (vfsp->vfs_bsize);
}

/*
 * Return the maximum file offset permitted for this device.
 * -1 means unrestricted.
 */
offset_t
spec_maxoffset(vp)
	struct vnode *vp;
{
	struct snode *sp = VTOS(vp);
	struct snode *csp = VTOS(sp->s_commonvp);

	if (vp->v_type == VBLK)
		return (MAXOFF_T);
	else if (STREAMSTAB(getmajor(sp->s_dev)))
		return ((offset_t)(-1));
	else if (csp->s_flag & SLOFFSET)
		return (MAXOFFSET_T);
	else
		return (MAXOFF_T);
}

void
specinit(vswp, fstype)
	struct vfssw *vswp;
	int fstype;
{
	dev_t dev;

	mutex_init(&stable_lock, "stable_lock", MUTEX_DEFAULT, NULL);
	mutex_init(&spec_syncbusy, "spec_syncbusy", MUTEX_DEFAULT, NULL);
	/*
	 * Associate vfs and vnode operations.
	 */
	vswp->vsw_vfsops = &spec_vfsops;
	specfstype = fstype;
	if ((dev = getudev()) == -1)
		dev = 0;
	specdev = makedevice(dev, 0);
}

int
device_close(vp, flag, cr)
	struct vnode *vp;
	int flag;
	struct cred *cr;
{
	struct snode *sp = VTOS(vp);
	enum vtype type = vp->v_type;
	struct vnode *cvp;
	struct snode *csp;
	dev_t dev;
	register int error;

	dev = sp->s_dev;
	cvp = sp->s_commonvp;
	csp = VTOS(cvp);

	switch (type) {

	case VCHR:
		if (STREAMSTAB(getmajor(dev))) {
			if (cvp->v_stream != NULL)
				error = strclose(cvp, flag, cr);
			vp->v_stream = NULL;
		} else
			error = dev_close(dev, flag, OTYP_CHR, cr);
		break;

	case VBLK:
		/*
		 * On last close a block device we must
		 * invalidate any in-core blocks so that we
		 * can, for example, change floppy disks.
		 */
		(void) spec_putpage(cvp, (offset_t)0,
		    (u_int)0, B_INVAL|B_FORCE, cr);
		bflush(dev);
		binval(dev);
		error = dev_close(dev, flag, OTYP_BLK, cr);
		break;
	}

	return (error);
}

struct vnode *
makectty(ovp)
	register vnode_t *ovp;
{
	register vnode_t *vp;

	if (vp = makespecvp(ovp->v_rdev, VCHR)) {
		register struct snode *sp;
		register struct snode *csp;
		register struct vnode *cvp;

		sp = VTOS(vp);
		mutex_enter(&sp->s_lock);
		sp->s_count++;
		cvp = sp->s_commonvp;
		mutex_exit(&sp->s_lock);

		csp = VTOS(cvp);
		mutex_enter(&csp->s_lock);
		csp->s_count++;
		mutex_exit(&csp->s_lock);

		/*
		 * Keep the reference count correct for the controlling tty.
		 */
		(void) mod_hold_dev_by_major(getmajor(ovp->v_rdev));
	}

	return (vp);
}

/* #ifdef MERGE */
/*
 * XENIX rdchk() support.
 */
int
spec_rdchk(vp, cr, rvalp)
	struct vnode *vp;
	struct cred *cr;
	int *rvalp;
{
	struct snode *sp = VTOS(vp);
	dev_t dev;
	int error;

	if (vp->v_type != VCHR || vp->v_op != spec_getvnodeops())
		return (ENOTTY);
	dev = sp->s_dev;

	if (STREAMSTAB(getmajor(dev)))
		error = strioctl(vp, FIORDCHK, 0, 0, K_TO_K, cr, rvalp);
	else
		error = cdev_ioctl(dev, FIORDCHK, 0, 0, cr, rvalp);
	return (error);
}
/* #endif MERGE */
