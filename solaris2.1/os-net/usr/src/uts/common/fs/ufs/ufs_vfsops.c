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

/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

/* From  "ufs_vfsops.c 2.55     90/01/08 SMI"  */

#pragma	ident	"@(#)ufs_vfsops.c	2.92	92/10/08 SMI"

#include <sys/types.h>
#include <sys/t_lock.h>
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/sysmacros.h>
#include <sys/kmem.h>
#include <sys/signal.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/disp.h>
#include <sys/buf.h>
#include <sys/pathname.h>
#include <sys/vfs.h>
#include <sys/vnode.h>
#include <sys/file.h>
#include <sys/uio.h>
#include <sys/conf.h>
#include <sys/kstat.h>
#include <sys/fs/ufs_fsdir.h>
#include <sys/fs/ufs_fs.h>
#include <sys/fs/ufs_inode.h>
#include <sys/fs/ufs_mount.h>
#ifdef QUOTA
#include <sys/fs/ufs_quota.h>
#endif
#undef NFS
#include <sys/statvfs.h>
#include <sys/mount.h>
#include <sys/swap.h>
#include <sys/errno.h>
#include <sys/debug.h>
#include "fs/fs_subr.h"
#include <sys/cmn_err.h>

#ifndef	BUILD_STATIC

/*
 * This is the loadable module wrapper.
 */
#include <sys/modctl.h>

extern struct vfsops ufs_vfsops;
extern int ufsinit();

struct  dquot *dquot, *dquotNDQUOT;

static struct vfssw vfw = {
	"ufs",
	ufsinit,
	&ufs_vfsops,
	0
};

/*
 * Module linkage information for the kernel.
 */
extern struct mod_ops mod_fsops;

static struct modlfs modlfs = {
	&mod_fsops, "filesystem for ufs", &vfw
};

static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modlfs, NULL
};

/* An attempt has been made to make this module unloadable.  In order to
test it, we need a system in which the root fs is NOT ufs.  THIS HAS NOT
BEEN DONE */

static char _depends_on[] = "fs/specfs";

static int module_keepcnt = 0;	/* ==0 means the module is unloadable */

extern kstat_t *ufs_misc_kstat;

_init()
{
	return (mod_install(&modlinkage));
}

_fini()
{
	if (module_keepcnt != 0)
	return (EBUSY);

	if (ufs_misc_kstat != NULL) {
		kstat_delete(ufs_misc_kstat);
		ufs_misc_kstat = NULL;
	}

	return (mod_remove(&modlinkage));
}

_info(modinfop)
	struct modinfo *modinfop;
{
	return (mod_info(&modlinkage, modinfop));
}

#endif /* BUILD_STATIC */


struct vnode *makespecvp();

extern int ufsfstype;

/*
 * ufs vfs operations.
 */
static int ufs_mount();
static int ufs_unmount();
static int ufs_root();
static int ufs_statvfs();
static int ufs_sync();
static int ufs_vget();
static int ufs_mountroot();
static int ufs_swapvp();	/* XXX */
void sbupdate();

struct vfsops ufs_vfsops = {
	ufs_mount,
	ufs_unmount,
	ufs_root,
	ufs_statvfs,
	ufs_sync,
	ufs_vget,
	ufs_mountroot,
	ufs_swapvp	/* XXX - swapvp */
};

kmutex_t	ufs_syncbusy;	/* initialized in ufs_init() */

extern int ufsfstype;

/*
 * XXX - this appears only to be used by the VM code to handle the case where
 * UNIX is running off the mini-root.  That probably wants to be done
 * differently.
 */
struct vnode *rootvp;

static int
ufs_mount(vfsp, mvp, uap, cr)
	register struct vfs *vfsp;
	struct vnode *mvp;
	struct mounta *uap;
	struct cred *cr;
{
	char *data = uap->dataptr;
	int datalen = uap->datalen;
	register dev_t dev;
	struct vnode *bvp;
	struct pathname dpn;
	register int error;
	enum whymountroot why;
	struct ufs_args args;
	struct ufs_args *argsp;

	module_keepcnt++;

	if (!suser(cr)) {
		module_keepcnt--;
		return (EPERM);
	}

	if (mvp->v_type != VDIR) {
		module_keepcnt--;
		return (ENOTDIR);
	}
	mutex_enter(&mvp->v_lock);


	if ((uap->flags & MS_REMOUNT) == 0 &&
		(mvp->v_count != 1 || (mvp->v_flag & VROOT))) {
			mutex_exit(&mvp->v_lock);
			module_keepcnt--;
			return (EBUSY);
	}
	mutex_exit(&mvp->v_lock);

