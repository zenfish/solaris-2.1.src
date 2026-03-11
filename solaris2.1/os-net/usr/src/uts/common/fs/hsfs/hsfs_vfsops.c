/*
 * VFS operations for High Sierra filesystem
 * Copyright (c) 1990 by Sun Microsystem, Inc.
 */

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

#include <sys/fs/ufs_inode.h>
#include <sys/fs/hsfs_spec.h>
#include <sys/fs/hsfs_isospec.h>
#include <sys/fs/hsfs_node.h>
#include <sys/fs/hsfs_susp.h>
#include <sys/fs/hsfs_rrip.h>

#include <sys/statvfs.h>
#include <sys/mount.h>
#include <sys/swap.h>
#include <sys/errno.h>
#include <sys/debug.h>
#include "fs/fs_subr.h"
#include <sys/cmn_err.h>

#ifndef BUILD_STATIC

/*
 * This is the loadable module wrapper.
 */
#include <sys/modctl.h>

extern struct vfsops hsfs_vfsops;
static int hsfsinit();

static struct vfssw vfw = {
	"hsfs",
	hsfsinit,
	&hsfs_vfsops,
	0
};

/*
 * Module linkage information for the kernel.
 */
extern struct mod_ops mod_fsops;

static struct modlfs modlfs = {
	&mod_fsops, "filesystem for hsfs", &vfw
};

static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modlfs, NULL
};

static int module_keepcnt = 0;  /* ==0 means the module is unloadable */

_init()
{
	return (mod_install(&modlinkage));
}

_fini()
{
	if (module_keepcnt != 0)
		return (EBUSY);

	return (mod_remove(&modlinkage));
}

_info(modinfop)
	struct modinfo *modinfop;
{
	return (mod_info(&modlinkage, modinfop));
}

#endif BUILD_STATIC

#define	BDEVFLAG(dev)	((devopsp[getmajor(dev)])->devo_cb_ops->cb_flag)

kmutex_t hs_mounttab_lock;
static struct hsfs *hs_mounttab = NULL;

/* default mode, uid, gid */
mode_t hsfs_default_mode = 0555;
uid_t hsfs_default_uid = 0;
gid_t hsfs_default_gid = 3;

#ifdef __STDC__
extern struct vnode *makespecvp(dev_t dev, vtype_t type);
extern struct hstable *hs_inithstbl(struct vfs *vfsp);

static int hsfs_mount(struct vfs *vfsp, struct vnode *mvp,
	struct mounta *uap, struct cred *cr);
static int hsfs_unmount(struct vfs *vfsp, struct cred *cr);
static int hsfs_root(struct vfs *vfsp, struct vnode **vpp);
static int hsfs_statvfs(struct vfs *vfsp, struct statvfs *sbp);
static int hsfs_vget(struct vfs *vfsp, struct vnode **vpp, struct fid *fidp);

static int hs_mountfs(struct vfs *vfsp, dev_t dev, char *path,
	mode_t mode, int use_rrip, struct cred *cr);
static int hs_findhsvol(struct hsfs *fsp, struct vnode *vp,
	struct hs_volume *hvp);
static int hs_parsehsvol(struct hsfs *fsp, u_char *volp,
	struct hs_volume *hvp);
static int hs_findisovol(struct hsfs *fsp, struct vnode *vp,
	struct hs_volume *hvp);
static int hs_parseisovol(struct hsfs *fsp, u_char *volp,
	struct hs_volume *hvp);
static void hs_copylabel(struct hs_volume *, unsigned char *);
static int hs_getmdev(char *fspec, int flags, dev_t *pdev, mode_t *mode);

#else

extern struct vnode *makespecvp();
struct hstable *hs_inithstbl();
static int hsfs_mount(), hsfs_unmount(), hsfs_root(), hsfs_statvfs(),
    hsfs_vget();
static int hs_mountfs(), hs_findhsvol(), hs_parsehsvol(), hs_findisovol(),
    hs_parseisovol();
static void hs_copylabel();

static int hs_getmdev();

#endif

struct vfsops hsfs_vfsops = {
	hsfs_mount,
	hsfs_unmount,
	hsfs_root,
	hsfs_statvfs,
	fs_sync,	/* sync */
	hsfs_vget,
	fs_nosys,	/* mountroot */
	fs_nosys	/* swapvp */
};

int ffs();

int hsfsfstype;

