/*
 * Copyright (c) 1989, by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)pc_node.c	1.10	92/08/27 SMI"

#include <sys/param.h>
#include <sys/t_lock.h>
#include <sys/errno.h>
#include <sys/sysmacros.h>
#include <sys/buf.h>
#include <sys/systm.h>
#include <sys/vfs.h>
#include <sys/vnode.h>
#include <sys/kmem.h>
#include <sys/proc.h>
#include <sys/cred.h>
#include <sys/fs/pc_label.h>
#include <sys/fs/pc_fs.h>
#include <sys/fs/pc_dir.h>
#include <sys/fs/pc_node.h>
#include <sys/dirent.h>

struct pchead pcfhead[NPCHASH];
struct pchead pcdhead[NPCHASH];

void pvn_vpzero();
int  pcfs_putapage();
extern krwlock_t pcnodes_lock;

/*
 * fake entry for root directory, since this does not have a parent
 * pointing to it.
 */
static struct pcdir rootentry = {
	"",
	"",
	PCA_DIR,
	0,
	"",
	{0, 0},
	0,
	0
};

void pc_gldiskchanged();
void pc_diskchanged();

void
pc_init()
{
	register struct pchead *hdp, *hfp;
	register int i;
	for (i = 0; i < NPCHASH; i++) {
		hdp = &pcdhead[i];
		hfp = &pcfhead[i];
		hdp->pch_forw =  (struct pcnode *)hdp;
		hdp->pch_back =  (struct pcnode *)hdp;
		hfp->pch_forw =  (struct pcnode *)hfp;
		hfp->pch_back =  (struct pcnode *)hfp;
	}
}

struct pcnode *
pc_getnode(fsp, blkno, offset, ep)
	register struct pcfs *fsp;	/* filsystem for node */
	register daddr_t blkno;		/* phys block no of dir entry */
	register int offset;		/* offset of dir entry in block */
	register struct pcdir *ep;	/* node dir entry */
{
	register struct pcnode *pcp;
	register struct pchead *hp;
	register struct vnode *vp;
	register short scluster;

	if (!(fsp->pcfs_flags & PCFS_LOCKED))
		panic("pc_getnode");
	if (ep == (struct pcdir *)0) {
		ep = &rootentry;
		scluster = 0;
	} else {
		scluster = ltohs(ep->pcd_scluster);
	}
	/*
	 * First look for active nodes.
	 * File nodes are identified by the location (blkno, offset) of
	 * its directory entry.
	 * Directory nodes are identified by the starting cluster number
	 * for the entries.
	 */
	if (ep->pcd_attr & PCA_DIR) {
		hp = &pcdhead[PCDHASH(fsp, scluster)];
		rw_enter(&pcnodes_lock, RW_READER);
		for (pcp = hp->pch_forw;
		    pcp != (struct pcnode *)hp; pcp = pcp->pc_forw) {
			if ((fsp == VFSTOPCFS(PCTOV(pcp)->v_vfsp)) &&
			    (scluster == pcp->pc_scluster)) {
				VN_HOLD(PCTOV(pcp));
				rw_exit(&pcnodes_lock);
				return (pcp);
			}
		}
		rw_exit(&pcnodes_lock);
	} else {
		hp = &pcfhead[PCFHASH(fsp, blkno, offset)];
		rw_enter(&pcnodes_lock, RW_READER);
		for (pcp = hp->pch_forw;
		    pcp != (struct pcnode *)hp; pcp = pcp->pc_forw) {
			if ((fsp == VFSTOPCFS(PCTOV(pcp)->v_vfsp)) &&
			    ((pcp->pc_flags & PC_INVAL) == 0) &&
			    (blkno == pcp->pc_eblkno) &&
			    (offset == pcp->pc_eoffset)) {
				VN_HOLD(PCTOV(pcp));
				rw_exit(&pcnodes_lock);
				return (pcp);
			}
		}
		rw_exit(&pcnodes_lock);
	}
	/*
	 * Cannot find node in active list. Allocate memory for a new node
	 * initialize it, and put it on the active list.
	 */
	pcp = (struct pcnode *)
		kmem_alloc ((u_int)sizeof (struct pcnode), KM_SLEEP);
	bzero((caddr_t)pcp, sizeof (struct pcnode));
	vp = (struct vnode *) kmem_alloc(sizeof (struct vnode), KM_SLEEP);
	bzero((caddr_t) vp, sizeof (struct vnode));
	mutex_init(&vp->v_lock, "pcfs v_lock", MUTEX_DEFAULT, DEFAULT_WT);
	pcp->pc_vn = vp;
	vp->v_count = 1;
	if (ep->pcd_attr & PCA_DIR) {
		vp->v_op = &pcfs_dvnodeops;
		vp->v_type = VDIR;
		vp->v_flag = VNOMAP; /* directory io go through buffer cache */
		if (scluster == 0) {
			vp->v_flag = VROOT;
			blkno = offset = 0;
		}
	} else {
		vp->v_op = &pcfs_fvnodeops;
		vp->v_type = VREG;
		vp->v_flag = VNOSWAP;
		fsp->pcfs_frefs++;
	}
	fsp->pcfs_nrefs++;
	vp->v_data = (caddr_t)pcp;
	vp->v_vfsp = PCFSTOVFS(fsp);
	pcp->pc_entry = *ep;
	pcp->pc_eblkno = blkno;
	pcp->pc_eoffset = offset;
	pcp->pc_scluster = ltohs(ep->pcd_scluster);
	pcp->pc_size = ltohl(ep->pcd_size);
	pcp->pc_flags = 0;
	rw_enter(&pcnodes_lock, RW_WRITER);
	insque(pcp, hp);
	rw_exit(&pcnodes_lock);
	return (pcp);
}

