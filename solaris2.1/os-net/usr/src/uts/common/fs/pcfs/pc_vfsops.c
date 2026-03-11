/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ident	"@(#)pc_vfsops.c	1.3	91/05/28 SMI"	/* from: 4.1.1: 1.28 */

#include <sys/param.h>
#include <sys/systm.h>
#include <sys/kmem.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/cred.h>
#include <sys/disp.h>
#include <sys/buf.h>
#include <sys/vfs.h>
#include <sys/vnode.h>
#include <sys/file.h>
#include <sys/uio.h>
#include <sys/conf.h>
#undef NFSCLIENT
#include <sys/statvfs.h>
#include <sys/mount.h>
#include <sys/swap.h>
#include <sys/fs/pc_label.h>
#include <sys/fs/pc_fs.h>
#include <sys/fs/pc_dir.h>
#include <sys/fs/pc_node.h>

#include <fs/fs_subr.h>

/*
 * Module linkage information for the kernel.
 */
#include <sys/modctl.h>

extern struct vfsops pcfs_vfsops;
static int pcfsinit();

static struct vfssw vfw = {
	"pcfs",
	pcfsinit,
	&pcfs_vfsops,
	0
};

extern struct mod_ops mod_fsops;

static struct modlfs modlfs = {
	&mod_fsops,
	"filesystem for PC",
	&vfw
};

static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modlfs, NULL
};

/*
 * XXX	Can't unload for now - need to check if all resources allocated are
 *	appropriately freed ..
 */

static int module_keepcnt = 1;

int
_init(void)
{
	return (mod_install(&modlinkage));
}

int
_info(struct modinfo *modinfop)
{
	return (mod_info(&modlinkage, modinfop));
}

/*
 * pcfs vfs operations.
 */
static int pcfs_mount();
static int pcfs_unmount();
static int pcfs_root();
static int pcfs_statvfs();
static int pcfs_sync();
#ifdef notdef
static int pcfs_vget();
#endif notdef
static int pcfs_badop();

struct vfsops pcfs_vfsops = {
	pcfs_mount,
	pcfs_unmount,
	pcfs_root,
	pcfs_statvfs,
	pcfs_sync,
	pcfs_badop,	/* vfs_vget */
	fs_nosys,	/* vfs_mountroot */
	fs_nosys	/* vfs_swapvp */
};

/*
 * Default device to mount on.
 */

int pcfsdebuglevel = 0;

/*
 * pclock:	protects the list of mounted pc filesystems "pc_mounttab.
 * pcfs_lock:	(inside per filesystem structure "pcfs")
 *		per filesystem lock. Most of the vfsops and vnodeops are
 *		protected by this lock.
 * pcnodes_lock: protects the pcnode hash table "pcdhead", "pcfhead".
 *
 * Lock hierarchy: pclock > pcfs_lock > pcnodes_lock
 */
kmutex_t	pcfslock;
krwlock_t pcnodes_lock; /* protect the pcnode hash table "pcdhead", "pcfhead" */

static int pcfstype;

static int
pcfsinit(vswp, fstype)
	struct vfssw *vswp;
	int fstype;
{
	vswp->vsw_vfsops = &pcfs_vfsops;
	pcfstype = fstype;
	(void) pc_init();
	mutex_init(&pcfslock, "PCFS lock", MUTEX_DEFAULT, DEFAULT_WT);
	rw_init(&pcnodes_lock,
	    "pcnode hash table lock", RW_DEFAULT, DEFAULT_WT);
	return (0);
}

static struct pcfs *pc_mounttab = NULL;

extern struct pcfs_args pc_tz;

/*
 * pc_mount system call
 */
