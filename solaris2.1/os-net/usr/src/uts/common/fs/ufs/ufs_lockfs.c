/*	Copyright (c) 1991 Sun Microsystems, Inc (SMI) */
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF SMI	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)ufs_lockfs.c	1.12	92/08/13 SMI"	/* SunOS-4.1.1 */

#include <sys/types.h>
#include <sys/t_lock.h>
#include <sys/param.h>
#include <sys/time.h>
#include <sys/systm.h>
#include <sys/sysmacros.h>
#include <sys/resource.h>
#include <sys/signal.h>
#include <sys/cred.h>
#include <sys/user.h>
#include <sys/buf.h>
#include <sys/vfs.h>
#include <sys/vnode.h>
#include <sys/proc.h>
#include <sys/disp.h>
#include <sys/file.h>
#include <sys/fcntl.h>
#include <sys/flock.h>
#include <sys/kmem.h>
#include <sys/uio.h>
#include <sys/conf.h>
#include <sys/mman.h>
#include <sys/pathname.h>
#include <sys/debug.h>
#include <sys/vmmeter.h>
#include <sys/vmsystm.h>
#include <sys/cmn_err.h>
#include <sys/vtrace.h>
#include <sys/acct.h>

#include <sys/fs/ufs_fs.h>
#include <sys/fs/ufs_inode.h>
#include <sys/fs/ufs_fsdir.h>
#ifdef QUOTA
#include <sys/fs/ufs_quota.h>
#endif
#include <sys/dirent.h>		/* must be AFTER <sys/fs/fsdir.h>! */
#include <sys/errno.h>
#include <sys/sysinfo.h>

#include <vm/hat.h>
#include <vm/page.h>
#include <vm/pvn.h>
#include <vm/as.h>
#include <vm/seg.h>
#include <vm/seg_map.h>
#include <vm/seg_vn.h>
#include <vm/rm.h>
#include <sys/swap.h>

extern int dnlc_purge_vfsp();
static int ufs_thaw_wlock();
static int ufs_thaw_hlock();
static int ufs_put_icache();
extern void page_idlock_enter();
extern void page_idlock_exit();
extern void _remque();
extern void _insque();

extern krwlock_t icache_lock;

/*
 * Validate lockfs request
 */
static int
ufs_getlfd(lockfsp, ul_lockfsp)
	struct lockfs *lockfsp;		/* new lock request */
	struct lockfs *ul_lockfsp;	/* old lock state */
{
	int	error = 0;

	/*
	 * no input flags defined
	 */
	if (lockfsp->lf_flags != 0) {
		error = EINVAL;
		goto errout;
	}

	/*
	 * check key
	 */
	if (!LOCKFS_IS_ULOCK(ul_lockfsp))
		if (lockfsp->lf_key != ul_lockfsp->lf_key) {
			error = EINVAL;
			goto errout;
	}

	lockfsp->lf_key = ul_lockfsp->lf_key + 1;

errout:
	return (error);
}

#ifdef	SYSACCT
/*
 * ufs_checkaccton
 *	check if accounting is turned on on this fs
 */
extern struct vnode	*acctvp;
ufs_checkaccton(vp)
	struct vnode	*vp;
{
	if (acctvp && acctvp->v_vfsp == vp->v_vfsp)
		return (EDEADLK);
	return (0);
}
#endif	/* SYSACCT */

/*
 * ufs_checkswapon
 *	check if local swapping is to file on this fs
 */
extern struct swapinfo	*swapinfo;
extern kmutex_t		anon_lock;
ufs_checkswapon(vp)
	struct vnode	*vp;
{
	struct swapinfo	*sip;

	mutex_enter(&anon_lock);
	for (sip = swapinfo; sip; sip = sip->si_next)
		if (sip->si_vp->v_vfsp == vp->v_vfsp) {
			mutex_exit(&anon_lock);
			return (EDEADLK);
		}
	mutex_exit(&anon_lock);
	return (0);
}

/*
 * ufs_freeze
 *	pend future accesses for current lock and desired lock
 */
int
ufs_freeze(ulp, lockfsp)
	struct ulockfs	*ulp;
	struct lockfs	*lockfsp;
{
	/*
	 * set to new lock type
	 */
	ulp->ul_lockfs.lf_lock = lockfsp->lf_lock;
	ulp->ul_lockfs.lf_key = lockfsp->lf_key;
	ulp->ul_lockfs.lf_comlen = lockfsp->lf_comlen;
	ulp->ul_lockfs.lf_comment = lockfsp->lf_comment;

	ulp->ul_fs_lock = (1 << ulp->ul_lockfs.lf_lock);

	return (0);
}

/*
 * ufs_unfreeze
 *	lock failed, reset the old lock
 */