int
syncpcp(pcp, flags)
	register struct pcnode *pcp;
	int flags;
{
	int err;
	if (PCTOV(pcp)->v_pages == NULL)
		err = 0;
	else
		err = VOP_PUTPAGE(PCTOV(pcp), (offset_t)0, (u_int)0,
		    flags, (struct cred *)0);

	return (err);
}

void
pc_rele(pcp)
	register struct pcnode *pcp;
{
	register struct pcfs *fsp;
	struct vnode * vp;

	vp = PCTOV(pcp);
PCFSDEBUG(8)
printf("pc_rele vp=0x%x\n", vp);

	fsp = VFSTOPCFS(vp->v_vfsp);
	if ((fsp->pcfs_flags & PCFS_LOCKED) == 0) {
		panic("pc_rele");
	}

	if (vp->v_type != VDIR && (pcp->pc_flags & PC_INVAL) == 0) {
		/*
		 * If the file was removed while active it may be safely
		 * truncated now.
		 */

		if (pcp->pc_entry.pcd_filename[0] == PCD_ERASED) {
			(void) pc_truncate(pcp, 0L);
		} else if (pcp->pc_flags & PC_CHG) {
			pc_nodeupdate(pcp);
		}
		syncpcp(pcp, B_INVAL);
	}
	pc_syncfat(fsp);
	ASSERT(vp->v_pages == 0);

	mutex_enter(&vp->v_lock);
	vp->v_count--;  /* release our hold from vn_rele */
	if (vp->v_count > 0) { /* Is this check still needed? */
PCFSDEBUG(3)
printf("pc_rele: pcp=0x%x HELD AGAIN!\n", pcp);
		mutex_exit(&vp->v_lock);
		return;
	}
	mutex_exit(&vp->v_lock);
	/* The pcnode can't be pcfs_lookup here because we lock the pcfs. */
	rw_enter(&pcnodes_lock, RW_WRITER);
	remque(pcp);
	rw_exit(&pcnodes_lock);
	if ((vp->v_type == VREG) && ! (pcp->pc_flags & PC_INVAL)) {
		fsp->pcfs_frefs--;
	}
	fsp->pcfs_nrefs--;
#ifdef notdef
	if (fsp->pcfs_nrefs < 0 || fsp->pcfs_frefs < 0)
		panic("pc_rele: ref count");
#endif notdef
	if (fsp->pcfs_nrefs < 0) {
		panic("pc_rele: nrefs count");
	}
	if (fsp->pcfs_frefs < 0) {
		panic("pc_rele: frefs count");
	}

	kmem_free((caddr_t) PCTOV(pcp), sizeof (struct vnode));
	kmem_free((caddr_t)pcp, (u_int)sizeof (struct pcnode));
	return;
}