	/*
	 * Get arguments
	 */
	if (data && datalen) {
		if (datalen != sizeof (args)) {
			module_keepcnt--;
			return (EINVAL);
		}
		if (copyin(data, (caddr_t)&args, sizeof (args))) {
			module_keepcnt--;
			return (EFAULT);
		}
		if (args.flags & ~UFSMNT_NOINTR) {
			module_keepcnt--;
			return (EINVAL);
		}
		argsp = &args;
	} else
		argsp = NULL;

	if (error = pn_get(uap->dir, UIO_USERSPACE, &dpn)) {
		module_keepcnt--;
		return (error);
	}

	/*
	 * Resolve path name of special file being mounted.
	 */
	if (error = lookupname(uap->spec, UIO_USERSPACE, FOLLOW, NULLVPP,
	    &bvp)) {
		pn_free(&dpn);
		module_keepcnt--;
		return (error);
	}
	if (bvp->v_type != VBLK) {
		VN_RELE(bvp);
		pn_free(&dpn);
		module_keepcnt--;
		return (ENOTBLK);
	}
	dev = bvp->v_rdev;
	VN_RELE(bvp);
	/*
	 * Ensure that this device isn't already mounted,
	 * unless this is a REMOUNT request
	 */
	if (vfs_devsearch(dev) != NULL) {
		if (uap->flags & MS_REMOUNT)
			why = ROOT_REMOUNT;
		else {
			pn_free(&dpn);
			module_keepcnt--;
			return (EBUSY);
		}
	} else {
		why = ROOT_INIT;
	}
	if (getmajor(dev) >= devcnt) {
		pn_free(&dpn);
		module_keepcnt--;
		return (ENXIO);
	}

	/*
	 * If the device is a tape, mount it read only
	 */
	if (devopsp[getmajor(dev)]->devo_cb_ops->cb_flag & D_TAPE)
		vfsp->vfs_flag |= VFS_RDONLY;

	if (uap->flags & MS_RDONLY)
		vfsp->vfs_flag |= VFS_RDONLY;

	/*
	 * Mount the filesystem.
	 */
	error = mountfs(vfsp, why, dev, dpn.pn_path, cr, 0, argsp);
	pn_free(&dpn);
	if (error)
		module_keepcnt--;
	return (error);
}

/*
 * Mount root file system.
 * "why" is ROOT_INIT on initial call, ROOT_REMOUNT if called to
 * remount the root file system, and ROOT_UNMOUNT if called to
 * unmount the root (e.g., as part of a system shutdown).
 *
 * XXX - this may be partially machine-dependent; it, along with the VFS_SWAPVP
 * operation, goes along with auto-configuration.  A mechanism should be
 * provided by which machine-INdependent code in the kernel can say "get me the
 * right root file system" and "get me the right initial swap area", and have
 * that done in what may well be a machine-dependent fashion.
 * Unfortunately, it is also file-system-type dependent (NFS gets it via
 * bootparams calls, UFS gets it from various and sundry machine-dependent
 * mechanisms, as SPECFS does for swap).
 */
static int
ufs_mountroot(vfsp, why)
	struct vfs *vfsp;
	enum whymountroot why;
{
	register struct fs *fsp;
	register int error;
	static int ufsrootdone = 0;
	dev_t rootdev;
	extern dev_t getrootdev();
	register struct buf *bp;
	struct vnode *vp;
	int ovflags;
	register struct ufsvfs *ufsvfsp = (struct ufsvfs *)vfsp->vfs_data;