static int
hsfsinit(vswp, fstype)
	struct vfssw *vswp;
	int fstype;
{
	vswp->vsw_vfsops = &hsfs_vfsops;
	hsfsfstype = fstype;
	mutex_init(&hs_mounttab_lock, "hsfs mountab lock",
		MUTEX_DEFAULT, DEFAULT_WT);
	return (0);
}

/*ARGSUSED*/
static int
hsfs_mount(vfsp, mvp, uap, cr)
	register struct vfs *vfsp;
	struct vnode *mvp;
	struct mounta *uap;
	struct cred *cr;
{
	dev_t dev;
	struct pathname dpn;
	register int error;
	mode_t	mode;
	int	use_rrip = 1;		/* will be 0 if NO_RRIP on cmd line */

	module_keepcnt++;		/* XXX no lock! must be a bug */

	if (!suser(cr)) {
		module_keepcnt--;
		return (EPERM);
	}

	if (mvp->v_type != VDIR) {
		module_keepcnt--;
		return (ENOTDIR);
	}

	/* mount option must be read only, else mount will be rejected */
	if (!(uap->flags & MS_RDONLY)) {
		module_keepcnt--;
		return (EROFS);
	}

	if ((uap->flags & MS_REMOUNT) == 0 &&
	    (mvp->v_count != 1 || (mvp->v_flag & VROOT))) {
		module_keepcnt--;
		return (EBUSY);
	}

	/* get arguments */
	if (error = pn_get(uap->dir, UIO_USERSPACE, &dpn)) {
		module_keepcnt--;
		return (error);
	}

	if ((error = hs_getmdev(uap->spec, uap->flags, &dev, &mode)) != 0) {
		pn_free(&dpn);
		module_keepcnt--;
		return (error);
	}

	/*
	 * Check if Rock Ridge is Implemented
	 */
	if (uap->flags & MS_NO_RRIP)
		use_rrip = 0;

	/*
	 * If the device is a tape, return error
	 */
	if ((BDEVFLAG(dev) & D_TAPE) == D_TAPE)  {
		pn_free(&dpn);
		module_keepcnt--;
		return (ENOTBLK);
	}

	/*
	 * Mount the filesystem.
	 */
	error = hs_mountfs(vfsp, dev, dpn.pn_path, mode, use_rrip, cr);
	pn_free(&dpn);

	if (error)
		module_keepcnt--;

	return (error);
}

/*ARGSUSED*/
static int
hsfs_unmount(vfsp, cr)
	struct vfs *vfsp;
	struct cred *cr;
{
	struct hsfs **tspp;
	struct hsfs *fsp;
	struct hsnode *rhp;

	fsp = VFS_TO_HSFS(vfsp);

	if (fsp->hsfs_rootvp->v_count != 1)
		return (EBUSY);

	/* destroy all old pages for this vfs */
	if (hs_synchash(vfsp))
		return (EBUSY);

	rhp = VTOH(fsp->hsfs_rootvp);
	/* release the root hsnode */
	VN_RELE(fsp->hsfs_rootvp);
	/* destroy the root hsnode lock */
	mutex_destroy(&rhp->hs_contents_lock);

	mutex_enter(&hs_mounttab_lock);
	for (tspp = &hs_mounttab; *tspp != NULL; tspp = &(*tspp)->hsfs_next) {
		if (*tspp == fsp)
			break;
	}
	if (*tspp == NULL) {
		mutex_exit(&hs_mounttab_lock);
		cmn_err(CE_PANIC, "hsfs_unmount: vfs not mounted?");
	}

	*tspp = fsp->hsfs_next;

	mutex_exit(&hs_mounttab_lock);

#ifdef LOCKNEST
	(void) spec_close(fsp->hsfs_devvp, FREAD, 1, (offset_t)0, cr);
#else
	(void) VOP_CLOSE(fsp->hsfs_devvp, FREAD, 1, (offset_t)0, cr);
#endif

	VN_RELE(fsp->hsfs_devvp);
	/* free path table space */
	if (fsp->hsfs_ptbl != NULL)
		kmem_free((caddr_t)fsp->hsfs_ptbl,
			(u_int) fsp->hsfs_vol.ptbl_len);
	/* free path table index table */
	if (fsp->hsfs_ptbl_idx != NULL)
		kmem_free((caddr_t)fsp->hsfs_ptbl_idx, (u_int)
			(fsp->hsfs_ptbl_idx_size * sizeof (struct ptable_idx)));

