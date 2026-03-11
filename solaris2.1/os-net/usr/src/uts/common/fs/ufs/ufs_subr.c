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
 *	All rights reserved.
 *
 */

#ident	"@(#)ufs_subr.c	2.64	92/08/05 SMI"
/* From: SVr4.0 fs:fs/ufs/ufs_subr.c  1.20	*/

#include <sys/types.h>
#include <sys/t_lock.h>
#include <sys/param.h>
#include <sys/time.h>
#include <sys/fs/ufs_fs.h>
#include <sys/cmn_err.h>

#ifdef _KERNEL

#include <sys/systm.h>
#include <sys/sysmacros.h>
#include <sys/buf.h>
#include <sys/conf.h>
#include <sys/user.h>
#include <sys/var.h>
#include <sys/vfs.h>
#include <sys/vnode.h>
#include <sys/proc.h>
#include <sys/debug.h>
#include <sys/fs/ufs_inode.h>
#include <sys/kmem.h>
#include <sys/vtrace.h>
#include <vm/hat.h>
#include <vm/as.h>
#include <vm/seg.h>
#include <vm/page.h>
#include <vm/pvn.h>
#include <vm/seg_map.h>
#include <sys/swap.h>
#include <vm/seg_kmem.h>

#else  /* _KERNEL */

#define	ASSERT(x)		/* don't use asserts for fsck et al */

#endif  /* _KERNEL */

#ifdef _KERNEL

struct check_node {
	struct vfs *vfsp;
	struct ufsvfs *ufsvfs;
	dev_t vfs_dev;
};
static int still_mounted();

/*
 * ufs_update performs the ufs part of `sync'.  It goes through the disk
 * queues to initiate sandbagged IO; goes through the inodes to write
 * modified nodes; and it goes through the mount table to initiate
 * the writing of the modified super blocks.
 */
void
ufs_update(flag)
	int flag;
{
	register struct vfs *vfsp;
	extern struct vfsops ufs_vfsops;
	struct fs *fs;
	struct ufsvfs *ufsvfsp;
	struct vfs *update_list = 0;
	timestruc_t start_time;
	int check_cnt = 0;
	size_t check_size;
	struct check_node *check_list, *ptr;

	mutex_enter(&ufs_syncbusy);
	/*
	 * Find all ufs vfs structures and add them to the update list.
	 * This is so that we don't hold the vfslock for a long time.
	 * If vfs_lock fails then skip it because somebody is doing a
	 * unmount on it.
	 */
	mutex_enter(&vfslist);
	for (vfsp = rootvfs; vfsp != NULL; vfsp = vfsp->vfs_next)
		if (vfsp->vfs_op == &ufs_vfsops && vfs_lock(vfsp) == 0) {
			vfsp->vfs_list = update_list;
			update_list = vfsp;
			check_cnt++;
		}
	mutex_exit(&vfslist);
	if (update_list == NULL) {
		mutex_exit(&ufs_syncbusy);
		return;
	}

	check_size = sizeof (struct check_node) * check_cnt;
	check_list = ptr =
	    (struct check_node *) kmem_alloc(check_size, KM_NOSLEEP);

	/*
	 * Write back modified superblocks.
	 * Consistency check that the superblock of
	 * each file system is still in the buffer cache.
	 */
	check_cnt = 0;
	for (vfsp = update_list; vfsp != NULL; vfsp = vfsp->vfs_list) {
		ufsvfsp = (struct ufsvfs *)vfsp->vfs_data;
		fs = ufsvfsp->vfs_fs;
		mutex_enter(&ufsvfsp->vfs_lock);
		/*
		 * Build up the STABLE check list, so we don't need to
		 * lock the vfs until the actual checking.
		 */
		if (check_list != NULL) {
			if ((fs->fs_ronly == 0) &&
			    (fs->fs_clean != FSBAD) &&
			    (fs->fs_clean != FSSUSPEND)) {
				/* ignore if read only or BAD or SUPEND */
				ptr->vfsp = vfsp;
				ptr->ufsvfs = ufsvfsp;
				ptr->vfs_dev = vfsp->vfs_dev;
				ptr++;
				check_cnt++;
			}
		}

		if (fs->fs_fmod == 0) {
			mutex_exit(&ufsvfsp->vfs_lock);
			vfs_unlock(vfsp);
			continue;
		}
		if (fs->fs_ronly != 0) {
			mutex_exit(&ufsvfsp->vfs_lock);
			mutex_exit(&ufs_syncbusy);
			cmn_err(CE_PANIC, "fs = %s update: ro fs mod\n",
				fs->fs_fsmnt);
		}
		fs->fs_fmod = 0;
		mutex_exit(&ufsvfsp->vfs_lock);

		sbupdate(vfsp);
		vfs_unlock(vfsp);
	}
	ufs_flushi(flag);
	/*
	 * Force stale buffer cache information to be flushed,
	 * for all devices.  This should cause any remaining control
	 * information (e.g., cg and inode info) to be flushed back.
	 */
	bflush((dev_t)NODEV);

	if (check_list == NULL) {
		mutex_exit(&ufs_syncbusy);
		return;
	}

	/*
	 * For each UFS filesystem in the STABLE check_list, update
	 * the clean flag if warranted.
	 */
	start_time.tv_sec = hrestime.tv_sec;
	start_time.tv_nsec = hrestime.tv_nsec;
	for (ptr = check_list; check_cnt > 0; check_cnt--, ptr++) {
		if (still_mounted(ptr)) {
			ufs_checkclean(ptr->vfsp, ptr->ufsvfs,
			    ptr->vfs_dev, &start_time);
			vfs_unlock(ptr->vfsp);
		}
	}

	mutex_exit(&ufs_syncbusy);
	kmem_free((void *)check_list, check_size);
	return;
}