	if (why == ROOT_INIT) {
		if (ufsrootdone++)
			return (EBUSY);
		rootdev = getrootdev();
		if (rootdev == (dev_t)NODEV)
			return (ENODEV);
		vfsp->vfs_dev = rootdev;
		module_keepcnt++;
#ifdef notneeded
		if ((boothowto & RB_WRITABLE) == 0) {
			/*
			 * We mount a ufs root file system read-only to
			 * avoid problems during fsck.   After fsck runs,
			 * we remount it read-write.
			 */
			vfsp->vfs_flag |= VFS_RDONLY;
		}
#endif
		vfsp->vfs_flag |= VFS_RDONLY;
	} else if (why == ROOT_REMOUNT) {
		vp = ((struct ufsvfs *)vfsp->vfs_data)->vfs_devvp;
		dnlc_purge_vfsp(vfsp, 0);
		(void) VOP_PUTPAGE(vp, (offset_t)0, (u_int)0, B_INVAL, CRED());
#ifdef QUOTA
		(void) ufs_iflush(vfsp, ufsvfsp->vfs_qinod);
#else
		(void) ufs_iflush(vfsp);
#endif
		binval(vfsp->vfs_dev);
		fsp = getfs(vfsp);

		ovflags = vfsp->vfs_flag;
		vfsp->vfs_flag &= ~VFS_RDONLY;
		vfsp->vfs_flag |= VFS_REMOUNT;
		rootdev = vfsp->vfs_dev;
	} else if (why == ROOT_UNMOUNT) {
		ufs_update(0);
		fsp = getfs(vfsp);
		bp = ufsvfsp->vfs_bufp;
		if (fsp->fs_clean != FSBAD) {
			fsp->fs_clean = FSCLEAN;
			vp = ((struct ufsvfs *)vfsp->vfs_data)->vfs_devvp;
			sbupdate(vfsp);
			(void) VOP_CLOSE(vp, FREAD|FWRITE, 1,
			    (offset_t)0, CRED());
			VN_RELE(vp);
		}
		bp->b_flags |= B_AGE;
		brelse(bp);	/* free the superblock buf */
		module_keepcnt--;
		return (0);
	}
	error = vfs_lock(vfsp);
	if (error) {
		if (why == ROOT_INIT)
			module_keepcnt--;
		return (error);
	}
	error = mountfs(vfsp, why, rootdev, "/", CRED(), 1, NULL);
	/*
	 * XXX - assumes root device is not indirect, because we don't set
	 * rootvp.  Is rootvp used for anything?  If so, make another arg
	 * to mountfs (in S5 case too?)
	 */
	if (error) {
		vfs_unlock(vfsp);
		if (why == ROOT_REMOUNT)
			vfsp->vfs_flag = ovflags;
		if (rootvp) {
			VN_RELE(rootvp);
			rootvp = (struct vnode *)0;
		}
		if (why == ROOT_INIT)
			module_keepcnt--;
		return (error);
	}
	if (why == ROOT_INIT)
		vfs_add((struct vnode *)0, vfsp,
		    (vfsp->vfs_flag & VFS_RDONLY) ? MS_RDONLY : 0);
	vfs_unlock(vfsp);
	fsp = getfs(vfsp);
	clkset(fsp->fs_time);
	return (0);
}

STATIC int
mountfs(vfsp, why, dev, path, cr, isroot, argsp)
	struct vfs *vfsp;
	enum whymountroot why;
	dev_t dev;
	char *path;
	struct cred *cr;
	int isroot;
	struct ufs_args *argsp;
{
	struct vnode *devvp = 0;
	register struct fs *fsp, *fspt;
	register struct ufsvfs *ufsvfsp = 0;
	register struct buf *bp = 0;
	struct buf *tp = 0;
	struct buf *tpt = 0;
	int error = 0;
	int blks;
	caddr_t space = 0;
	caddr_t allocp;
	int i;
	long size;
	size_t len;
	int needclose = 0;
	struct inode *rip;
	struct vnode *rvp;
	struct buf *ngeteblk();
	struct ulockfs *ulp;

	if (why == ROOT_INIT) {
		/*
		 * Open the device.
		 */
		devvp = makespecvp(dev, VBLK);

		/*
		 * Open block device mounted on.
		 * When bio is fixed for vnodes this can all be vnode
		 * operations.
		 */
		error = VOP_OPEN(&devvp,
		    (vfsp->vfs_flag & VFS_RDONLY) ? FREAD : FREAD|FWRITE, cr);
		if (error)
			return (error);
		needclose = 1;

		/*
		 * Refuse to go any further if this
		 * device is being used for swapping.
		 */
		if (IS_SWAPVP(devvp)) {
			error = EBUSY;
			goto out;
		}
	}