/*
 * Mark a pcnode as modified with the current time.
 */
void
pc_mark(pcp)
	register struct pcnode *pcp;
{
	if (PCTOV(pcp)->v_type == VREG) {
		pc_tvtopct(&hrestime, &pcp->pc_entry.pcd_mtime);
		pcp->pc_flags |= PC_CHG;
	}
}

/*
 * Truncate a file to a length.
 * Node must be locked.
 */
int
pc_truncate(pcp, length)
	register struct pcnode *pcp;
	long length;
{
	register struct pcfs *fsp;
	struct vnode * vp;
	u_int off;
	int error = 0;

PCFSDEBUG(4)
printf("pc_truncate pcp=0x%x, len=%d, size=%d\n", pcp, length, pcp->pc_size);
	vp = PCTOV(pcp);
	if (pcp->pc_flags & PC_INVAL)
		return (EIO);
	fsp = VFSTOPCFS(vp->v_vfsp);
	/*
	 * directories are always truncated to zero and are not marked
	 */
	if (vp->v_type == VDIR) {
		error = pc_bfree(pcp, (short)0);
		return (error);
	}
	/*
	 * If length is the same as the current size
	 * just mark the pcnode and return.
	 */
	if (length > pcp->pc_size) {
		daddr_t bno;
		u_int lcn, llcn;

		/*
		 * We are extending a file.
		 * Extend it with pc_balloc (no holes).
		 */
		for (lcn = howmany (pcp->pc_size, fsp->pcfs_clsize),
		    llcn = howmany (length, fsp->pcfs_clsize);
		    lcn < llcn;
		    lcn++, pcp->pc_size = lcn * fsp->pcfs_clsize) {
			error = pc_balloc(pcp, (daddr_t) lcn, &bno);
			if (error) {
PCFSDEBUG(2)
printf("pc_truncate: error=%d\n", error);
				break;
			}
		}
		if (error == 0)
			pcp->pc_size = length;

		/* ?? What to do when error? */
	} else if (length < pcp->pc_size) {
		/*
		 * We are shrinking a file.
		 * Free blocks after the block that length points to.
		 */
		off = pc_blkoff(fsp, length);
		if (off == 0) {
			pvn_vplist_dirty(PCTOV(pcp), (u_int)length,
				pcfs_putapage, B_INVAL | B_TRUNC, CRED());
		} else {
			pvn_vpzero(PCTOV(pcp), (u_int)length,
			    (u_int)(fsp->pcfs_clsize - off));
			pvn_vplist_dirty(PCTOV(pcp), (u_int)length,
				pcfs_putapage, B_INVAL | B_TRUNC, CRED());
		}
		error = pc_bfree(pcp, (short)howmany(length, fsp->pcfs_clsize));
		pcp->pc_size = length;
	}
	pc_mark(pcp);
	return (error);
}

/*
 * Get block for entry.
 */
static int
pc_getentryblock(pcp, bpp)
	register struct pcnode *pcp;
	struct buf **bpp;
{
	register struct pcfs *fsp;

	fsp = VFSTOPCFS(PCTOV(pcp)->v_vfsp);
	if (pcp->pc_eblkno >= fsp->pcfs_datastart ||
	    (pcp->pc_eblkno - fsp->pcfs_rdirstart) <
	    (fsp->pcfs_rdirsec & ~(fsp->pcfs_spcl - 1))) {
		*bpp = pc_bread(PCFSTOVFS(fsp)->vfs_dev,
		    pc_dbdaddr(fsp, pcp->pc_eblkno), fsp->pcfs_clsize);
	} else {
		*bpp = pc_bread(PCFSTOVFS(fsp)->vfs_dev,
		    pc_dbdaddr(fsp, pcp->pc_eblkno),
		    (int) (fsp->pcfs_datastart-pcp->pc_eblkno) *
		    fsp->pcfs_secsize);
	}
	if ((*bpp)->b_flags & B_ERROR) {
PCFSDEBUG(1)
printf("pc_getentryblock ");
		if ((*bpp)->b_flags & B_ERROR) {
			pc_gldiskchanged(fsp);
		} else {
			brelse(*bpp);
		}
		return (EIO);
	}
	return (0);
}