void
ufs_flushi(flag)
	int flag;
{
	register struct inode *ip, *lip;
	register struct vnode *vp;
	register int cheap = flag & SYNC_ATTR;

	/*
	 * Write back each (modified) inode,
	 * but don't sync back pages if vnode is
	 * part of the virtual swap device.
	 */
	register union  ihead *ih;
	extern krwlock_t	icache_lock;

	rw_enter(&icache_lock, RW_READER);
	for (ih = ihead; ih < &ihead[INOHSZ]; ih++) {
		for (ip = ih->ih_chain[0], lip = NULL;
		    ip && ip != (struct inode *)ih; ip = ip->i_forw) {
			int	flag = ip->i_flag;	/* Atomic read */

			vp = ITOV(ip);
			/*
			 * Skip locked & inactive inodes.
			 * Skip inodes w/ no pages and no inode changes.
			 * Skip inodes from read only vfs's.
			 */
			if ((flag & IREF) == 0 ||
			    ((vp->v_pages == NULL) &&
			    ((flag & (IMODACC|IMOD|IACC|IUPD|ICHG)) == 0)) ||
			    (vp->v_vfsp == NULL) ||
			    ((vp->v_vfsp->vfs_flag & VFS_RDONLY) != 0))
				continue;

			if (!rw_tryenter(&ip->i_contents, RW_WRITER))
				continue;

			VN_HOLD(vp);
			/*
			 * Can't call ufs_iput with ip because we may
			 * kmem_free the inode destorying i_forw.
			 */
			if (lip != NULL)
				ufs_iput(lip);
			lip = ip;

			/*
			 * If this is an inode sync for file system hardening
			 * or this is a full sync but file is a swap file,
			 * don't sync pages but make sure the inode is up
			 * to date.  In other cases, push everything out.
			 */
			if (cheap || IS_SWAPVP(vp)) {
				ufs_iupdat(ip, 0);
			} else {
				(void) ufs_syncip(ip, B_ASYNC, I_SYNC);
			}
			rw_exit(&ip->i_contents);
		}
		if (lip != NULL)
			ufs_iput(lip);
	}
	rw_exit(&icache_lock);
}

/*
 * Flush all the pages associated with an inode using the given 'flags',
 * then force inode information to be written back using the given 'waitfor'.
 */