	/* free the incore path table */
	hs_freehstbl(vfsp);

	kmem_free((caddr_t)fsp, sizeof (*fsp));
	module_keepcnt--;
	return (0);
}

/*ARGSUSED*/
static int
hsfs_root(vfsp, vpp)
	struct vfs *vfsp;
	struct vnode **vpp;
{

	*vpp = (VFS_TO_HSFS(vfsp))->hsfs_rootvp;
	VN_HOLD(*vpp);
	return (0);
}

/*ARGSUSED*/
static int
hsfs_statvfs(vfsp, sbp)
	register struct vfs *vfsp;
	register struct statvfs *sbp;
{
	register struct hsfs *fsp;

	fsp = VFS_TO_HSFS(vfsp);
	if (fsp->hsfs_magic != HSFS_MAGIC)
		return (EINVAL);
	bzero((caddr_t)sbp, (int)sizeof (*sbp));
	sbp->f_bsize = vfsp->vfs_bsize;
	sbp->f_frsize = sbp->f_bsize; /* no fragment, same as block size */
	sbp->f_blocks = fsp->hsfs_vol.vol_size;

	sbp->f_bfree = -1;
	sbp->f_bavail = -1;
	sbp->f_files = -1;
	sbp->f_ffree = -1;
	sbp->f_favail = -1;
	sbp->f_fsid = vfsp->vfs_dev;
	strcpy(sbp->f_basetype, vfssw[vfsp->vfs_fstype].vsw_name);
	sbp->f_flag = vf_to_stf(vfsp->vfs_flag);
	sbp->f_namemax = 31; /* assume level 2 */
	strcpy(sbp->f_fstr, fsp->hsfs_vol.vol_id);

	return (0);
}

static int
hsfs_vget(vfsp, vpp, fidp)
	struct vfs *vfsp;
	struct vnode **vpp;
	struct fid *fidp;
{
	register struct hsfid *fid;
	register struct hstable *htp;
	int error;

	htp = ((struct hsfs *)VFS_TO_HSFS(vfsp))->hsfs_hstbl;
	fid = (struct hsfid *)fidp;

	/*
	 * Look for vnode on hashlist.
	 * If found, it's now active and the refcnt was incremented.
	 */

	rw_enter(&htp->hshash_lock, RW_READER);

	if ((*vpp = hs_findhash(fid->hf_nodeid, vfsp)) == NULL) {
		/*
		 * Not in cache, so we need to remake it.
		 * hs_remakenode() will read the directory entry
		 * and then check again to see if anyone else has
		 * put it in the cache.
		 */
		rw_exit(&htp->hshash_lock);
		error = hs_remakenode(fid->hf_dir_lbn, (u_int) fid->hf_dir_off,
		    vfsp, vpp);
		return (error);
	}
	rw_exit(&htp->hshash_lock);
	return (0);
}

/*ARGSUSED*/
static int
hs_mountfs(vfsp, dev, path, mode, use_rrip, cr)
	struct vfs *vfsp;
	dev_t dev;
	char *path;
	mode_t mode;
	int use_rrip;
	struct cred *cr;
{
	struct vnode *devvp = 0;
	register struct hsfs *tsp;
	register struct hsfs *fsp;
	struct vattr vap;
	struct hsnode *hp;
	int error;
	struct timeval tv;
	long fsid;

	/*
	 * Open the device
	 */
	devvp = makespecvp(dev, VBLK);
	ASSERT(devvp != 0);
	/*
	 * Open the target device (file) for read only.
	 */
#ifdef LOCKNEST
	if (error = spec_open(&devvp, FREAD, cr))
#else
	if (error = VOP_OPEN(&devvp, FREAD, cr))
#endif
		return (error);