	/*
	 * check for dev already mounted on
	 */
	if (vfsp->vfs_flag & VFS_REMOUNT) {
		ufsvfsp = (struct ufsvfs *)vfsp->vfs_data;
		ulp = &ufsvfsp->vfs_ulockfs;
		bp = ufsvfsp->vfs_bufp;
		fsp = (struct fs *)bp->b_un.b_addr;
		devvp = ufsvfsp->vfs_devvp;

		/* cannot remount to RDONLY */
		if (vfsp->vfs_flag & VFS_RDONLY)
			return (EINVAL);

		if (vfsp->vfs_dev != dev)
			return (EINVAL);

		/*
		 * fsck may have altered the file system; discard
		 * as much incore data as possible.  Don't flush
		 * if this is a rw to rw remount; its just reseting
		 * the options.
		 */
		if (fsp->fs_ronly) {
			dnlc_purge_vfsp(vfsp, 0);
			(void) VOP_PUTPAGE(devvp, (offset_t)0, (u_int)0,
					B_INVAL, CRED());
#ifdef QUOTA
			(void) ufs_iflush(vfsp, ufsvfsp->vfs_qinod);
#else
			(void) ufs_iflush(vfsp);
#endif
			bflush(dev);
			binval(dev);
		}

		/*
		 * synchronize w/ufs ioctls
		 */
		mutex_enter(&ulp->ul_lock);
		/*
		 * ro to rw disallowed if wlock or hlock
		 */
		if (fsp->fs_ronly)
			if (ULOCKFS_IS_WLOCK(ulp) || ULOCKFS_IS_HLOCK(ulp)) {
				error = EBUSY;
				goto remountout;
			}

		/*
		 * reset options
		 */
		ufsvfsp->vfs_nointr = (argsp && argsp->flags & UFSMNT_NOINTR);
		cv_broadcast(&ulp->ul_vnops_cnt_cv);

		/*
		 * read/write to read/write; all done
		 */
		if (fsp->fs_ronly == 0)
			goto remountout;

		/*
		 * fsck may have updated the superblock so wait for I/O
		 * rundown and read in the superblock again
		 */
		tpt = bread(vfsp->vfs_dev, SBLOCK, SBSIZE);
		if (tpt->b_flags & B_ERROR) {
			error = EIO;
			goto remountout;
		}
		fspt = (struct fs *)tpt->b_un.b_addr;
		if (fspt->fs_magic != FS_MAGIC || fspt->fs_bsize > MAXBSIZE ||
		    fspt->fs_frag > MAXFRAG ||
		    fspt->fs_bsize < sizeof (struct fs) ||
		    fspt->fs_bsize < PAGESIZE/2) {
			tpt->b_flags |= B_STALE | B_AGE;
			error = EINVAL;
			goto remountout;
		}

		if (((fspt->fs_state + (long)fspt->fs_time) == FSOKAY) &&
		    ((fspt->fs_clean == FSCLEAN) ||
		    (fspt->fs_clean == FSSTABLE))) {

			if (error = ufs_getsummaryinfo(vfsp->vfs_dev, fspt))
				goto remountout;

			/* free the old cg space */
			kmem_free((caddr_t)fsp->fs_csp[0],
				(u_int)fsp->fs_cssize);
			/* switch in the new superblock */
			bcopy((caddr_t)tpt->b_un.b_addr,
				(caddr_t)bp->b_un.b_addr,
				(u_int) fspt->fs_sbsize);

			fsp->fs_clean = FSSTABLE;
		} /* superblock updated in memory */
		tpt->b_flags |= B_STALE | B_AGE;
		brelse(tpt);
		tpt = 0;

		if (fsp->fs_clean != FSSTABLE) {
			error = ENOSPC;
			goto remountout;
		}

		if (ufsvfsp->vfs_dio)
			fsp->fs_clean = FSSUSPEND;

		tp = ngeteblk((int)fsp->fs_bsize);
		tp->b_edev = dev;
		tp->b_dev = cmpdev(dev);
		tp->b_blkno = SBLOCK;
		tp->b_bcount = fsp->fs_sbsize;

		/*
		 * superblock gets flushed immediately, no need to bother
		 * ufs_update
		 */
		fsp->fs_fmod = 0;
		fsp->fs_ronly = 0;

		/*
		 * Update the mount point in the Superblock
		 */
		copystr(path, fsp->fs_fsmnt, sizeof (fsp->fs_fsmnt) - 1, &len);
		bzero(fsp->fs_fsmnt + len, sizeof (fsp->fs_fsmnt) - len);

		bcopy((char *)fsp, tp->b_un.b_addr, (u_int)fsp->fs_sbsize);
		bwrite(tp);
remountout:
		if (tpt)
			brelse(tpt);
		mutex_exit(&ulp->ul_lock);
		return (error);
	}
	ASSERT(devvp != 0);

	/*
	 * Flush back any dirty pages on the block device to
	 * try and keep the buffer cache in sync with the page
	 * cache if someone is trying to use block devices when
	 * they really should be using the raw device.
	 */
	(void) VOP_PUTPAGE(devvp, (offset_t)0, (u_int)0, B_INVAL, cr);

	/*
	 * read in superblock
	 */