int
ufs_syncip(ip, flags, waitfor)
	register struct inode *ip;
	int flags;
	int waitfor;
{
	int	error;
	int	fastsymflag;		/* fast symbolic link is active */
	long	fastsymlnk[FSL_SIZE/4];	/* for sun4 alignment */
	ino_t	ino;			/* old ino number */
	long	igen;			/* old generation number */
	register struct vnode *vp = ITOV(ip);

	ASSERT(RW_WRITE_HELD(&ip->i_contents));

	TRACE_3 (TR_FAC_UFS, TR_UFS_SYNCIP_START,
		"ufs_syncip_start:vp %x flags %x waitfor %x",
		vp, flags, waitfor);

	/*
	 * Return if file system has been forcibly umounted.
	 */
	if (ip->i_ufsvfs == NULL)
		return (0);

	fastsymflag = ip->i_flag & IFASTSYMLNK;
	if (fastsymflag) {
		/* remove fast symbolic links from inode */
		int i;

		ino = ip->i_number;
		igen = ip->i_gen;
		(void) bcopy((caddr_t) &ip->i_db[1],
			(caddr_t) fastsymlnk, (u_int)ip->i_size);
		mutex_enter(&ip->i_tlock);
		ip->i_flag &= ~IFASTSYMLNK;
		mutex_exit(&ip->i_tlock);
		for (i = 1; i < NDADDR && ip->i_db[i]; i++)
			ip->i_db[i] = 0;
		for (i = 0; i < NIADDR && ip->i_ib[i]; i++)
			ip->i_ib[i] = 0;
	}
	/*
	 * The data for directories is always written synchronously
	 * so we can skip pushing pages if we are just doing a B_ASYNC
	 */
	if (vp->v_pages == NULL || vp->v_type == VCHR ||
	    (vp->v_type == VDIR && flags == B_ASYNC)) {
		error = 0;
	} else {
		rw_exit(&ip->i_contents);
		error = VOP_PUTPAGE(vp, (offset_t)0, (u_int)0, flags, CRED());
		rw_enter(&ip->i_contents, RW_WRITER);
	}
	if (ip->i_flag & (IUPD |IACC | ICHG | IMOD |IMODACC))
		ufs_iupdat(ip, waitfor);
	/* restore fast symbolic links back to incore inode */
	if (fastsymflag) {
		if (ip->i_number == ino && ip->i_gen == igen) {
			(void) bcopy((caddr_t) fastsymlnk,
			    (caddr_t) &ip->i_db[1], (u_int)ip->i_size);
			mutex_enter(&ip->i_tlock);
			ip->i_flag |= IFASTSYMLNK;
			mutex_exit(&ip->i_tlock);
		}
	}
	TRACE_2 (TR_FAC_UFS, TR_UFS_SYNCIP_END,
		"ufs_syncip_end:vp %x error %d",
		vp, error);

	return (error);
}

/*
 * Flush all indirect blocks related to an inode.
 * N.B. No support for three levels of indirect blocks.
 */
int
ufs_sync_indir(ip)
	register struct inode *ip;
{
	register int i;
	register daddr_t blkno;
	register daddr_t lbn;	/* logical blkno of last blk in file */
	register daddr_t clbn;	/* current logical blk */
	register daddr_t *bap;
	struct fs *fs;
	struct buf *bp;
	int bsize;

	fs = ip->i_fs;
	bsize = fs->fs_bsize;
	lbn = lblkno(fs, ip->i_size - 1);
	if (lbn < NDADDR)
		return (0);	/* No indirect blocks used */
	if (lbn < NDADDR + NINDIR(fs)) {
		/* File has one indirect block. */
		blkflush(ip->i_dev, (daddr_t)fsbtodb(fs, ip->i_ib[0]));
		return (0);
	}

	/* Write out all the first level indirect blocks */
	for (i = 0; i <= NIADDR; i++) {
		if ((blkno = ip->i_ib[i]) == 0)
			continue;
		blkflush(ip->i_dev, (daddr_t)fsbtodb(fs, blkno));
	}
	/* Write out second level of indirect blocks */
	if ((blkno = ip->i_ib[1]) == 0)
		return (0);
	bp = bread(ip->i_dev, (daddr_t)fsbtodb(fs, blkno), bsize);
	if (bp->b_flags & B_ERROR) {
		brelse(bp);
		return (EIO);
	}
	bap = bp->b_un.b_daddr;
	clbn = NDADDR + NINDIR(fs);
	for (i = 0; i < NINDIR(fs); i++) {
		if (clbn > lbn)
			break;
		clbn += NINDIR(fs);
		if ((blkno = bap[i]) == 0)
			continue;
		blkflush(ip->i_dev, (daddr_t)fsbtodb(fs, blkno));
	}
	brelse(bp);
	return (0);
}

/*
 * Check that a specified block number is in range.
 */
int
ufs_badblock(fs, bn)
	register struct fs *fs;
	daddr_t bn;
{

	if ((unsigned)bn >= fs->fs_size) {
		cmn_err(CE_WARN,
		    "bad block %d, %s: bad block\n", bn, fs->fs_fsmnt);
		return (1);
	}
	return (0);
}

/*
 * As part of the ufs 'sync' operation, this routine is called to mark
 * the filesystem as STABLE if there is no modified metadata in memory.
 */