	/*
	 * Refuse to go any further if this
	 * device is being used for swapping
	 */
	if (IS_SWAPVP(devvp)) {
		error = EBUSY;
		goto cleanup;
	}
	/*
	 * Init a new hsfs structure.
	 */
	fsp = (struct hsfs *)kmem_alloc(sizeof (*fsp), KM_SLEEP);
	bzero((caddr_t)fsp, sizeof (*fsp));

#ifdef LOCKNEST
	if ((error = spec_getattr(devvp, &vap, ATTR_COMM, cr)) != 0)  {
#else
	if ((error = VOP_GETATTR(devvp, &vap, ATTR_COMM, cr)) != 0)  {
#endif
		cmn_err(CE_NOTE, "Canot get attributes of the CD-ROM driver\n");
		goto cleanup;
	}

	/* hardwire perms, uid, gid */
	fsp->hsfs_vol.vol_uid = hsfs_default_uid;
	fsp->hsfs_vol.vol_gid =  hsfs_default_gid;
	fsp->hsfs_vol.vol_prot = hsfs_default_mode;

	/*
	 * Look for a Standard File Structure Volume Descriptor,
	 * of which there must be at least one.
	 * If found, check for volume size consistency.
	 *
	 * XXX - va_size may someday not be large enough to do this correctly.
	 */
	error = hs_findhsvol(fsp, devvp, &fsp->hsfs_vol);
	if (error == EINVAL) {
		/* not in hs format, try iso 9660 format */
		error = hs_findisovol(fsp, devvp, &fsp->hsfs_vol);
		if (error == EINVAL)
			cmn_err(CE_NOTE,
				"hsfs: Unknown CD-ROM structure format\n");
	}

	if (error)
		goto cleanup;

	/*
	 * We are now committed to the new filesystem.
	 *
	 * Find a unique filesystem id.
	 * Use creation date, but be prepared in case it is not unique
	 * (e.g., creation date could be 0 or -1 if conversion error).
	 *
	 * If creation date is used, this gives some chance of integrity
	 * across disk change.  That is, if a client has an fhandle, it
	 * will be valid as long as the same disk is mounted.
	 *
	 * If all else fails, use a unique value which will guarantee
	 * that client fhandles go stale if the server crashes.
	 */
	fsid = fsp->hsfs_vol.cre_date.tv_sec;
	mutex_enter(&hs_mounttab_lock);
	for (tsp = hs_mounttab; tsp != NULL; tsp = tsp->hsfs_next) {
		if ((fsid == tsp->hsfs_vfs->vfs_fsid.val[0]) ||
		    (fsid == 0) || (fsid == -1)) {
			uniqtime(&tv);
			fsid = tv.tv_sec;
			break;
		}
	}

	fsp->hsfs_next = hs_mounttab;
	hs_mounttab = fsp;

	fsp->hsfs_devvp = devvp;
	fsp->hsfs_vfs = vfsp;
	fsp->ext_impl_bits = 0L;

	vfsp->vfs_data = (caddr_t)fsp;
	vfsp->vfs_dev = dev;
	vfsp->vfs_fstype = hsfsfstype;
	vfsp->vfs_bsize = fsp->hsfs_vol.lbn_size; /* %% */
	vfsp->vfs_fsid.val[0] = fsid;
	vfsp->vfs_fsid.val[1] =  hsfsfstype;

	/* initialize incore hsnode table */
	fsp->hsfs_hstbl = hs_inithstbl(vfsp);
	fsp->hsfs_rootvp = hs_makenode(&fsp->hsfs_vol.root_dir,
	    fsp->hsfs_vol.root_dir.ext_lbn, 0, vfsp);
	/* mark vnode as VROOT */
	fsp->hsfs_rootvp->v_flag |= VROOT;

	/* XXX - ignore the path table for now */
	fsp->hsfs_ptbl = NULL;
	hp = VTOH(fsp->hsfs_rootvp);
	hp->hs_ptbl_idx = NULL;

	if (use_rrip)
		hs_check_root_dirent(fsp->hsfs_rootvp, &(hp->hs_dirent));

	/* set the magic word */
	fsp->hsfs_magic = HSFS_MAGIC;
	mutex_exit(&hs_mounttab_lock);

	return (0);

cleanup:
#ifdef LOCKNEST
	(void) spec_close(devvp, FREAD, 1, (offset_t)0, cr);
#else
	(void) VOP_CLOSE(devvp, FREAD, 1, (offset_t)0, cr);
#endif
	kmem_free((caddr_t)fsp, sizeof (*fsp));
	return (error);
}

/*
 * hs_findhsvol()
 *
 * Locate the Standard File Structure Volume Descriptor and
 * parse it into an hs_volume structure.
 *
 * XXX - May someday want to look for Coded Character Set FSVD, too.
 */
static int
hs_findhsvol(fsp, vp, hvp)
	struct hsfs *fsp;
	struct vnode *vp;
	struct hs_volume *hvp;
{
	register int i;
	u_char *volp;
	int error;
	u_int secno;
	u_int buffer[HS_SECTOR_SIZE/4];