void
ufs_unfreeze(ulp, lockfsp)
	struct ulockfs	*ulp;
	struct lockfs	*lockfsp;
{
	u_int		comlen;
	caddr_t		comment;

	/*
	 * can't unfreeze a hlock
	 */
	if (LOCKFS_IS_HLOCK(&ulp->ul_lockfs)) {
		/*
		 * free up comment from reset lock
		 */
		comlen  = lockfsp->lf_comlen;
		comment = lockfsp->lf_comment;
		goto out;
	} else {
		/*
		 * free up comment from failed lock
		 */
		comlen  = ulp->ul_lockfs.lf_comlen;
		comment = ulp->ul_lockfs.lf_comment;
	}

	/*
	 * reset lock
	 */
	bcopy((caddr_t)lockfsp, (caddr_t)&ulp->ul_lockfs,
		(u_int)sizeof (struct lockfs));

	ulp->ul_fs_lock = (1 << lockfsp->lf_lock);
out:
	kmem_free(comment, comlen);
}
/*
 * ufs_quiesce
 *	wait for outstanding accesses to finish
 */
int
ufs_quiesce(ulp)
	struct ulockfs	*ulp;
{
	int error = 0;

	/*
	 * Set a softlock to suspend future ufs_vnops so that
	 * this lockfs request will not be starved
	 */
	ULOCKFS_SET_SLOCK(ulp);

	/* check if there is any outstanding ufs vnodeops calls */
	while (ulp->ul_vnops_cnt)
		if (!cv_wait_sig(&ulp->ul_vnops_cnt_cv, &ulp->ul_lock)) {
			error = EINTR;
			goto out;
		}

out:
	/*
	 * unlock the soft lock
	 */
	ULOCKFS_CLR_SLOCK(ulp);

	return (error);
}

/*
 * ufs_flush_icache
 *	Go thru inode cache, remove all inodes of interest from hash chain.
 *	Flush everything that is currently dirty.  Blow Away all pages
 *	of inactive inodes. Return a list of inodes to be disposed of
 *	by the caller
 * 	precondition: the whole file system is locked from being accessed.
 *	That is, no new ufs_iget()s.  However, ufs_inactive() is allowed.
 */
int
ufs_flush_icache(vfsp, ilist)
	struct vfs *vfsp;
	struct inode **ilist;
{
	union ihead	*ih;
	struct inode	*ip, *inext, *ifirst = NULL;
	int		error;
	int		saverror = 0;
	int		odel = 0;
	dev_t		dev = vfsp->vfs_dev;
	timestruc_t	start_time;
	struct ufsvfs	*ufsvfsp = (struct ufsvfs *) vfsp->vfs_data;
	struct fs	*fsp = getfs(vfsp);

	/*
	 * purge dnlc
	 */
	(void) dnlc_purge_vfsp(vfsp, 0);

#ifdef	QUOTA
	/*
	 * flush quota records
	 */
	(void) qsync(ufsvfsp);
#endif	/* QUOTA */

	/*
	 * Create a list of inodes for this vfsp. Remove them immediately
	 * from hash chain in order to minimize the time for write locking
	 * the hash chain.
	 */
	rw_enter(&icache_lock, RW_WRITER);
	for (ih = ihead; ih < &ihead[INOHSZ]; ih++) {
		inext = ih->ih_chain[0];
		while (inext != (struct inode *)ih) {
			ip = inext;
			inext = ip->i_forw;
			if (ip->i_dev != dev) continue;

			/*
			 * hold and lock the inode
			 */
			VN_HOLD(ITOV(ip));
			rw_enter(&ip->i_contents, RW_WRITER);
			/*
			 * remove from free list
			 */
			mutex_enter(&ip->i_tlock);
			if ((ip->i_flag & IREF) == 0) {
				ufs_irmfree(ip);
				ip->i_flag |= IREF;
			}
			mutex_exit(&ip->i_tlock);
			/*
			 * remove from hash chain
			 */
			_remque(ip);
			ip->i_forw = ifirst;
			ip->i_back = NULL;
			ifirst = ip;
			/*
			 * prevent deadlock with free list lock
			 */
			rw_exit(&ip->i_contents);
		}
	}
	rw_exit(&icache_lock);

	/*
	 * At this point, all inodes are held.
	 * They will be released by ufs_put_icache or ufs_lockfs_fumount.
	 */

	/*
	 * flush w/invalidate pages
	 */
	inext = ifirst;
	while (inext != NULL) {
		ip = inext;
		inext = ip->i_forw;

		rw_enter(&ip->i_contents, RW_WRITER);
		/*
		 * asynchronously push all the dirty pages
		 */
		if ((error = ufs_syncip(ip, B_ASYNC, 0)) == 0)
			/*
			 * wait for io and discard all pages+mappings
			 */
			error = ufs_syncip(ip, B_INVAL, 0);
		rw_exit(&ip->i_contents);
		/*
		 * remember last error
		 */
		if (error)
			saverror = error;
		/*
		 * remember open, deleted files
		 */
		if ((ip->i_nlink <= 0) && (ip->i_mode))
			odel++;
	}