static int
pcfs_mount(vfsp, mvp, uap, cr)
	register struct vfs *vfsp;
	struct vnode *mvp;
	struct mounta *uap;
	struct cred *cr;
{
	register struct pcfs *fsp;
	struct vnode *bvp;
	struct vnode *devvp;
	char *data = uap->dataptr;
	int datalen = uap->datalen;
	dev_t dev;
	int error;

PCFSDEBUG(4)
printf("pcfs_mount\n");
	if (mvp->v_type != VDIR)
		return (ENOTDIR);
	mutex_enter(&mvp->v_lock);
	if ((uap->flags & MS_REMOUNT) == 0 &&
	    (mvp->v_count != 1 || (mvp->v_flag & VROOT))) {
		mutex_exit(&mvp->v_lock);
		return (EBUSY);
	}
	mutex_exit(&mvp->v_lock);
	/*
	 * Resolve path name of special file being mounted.
	 */
	if (error =
	    lookupname(uap->spec, UIO_USERSPACE, FOLLOW, NULLVPP, &bvp)) {
		return (error);
	}
	if (bvp->v_type != VBLK) {
		VN_RELE(bvp);
		return (ENOTBLK);
	}
	dev = bvp->v_rdev;
	VN_RELE(bvp);
	if (getmajor(dev) >= devcnt) {
		return (ENXIO);
	}
	if (datalen != sizeof (struct pcfs_args))
		return (EINVAL);
	else if (copyin(data, (caddr_t)&pc_tz, sizeof (struct pcfs_args)))
		return (EFAULT);
	/*
	 * Ensure that this device isn't already mounted,
	 * unless this is a REMOUNT request
	 */
	if (vfs_devsearch(dev) != NULL) {
		if (uap->flags & MS_REMOUNT)
			return (0);
		else {
			return (EBUSY);
		}
	}
	if (uap->flags & MS_RDONLY)
		vfsp->vfs_flag |= VFS_RDONLY;
	/*
	 * Mount the filesystem
	 */
	devvp = makespecvp(dev, VBLK);
	if (IS_SWAPVP(devvp)) {
		VN_RELE(devvp);
		return (EBUSY);
	}
	(void) VOP_PUTPAGE(devvp, (offset_t)0, (u_int)0, B_INVAL, cr);
	fsp = (struct pcfs *)kmem_alloc((u_int)sizeof (struct pcfs), KM_SLEEP);
	bzero((caddr_t)fsp, sizeof (struct pcfs));
	fsp->pcfs_devvp = devvp;
	fsp->pcfs_vfs = vfsp;
	vfsp->vfs_dev = dev;
	error = pc_getfat(fsp);
	if (error) {
		VN_RELE(devvp);
		kmem_free((caddr_t)fsp, (u_int) sizeof (struct pcfs));
		return (error);
	}
	mutex_enter(&pcfslock);
	fsp->pcfs_nxt = pc_mounttab;
	pc_mounttab = fsp;
	mutex_exit(&pcfslock);
	vfsp->vfs_fstype = pcfstype;
	vfsp->vfs_bsize = fsp->pcfs_clsize;
	vfsp->vfs_fsid.val[0] = (long)dev;
	vfsp->vfs_fsid.val[1] = pcfstype;
	vfsp->vfs_data = (caddr_t)fsp;
	vfsp->vfs_bcount = 0;
	mutex_init(&fsp->pcfs_lock, "pcfs_lock", MUTEX_DEFAULT, NULL);
	return (0);
}

/*
 * vfs operations
 */

static int
pcfs_unmount(vfsp, cr)
	register struct vfs *vfsp;
	struct cred *cr;
{
	register struct pcfs *fsp, *fsp1;
PCFSDEBUG(4)
printf("pcfs_unmount\n");
	fsp = VFSTOPCFS(vfsp);
	/*
	 * We don't have to lock fsp because the VVFSLOCK in vfs layer will
	 * prevent lookuppn from crossing the mount point.
	 */
	if (fsp->pcfs_nrefs) {
		return (EBUSY);
	}

	/* now there should be no pcp node on pcfhead or pcdhead. */

	mutex_enter(&pcfslock);
	if (fsp == pc_mounttab) {
		pc_mounttab = fsp->pcfs_nxt;
	} else {
		for (fsp1 = pc_mounttab; fsp1 != NULL; fsp1 = fsp1->pcfs_nxt)
			if (fsp1->pcfs_nxt == fsp)
				fsp1->pcfs_nxt = fsp->pcfs_nxt;
	}
	mutex_exit(&pcfslock);

	/* binval(vfsp->vfs_dev); we don't need this because we are stateless */
	if (fsp->pcfs_fatp != (u_char *)0) {
		pc_invalfat(fsp);
	}
	VN_RELE(fsp->pcfs_devvp);
	kmem_free((caddr_t)fsp, (u_int) sizeof (struct pcfs));
	return (0);
}