void
ufs_checkclean(vfsp, ufsvfsp, dev, timevp)
	register struct vfs *vfsp;
	register struct ufsvfs *ufsvfsp;
	register dev_t dev;
	register timestruc_t *timevp;
{
	register struct fs *fs;
	static int ufs_icheck();
	struct ulockfs *ulp = &ufsvfsp->vfs_ulockfs;

	ASSERT(vfsp->vfs_flag & VFS_REF || MUTEX_HELD(&ulp->ul_lock));

	fs = ufsvfsp->vfs_fs;
	/*
	 * ignore if buffers or inodes are busy
	 */
	if ((bcheck(dev, ufsvfsp->vfs_bufp)) || (ufs_icheck(ufsvfsp)))
		return;
	mutex_enter(&ufsvfsp->vfs_lock);
	/*
	 * ignore if someone else modified the superblock while we
	 * are doing the "stable" checking.
	 */
	if (fs->fs_time > timevp->tv_sec || (fs->fs_time == timevp->tv_sec &&
	    fs->fs_ntime >= timevp->tv_nsec)) {
		mutex_exit(&ufsvfsp->vfs_lock);
		return;
	}
	if (fs->fs_clean == FSSTABLE) {
		mutex_exit(&ufsvfsp->vfs_lock);
		return;
	}
	fs->fs_clean = FSSTABLE;
	/*
	 * write superblock synchronously
	 */
	ufs_sbwrite(ufsvfsp);
	mutex_exit(&ufsvfsp->vfs_lock);
}

/*
 * When i_rwlock is write-locked or has a writer pended, then the inode
 * is going to change in a way that the filesystem will be marked as
 * active. So no need to let the filesystem be mark as stable now.
 * Also to ensure the filesystem consistency during the directory
 * operations, filesystem cannot be marked as stable if i_rwlock of
 * the directory inode is write-locked.
 */
/*
 * XXX:  Fix me!
 * XXX:  This is wrong now that we have lock statistics.
 */

#define	RW_ISWRITER(x) (RW_WRITE_HELD(x) || (x)->un.rw.writewanted)

/*
 * Check for busy inodes for this filesystem.
 * NOTE: Needs better way to do this expensive operation in the future.
 */
static int
ufs_icheck(ufsvfsp)
	register struct ufsvfs	*ufsvfsp;
{
	register union  ihead	*ih;
	register struct inode	*ip;
	extern krwlock_t icache_lock;

	rw_enter(&icache_lock, RW_READER);
	for (ih = ihead; ih < &ihead[INOHSZ]; ih++) {
		for (ip = ih->ih_chain[0];
		    ((ip != NULL) && (ip != (struct inode *)ih));
		    ip = ip->i_forw) {
			/*
			 * if inode is busy/modified/deleted, filesystem is busy
			 */
			if ((ip->i_ufsvfs == ufsvfsp) &&
			    ((ip->i_flag & (IMOD|IUPD|ICHG)) ||
			    (RW_ISWRITER(&ip->i_rwlock)) ||
			    ((ip->i_nlink <= 0) && (ip->i_flag & IREF)))) {
				rw_exit(&icache_lock);
				return (1);
			}
		}

	}
	rw_exit(&icache_lock);
	return (0);
}

/*
 * Before any modified metadata written back to the disk, this routine
 * is called to mark the filesystem as ACTIVE.
 */
void
ufs_notclean(ufsvfsp)
	register struct ufsvfs *ufsvfsp;
{
	register struct fs	*fs = ufsvfsp->vfs_fs;

	ASSERT(MUTEX_HELD(&ufsvfsp->vfs_lock));
	ULOCKFS_SET_MOD((&ufsvfsp->vfs_ulockfs));
	/*
	 * ignore if active or bad or suspended or readonly
	 */
	if ((fs->fs_clean == FSACTIVE) ||
	    (fs->fs_clean == FSBAD) || (fs->fs_clean == FSSUSPEND) ||
	    (fs->fs_ronly))
		return;
	ASSERT(fs->fs_clean != FSACTIVE);
	fs->fs_clean = FSACTIVE;
	/*
	 * write superblock synchronously
	 */
	ufs_sbwrite(ufsvfsp);
}

/*
 * ufs specific fbwrite()
 */