	tp = bread(dev, SBLOCK, SBSIZE);
	if (tp->b_flags & B_ERROR) {
		goto out;
	}
	fsp = (struct fs *)tp->b_un.b_addr;
	if (fsp->fs_magic != FS_MAGIC || fsp->fs_bsize > MAXBSIZE ||
	    fsp->fs_frag > MAXFRAG ||
	    fsp->fs_bsize < sizeof (struct fs) || fsp->fs_bsize < PAGESIZE) {
		error = EINVAL;	/* also needs translation */
		goto out;
	}
	/*
	 * Allocate VFS private data.
	 */
	if ((ufsvfsp = (struct ufsvfs *)
	    kmem_zalloc(sizeof (struct ufsvfs), KM_SLEEP)) == NULL)
		return (EBUSY);

	vfsp->vfs_bcount = 0;
	vfsp->vfs_data = (caddr_t) ufsvfsp;
	vfsp->vfs_fstype = ufsfstype;
	vfsp->vfs_dev = dev;
	vfsp->vfs_flag |= VFS_NOTRUNC;
	vfsp->vfs_fsid.val[0] = dev;
	vfsp->vfs_fsid.val[1] = ufsfstype;
	ufsvfsp->vfs_devvp = devvp;

	/*
	 * Copy the super block into a buffer in its native size.
	 * Use ngeteblk to allocate the buffer
	 */
	bp = ngeteblk((int)fsp->fs_bsize);
	ufsvfsp->vfs_bufp = bp;
	bp->b_edev = dev;
	bp->b_dev = cmpdev(dev);
	bp->b_blkno = SBLOCK;
	bp->b_bcount = fsp->fs_sbsize;
	bcopy((caddr_t)tp->b_un.b_addr, (caddr_t)bp->b_un.b_addr,
	    (u_int)fsp->fs_sbsize);
	tp->b_flags |= B_STALE | B_AGE;
	brelse(tp);
	tp = 0;

	fsp = (struct fs *)bp->b_un.b_addr;
	if (vfsp->vfs_flag & VFS_RDONLY) {
		fsp->fs_ronly = 1;
		fsp->fs_fmod = 0;
		if (((fsp->fs_state + (long)fsp->fs_time) == FSOKAY) &&
		    (fsp->fs_clean == FSCLEAN || fsp->fs_clean == FSSTABLE))
			fsp->fs_clean = FSSTABLE;
		else
			fsp->fs_clean = FSBAD;
	} else {

		/*
		 * superblock gets flushed immediately, no need to bother
		 * ufs_update
		 */
		fsp->fs_fmod = 0;
		fsp->fs_ronly = 0;

		if (((fsp->fs_state + (long)fsp->fs_time) == FSOKAY) &&
		    (fsp->fs_clean == FSCLEAN || fsp->fs_clean == FSSTABLE))
			fsp->fs_clean = FSSTABLE;
		else {
			if (isroot)
				/*
				 * allow root partition to be mounted even
				 * when fs_state is not ok
				 * will be fixed later by a remount root
				 */
				fsp->fs_clean = FSBAD;
			else {
				error = ENOSPC;
				goto out;
			}
		}

		tp = ngeteblk((int)fsp->fs_bsize);
		tp->b_edev = dev;
		tp->b_dev = cmpdev(dev);
		tp->b_blkno = SBLOCK;
		tp->b_bcount = fsp->fs_sbsize;
		bcopy((char *)fsp, tp->b_un.b_addr,
		    (u_int)fsp->fs_sbsize);
		bwrite(tp);
		tp = 0;

	}

	vfsp->vfs_bsize = fsp->fs_bsize;

	/*
	 * Read in cyl group info. Allocate space for all the cylinder
	 * group summary information plus a mutex.
	 */