	/*
	 * synchronously flush superblock and summary info
	 */
	if (fsp->fs_ronly == 0 && fsp->fs_fmod) {
		fsp->fs_fmod = 0;
		sbupdate(vfsp);
	}
	/*
	 * flush w/invalidate block device pages and buf cache
	 */
	if ((error = VOP_PUTPAGE(ufsvfsp->vfs_devvp, (offset_t) 0, 0, B_INVAL,
	    CRED())) > 0)
		saverror = error;
	(void) bflush((dev_t)dev);
	(void) binval((dev_t)dev);

	/*
	 * need to set the clean flag
	 */
	if ((fsp->fs_ronly == 0) &&
	    (fsp->fs_clean != FSBAD) &&
	    (fsp->fs_clean != FSSUSPEND) &&
	    (saverror == 0) && (odel == 0)) {
		start_time.tv_sec = hrestime.tv_sec;
		start_time.tv_nsec = hrestime.tv_nsec;
		ufs_checkclean(vfsp, ufsvfsp, dev, &start_time);
	}

	/* put the inode back in hash, if error, or if requested */
	if ((saverror) || (ilist == NULL)) {

		(void) ufs_put_icache(vfsp, ifirst);

		if (ilist != NULL)
			*ilist = NULL;
	}
	else
		*ilist = ifirst;
	return (saverror);
}

/*
 * put the inodes taken away from the inode cahce by ufs_flush_icache
 * back to the inode cache
 */
static int
ufs_put_icache(vfsp, ilist)
	struct vfs	*vfsp;
	struct inode	*ilist;
{
	union ihead	*ih;
	struct inode	*ip, *inext;
	dev_t		dev = vfsp->vfs_dev;

	/* quick check for null */
	if (ilist == NULL)
		return (0);

	inext = ilist;
	while (inext != NULL) {
		ip = inext;
		inext = ip->i_forw;

		ip->i_forw = ip;
		ip->i_back = ip;

		/* put it back in the hash chain */
		ih = &ihead[INOHASH(dev, ip->i_number)];
		rw_enter(&icache_lock, RW_WRITER);
		_insque(ip, ih);
		rw_exit(&icache_lock);

		/*
		 * The inode was held by ufs_flush_icache.
		 * This call should be fast because ufs_flush_icache
		 * has done all the I/Os.
		 */
		VN_RELE(ITOV(ip));
	}
	return (0);
}

/*
 * ufs_flush
 *	This implements a per file system "destructive" flush.
 */
ufs_flush(vfsp)
	struct vfs *vfsp;
{
	return (ufs_flush_icache(vfsp, (struct inode **) NULL));
}

/*
 * ufs_thaw
 *	thaw file system lock down to current value
 */
static int
ufs_thaw(ulp)
	struct ulockfs	*ulp;
{
	int		error	= 0;
	int		noidel	= (ulp-> ul_flag & ULOCKFS_NOIDEL);
	struct inode	*ilist;
	struct vfs	*vfsp = ulp->ul_vfsp;
	struct ufsvfs	*ufsvfsp = (struct ufsvfs *) vfsp->vfs_data;
	struct fs	*fs = getfs(vfsp);

	/*
	 * if wlock or hlock
	 */
	if (ULOCKFS_IS_WLOCK(ulp) || ULOCKFS_IS_HLOCK(ulp)) {

		/*
		 * don't keep access times
		 * don't free deleted files
		 */
		ulp->ul_flag |= (ULOCKFS_NOIACC|ULOCKFS_NOIDEL);

		/*
		 * wait for writes for deleted files and superblock updates
		 */
		if (error = ufs_flush_icache(vfsp, &ilist))
			goto errout;

		/*
		 * special processing for wlock/hlock
		 */
		if (ULOCKFS_IS_WLOCK(ulp)) {
			error = ufs_thaw_wlock(vfsp, ilist);
			(void) ufs_put_icache(vfsp, ilist);
			if (error)
				goto errout;
		}
		if (ULOCKFS_IS_HLOCK(ulp)) {
			(void) ufs_thaw_hlock(ilist);
			(void) ufs_put_icache(vfsp, ilist);
		}
		/*
		 * Suspend clean flag processing
		 */
		if ((fs->fs_ronly == 0) &&
		    (fs->fs_clean != FSBAD) &&
		    (fs->fs_clean != FSSUSPEND)) {
			mutex_enter(&ufsvfsp->vfs_lock);
			fs->fs_clean = FSSUSPEND;
			ufs_sbwrite(ufsvfsp);
			mutex_exit(&ufsvfsp->vfs_lock);
		}
	} else {

		/*
		 * okay to keep access times
		 * okay to free deleted files
		 * okay to write the superblock
		 */
		ulp->ul_flag &= ~(ULOCKFS_NOIACC|ULOCKFS_NOIDEL);

		/*
		 * Enable clean flag processing
		 */
		if ((fs->fs_ronly == 0) &&
		    (fs->fs_clean == FSSUSPEND) &&
		    (ufsvfsp->vfs_dio == 0)) {
			mutex_enter(&ufsvfsp->vfs_lock);
			fs->fs_clean = FSACTIVE;
			ufs_sbwrite(ufsvfsp);
			mutex_exit(&ufsvfsp->vfs_lock);
		}

		/*
		 * flush in case deleted files are in memory
		 */
		if (noidel)
			if (error = ufs_flush(ulp->ul_vfsp))
				goto errout;
	}

errout:
	cv_broadcast(&ulp->ul_vnops_cnt_cv);
	return (error);
}