/*
 * find root of pcfs
 */
static int
pcfs_root(vfsp, vpp)
	struct vfs *vfsp;
	struct vnode **vpp;
{
	register struct pcfs *fsp;
	struct pcnode *pcp;

	fsp = VFSTOPCFS(vfsp);
	pc_lockfs(fsp);
	pcp = pc_getnode(fsp, (daddr_t)0, 0, (struct pcdir *)0);
PCFSDEBUG(9)
printf("pcfs_root(0x%x) pcp= 0x%x\n", vfsp, pcp);
	pc_unlockfs(fsp);
	*vpp = PCTOV(pcp);
	pcp->pc_flags |= PC_EXTERNAL;
	return (0);
}

/*
 * Get file system statistics.
 */
static int
pcfs_statvfs(vfsp, sp)
	register struct vfs *vfsp;
	struct statvfs *sp;
{
	register struct pcfs *fsp;
	int error;

	fsp = VFSTOPCFS(vfsp);
	error = pc_getfat(fsp);
	if (error)
		return (error);
	(void) bzero ((caddr_t)sp, (int)sizeof (*sp));
	sp->f_bsize = sp->f_frsize = fsp->pcfs_clsize;
	sp->f_blocks = fsp->pcfs_ncluster;
	sp->f_bavail = sp->f_bfree = pc_freeclusters(fsp);
#ifdef notdef
	sp->f_fsid = (long)fsp->pcfs_devvp->v_rdev;
#endif notdef
	sp->f_fsid = vfsp->vfs_dev;
	strcpy(sp->f_basetype, vfssw[vfsp->vfs_fstype].vsw_name);
	sp->f_flag = vf_to_stf(vfsp->vfs_flag);
	sp->f_namemax = PCFNAMESIZE;
	return (0);
}

static int
pc_syncfsnodes(fsp)
register struct pcfs * fsp;
{
	register struct pchead * hp;
	register struct pcnode * pcp;
	int error;

PCFSDEBUG(7)
printf("pcfs_syncfsnodes\n");
	pc_lockfs(fsp);
	if (!(error = pc_syncfat(fsp))) {
		hp = pcfhead;
		while (hp < & pcfhead [ NPCHASH ]) {
			rw_enter(&pcnodes_lock, RW_READER);
			pcp = hp->pch_forw;
			while (pcp != (struct pcnode *) hp) {
				if (VFSTOPCFS (PCTOV (pcp) -> v_vfsp) == fsp)
					if (error = pc_nodesync (pcp))
						break;
				pcp = pcp -> pc_forw;
			}
			rw_exit(&pcnodes_lock);
			if (error)
				break;
			hp ++;
		}
	}
	pc_unlockfs(fsp);
	return (error);
}

/*
 * Flush any pending I/O.
 */
/*ARGSUSED*/
static int
pcfs_sync(vfsp, flag, cr)
	register struct vfs *vfsp;
	short flag;
	struct cred *cr;
{
	struct pcfs * fsp;
	int error = 0;

	/* this prevents the filesystem from being umounted. */
	mutex_enter(&pcfslock);
	if (vfsp != NULL) {
		error = pc_syncfsnodes(VFSTOPCFS(vfsp));
	} else {
		fsp = pc_mounttab;
		while (fsp != NULL) {
			error = pc_syncfsnodes(fsp);
			if (error) break;
			fsp = fsp->pcfs_nxt;
		}
	}
	mutex_exit(&pcfslock);
	return (error);
}

int
pc_lockfs(fsp)
	register struct pcfs *fsp;
{
	if ((fsp->pcfs_flags & PCFS_LOCKED) && (fsp->pcfs_owner == curthread)) {
		fsp->pcfs_count++;
	} else {
		mutex_enter(&fsp->pcfs_lock);
		if (fsp->pcfs_flags & PCFS_LOCKED)
			panic("pc_lockfs");
		fsp->pcfs_flags |= PCFS_LOCKED;
		fsp->pcfs_owner = curthread;
		fsp->pcfs_count++;
	}
	return (0);
}