	blks = howmany(fsp->fs_cssize, fsp->fs_fsize);
	allocp = (caddr_t)kmem_alloc((u_int)fsp->fs_cssize, KM_SLEEP);
	if (allocp == 0) {
		error = ENOMEM;
		goto out;
	}
	space = allocp;
	for (i = 0; i < blks; i += fsp->fs_frag) {
		size = fsp->fs_bsize;
		if (i + fsp->fs_frag > blks)
			size = (blks - i) * fsp->fs_fsize;
		tp = bread(dev, (daddr_t) fsbtodb(fsp, fsp->fs_csaddr+i),
		    fsp->fs_bsize);
		if (tp->b_flags & B_ERROR) {
			kmem_free((void *)allocp, (u_int)fsp->fs_cssize);
			goto out;
		}
		bcopy((caddr_t)tp->b_un.b_addr, space, (u_int)size);
		fsp->fs_csp[fragstoblks(fsp, i)] = (struct csum *)space;
		space += size;
		tp->b_flags |= B_AGE;
		brelse(tp);
		tp = 0;
	}
	mutex_init(&ufsvfsp->vfs_lock, "fs_lock", MUTEX_DEFAULT, NULL);
	copystr(path, fsp->fs_fsmnt, sizeof (fsp->fs_fsmnt) - 1, &len);
	bzero(fsp->fs_fsmnt + len, sizeof (fsp->fs_fsmnt) - len);
	/*
	 * Sanity checks for old file systems
	 */
	ufsvfsp->vfs_npsect = MAX(fsp->fs_npsect, fsp->fs_nsect);
	ufsvfsp->vfs_interleave = MAX(fsp->fs_interleave, 1);
	if (fsp->fs_postblformat == FS_42POSTBLFMT)
		ufsvfsp->vfs_nrpos = 8;
	else
		ufsvfsp->vfs_nrpos = fsp->fs_nrpos;

	/*
	 * Initialize lockfs structure to support file system locking
	 */
	bzero((caddr_t) &ufsvfsp->vfs_ulockfs.ul_lockfs,
		sizeof (struct lockfs));
	ufsvfsp->vfs_ulockfs.ul_fs_lock = ULOCKFS_ULOCK;
	ufsvfsp->vfs_ulockfs.ul_vfsp = vfsp;
	mutex_init(&ufsvfsp->vfs_ulockfs.ul_lock, "ufs_lockfs_lock",
	    MUTEX_DEFAULT, NULL);
	cv_init(&ufsvfsp->vfs_ulockfs.ul_vnops_cnt_cv, "ufs_lockfs_cv",
	    CV_DEFAULT, NULL);

	/*
	 * Sanity checks for old file systems
	 */
	ufsvfsp->vfs_npsect = MAX(fsp->fs_npsect, fsp->fs_nsect);
	ufsvfsp->vfs_interleave = MAX(fsp->fs_interleave, 1);
	if (fsp->fs_postblformat == FS_42POSTBLFMT)
		ufsvfsp->vfs_nrpos = 8;
	else
		ufsvfsp->vfs_nrpos = fsp->fs_nrpos;

	if (why == ROOT_INIT) {
		if (isroot)
			rootvp = devvp;
	}
	if (error = ufs_iget(vfsp, fsp, UFSROOTINO, &rip, cr))
		goto out;
	rvp = ITOV(rip);
	mutex_enter(&rvp->v_lock);
	rvp->v_flag |= VROOT;
	mutex_exit(&rvp->v_lock);
	ufsvfsp->vfs_root = rvp;

	/* options */
	ufsvfsp->vfs_nointr = (argsp && argsp->flags & UFSMNT_NOINTR);

	ufsvfsp->vfs_nindiroffset = fsp->fs_nindir - 1;
	ufsvfsp->vfs_nindirshift = highbit(ufsvfsp->vfs_nindiroffset);
	ufsvfsp->vfs_rdclustsz = ufsvfsp->vfs_wrclustsz =
	    fsp->fs_bsize * fsp->fs_maxcontig;

	return (0);
out:
	if (error == 0)
		error = EIO;
	if (bp) {
		bp->b_flags |= B_AGE;
		brelse(bp);
	}
	if (tp) {
		tp->b_flags |= B_AGE;
		brelse(tp);
	}
	if (ufsvfsp)
		kmem_free((caddr_t)ufsvfsp, sizeof (struct ufsvfs));

	if (needclose) {
		(void) VOP_CLOSE(devvp, (vfsp->vfs_flag & VFS_RDONLY) ?
			FREAD : FREAD|FWRITE, 1, (offset_t)0, cr);
		binval(dev);
	}
	VN_RELE(devvp);
	return (error);
}

/*
 * vfs operations
 */
static int
ufs_unmount(vfsp, cr)
	struct vfs *vfsp;
	struct cred *cr;
{

	return (unmount1(vfsp, 0, cr));
}

static int
unmount1(vfsp, forcibly, cr)
	register struct vfs *vfsp;
	int forcibly;
	struct cred *cr;
{
	dev_t dev = vfsp->vfs_dev;
	register struct fs *fs;
	register struct ufsvfs *ufsvfsp = (struct ufsvfs *)vfsp->vfs_data;
	int flag;
	struct vnode *bvp, *rvp;
	struct inode *rip;
	struct buf *bp;
	struct ulockfs *ulp;
	int error;