/*
 * ufs_thaw_wlock
 *	special processing when thawing down to wlock
 */
static int
ufs_thaw_wlock(vfsp, ilist)
	struct vfs	*vfsp;
	struct inode 	*ilist;
{
	struct inode	*ip, *inext;
	int		pages = 0;
	struct fs	*fsp = getfs(vfsp);

	inext = ilist;
	while (inext != NULL) {
		ip = inext;
		inext = ip->i_forw;
		rw_enter(&ip->i_contents, RW_WRITER);
		/*
		 * pages; pages are mlocked or slock failed -- fail wlock
		 */
		if ((ITOV(ip)->v_type != VCHR) && (ITOV(ip)->v_pages))
			pages++;
		if (fsp->fs_ronly)
			ip->i_flag &= ~(IMOD|IMODACC|IACC|IUPD|ICHG);
		rw_exit(&ip->i_contents);
	}
	/*
	 * Cannot write lock a file system that has pages
	 */
	if (pages)
		return (EPERM);
	return (0);
}

/*
 * ufs_thaw_hlock
 *	special processing when thawing down to hlock
 */
static int
ufs_thaw_hlock(ilist)
	struct inode 	*ilist;
{
	struct inode	*ip, *inext;

	/*
	 * blow away all pages - even if it is mlocked
	 */
	inext = ilist;
	while (inext != NULL) {
		ip = inext;
		inext = ip->i_forw;
		rw_enter(&ip->i_contents, RW_WRITER);
		ip->i_flag &= ~(IMOD|IMODACC|IACC|IUPD|ICHG);
		(void) ufs_syncip(ip, B_INVAL+B_FORCE, 0);
		rw_exit(&ip->i_contents);
	}
	return (0);
}

/*
 * ufs_reconcile_fs
 *	reconcile incore superblock with ondisk superblock
 */
static int
ufs_reconcile_fs(ulp)
	struct ulockfs	*ulp;
{
	int		i;
	struct fs	*mfs; 	/* in-memory superblock */
	struct fs	*dfs;	/* on-disk   superblock */
	struct buf	*bp;	/* on-disk   superblock buf */
	struct vfs	*vfsp;

	vfsp = ulp->ul_vfsp;
	mfs = getfs(vfsp);

	/*
	 * BIG BOO-BOO
	 */
	if (mfs->fs_fmod)
		return (EPERM);

	/*
	 * get the on-disk copy of the superblock
	 */
	bp = bread(vfsp->vfs_dev, SBLOCK, SBSIZE);
	if (bp->b_flags & B_ERROR) {
		brelse(bp);
		return (EIO);
	}
	dfs = bp->b_un.b_fs;