void
pc_unlockfs(fsp)
	register struct pcfs *fsp;
{

	if ((fsp->pcfs_flags & PCFS_LOCKED) == 0)
		panic("pc_unlockfs");
	if (--fsp->pcfs_count < 0)
		panic("pc_unlockfs: count");
	if (fsp->pcfs_count == 0) {
		fsp->pcfs_flags &= ~PCFS_LOCKED;
		fsp->pcfs_owner = 0;
		mutex_exit(&fsp->pcfs_lock);
	}
}

struct bootsec {
	char	instr[3];
	char	version[8];
	u_char	bps[2];			/* bytes per sector */
	u_char	spcl;			/* sectors per alloction unit */
	u_char	res_sec[2];		/* reserved sectors, starting at 0 */
	u_char	nfat;			/* number of FATs */
	u_char	rdirents[2];		/* number of root directory entries */
	u_char	totalsec[2];		/* total sectors in logical image */
	char	mediadesriptor;		/* media descriptor byte */
	u_short	fatsec;			/* number of sectors per FAT */
	u_short	spt;			/* sectors per track */
	u_short nhead;			/* number of heads */
	u_short hiddensec;		/* number of hidden sectors */
};

/*
 * Get the file allocation table.
 * If there is an old one, invalidate it.
 */
int
pc_getfat(fsp)
	register struct pcfs *fsp;
{
	struct vfs *vfsp = PCFSTOVFS(fsp);
	register struct buf *bp = 0;
	register struct buf *tp = 0;
	register u_char *fatp;
	struct bootsec *bootp;
	struct vnode *devvp;
	int error;
	int secsize;

PCFSDEBUG(5)
printf("pc_getfat\n");
	devvp = fsp->pcfs_devvp;
	if (fsp->pcfs_fatp) {
		/*
		 * There is a fat in core.
		 * If there are open file pcnodes or we have modified it or
		 * it hasn't timed out yet use the in core fat.
		 * Otherwise invalidate it and get a new one
		 */
#ifdef notdef
		if (fsp->pcfs_frefs ||
		    (fsp->pcfs_flags & PCFS_FATMOD) ||
		    (hrestime.tv_sec < fsp->pcfs_fattime)) {
			return  (0);
		} else {
			pc_invalfat(fsp);
		}
#endif notdef
		return  (0);
	}
	/*
	 * Open block device mounted on.
	 */
	error = VOP_OPEN(&devvp,
	    (vfsp->vfs_flag & VFS_RDONLY) ? FREAD : FREAD|FWRITE,
	    CRED());
	if (error) {
PCFSDEBUG(1)
printf("pc_getfat: open error=%d\n", error);
		return (error);
	}
	/*
	 * Get fat and check it for validity
	 */
	tp = bread(vfsp->vfs_dev, (daddr_t)0,
	    PC_MAXFATSEC * PC_SECSIZE);
	if (tp->b_flags & (B_ERROR | B_STALE)) {
PCFSDEBUG(1)
printf("pc_getfat: error\n");
		if (tp->b_flags & B_ERROR)
			pc_gldiskchanged (fsp);
		else
			brelse (tp);
		return (EIO);
	}
	tp->b_flags |= B_STALE | B_AGE;
	bootp = (struct bootsec *)tp->b_un.b_addr;
	/* get the sector size - may be more than 512 bytes */
	secsize = (int) ltohs(bootp->bps[0]);
	/* check for bogus sector size - fat should be at least 1 sector */
	if ((secsize <= 0) || (((PC_MAXFATSEC * PC_SECSIZE) -
	    (PC_FATBLOCK * secsize)) < PC_SECSIZE)) {
		error = EINVAL;
		goto out;
	}
	fatp = (u_char *)(tp->b_un.b_addr + PC_FATBLOCK * secsize);
	if (fatp[1] != 0xFF || fatp[2] != 0xFF ||
	    ltohs(bootp->res_sec[0]) != 1) {
		/* we don't support disks with reserved sectors. */
		error = EINVAL;
		goto out;
	}
	switch (fatp[0]) {
	case SS8SPT:
	case DS8SPT:
	case SS9SPT:
	case DS9SPT:
	case DS18SPT:
	case DS9_15SPT:
		fsp->pcfs_secsize = (int) secsize;
		fsp->pcfs_sdshift = ffs((long) howmany(secsize, DEV_BSIZE)) -1;
		fsp->pcfs_entps = secsize / sizeof (struct pcdir);
		fsp->pcfs_spcl = (int)bootp->spcl;
		fsp->pcfs_fatsec = (int)ltohs(bootp->fatsec);
		fsp->pcfs_spt = (int)ltohs(bootp->spt);
		fsp->pcfs_rdirsec = (int)ltohs(bootp->rdirents[0])
					* sizeof (struct pcdir) / secsize;
		fsp->pcfs_clsize = fsp->pcfs_spcl * secsize;
		fsp->pcfs_rdirstart = PC_FATBLOCK +
					(bootp->nfat * fsp->pcfs_fatsec);
		fsp->pcfs_datastart = fsp->pcfs_rdirstart + fsp->pcfs_rdirsec;
		fsp->pcfs_ncluster = ((int)ltohs(bootp->totalsec[0]) -
					fsp->pcfs_datastart) / fsp->pcfs_spcl;
		break;
	default:
		error = EINVAL;
		goto out;
	}

	/*
	 * Copy the fat into a buffer in its native size.
	 */
	bp = ngeteblk(fsp->pcfs_fatsec * fsp->pcfs_secsize);
	bcopy((caddr_t)fatp, (caddr_t)bp->b_un.b_addr,
	    (u_int)(fsp->pcfs_fatsec * fsp->pcfs_secsize));
	brelse(tp);

	fsp->pcfs_fatbp = bp;
	fsp->pcfs_fatp = (u_char *)bp->b_un.b_addr;
	fsp->pcfs_fattime = hrestime.tv_sec + PCFS_DISKTIMEOUT;
	return (0);
out:
PCFSDEBUG(1)
printf("pc_getfat: illegal disk format\n");
	uprintf("pcfs: disk not in DOS format!\n");
	if (tp)
		brelse(tp);

	(void) VOP_CLOSE(devvp, (vfsp->vfs_flag & VFS_RDONLY) ?
	    FREAD : FREAD|FWRITE, 1, (offset_t)0, CRED());
	return (error);
}