	if (!suser(cr))
		return (EPERM);

	ulp = &ufsvfsp->vfs_ulockfs;
	mutex_enter(&ulp->ul_lock);

	/* check if file system is busy */
	if (ulp->ul_vnops_cnt || ULOCKFS_IS_SLOCK(ulp)) {
		mutex_exit(&ulp->ul_lock);
		return (EBUSY);
	}

	/* if file system has been hard-locked, forcibly umount it */
	if ((forcibly = ULOCKFS_IS_HLOCK(ulp)) > 0) {
		if (error = ufs_lockfs_fumount(vfsp)) {
			mutex_exit(&ulp->ul_lock);
			return (error);
		}
	}
	mutex_exit(&ulp->ul_lock);

	rvp = ufsvfsp->vfs_root;
	ASSERT(rvp != NULL);
	rip = VTOI(rvp);

	if (!forcibly) {

#ifdef QUOTA
		if (ufs_iflush(vfsp, ufsvfsp->vfs_qinod) < 0 &&
		    !forcibly) {
#else
		if (ufs_iflush(vfsp) < 0 && !forcibly) {
#endif
			return (EBUSY);
	}

#ifdef QUOTA
		(void) closedq(ufsvfsp, cr);
	/*
	 * Here we have to ufs_iflush again to get rid of the quota inode.
	 * A drag, but it would be ugly to cheat, & this doesn't happen often
	 */
		(void) ufs_iflush(vfsp, (struct inode *)NULL);
#endif
		/* Flush root inode to disk */
		rw_enter(&rip->i_contents, RW_WRITER);
		(void) ufs_syncip(rip, B_INVAL, I_SYNC);
		rw_exit(&rip->i_contents);

	}

	fs = getfs(vfsp);
	bp = ufsvfsp->vfs_bufp;
	bvp = ufsvfsp->vfs_devvp;
	flag = !fs->fs_ronly;
	mutex_enter(&ufs_syncbusy);
	if (!fs->fs_ronly && !forcibly && !ULOCKFS_IS_WLOCK(ulp)) {
		bflush(dev);
		if (fs->fs_clean != FSBAD)
			fs->fs_clean = FSCLEAN;
		sbupdate(vfsp);
	}
	bp->b_flags |= B_AGE;
	brelse(bp);			/* free the superblock buf */

	kmem_free((caddr_t)fs->fs_csp[0], (u_int)fs->fs_cssize);
	mutex_exit(&ufs_syncbusy);
	(void) VOP_PUTPAGE(bvp, (offset_t)0, (u_int)0, B_INVAL, cr);
	(void) VOP_CLOSE(bvp, flag, 1, (offset_t)0, cr);
	binval(dev);
	VN_RELE(bvp);
	ufs_delcache(rip);
	ufs_iput(rip);

	/* free up lockfs comment structure, if any */
	if (ulp->ul_lockfs.lf_comlen)
		kmem_free(ulp->ul_lockfs.lf_comment,
			(u_int) ulp->ul_lockfs.lf_comlen);

	kmem_free((caddr_t)ufsvfsp, sizeof (struct ufsvfs));
	module_keepcnt--;
	return (0);
}

static int
ufs_root(vfsp, vpp)
	struct vfs *vfsp;
	struct vnode **vpp;
{
	struct ufsvfs *ufsvfsp = (struct ufsvfs *)vfsp->vfs_data;
	struct vnode *vp = ufsvfsp->vfs_root;

	VN_HOLD(vp);
	*vpp = vp;
	return (0);
}

/*
 * Get file system statistics.
 */
static int
ufs_statvfs(vfsp, sp)
	register struct vfs *vfsp;
	struct statvfs *sp;
{
	register struct fs *fsp;
	int blk, i;
	long max_avail, used;

	fsp = getfs(vfsp);
	if (fsp->fs_magic != FS_MAGIC)
		return (EINVAL);
	(void) bzero((caddr_t)sp, (int)sizeof (*sp));
	sp->f_bsize = fsp->fs_bsize;
	sp->f_frsize = fsp->fs_fsize;
	sp->f_blocks = fsp->fs_dsize;
	sp->f_bfree = fsp->fs_cstotal.cs_nbfree * fsp->fs_frag +
	    fsp->fs_cstotal.cs_nffree;
	/*
	 * avail = MAX(max_avail - used, 0)
	 */
	max_avail = fsp->fs_dsize - (fsp->fs_dsize / 100) * fsp->fs_minfree;