	/*
	 * if superblock has changed too much, abort
	 */
	if ((mfs->fs_sblkno		!= dfs->fs_sblkno) ||
	    (mfs->fs_cblkno		!= dfs->fs_cblkno) ||
	    (mfs->fs_iblkno		!= dfs->fs_iblkno) ||
	    (mfs->fs_dblkno		!= dfs->fs_dblkno) ||
	    (mfs->fs_cgoffset		!= dfs->fs_cgoffset) ||
	    (mfs->fs_cgmask		!= dfs->fs_cgmask) ||
	    (mfs->fs_bsize		!= dfs->fs_bsize) ||
	    (mfs->fs_fsize		!= dfs->fs_fsize) ||
	    (mfs->fs_frag		!= dfs->fs_frag) ||
	    (mfs->fs_bmask		!= dfs->fs_bmask) ||
	    (mfs->fs_fmask		!= dfs->fs_fmask) ||
	    (mfs->fs_bshift		!= dfs->fs_bshift) ||
	    (mfs->fs_fshift		!= dfs->fs_fshift) ||
	    (mfs->fs_fragshift		!= dfs->fs_fragshift) ||
	    (mfs->fs_fsbtodb		!= dfs->fs_fsbtodb) ||
	    (mfs->fs_sbsize		!= dfs->fs_sbsize) ||
	    (mfs->fs_nindir		!= dfs->fs_nindir) ||
	    (mfs->fs_nspf		!= dfs->fs_nspf) ||
	    (mfs->fs_trackskew		!= dfs->fs_trackskew) ||
	    (mfs->fs_cgsize		!= dfs->fs_cgsize) ||
	    (mfs->fs_ntrak		!= dfs->fs_ntrak) ||
	    (mfs->fs_nsect		!= dfs->fs_nsect) ||
	    (mfs->fs_spc		!= dfs->fs_spc) ||
	    (mfs->fs_cpg		!= dfs->fs_cpg) ||
	    (mfs->fs_ipg		!= dfs->fs_ipg) ||
	    (mfs->fs_fpg		!= dfs->fs_fpg) ||
	    (mfs->fs_postblformat	!= dfs->fs_postblformat) ||
	    (mfs->fs_magic		!= dfs->fs_magic)) {
		brelse(bp);
		return (EACCES);
	}

	/*
	 * get new summary info
	 */
	if (ufs_getsummaryinfo(vfsp->vfs_dev, dfs)) {
		brelse(bp);
		return (EIO);
	}

	/*
	 * release old summary info and update in-memory superblock
	 */
	kmem_free((caddr_t)mfs->fs_csp[0], (u_int)mfs->fs_cssize);
	for (i = 0; i < MAXCSBUFS; ++i)
		mfs->fs_csp[i] = dfs->fs_csp[i];

	/*
	 * update fields allowed to change
	 */
	mfs->fs_size		= dfs->fs_size;
	mfs->fs_dsize		= dfs->fs_dsize;
	mfs->fs_ncg		= dfs->fs_ncg;
	mfs->fs_minfree		= dfs->fs_minfree;
	mfs->fs_rotdelay	= dfs->fs_rotdelay;
	mfs->fs_rps		= dfs->fs_rps;
	mfs->fs_maxcontig	= dfs->fs_maxcontig;
	mfs->fs_maxbpg		= dfs->fs_maxbpg;
	mfs->fs_csmask		= dfs->fs_csmask;
	mfs->fs_csshift		= dfs->fs_csshift;
	mfs->fs_optim		= dfs->fs_optim;
	mfs->fs_csaddr		= dfs->fs_csaddr;
	mfs->fs_cssize		= dfs->fs_cssize;
	mfs->fs_ncyl		= dfs->fs_ncyl;
	mfs->fs_cstotal		= dfs->fs_cstotal;

	/* XXX What to do about sparecon? */

	/* XXX need to copy volume label */

	/*
	 * ondisk clean flag overrides inmemory clean flag iff == FSBAD
	 */
	if (FSOKAY != dfs -> fs_state + dfs->fs_time)
		mfs->fs_clean = FSBAD;
	if (dfs->fs_clean == FSBAD)
		mfs->fs_clean = FSBAD;
	brelse(bp);
	return (0);
}

/*
 * ufs_reconcile_ip
 *	reconcile ondisk inode with incore inode
 */
static int
ufs_reconcile_ip(fs, ip)
	struct fs	*fs;
	struct inode	*ip;		/* incore inode */
{
	int		i;
	int		ndaddr;
	int		niaddr;
	struct dinode	*dp;		/* ondisk inode */
	struct buf	*bp	= NULL;
	uid_t		d_uid;
	gid_t		d_gid;
	int		error = 0;

	/*
	 * BIG BOO-BOO, reconciliation fails
	 */
	if (ip->i_flag & (IMOD|IMODACC|IACC|IUPD|ICHG))
		return (EPERM);

	/*
	 * get the dinode
	 */
	bp = bread(ip->i_dev, (daddr_t)fsbtodb(fs, itod(fs, ip->i_number)),
	    (int)fs->fs_bsize);
	if (bp->b_flags & B_ERROR) {
		brelse(bp);
		return (EIO);
	}
	dp  = bp->b_un.b_dino;
	dp += itoo(fs, ip->i_number);

	rw_enter(&ip->i_contents, RW_WRITER);

	/*
	 * handle Sun's implementation of EFT
	 */
	d_uid = (dp->di_suid == UID_LONG) ? dp->di_uid : (uid_t) dp->di_suid;
	d_gid = (dp->di_sgid == GID_LONG) ? dp->di_gid : (uid_t) dp->di_sgid;