int
ufs_fbwrite(fbp, ip)
	register struct fbuf *fbp;
	register struct inode *ip;
{
	mutex_enter(&ip->i_ufsvfs->vfs_lock);
	ufs_notclean(ip->i_ufsvfs);
	mutex_exit(&ip->i_ufsvfs->vfs_lock);
	return ((ip->i_ufsvfs->vfs_dio) ? fbdwrite(fbp) : fbwrite(fbp));
}

/*
 * ufs specific fbiwrite()
 */
int
ufs_fbiwrite(fbp, ip, bn, bsize)
	register struct fbuf *fbp;
	register struct inode *ip;
	daddr_t bn;
	long bsize;
{
	mutex_enter(&ip->i_ufsvfs->vfs_lock);
	ufs_notclean(ip->i_ufsvfs);
	mutex_exit(&ip->i_ufsvfs->vfs_lock);
	return (fbiwrite(fbp, ip->i_devvp, bn, (int) bsize));
}

/*
 * Write the ufs superblock only.
 */
void
ufs_sbwrite(ufsvfsp)
	register struct ufsvfs *ufsvfsp;
{
	register struct fs *fs = ufsvfsp->vfs_fs;
	char save_mod;

	ASSERT(MUTEX_HELD(&ufsvfsp->vfs_lock));
	ULOCKFS_SET_MOD((&ufsvfsp->vfs_ulockfs));
	/*
	 * update superblock timestamp and fs_clean checksum
	 */
	fs->fs_time = hrestime.tv_sec;
	fs->fs_ntime = hrestime.tv_nsec;
	fs->fs_state = FSOKAY - (long)fs->fs_time;
	switch (fs->fs_clean) {
	case FSCLEAN:
	case FSSTABLE:
	case FSACTIVE:
	case FSSUSPEND:
	case FSBAD:
		break;
	default:
		fs->fs_clean = FSACTIVE;
		break;
	}
	save_mod = fs->fs_fmod;
	fs->fs_fmod = 0;	/* fs_fmod must always be 0 */
	fs->fs_ntime = 0L;
	/*
	 * Don't release the buffer after written to the disk
	 */
	bwrite2(ufsvfsp->vfs_bufp);		/* update superblock */
	fs->fs_fmod = save_mod;
}

/*
 * Returns 1 and hold the lock if the vfs is still being mounted.
 * Otherwise, returns 0.
 */
static int
still_mounted(checkp)
	register struct check_node *checkp;
{
	register struct vfs	*vfsp;

	mutex_enter(&vfslist);
	for (vfsp = rootvfs; vfsp != NULL; vfsp = vfsp->vfs_next) {
		if (vfsp == checkp->vfsp &&
		    (struct ufsvfs *)vfsp->vfs_data == checkp->ufsvfs &&
		    vfsp->vfs_dev == checkp->vfs_dev && vfs_lock(vfsp) == 0) {
			mutex_exit(&vfslist);
			return (1);
		}
	}
	mutex_exit(&vfslist);
	return (0);
}

/*
 * ufs_getsummaryinfo(devvp, fs)
 */
int
ufs_getsummaryinfo(dev, fs)
	dev_t		dev;
	struct fs	*fs;
{
	int		i;		/* `for' loop counter */
	int		size;		/* bytes of summary info to read */
	daddr_t		frags;		/* frags of summary info to read */
	caddr_t		sip, osip;	/* summary info */
	struct buf	*tp;		/* tmp buf */

	/*
	 * Compute #frags and allocate space for summary info
	 */
	frags = howmany(fs->fs_cssize, fs->fs_fsize);
	osip = sip = kmem_alloc((u_int)fs->fs_cssize, KM_SLEEP);
	if (sip == NULL)
		return (ENOMEM);
	/*
	 * Read summary info a fs block at a time and fill in array of pointers
	 */
	for (i = 0; i < frags; i += fs->fs_frag) {
		size = fs->fs_bsize;
		if (i + fs->fs_frag > frags)
			size = (frags - i) * fs->fs_fsize;
		tp = bread(dev, (daddr_t) fsbtodb(fs, fs->fs_csaddr+i),
			fs->fs_bsize);
		if (tp->b_flags & B_ERROR) {
			tp->b_flags |= B_STALE | B_AGE;
			kmem_free(osip, (u_int)fs->fs_cssize);
			brelse(tp);
			return (EIO);
		}
		bcopy((caddr_t)tp->b_un.b_addr, sip, (u_int)size);
		fs->fs_csp[fragstoblks(fs, i)] = (struct csum *)sip;
		sip += size;
		tp->b_flags |= B_AGE;
		brelse(tp);
	}
	return (0);
}
#endif	_KERNEL