	secno = HS_VOLDESC_SEC;		/* 1st sector of volume descriptors */
	volp = (u_char *) &buffer[0];
	if (error = hs_readsector(vp, secno, volp))
		return (error);
	while (HSV_DESC_TYPE(volp) != VD_EOV) {
		for (i = 0; i < HSV_ID_STRLEN; i++)
			if (HSV_STD_ID(volp)[i] != HSV_ID_STRING[i])
				goto cantfind;
		if (HSV_STD_VER(volp) != HSV_ID_VER)
			goto cantfind;
		switch (HSV_DESC_TYPE(volp)) {
		case VD_SFS:
			/* Standard File Structure */
			fsp->hsfs_vol_type = HS_VOL_TYPE_HS;
			error = hs_parsehsvol(fsp, volp, hvp);
			return (error);

		case VD_CCFS:
			/* Coded Character File Structure */
		case VD_BOOT:
		case VD_UNSPEC:
			break;
		}
		if (error = hs_readsector(vp, ++secno, volp))
			return (error);
	}
cantfind:
	return (EINVAL);
}
/*
 * hs_parsehsvol
 *
 * Parse the Standard File Structure Volume Descriptor into
 * an hs_volume structure.  We can't just bcopy it into the
 * structure because of byte-ordering problems.
 *
 */
static int
hs_parsehsvol(fsp, volp, hvp)
	struct hsfs *fsp;
	u_char *volp;
	struct hs_volume *hvp;
{

	hvp->vol_size = HSV_VOL_SIZE(volp);
	hvp->lbn_size = HSV_BLK_SIZE(volp);
	hvp->lbn_shift = ffs((long)hvp->lbn_size) - 1;
	hvp->lbn_secshift = ffs((long)howmany(HS_SECTOR_SIZE,
				(int)hvp->lbn_size)) - 1;
	hs_parse_longdate(HSV_cre_date(volp), &hvp->cre_date);
	hs_parse_longdate(HSV_mod_date(volp), &hvp->mod_date);
	hvp->file_struct_ver = HSV_FILE_STRUCT_VER(volp);
	hvp->ptbl_len = HSV_PTBL_SIZE(volp);
	hvp->vol_set_size = (u_short) HSV_SET_SIZE(volp);
	hvp->vol_set_seq = (u_short) HSV_SET_SEQ(volp);
#if defined(vax) || defined(i386)
	hvp->ptbl_lbn = HSV_PTBL_MAN_LS(volp);
#else
	hvp->ptbl_lbn = HSV_PTBL_MAN_MS(volp);
#endif
	hs_copylabel(hvp, HSV_VOL_ID(volp));

	/*
	 * Make sure that lbn_size is a power of two and otherwise valid.
	 */
	if (hvp->lbn_size & ~(1 << hvp->lbn_shift)) {
		cmn_err(CE_NOTE,
			"hsfs: %d-byte logical block size not supported\n",
			hvp->lbn_size);
		return (EINVAL);
	}
	return (hs_parsedir(fsp, HSV_ROOT_DIR(volp), &hvp->root_dir,
			(char *) NULL, (int *)NULL));
}

/*
 * hs_findisovol()
 *
 * Locate the Primary Volume Descriptor
 * parse it into an hs_volume structure.
 *
 * XXX - Supplementary, Partition not yet done
 */
static int
hs_findisovol(fsp, vp, hvp)
	struct hsfs *fsp;
	struct vnode *vp;
	struct hs_volume *hvp;
{
	register int i;
	u_char *volp;
	int error;
	u_int secno;
	int found = 0;

	u_int buffer[ISO_SECTOR_SIZE/4];