int
pc_syncfat(fsp)
	register struct pcfs *fsp;
{
	register struct buf *bp;
	register int fatsize;

PCFSDEBUG(7)
printf("pcfs_syncfat\n");
	if ((fsp->pcfs_fatp == (u_char *)0) || !(fsp->pcfs_flags & PCFS_FATMOD))
		return (0);
	/*
	 * write out fat
	 */
	fsp->pcfs_flags &= ~PCFS_FATMOD;
	fsp->pcfs_fattime = hrestime.tv_sec + PCFS_DISKTIMEOUT;
	fatsize = fsp->pcfs_fatbp->b_bcount;
	bp = ngeteblk(fatsize);
	bp->b_edev = PCFSTOVFS(fsp)->vfs_dev;
	bp->b_dev = cmpdev(bp->b_edev);
	bp->b_blkno = pc_dbdaddr(fsp, PC_FATBLOCK);
	bcopy((caddr_t)fsp->pcfs_fatp, bp->b_un.b_addr, (u_int)fatsize);
	bwrite(bp);
	if (bp -> b_flags & B_ERROR) {
		pc_gldiskchanged (fsp);
		return (EIO);
	}
	/*
	 * write out alternate fat
	 */
	bp = ngeteblk(fatsize);
	bp->b_edev = PCFSTOVFS(fsp)->vfs_dev;
	bp->b_dev = cmpdev(bp->b_edev);
	bp->b_blkno = pc_dbdaddr(fsp, PC_FATBLOCK + fsp->pcfs_fatsec);
	bcopy((caddr_t)fsp->pcfs_fatp, bp->b_un.b_addr, (u_int)fatsize);
	bawrite(bp);
PCFSDEBUG(6)
printf("pcfs_syncfat: wrote out fat\n");
	return (0);
}