	/*
	 * some fields are not allowed to change
	 */
	if ((ip->i_mode  != dp->di_mode) ||
	    (ip->i_uid   != d_uid) ||
	    (ip->i_gid   != d_gid)) {
		error = EACCES;
		goto out;
	}

	/*
	 * and some are allowed to change
	 */
	ip->i_size		= dp->di_size;
	ip->i_ic.ic_flags	= dp->di_ic.ic_flags;
	ip->i_blocks		= dp->di_blocks;
	ip->i_gen		= dp->di_gen;
	ip->i_nlink		= dp->di_nlink;
	if (ip->i_flag & IFASTSYMLNK) {
		ndaddr = 1;
		niaddr = 0;
	} else {
		ndaddr = NDADDR;
		niaddr = NIADDR;
	}
	for (i = 0; i < ndaddr; ++i)
		ip->i_db[i] = dp->di_db[i];
	for (i = 0; i < niaddr; ++i)
		ip->i_ib[i] = dp->di_ib[i];

out:
	rw_exit(&ip->i_contents);
	brelse(bp);
	return (error);
}

/*
 * ufs_reconcile_inodes
 *	reconcile all incore inodes for this fs with ondisk inodes
 */
static int
ufs_reconcile_inodes(ulp)
	struct ulockfs	*ulp;
{
	struct inode	*ilist, *ip, *inext;
	int		error = 0;
	struct fs	*fs;

	fs = getfs(ulp->ul_vfsp);
	(void) ufs_flush_icache(ulp->ul_vfsp, &ilist);

	inext = ilist;
	while ((inext != NULL) && (error == 0)) {
		ip = inext;
		inext = ip->i_forw;
		error = ufs_reconcile_ip(fs, ip);
	}
	(void) ufs_put_icache(ulp->ul_vfsp, ilist);
	return (error);
}

/*
 * ufs_reconcile
 *	reconcile ondisk superblock/inodes with any incore
 */
static int
ufs_reconcile(ulp)
	struct ulockfs	*ulp;
{
	int		error = 0;

	/*
	 * get rid of as much inmemory data as possible
	 */
	(void) ufs_flush(ulp->ul_vfsp);

	/*
	 * reconcile the superblock and inodes
	 */
	if (error = ufs_reconcile_fs(ulp))
		return (error);
	if (error = ufs_reconcile_inodes(ulp))
		return (error);

	return (error);
}

/*
 * File system locking
 */
int
ufs_fiolfs(vp, lockfsp)
	struct vnode *vp;
	struct lockfs *lockfsp;
{
	struct ulockfs *ulp;
	struct lockfs lfs;
	int	error;

	/* check valid lock type */
	if (lockfsp->lf_lock > LOCKFS_MAXLOCK)
		return (EINVAL);

	/* wait for existing sync to complete */
	mutex_enter(&ufs_syncbusy);

	ulp = VTOUL(vp);

	mutex_enter(&ulp->ul_lock);

	/*
	 * Quit if there is another lockfs request in progress
	 * that is waiting for existing ufs_vnops to complete.
	 */
	if (ULOCKFS_IS_BUSY(ulp)) {
		error = EBUSY;
		goto errexit;
	}

	/* cannot ulocked or downgrade a hard-lock */
	if (ULOCKFS_IS_HLOCK(ulp)) {
		error = EIO;
		goto errexit;
	}

	/* get and validate the input lockfs request */
	if (error = ufs_getlfd(lockfsp, &ulp->ul_lockfs))
		goto errexit;

	/*
	 * save current ulockfs struct
	 */
	bcopy((caddr_t) &ulp->ul_lockfs, (caddr_t) &lfs,
		(u_int) sizeof (struct lockfs));

	/*
	 * Freeze the file system (pend future accesses)
	 */

	if (error = ufs_freeze(ulp, lockfsp))
		goto errexit;

	/*
	 * Set locking in progress because ufs_quiesce may free the
	 * ul_lock mutex.
	 */

	ULOCKFS_SET_BUSY(ulp);
	/* update the ioctl copy */
	LOCKFS_SET_BUSY(&ulp->ul_lockfs);

	/*
	 * Quiesce (wait for outstanding accesses to finish)
	 */
	if (error = ufs_quiesce(ulp))
		goto errout;

	/*
	 * can't wlock fs with accounting or local swap file
	 */
	if (ULOCKFS_IS_WLOCK(ulp)) {
#ifdef	SYSACCT
		if (error = ufs_checkaccton(vp))
			goto errout;
#endif	SYSACCT
		if (error = ufs_checkswapon(vp))
			goto errout;
	}