/*
 * Sync all data associated with a file.
 * Flush all the blocks in the buffer cache out to disk, sync the FAT and
 * update the directory entry.
 */
int
pc_nodesync(pcp)
	register struct pcnode *pcp;
{
	register struct pcfs *fsp;
	int err;
	struct vnode * vp;

PCFSDEBUG(7)
printf("pc_nodesync pcp=0x%x\n", pcp);
	vp = PCTOV(pcp);
	fsp = VFSTOPCFS(vp->v_vfsp);
	if ((pcp->pc_flags & (PC_MOD | PC_CHG)) && (vp->v_type == VDIR)) {
		panic("pc_nodesync");
	}
	err = 0;
	if (pcp->pc_flags & PC_MOD) {
		/*
		 * Flush all data blocks from buffer cache and
		 * update the fat which points to the data.
		 */
		if (err = syncpcp(pcp, 0)) { /* %% ?? how to handle error? */
			if (err == ENOMEM)
				return (err);
			else {
				pc_diskchanged (fsp);
				return (EIO);
			}
		}
		pcp->pc_flags &= ~PC_MOD;
	}
	/*
	 * update the directory entry
	 */
	if (pcp->pc_flags & PC_CHG)
		pc_nodeupdate(pcp);
	return (err);
}

/*
 * Update the node's directory entry.
 */
int
pc_nodeupdate(pcp)
	register struct pcnode *pcp;
{
	struct buf *bp;
	int error;
	struct vnode * vp;

	vp = PCTOV(pcp);
	if (vp -> v_flag & VROOT) {
		panic("pc_nodeupdate");
	}
	if (pcp->pc_flags & PC_INVAL)
		return (0);
PCFSDEBUG(7)
printf("pc_nodeupdate pcp=0x%x, bn=%d, off=%d\n",
pcp, pcp->pc_eblkno, pcp->pc_eoffset);

	if (pc_getentryblock(pcp, &bp)) {
		return (0);
	}
	pcp->pc_entry.pcd_scluster = htols(pcp->pc_scluster);
	pcp->pc_entry.pcd_size = htoll(pcp->pc_size);
	*((struct pcdir *)(bp->b_un.b_addr + pcp->pc_eoffset)) = pcp->pc_entry;
	bwrite(bp);
	error = (bp->b_flags & B_ERROR) ? EIO : 0;
	if (error) {
PCFSDEBUG(1)
printf("pc_nodeupdate ERROR\n");
		pc_gldiskchanged(VFSTOPCFS(vp->v_vfsp));
	}
	pcp->pc_flags &= ~PC_CHG;
	return (error);
}

/*
 * Verify that the disk in the drive is the same one that we
 * got the pcnode from.
 * MUST be called with node unlocked.
 */
int
pc_verify(pcp)
	register struct pcnode *pcp;
{
	struct buf *bp;
	register struct pcdir *ep;
	register struct pcfs *fsp;
	int error;
	struct vnode * vp;

	/*
	 * XXX Since the statelessness of the filesystem doesn't work at
	 * this moment, users have to unmount the filesystem before changing
	 * the floppy. So there is no need to do real checking here.
	 * Someone should fix this someday!
	 */
	return (0);
#ifdef notdef
PCFSDEBUG(3)
printf("pc_verify pcp=0x%x, bn=%d\n", pcp, pcp->pc_eblkno);
	vp = PCTOV(pcp);
	if (pcp->pc_flags & PC_INVAL) {
		return (EIO);
	}
	if (vp->v_flag & VROOT) {
		return (0);
	}
	fsp = VFSTOPCFS(vp->v_vfsp);
	/*
	 * If we have verified the disk recently, don't bother.
	 * Otherwise, setup the next verify interval and reset the fat
	 * timer to this because we don't have to time out the fat since
	 * the disk has been verified.
	 */
	if (hrestime.tv_sec < fsp->pcfs_verifytime)
		return (0);
	fsp->pcfs_verifytime = hrestime.tv_sec + PCFS_DISKTIMEOUT;
	fsp->pcfs_fattime = fsp->pcfs_verifytime;
	error = pc_getentryblock(pcp, &bp);
	if (error)
		return (error);
	ep = (struct pcdir *)(bp->b_un.b_addr + pcp->pc_eoffset);
	/*
	 * Check that the name extension and attributes are the same.
	 */
	if (bcmp(ep->pcd_filename, pcp->pc_entry.pcd_filename, PCFNAMESIZE) ||
	    bcmp(ep->pcd_ext, pcp->pc_entry.pcd_ext, PCFEXTSIZE) ||
	    ((ep->pcd_attr & PCA_DIR) != (pcp->pc_entry.pcd_attr & PCA_DIR)) ||
	    ((ep->pcd_attr & PCA_DIR) &&
	    (ep->pcd_scluster != pcp->pc_entry.pcd_scluster))) {
		error = EIO;
	}
	if (error) {
PCFSDEBUG(1)
printf("pc_verify ");

		pc_gldiskchanged (fsp);
	} else {
		brelse(bp);
	}
	return (error);
#endif notdef
}