void
pc_invalfat(fsp)
	register struct pcfs *fsp;
{

PCFSDEBUG(7)
printf("pc_invalfat\n");
	if (fsp->pcfs_fatp == (u_char *)0 || fsp->pcfs_frefs ||
		(fsp->pcfs_flags & PCFS_FATMOD))
		panic("pc_invalfat");
	/*
	 * Release old fat, invalidate all the blocks associated
	 * with the device.
	 */
	brelse(fsp->pcfs_fatbp);
	fsp->pcfs_fatbp = (struct buf *)0;
	fsp->pcfs_fatp = (u_char *)0;
	/*
	 * close mounted device
	 */
	(void) VOP_CLOSE(fsp->pcfs_devvp,
	    (PCFSTOVFS(fsp)->vfs_flag & VFS_RDONLY) ?
	    FREAD : FREAD|FWRITE, 1, (offset_t)0, CRED());
}

void
pc_badfs(fsp)
	struct pcfs *fsp;
{
	uprintf("corrupted PC file system on dev 0x%x\n",
	    fsp->pcfs_devvp->v_rdev);
}

#ifdef notdef
/*
 * The problem with supporting NFS mount PCFS filesystem is that there
 * is no good place to keep the generation number. The only possible
 * place is inside a directory entry. (There are a few words that are
 * not used.) But directory entries come and go. That is, if a
 * directory is removed completely, its directory blocks are freed
 * and the generation numbers are lost. Whereas in ufs, inode blocks
 * are dedicated for inodes, so the generation numbers are permanently
 * kept on the disk.
 */
static int
pcfs_vget(vfsp, vpp, fidp)
	struct vfs *vfsp;
	struct vnode **vpp;
	struct fid *fidp;
{
	struct pcnode *pcp;
	struct pcdir *ep;
	struct pcfid *pcfid;
	struct pcfs *fsp;
	long eblkno;
	int eoffset;
	struct buf *bp;
	int error;

	pcfid = (struct pcfid *)fidp;
	fsp = VFSTOPCFS(vfsp);

	if (pcfid->pcfid_fileno == -1) {
		pcp = pc_getnode(fsp, (daddr_t)0, 0, (struct pcdir *)0);
		pcp -> pc_flags |= PC_EXTERNAL;
		*vpp = PCTOV(pcp);
		return (0);
	}
	if (pcfid->pcfid_fileno < 0) {
		eblkno = pc_daddrdb(fsp, pc_cldaddr(fsp,
		    -pcfid->pcfid_fileno - 1));
		eoffset = 0;
	} else {
		eblkno = pcfid->pcfid_fileno / fsp->pcfs_entps;
		eoffset = (pcfid->pcfid_fileno % fsp->pcfs_entps) *
		    sizeof (struct pcdir);
	}
	error = pc_lockfs(fsp);
	if (error) {
		*vpp = NULL;
		return (error);
	}

	if (eblkno >= fsp->pcfs_datastart || (eblkno-fsp->pcfs_rdirstart)
	    < (fsp->pcfs_rdirsec & ~(fsp->pcfs_spcl - 1))) {
		bp = bread(vfsp->vfs_dev, eblkno, fsp->pcfs_clsize);
	} else {
		bp = bread(vfsp->vfs_dev, eblkno,
		    (int) (fsp->pcfs_datastart - eblkno) * fsp->pcfs_secsize);
	}
	if ((bp)->b_flags & (B_ERROR | B_STALE)) {
		if (bp -> b_flags & B_ERROR)
			pc_gldiskchanged (fsp);
		else
			brelse (bp);
		*vpp = NULL;
		pc_unlockfs(fsp);
		return (EIO);
	}
	ep = (struct pcdir *)(bp->b_un.b_addr + eoffset);
	if ((ep->pcd_gen == pcfid->pcfid_gen) &&
		pc_validchar(ep->pcd_filename[0])) {
		pcp = pc_getnode(fsp, eblkno, eoffset, ep);
		*vpp = PCTOV(pcp);
		pcp -> pc_flags |= PC_EXTERNAL;
	} else
		*vpp = NULL;
	pc_unlockfs(fsp);
	bp->b_flags |= B_STALE;
	brelse(bp);
	return (0);
}
#endif notdef

/*ARGSUSED*/
static int
pcfs_badop()
{
	panic("pcfs_badop");
}