	/*
	 * reconcile superblock and inodes if fs was wlocked
	 */
	if (LOCKFS_IS_WLOCK(&lfs))
		if (error = ufs_reconcile(ulp))
			goto errout;
	/*
	 * At least everything *currently* dirty goes out.
	 */
	if (error = ufs_flush(ulp->ul_vfsp))
		goto errout;

	/*
	 * thaw file system and wakeup pended processes
	 */
	if (error = ufs_thaw(ulp))
		goto errout;

	/*
	 * reset modified flag if not already write locked
	 */
	if (!LOCKFS_IS_WLOCK(&lfs))
		ULOCKFS_CLR_MOD(ulp);

	/*
	 * idle the lock struct
	 */
	ULOCKFS_CLR_BUSY(ulp);
	/* update the ioctl copy */
	LOCKFS_CLR_BUSY(&ulp->ul_lockfs);

	/*
	 * free current comment
	 */
	kmem_free((caddr_t)lfs.lf_comment, (u_int)lfs.lf_comlen);

	mutex_exit(&ulp->ul_lock);
	mutex_exit(&ufs_syncbusy);
	return (0);

errout:
	/*
	 * if possible, apply original lock and clean up lock things
	 */
	ufs_unfreeze(ulp, &lfs);
	(void) ufs_thaw(ulp);
	ULOCKFS_CLR_BUSY(ulp);
	LOCKFS_CLR_BUSY(&ulp->ul_lockfs);

errexit:
	mutex_exit(&ulp->ul_lock);
	mutex_exit(&ufs_syncbusy);
	return (error);
}

/*
 * fiolfss
 * 	return the current file system locking state info
 */
int
ufs_fiolfss(vp, lockfsp)
	struct vnode *vp;
	struct lockfs *lockfsp;
{
	struct ulockfs *ulp;

	/* file system has been forcibly unmounted */
	if (VTOI(vp)->i_ufsvfs == NULL)
		return (EIO);

	ulp = VTOUL(vp);

	mutex_enter(&ulp->ul_lock);
	*lockfsp = ulp->ul_lockfs;	/* structure assignment */
	if (ULOCKFS_IS_MOD(ulp))
		lockfsp->lf_flags |= LOCKFS_MOD;
	mutex_exit(&ulp->ul_lock);
	return (0);
}

/*
 * ufs_lockfs_fumount - forced umount
 *	set i_vfsufs to null for all referenced inodes
 */
int
ufs_lockfs_fumount(vfsp)
	struct vfs *vfsp;
{
	struct inode *ilist;
	struct inode    *ip, *inext;
	struct vnode *vp;


	(void) ufs_flush_icache(vfsp, &ilist);

	/*
	 * Note: All I/Os have been done in ufs_flush_icache().
	 */
	inext = ilist;
	while (inext != NULL) {
		ip = inext;
		inext = ip->i_forw;
		ip->i_forw = ip->i_back = ip;

		/* forced umount, mask out all i_ufsvfs */
		ip->i_ufsvfs = NULL;
		vp = ITOV(ip);
		vp->v_vfsp = NULL;
		VN_RELE(vp);
	}

	return (0);
}
/*
 * ufs_check_lockfs
 *	check whether a ufs_vnops conflicts with the file system lock
 */
int
ufs_check_lockfs(ulp, mask)
	struct ulockfs	*ulp;
	u_long		mask;
{
	k_sigset_t	smask;
	int		sig;
	void		sigintr();
	void		sigunintr();

	ASSERT(MUTEX_HELD(&ulp->ul_lock));

	if (ULOCKFS_IS_HLOCK(ulp))
		return (EIO);

	while (ulp->ul_fs_lock & mask) {
		if ((curthread->t_flag & T_DONTPEND) &&
		    !ULOCKFS_IS_SLOCK(ulp)) {
			curthread->t_flag |= T_WOULDBLOCK;
			return (EAGAIN);
		}
		curthread->t_flag &= ~T_WOULDBLOCK;
		if (((struct ufsvfs *)(ulp->ul_vfsp->vfs_data))->vfs_nointr)
			cv_wait(&ulp->ul_vnops_cnt_cv, &ulp->ul_lock);
		else {
			sigintr(&smask, 1);
			sig = cv_wait_sig(&ulp->ul_vnops_cnt_cv, &ulp->ul_lock);
			sigunintr(&smask);
			if (!sig)
				return (EINTR);
		}
	}
	ulp->ul_vnops_cnt++;
	return (0);
}

/*
 * ufs_lockfs_begin - start the lockfs locking protocol
 */
int
ufs_lockfs_begin(ulp, mask)
	struct ulockfs *ulp;
	u_long	mask;
{
	int error;

	mutex_enter(&ulp->ul_lock);
	if (ULOCKFS_IS_ULOCK(ulp) && !ULOCKFS_IS_SLOCK(ulp))
		ulp->ul_vnops_cnt++;
	else {
		if (error = ufs_check_lockfs(ulp, mask)) {
			mutex_exit(&ulp->ul_lock);
			return (error);
		}
	}
	mutex_exit(&ulp->ul_lock);

	curthread->t_flag |= T_DONTBLOCK;
	return (0);
}