/*
 * The disk has changed, grab lock and call pc_diskchanged.
 */
void
pc_gldiskchanged(fsp)
	register struct pcfs *fsp;
{
	rw_enter(&pcnodes_lock, RW_WRITER);
	pc_diskchanged(fsp);
	rw_exit(&pcnodes_lock);
}


/*
 * The disk has been changed!
 */
void
pc_diskchanged(fsp)
	register struct pcfs *fsp;
{
	register struct pcnode *pcp, * npcp;
	register struct pchead *hp;

	/*
	 * Eliminate all pcnodes (dir & file) associated to this fs.
	 * If the node is internal, ie, no references outside of
	 * pcfs itself, then release the associated vnode structure.
	 * Invalidate the in core fat.
	 * Invalidate cached data blocks and blocks waiting for I/O.
	 */
PCFSDEBUG(1)
printf("pc_diskchanged fsp=0x%x\n", fsp);

	printf("I/O error or floppy disk change: possible file damage\n");
	for (hp = pcdhead; hp < &pcdhead[NPCHASH]; hp++) {
		for (pcp = hp->pch_forw;
		    pcp != (struct pcnode *)hp; pcp = npcp) {
			npcp = pcp -> pc_forw;
			if (VFSTOPCFS(PCTOV(pcp)->v_vfsp) == fsp) {
				remque(pcp);
				PCTOV(pcp)->v_data = NULL;
				if (! (pcp->pc_flags & PC_EXTERNAL)) {
					kmem_free((caddr_t) PCTOV(pcp),
					    sizeof (struct vnode));
				}
				kmem_free((caddr_t) pcp,
					sizeof (struct pcnode));

				fsp -> pcfs_nrefs --;
			}
		}
	}
	for (hp = pcfhead; fsp->pcfs_frefs && hp < &pcfhead[NPCHASH]; hp++) {
		for (pcp = hp->pch_forw; fsp->pcfs_frefs &&
		    pcp != (struct pcnode *)hp; pcp = npcp) {
			npcp = pcp -> pc_forw;
			if (VFSTOPCFS(PCTOV(pcp)->v_vfsp) == fsp) {
				remque(pcp);
				PCTOV(pcp)->v_data = NULL;
				if (! (pcp->pc_flags & PC_EXTERNAL)) {
					kmem_free((caddr_t) PCTOV(pcp),
						sizeof (struct vnode));
				}
				kmem_free((caddr_t) pcp,
					sizeof (struct pcnode));
				fsp -> pcfs_frefs --;
				fsp -> pcfs_nrefs --;
			}
		}
	}
	if (fsp->pcfs_frefs) {
		rw_exit(&pcnodes_lock);
		panic("pc_diskchanged: frefs");
	}
	if (fsp->pcfs_nrefs) {
		rw_exit(&pcnodes_lock);
		panic ("pc_diskchanged: nrefs");
	}
	if (fsp->pcfs_fatp != (u_char *)0) {
		pc_invalfat(fsp);
	} else {
		binval(PCFSTOVFS(fsp)->vfs_dev);
	}
	return;
}