	secno = ISO_VOLDESC_SEC;	/* 1st sector of volume descriptors */
	volp = (u_char *) &buffer[0];
	if (error = hs_readsector(vp, secno, volp))
		return (error);
	while ((enum iso_voldesc_type) ISO_DESC_TYPE(volp) != ISO_VD_EOV) {
		for (i = 0; i < ISO_ID_STRLEN; i++)
			if (ISO_STD_ID(volp)[i] != ISO_ID_STRING[i])
				goto cantfind;
		if (ISO_STD_VER(volp) != ISO_ID_VER)
			goto cantfind;
		switch (ISO_DESC_TYPE(volp)) {
		case ISO_VD_PVD:
			/* Standard File Structure */
			fsp->hsfs_vol_type = HS_VOL_TYPE_ISO;
			if (error = hs_parseisovol(fsp, volp, hvp))
				return (error);
			found = 1;
			break;
		case ISO_VD_SVD:
			/* Supplementary Volume Descriptor */
			break;
		case ISO_VD_BOOT:
			break;
		case ISO_VD_VPD:
			/* currently cannot handle partition */
			break;
		}
		if (error = hs_readsector(vp, ++secno, volp))
			return (error);
	}
	if (found) return (0);
cantfind:
	return (EINVAL);
}
/*
 * hs_parseisovol
 *
 * Parse the Primary Volume Descriptor into an hs_volume structure.
 *
 */
static int
hs_parseisovol(fsp, volp, hvp)
	struct hsfs *fsp;
	u_char *volp;
	struct hs_volume *hvp;
{

	hvp->vol_size = ISO_VOL_SIZE(volp);
	hvp->lbn_size = ISO_BLK_SIZE(volp);
	hvp->lbn_shift = ffs((long)hvp->lbn_size) - 1;
	hvp->lbn_secshift = ffs((long)howmany(ISO_SECTOR_SIZE,
				(int)hvp->lbn_size)) - 1;
	hs_parse_longdate(ISO_cre_date(volp), &hvp->cre_date);
	hs_parse_longdate(ISO_mod_date(volp), &hvp->mod_date);
	hvp->file_struct_ver = ISO_FILE_STRUCT_VER(volp);
	hvp->ptbl_len = ISO_PTBL_SIZE(volp);
	hvp->vol_set_size = (u_short) ISO_SET_SIZE(volp);
	hvp->vol_set_seq = (u_short) ISO_SET_SEQ(volp);
#if defined(vax) || defined(i386)
	hvp->ptbl_lbn = ISO_PTBL_MAN_LS(volp);
#else
	hvp->ptbl_lbn = ISO_PTBL_MAN_MS(volp);
#endif
	hs_copylabel(hvp, ISO_VOL_ID(volp));

	/*
	 * Make sure that lbn_size is a power of two and otherwise valid.
	 */
	if (hvp->lbn_size & ~(1 << hvp->lbn_shift)) {
		cmn_err(CE_NOTE,
			"hsfs: %d-byte logical block size not supported\n",
			hvp->lbn_size);
		return (EINVAL);
	}
	return (hs_parsedir(fsp, ISO_ROOT_DIR(volp), &hvp->root_dir,
			(char *) NULL, (int *)NULL));
}

/*
 * Common code for mount and umount.
 * Check that the user's argument is a reasonable
 * thing on which to mount, and return the device number if so.
 */
static int
hs_getmdev(fspec, flags, pdev, mode)
	char *fspec;
	int flags;
	dev_t *pdev;
	mode_t *mode;
{
	register int error;
	struct vnode *vp;
	struct vattr vap;
	register dev_t dev;

	/*
	 * Get the device to be mounted
	 */
	error = lookupname(fspec, UIO_USERSPACE, FOLLOW,
	    NULLVPP, &vp);
	if (error) {
		if (error == ENOENT) {
			return (ENODEV);	/* needs translation */
		}
		return (error);
	}
	if (vp->v_type != VBLK) {
		VN_RELE(vp);
		return (ENOTBLK);
	}
	/* get protection mode */
#ifdef LOCKNEST
	(void) spec_getattr(vp, &vap, 0, CRED());
#else
	(void) VOP_GETATTR(vp, &vap, 0, CRED());
#endif
	*mode = vap.va_mode;

	dev = *pdev = vp->v_rdev;
	VN_RELE(vp);

	/*
	 * Ensure that this device isn't already mounted,
	 * unless this is a REMOUNT request
	 */
	if (vfs_devsearch(dev) != NULL) {
		if (!(flags & MS_REMOUNT))
			return (EBUSY);
	}

	if (getmajor(*pdev) >= devcnt)
		return (ENXIO);
	return (0);
}

static void
hs_copylabel(hvp, label)
	struct hs_volume *hvp;
	unsigned char *label;
{
	/* cdrom volid is at most 32 bytes */
	bcopy((char *)label, hvp->vol_id, 32);
	hvp->vol_id[31] = NULL;
}