/*
 * ufs_lockfs_end - terminate the lockfs locking protocol
 */
void
ufs_lockfs_end(ulp)
	struct ulockfs *ulp;
{
	curthread->t_flag &= ~T_DONTBLOCK;
	mutex_enter(&ulp->ul_lock);
	if (--ulp->ul_vnops_cnt == 0)
		cv_broadcast(&ulp->ul_vnops_cnt_cv);
	mutex_exit(&ulp->ul_lock);
}


int
ufs_lockfs_vp_begin(vp, mask, ulpp)
	struct vnode	*vp;
	u_long		mask;
	struct ulockfs	**ulpp;
{
	/* file system has been forcibly unmounted */
	if (VTOI(vp)->i_ufsvfs == NULL)	{
		*ulpp = NULL;
		return (EIO);
	} else if (curthread->t_flag & T_DONTBLOCK) {
		*ulpp = NULL;
		return (0);
	} else {
		/* inline ufs_lockfs_begin() */
		struct ulockfs *ulp = VTOUL(vp);
		int error;

		mutex_enter(&ulp->ul_lock);
		if (ULOCKFS_IS_ULOCK(ulp) && !ULOCKFS_IS_SLOCK(ulp))
			ulp->ul_vnops_cnt++;
		else {
			if (error = ufs_check_lockfs(ulp, mask)) {
				mutex_exit(&ulp->ul_lock);
				*ulpp = NULL;
				return (error);
			}
		}
		mutex_exit(&ulp->ul_lock);
		curthread->t_flag |= T_DONTBLOCK;
		*ulpp = ulp;
		return (0);
	}
}

void
ufs_lockfs_vp_end(ulp)
	struct ulockfs *ulp;

{
	if (ulp != NULL) {
		/* inline ufs_lockfs_end() */
		curthread->t_flag &= ~T_DONTBLOCK;
		mutex_enter(&ulp->ul_lock);
		if (--ulp->ul_vnops_cnt == 0)
			cv_broadcast(&ulp->ul_vnops_cnt_cv);
		mutex_exit(&ulp->ul_lock);
	}
}

/*
 * ufs_lockfs_getpage_begin() is a specialized version of
 * ufs_lockfs_vp_begin() called by ufs_getpage().
 */
int
ufs_lockfs_getpage_begin(vp, seg, read_access, ulpp, protp)
	struct vnode    *vp;
	struct seg	*seg;
	int		read_access;
	struct ulockfs  **ulpp;
	u_int		*protp;
{
	struct segvn_data	*svd;
	u_long			mask;

	/*
	 * file system has been forcibly unmounted
	 */
	if (VTOI(vp)->i_ufsvfs == NULL) {
		*ulpp = NULL;
		return (EIO);
	} else if (curthread->t_flag & T_DONTBLOCK) {
		/*
		 * Recursive VOP call (e.g., VOP_READ calling VOP_GETPAGE);
		 * ignore
		 */
		*ulpp = NULL;
		return (0);
	} else {
		/*
		 * Do lockfs protocol
		 */
		struct ulockfs *ulp = VTOUL(vp);
		int error;

		mutex_enter(&ulp->ul_lock);
		if (ULOCKFS_IS_ULOCK(ulp) && !ULOCKFS_IS_SLOCK(ulp))
			/*
			 * fs is not locked, simply inc the active-ops counter
			 */
			ulp->ul_vnops_cnt++;
		else {
			svd = (struct segvn_data *)seg->s_data;
			if (svd->type != MAP_SHARED) {
				mask = (u_long)ULOCKFS_GETREAD_MASK;
			} else if (protp && read_access) {
				/*
				 * Restrict the mapping to readonly.
				 * Writes to this mapping will cause
				 * another fault which will then
				 * be suspended if fs is write locked
				 */
				*protp &= ~PROT_WRITE;
				mask = (u_long)ULOCKFS_GETREAD_MASK;
			} else
				mask = (u_long)ULOCKFS_GETWRITE_MASK;

			/*
			 * will sleep if this fs is locked against this VOP
			 */
			if (error = ufs_check_lockfs(ulp, mask)) {
				mutex_exit(&ulp->ul_lock);
				*ulpp = NULL;
				return (error);
			}
		}
		mutex_exit(&ulp->ul_lock);
		/*
		 * This thread ignores the lockfs protocol for future VOP calls
		 */
		curthread->t_flag |= T_DONTBLOCK;
		*ulpp = ulp;
		return (0);
	}
}