	used = (fsp->fs_dsize - sp->f_bfree);


	if (max_avail > used)
		sp->f_bavail = max_avail - used;
	else
		sp->f_bavail = 0;
	/*
	 * inodes
	 */
	sp->f_files =  fsp->fs_ncg * fsp->fs_ipg;
	sp->f_ffree = sp->f_favail = fsp->fs_cstotal.cs_nifree;
	sp->f_fsid = vfsp->vfs_dev;
	strcpy(sp->f_basetype, vfssw[vfsp->vfs_fstype].vsw_name);
	sp->f_flag = vf_to_stf(vfsp->vfs_flag);
	sp->f_namemax = MAXNAMLEN;
	blk = fsp->fs_spc * fsp->fs_cpc / NSPF(fsp);
	for (i = 0; i < blk; i += fsp->fs_frag) /* CSTYLED */
		/* void */;
	i -= fsp->fs_frag;
	blk = i / fsp->fs_frag;
/*	bcopy((char *)&(fsp->fs_rotbl[blk]), sp->f_fstr, 14);	*/
	bcopy((char *)&(fs_rotbl(fsp)[blk]), sp->f_fstr, 14);
	return (0);
}

/*
 * Flush any pending I/O to file system vfsp.
 * The ufs_update() routine will only flush *all* ufs files.
 */
/*ARGSUSED*/
static int
ufs_sync(vfsp, flag, cr)
	struct vfs *vfsp;
	short flag;
	struct cred *cr;
{
	ufs_update(flag);
	return (0);
}

void
sbupdate(vfsp)
	struct vfs *vfsp;
{
	register struct ufsvfs *ufsvfsp = (struct ufsvfs *)vfsp->vfs_data;
	register struct fs *fs = ufsvfsp->vfs_fs;
	register struct buf *bp;
	int blks;
	caddr_t space;
	int i;
	long size;

	ULOCKFS_SET_MOD((&ufsvfsp->vfs_ulockfs));

	blks = howmany(fs->fs_cssize, fs->fs_fsize);
	space = (caddr_t)fs->fs_csp[0];
	for (i = 0; i < blks; i += fs->fs_frag) {
		size = fs->fs_bsize;
		if (i + fs->fs_frag > blks)
			size = (blks - i) * fs->fs_fsize;
		bp = getblk(vfsp->vfs_dev,
			(daddr_t)(fsbtodb(fs, fs->fs_csaddr+i)),
			fs->fs_bsize);
		bcopy(space, bp->b_un.b_addr, (u_int)size);
		space += size;
		bp->b_bcount = size;
		bwrite(bp);
	}
	mutex_enter(&ufsvfsp->vfs_lock);
	ufs_sbwrite(ufsvfsp);
	mutex_exit(&ufsvfsp->vfs_lock);
}

static int
ufs_vget(vfsp, vpp, fidp)
	struct vfs *vfsp;
	struct vnode **vpp;
	struct fid *fidp;
{
	register struct ufid *ufid;
	register struct fs *fs = getfs(vfsp);
	struct inode *ip;
	struct ulockfs *ulp;
	int error = 0;

	/* obey lockfs protocol */
	ulp = (struct ulockfs *) &(((struct ufsvfs *) vfsp->vfs_data)
		-> vfs_ulockfs);
	if (error = ufs_lockfs_begin(ulp, ULOCKFS_LOOKUP_MASK))
		return (error);

	ufid = (struct ufid *)fidp;
	if (ufs_iget(vfsp, fs, ufid->ufid_ino, &ip, CRED())) {
		*vpp = NULL;
		goto errout;
	}
	rw_enter(&ip->i_contents, RW_WRITER);
	if (ip->i_gen != ufid->ufid_gen) {
		idrop(ip);	/* Releases i_contents */
		*vpp = NULL;
		goto errout;
	}
	*vpp = ITOV(ip);
	if ((ip->i_mode & ISVTX) && !(ip->i_mode & (IEXEC | IFDIR))) {
		mutex_enter(&(*vpp)->v_lock);
		(*vpp)->v_flag |= VISSWAP;
		mutex_exit(&(*vpp)->v_lock);
	}
	rw_exit(&ip->i_contents);
errout:
	/* follow lockfs protocol */
	ufs_lockfs_end(ulp);

	return (0);
}

/* ARGSUSED */
static int
ufs_swapvp(vfsp, vpp, nm)
	struct vfs *vfsp;
	struct vnode **vpp;
	char *nm;
{
	return (ENOSYS);
}