extern	int around[9];
extern	int inside[9];
extern	u_char *fragtbl[];

/*
 * Update the frsum fields to reflect addition or deletion
 * of some frags.
 */
void
fragacct(fs, fragmap, fraglist, cnt)
	struct fs *fs;
	int fragmap;
	long fraglist[];
	int cnt;
{
	int inblk;
	register int field, subfield;
	register int siz, pos;

	/*
	 * ufsvfsp->vfs_lock is held when calling this.
	 */
	inblk = (int)(fragtbl[fs->fs_frag][fragmap]) << 1;
	fragmap <<= 1;
	for (siz = 1; siz < fs->fs_frag; siz++) {
		if ((inblk & (1 << (siz + (fs->fs_frag % NBBY)))) == 0)
			continue;
		field = around[siz];
		subfield = inside[siz];
		for (pos = siz; pos <= fs->fs_frag; pos++) {
			if ((fragmap & field) == subfield) {
				fraglist[siz] += cnt;
				ASSERT(fraglist[siz] >= 0);
				pos += siz;
				field <<= siz;
				subfield <<= siz;
			}
			field <<= 1;
			subfield <<= 1;
		}
	}
	return;
}

/*
 * Block operations
 */

/*
 * Check if a block is available
 */

isblock(fs, cp, h)
	struct fs *fs;
	unsigned char *cp;
	daddr_t h;
{
	unsigned char mask;

	/*
	 * ufsvfsp->vfs_lock is held when calling this.
	 */
	switch ((int)fs->fs_frag) {
	case 8:
		return (cp[h] == 0xff);
	case 4:
		mask = 0x0f << ((h & 0x1) << 2);
		return ((cp[h >> 1] & mask) == mask);
	case 2:
		mask = 0x03 << ((h & 0x3) << 1);
		return ((cp[h >> 2] & mask) == mask);
	case 1:
		mask = 0x01 << (h & 0x7);
		return ((cp[h >> 3] & mask) == mask);
	default:
		cmn_err(CE_PANIC, "isblock");
		return (NULL);
	}
}

/*
 * Take a block out of the map
 */
void
clrblock(fs, cp, h)
	struct fs *fs;
	u_char *cp;
	daddr_t h;
{
	/*
	 * ufsvfsp->vfs_lock is held when calling this.
	 */
	switch ((int)fs->fs_frag) {
	case 8:
		cp[h] = 0;
		return;
	case 4:
		cp[h >> 1] &= ~(0x0f << ((h & 0x1) << 2));
		return;
	case 2:
		cp[h >> 2] &= ~(0x03 << ((h & 0x3) << 1));
		return;
	case 1:
		cp[h >> 3] &= ~(0x01 << (h & 0x7));
		return;
	default:
		cmn_err(CE_PANIC, "clrblock");
	}
	return;
}

/*
 * Put a block into the map
 */
void
setblock(fs, cp, h)
	struct fs *fs;
	unsigned char *cp;
	daddr_t h;
{
	/*
	 * ufsvfsp->vfs_lock is held when calling this.
	 */
	switch ((int)fs->fs_frag) {
	case 8:
		cp[h] = 0xff;
		return;
	case 4:
		cp[h >> 1] |= (0x0f << ((h & 0x1) << 2));
		return;
	case 2:
		cp[h >> 2] |= (0x03 << ((h & 0x3) << 1));
		return;
	case 1:
		cp[h >> 3] |= (0x01 << (h & 0x7));
		return;
	default:
		cmn_err(CE_PANIC, "setblock");
	}
	return;
}

#if !(defined(vax) || defined(sun)) || defined(VAX630)
/*
 * C definitions of special vax instructions.
 */

scanc(u_int size, u_char *cp, u_char *table, u_char mask)
{
	u_char *end = &cp[size];

	while (cp < end && (table[*cp] & mask) == 0)
		cp++;
	return (end - cp);
}
#endif !(defined(vax) || defined(sun)) || defined(VAX630)

#if !defined(vax)

skpc(char c, u_int len, char *cp)
{

	if (len == 0)
		return (0);
	while (*cp++ == c && --len)
		;
	return (len);
}

#ifdef notdef
locc(c, len, cp)
	register char c;
	register u_int len;
	register char *cp;
{

	if (len == 0)
		return (0);
	while (*cp++ != c && --len)
		;
	return (len);
}
#endif notdef

#endif !defined(vax)
