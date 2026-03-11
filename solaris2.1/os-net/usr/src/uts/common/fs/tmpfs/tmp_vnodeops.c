#ident	"@(#)tmp_vnodeops.c	1.23	92/09/10 SMI"
/*  tmp_vnodeops.c 1.23 90/04/03 SMI */

/*
 * Copyright (c) 1989, 1990, 1991 by Sun Microsystems, Inc.
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/t_lock.h>
#include <sys/systm.h>
#include <sys/sysmacros.h>
#include <sys/user.h>
#include <sys/time.h>
#include <sys/vfs.h>
#include <sys/vnode.h>
#include <sys/file.h>
#include <sys/fcntl.h>
#include <sys/flock.h>
#include <sys/kmem.h>
#include <sys/uio.h>
#include <sys/errno.h>
#include <sys/stat.h>
#include <sys/cred.h>
#include <sys/dirent.h>
#include <sys/pathname.h>
#include <sys/fs/tmp.h>
#include <sys/fs/tmpnode.h>
#include <sys/mman.h>
#include <vm/hat.h>
#include <vm/seg_vn.h>
#include <vm/seg_map.h>
#include <vm/seg.h>
#include <vm/anon.h>
#include <vm/as.h>
#include <vm/page.h>
#include <sys/cmn_err.h>
#include <sys/debug.h>
#include <sys/swap.h>

static  int tmp_open();
static  int tmp_close();
static  int tmp_read();
static  int tmp_write();
static  int tmp_ioctl();
static  int tmp_getattr();
static  int tmp_setattr();
static  int tmp_access();
static  int tmp_lookup();
static  int tmp_create();
static  int tmp_remove();
static  int tmp_link();
static  int tmp_rename();
static  int tmp_mkdir();
static  int tmp_rmdir();
static  int tmp_readdir();
static  int tmp_symlink();
static  int tmp_readlink();
static  int tmp_fsync();
static  void tmp_inactive();
static  int tmp_fid();
static  void tmp_rwlock();
static  void tmp_rwunlock();
static  int tmp_seek();
static  int tmp_frlock();
static  int tmp_space();
static  int tmp_getpage();
static  int tmp_putpage();
static  int tmp_map();
static  int tmp_addmap();
static  int tmp_delmap();

extern	int fs_setfl();
extern	int fs_cmp();
extern	int fs_poll();
extern	int fs_pathconf();
extern	int fs_nosys();

extern	struct tmpnode *tmpnode_alloc();
extern	int tmpnode_trunc();
extern	void tmpnode_free();
extern	void tmpnode_growmap();
extern	int tdirlookup();
extern	int tdirenter();
extern	int tdirdelete();
extern	int tdirinit();
extern	void tdirtrunc();
extern	char *tmp_memalloc();
extern	void tmp_memfree();
extern	int tmp_resv();
extern	int tmp_taccess();
extern	void tmp_timestamp();
extern	void tmpnode_rele();
extern	void tmpnode_hold();
extern	void tmpnode_rmanon();
extern	int tmp_anonalloc;

#define	ISVDEV(t) ((t == VCHR) || (t == VBLK) || (t == VFIFO))

#ifdef TMPFSDEBUG
int tmpdebug = 0;
/*
 * if tmpcheck is set, tmp_findnode() and tmp_findentry() are called
 * in appropriate places in the code (e.g. tdirlookup, tmpnode_free).
 */
int tmpcheck = 0;
#endif /* TMPFSDEBUG */

extern int fs_frlock();
extern int cleanlocks();
extern int chklock();

struct vnodeops tmp_vnodeops = {
	tmp_open,
	tmp_close,
	tmp_read,
	tmp_write,
	tmp_ioctl,
	fs_setfl,
	tmp_getattr,
	tmp_setattr,
	tmp_access,
	tmp_lookup,
	tmp_create,
	tmp_remove,
	tmp_link,
	tmp_rename,
	tmp_mkdir,
	tmp_rmdir,
	tmp_readdir,
	tmp_symlink,
	tmp_readlink,
	tmp_fsync,
	tmp_inactive,
	tmp_fid,
	tmp_rwlock,
	tmp_rwunlock,
	tmp_seek,
	fs_cmp,
	tmp_frlock,
	tmp_space,
	fs_nosys,	/* realvp */
	tmp_getpage,
	tmp_putpage,
	tmp_map,
	tmp_addmap,
	tmp_delmap,
	fs_poll,
	fs_nosys,	/* dump */
	fs_pathconf
};

/* ARGSUSED1 */
static int
tmp_open(struct vnode **vpp, int flag, struct cred *cred)
{
	/*
	 * swapon to a tmpfs file is not supported so access
	 * is denied on open if VISSWAP is set.
	 */
	if ((*vpp)->v_flag & VISSWAP)
		return (EINVAL);
	return (0);
}

/* ARGSUSED1 */
static int
tmp_close(struct vnode *vp, int flag, int count,
    offset_t offset, struct cred *cred)
{
	register struct tmpnode *tp = (struct tmpnode *)VTOTN(vp);

	tmp_timestamp(tp, tp->tn_flags);
	cleanlocks(vp, ttoproc(curthread)->p_epid, ttoproc(curthread)->p_sysid);
	return (0);
}

static int
rwtmp(
	struct tmount *tm,
	struct tmpnode *tp,
	struct uio *uiop,
	enum uio_rw rw,
	struct cred *cred)
{
	register char *base = NULL;	/* base of segmap */
	register u_int offset;		/* offset in tmpfs file (uio_offset) */
	register u_int pageoffset;	/* byte offset from page boundary */
	register u_int segmap_offset;	/* pagesize byte offset into segmap */
	register int pagenumber;	/* offset in pages into tmp file */
	register int bytes;		/* bytes to uiomove */
	register int nmoved;		/* bytes actually moved */
	int pagecreate = 0;		/* == 1 if we allocated a page */
	struct vnode *swapvp;		/* swapvp, swapoff is name of tmpfs */
	u_int swapoff;			/* page on underlying swap device */
	int error = 0;
	struct vnode *vp = TNTOV(tp);
	register struct anon_map *amp = tp->tn_amap;
	register struct anon *ap;
	long oresid = uiop->uio_resid;
	register page_t *pp;
	page_t *tmp_pl[1 + 1];
	int fauxanon = 0;		/* set if anon was for map beyond EOF */
	extern void kzero();
	extern void page_unlock();
	u_long oldsize = tp->tn_size;
	off_t startoff = uiop->uio_offset;

	TMP_PRINT(T_DEBUG, "rwtmp: tp %x off %ld res %ld rw %d\n",
		    tp, uiop->uio_offset, uiop->uio_resid, rw, 0);

	ASSERT(rw == UIO_READ || rw == UIO_WRITE);
	ASSERT(vp->v_type == VREG);

	/*
	 * no other locks should be held
	 */
	ASSERT(rw == UIO_READ ? RW_READ_HELD(&tp->tn_rwlock) :
	    RW_WRITE_HELD(&tp->tn_rwlock));
	ASSERT(rw == UIO_READ ? RW_READ_HELD(&tp->tn_contents) :
	    RW_WRITE_HELD(&tp->tn_contents));

	/*
	 * check for locks
	 */
	if (MANDLOCK(vp, tp->tn_mode)) {
		/* Drop the contents lock, as chklock calls tmp_getattr */
		rw_exit(&tp->tn_contents);
		error = chklock(vp, rw == UIO_READ ? FREAD : FWRITE,
		    uiop->uio_offset, uiop->uio_resid, uiop->uio_fmode);
		if (rw == UIO_READ)
			rw_enter(&tp->tn_contents, RW_READER);
		else
			rw_enter(&tp->tn_contents, RW_WRITER);
		if (error)
			return (error);
	}

	ASSERT(uiop->uio_offset <= MAXOFF_T);
	if (uiop->uio_offset < 0 || (uiop->uio_offset + uiop->uio_resid) < 0)
		return (EINVAL);
	if (uiop->uio_resid == 0)
		return (0);

	mutex_enter(&tp->tn_tlock);
	if (rw == UIO_WRITE)
		tp->tn_flags |= (TUPD|TACC);
	else
		tp->tn_flags |= TACC;
	mutex_exit(&tp->tn_tlock);

	while (uiop->uio_resid > 0 && !error) {
		/*
		 * Determine offset and bytes needed within a page.
		 */
		offset = uiop->uio_offset;
		pageoffset = offset & PAGEOFFSET;
		/*
		 * A maximum of PAGESIZE bytes of data is transferred
		 * each pass through this loop
		 */
		bytes = MIN(PAGESIZE - pageoffset, uiop->uio_resid);

		/*
		 * If we have a segmap and are starting on a new page
		 * in the file, release the segmap.
		 */
		if (base != NULL) {
			(void) segmap_release(segkmap, (caddr_t)base, 0);
			base = NULL;
		}
		if (rw == UIO_READ) {
			/*
			 * Only read to end of file
			 */
			int diff = tp->tn_size - offset;

			if (diff <= 0) {
				error = 0;
				break;
			}
			if (diff < bytes)
				bytes = diff;
		} else if (uiop->uio_offset + bytes >= uiop->uio_limit) {
			/*
			 * Error immediately if offset is past rlimit.
			 */
			if (uiop->uio_offset >= uiop->uio_limit) {
				error = EFBIG;
				break;
			}
			/*
			 * Just write the amount that is legal.
			 */
			bytes = uiop->uio_limit - uiop->uio_offset;
		}

		ASSERT(base == NULL);
		TMP_PRINT(T_ALLOC, "rwtmp: offset %d bytes %d tn_size %d\n",
		    offset, bytes, tp->tn_size, 0, 0);
		if (rw == UIO_WRITE) {
			/*
			 * delta is the amount of anonymous memory
			 * to reserve for the file.
			 * We always reserve in pagesize increments so
			 * unless we're extending the file into a new page,
			 * we don't need to call tmp_resv.
			 */
			int delta = offset + bytes -
			    roundup(tp->tn_size, PAGESIZE);
			TMP_PRINT(T_ALLOC,
			    "rwtmp: roundup(tn_size) %d delta %d\n",
			    roundup(tp->tn_size, PAGESIZE), delta, 0, 0, 0);
			if (delta > 0) {
				/*
				 * If we're writing past the end of the file
				 * into a new page, we need to reserve a page
				 * of anonymous memory
				 */
				pagecreate = 1;
				if (tmp_resv(tm, tp, (u_int)delta,
				    pagecreate)) {
					cmn_err(CE_WARN,
"%s: File system full, swap space limit exceeded\n",
					    tm->tm_mntpath);
					error = ENOSPC;
					break;
				}
			}

			/*
			 * Grow the file to the new length
			 */
			if (offset + bytes > tp->tn_size) {
				TMP_PRINT(T_ALLOC,
				    "rwtmp: file size = %d bytes\n",
				    offset + bytes, 0, 0, 0, 0);
				tp->tn_size = offset + bytes;
			}
			/*
			 * Grow the size of the anon array if offset
			 * greater than limit of anon array
			 */
			if (roundup(offset, PAGESIZE) >= amp->size)
				tmpnode_growmap(tp, roundup(offset, PAGESIZE));
		}
		mutex_enter(&amp->serial_lock);
		mutex_enter(&amp->lock);

		pagenumber = btop(offset);

		/*
		 * If there are any anon slots past the old file length,
		 * they were allocated to detect a mapping access past EOF.
		 * Blow it away since we'll be creating a new valid anon struct.
		 */
		if ((tp->tn_flags & TMAP) && pagecreate &&
		    amp->anon[pagenumber] != NULL) {
			ap = amp->anon[pagenumber];
			anlock_enter(ap);
			ASSERT(ap->an_vp == TNTOV(tp));
			ASSERT(ap->an_off == ptob(pagenumber));
			if (--(ap->an_refcnt) == 0) {
				anlock_exit(ap);
				anlock_destroy(ap);
				kmem_free((char *) ap, sizeof (struct anon));
			} else {
				ap->an_vp = NULL;
				anlock_exit(ap);
			}
			amp->anon[pagenumber] = NULL;
			fauxanon = 1;
		}

		/*
		 * If we're writing past the end of the file
		 * or we're filling in a hole in the anon array
		 * we need to allocate an anon slot
		 */
		if (pagecreate || amp->anon[pagenumber] == NULL) {
			ASSERT(amp->anon[pagenumber] == NULL);
			/*
			 * anon_alloc should never fail since we've
			 * already reserved the swap space
			 */
			ap = anon_alloc();
			ASSERT(ap != NULL);
			INCR_COUNT(&tmp_anonalloc, &tmpfs_mutex);
			pagecreate = 1;

			amp->anon[pagenumber] = ap;
			TMP_PRINT(T_ALLOC, "rwtmp: anon[%d] = %x\n",
			    pagenumber, ap, 0, 0, 0);
			tp->tn_nblocks++;
		}
		/*
		 * Once we have the anon slot, we need to lock it to prevent
		 * it from being renamed.  Once we have that, we can drop
		 * the anon map locks.
		 */
		ap = amp->anon[pagenumber];
		anlock_enter(ap);

		mutex_exit(&amp->lock);
		mutex_exit(&amp->serial_lock);

		/*
		 * For tmpfs, the underlying filesystem blocks are actually
		 * anonymous pages whose vp & offset correspond to a swap
		 * device rather than the tmpfs file.  Addresses and offsets
		 * regarding the uiomove are set relative to swapvp rather
		 * than what is in the uio structure.
		 */
		swap_xlate(ap, &swapvp, &swapoff);

		/*
		 * The base for the uiomove is set relative to
		 * offset on the swap device.
		 */
		base = segmap_getmap(segkmap, swapvp, (swapoff & MAXBMASK));

		/*
		 * Get offset within the segmap mapping
		 */
		segmap_offset = swapoff & MAXBOFFSET;

		/*
		 * If we're creating a new page, we need to call getpage
		 * here so 1, we can be sure the any on-disk resources
		 * for the backing store will have been allocated
		 * (e.g. holey ufs swap files), and 2 so that we get the
		 * page exclusively locked to prevent anyone else from
		 * getting to it before we've initialized it.
		 * We then need to get a locked translation from the segmap
		 * to the page to prevent a pagefault.  If we got a fault at
		 * this point it would deadlock since the page is already
		 * exclusively locked.
		 */
		if (pagecreate) {
			error = VOP_GETPAGE(swapvp, (offset_t)swapoff, PAGESIZE,
			    (u_int *) NULL, tmp_pl, PAGESIZE, segkmap,
			    base + segmap_offset, S_CREATE, cred);

			if (error) {
				anlock_exit(ap);
				continue;
			}

			/*
			 * page is now exclusively locked
			 */
			pp = tmp_pl[0];

			/*
			 * Load up a locked translation to segmap to prevent
			 * any faults from occuring during uiomove
			 */
			hat_memload(segkmap->s_as->a_hat, segkmap->s_as,
			    base + segmap_offset, pp,
			    PROT_READ | PROT_WRITE, HAT_LOCK);

			if (rw == UIO_READ)
				pagezero(pp, 0, PAGESIZE);
		}

		TMP_PRINT(T_DEBUG, "rwtmp: %s %x %d\n",
		    (rw == UIO_READ ? "reading" : "writing"),
		    base + pageoffset + segmap_offset, bytes, 0, 0);

		/*
		 * XXX There's a potential deadlock here if the source
		 * and destination page are the same and we take a
		 * translation fault on either.  This can occur if a process
		 * mmaps a tmpfs file and either reads from the file into the
		 * mapping or writes from the mapping into the file.
		 * If we fault on the source, we hang on the anon slot lock.
		 * If we fault on the destination (and we created the page)
		 * we hang on the exclusive lock on the page.  The good news
		 * is that tmpfs is bug-for-bug compatible with ufs...
		 */
		error = uiomove(base + segmap_offset + pageoffset, bytes,
		    rw, uiop);

		/*
		 * If there was an error, restore the fake anon slot
		 */
		if (error & fauxanon) {
			amp->anon[pagenumber] = (struct anon *)
			    kmem_zalloc(sizeof (struct anon), KM_SLEEP);
			ap->an_refcnt = 1;
			ap->an_vp = vp;
			ap->an_off = ptob(pagenumber);
		}

		nmoved = uiop->uio_offset - offset;
		ASSERT((nmoved + pageoffset) <= PAGESIZE);

		/*
		 * if we wrote a partial page, its remainder must be zeroed
		 */
		if (rw == UIO_WRITE && pagecreate && !error) {
			int zoffset;	/* offset into page to zero from */

			/*
			 * Clear from the beginning of the page to the starting
			 * offset of the data.
			 */
			if (pageoffset > 0)
				kzero(base + segmap_offset, (u_int)pageoffset);

			/*
			 * Zero from the end of data in the page to the
			 * end of the page.
			 */
			if ((zoffset = pageoffset + nmoved) < PAGESIZE)
				kzero(base + segmap_offset + zoffset,
				    (u_int)PAGESIZE - zoffset);
		}

		/*
		 * We can drop the locks now since we've finished
		 * accessing the data in the page
		 */
		if (pagecreate) {
			hat_unlock(segkmap->s_as->a_hat, segkmap->s_as,
			    base + segmap_offset);
			page_unlock(pp);
		}
		anlock_exit(ap);

		if (rw == UIO_WRITE && !error) {
			if (cred->cr_ruid != 0 && (tp->tn_mode &
			    (S_IXUSR | S_IXGRP | S_IXOTH)) != 0)
				tp->tn_mode &= ~(S_ISUID|S_ISGID);
			mutex_enter(&tp->tn_tlock);
			tp->tn_flags |= TCHG|TUPD;
			mutex_exit(&tp->tn_tlock);
		}
		fauxanon = pagecreate = 0;
	}
	/*
	 * XXX if there was an error in the uiomove, we could
	 * delete appropriate anon slots allocated for the tmpnode
	 */
	if (base != NULL)
		(void) segmap_release(segkmap, (caddr_t)base, 0);

	/*
	 * If we successfully did any writes beyond the old EOF,
	 * remove all fake anon slots (created to detect mmap beyond EOF)
	 * from the old EOF up to the new place we started writing.
	 */
	if (tp->tn_size > oldsize)
		tmpnode_rmanon(tp, oldsize, (u_long) ptob(btop(startoff)));

	/*
	 * If we've done a partial write, terminate the write
	 * but return no error.
	 */
	if (oresid != uiop->uio_resid)
		error = 0;

	return (error);
}

/* ARGSUSED2 */
static int
tmp_read(struct vnode *vp, struct uio *uiop, int ioflag, struct cred *cred)
{
	struct tmpnode *tp = (struct tmpnode *)VTOTN(vp);
	struct tmount *tm = (struct tmount *)VTOTM(vp);
	int error;

	TMP_PRINT(T_DEBUG, "tmp_read: tp %x\n", tp, 0, 0, 0, 0);
	/*
	 * We don't currently support reading non-regular files
	 */
	if (vp->v_type != VREG)
		return (EINVAL);
	/*
	 * tmp_rwlock should have already been called from layers above
	 */
	ASSERT(RW_READ_HELD(&tp->tn_rwlock));

	rw_enter(&tp->tn_contents, RW_READER);
	error = rwtmp(tm, tp, uiop, UIO_READ, cred);
	tmp_timestamp(tp, tp->tn_flags);
	rw_exit(&tp->tn_contents);

	return (error);
}

static int
tmp_write(struct vnode *vp, struct uio *uiop, int ioflag, struct cred *cred)
{
	struct tmpnode *tp = (struct tmpnode *)VTOTN(vp);
	struct tmount *tm = (struct tmount *)VTOTM(vp);
	int error;
	extern int fs_vcode();

	TMP_PRINT(T_DEBUG, "tmp_write: tm %x, tp %x\n", tm, tp, 0, 0, 0);
	/*
	 * We don't currently support writing to non-regular files
	 */
	if (vp->v_type != VREG)
		return (EINVAL);	/* XXX EISDIR? */
	/*
	 * tmp_rwlock should have already been called from layers above
	 */
	ASSERT(RW_WRITE_HELD(&tp->tn_rwlock));
	rw_enter(&tp->tn_contents, RW_WRITER);

	if (error = fs_vcode(vp, &tp->tn_vcode)) {
		rw_exit(&tp->tn_contents);
		return (error);
	}

	if (ioflag & IO_APPEND) {
		/*
		 * In append mode start at end of file.
		 */
		uiop->uio_offset = tp->tn_size;
	}

	error = rwtmp(tm, tp, uiop, UIO_WRITE, cred);
	rw_exit(&tp->tn_contents);
	tmp_timestamp(tp, tp->tn_flags);

	return (error);
}

/* ARGSUSED */
static int
tmp_ioctl(struct vnode *vp, int com, caddr_t data, int flag,
    struct cred *cred, int rvalp)
{
	return (ENOTTY);
}

/* ARGSUSED2 */
static int
tmp_getattr(struct vnode *vp, struct vattr *vap, int flags, struct cred *cred)
{
	struct tmpnode *tp = (struct tmpnode *)VTOTN(vp);

	rw_enter(&tp->tn_contents, RW_READER);
	tmp_accessed(tp);
	vap->va_mask = tp->tn_mask;
	vap->va_type = vp->v_type;
	vap->va_mode = tp->tn_mode & MODEMASK;
	vap->va_uid = tp->tn_uid;
	vap->va_gid = tp->tn_gid;
	vap->va_fsid = tp->tn_fsid;
	vap->va_nodeid = tp->tn_nodeid;
	vap->va_nlink = tp->tn_nlink;
	vap->va_size = tp->tn_size;
	vap->va_atime.tv_sec = tp->tn_atime.tv_sec;
	vap->va_atime.tv_nsec = tp->tn_atime.tv_nsec;
	vap->va_mtime.tv_sec = tp->tn_mtime.tv_sec;
	vap->va_mtime.tv_nsec = tp->tn_mtime.tv_nsec;
	vap->va_ctime.tv_sec = tp->tn_ctime.tv_sec;
	vap->va_ctime.tv_nsec = tp->tn_ctime.tv_nsec;
	vap->va_blksize = PAGESIZE;
	vap->va_rdev = tp->tn_rdev;
	vap->va_vcode = tp->tn_vcode;
	/*
	 * XXX Holes are not taken into account.  We could take the time to
	 * run through the anon array looking for allocated slots...
	 */
	vap->va_nblocks = btodb(ptob(btopr(vap->va_size)));
	rw_exit(&tp->tn_contents);
	return (0);
}

static int
tmp_setattr(struct vnode *vp, struct vattr *vap, int flags, struct cred *cred)
{
	struct tmount *tm = (struct tmount *)VTOTM(vp);
	struct tmpnode *tp = (struct tmpnode *)VTOTN(vp);
	int error = 0;
	struct vattr *get;
	register long int mask = vap->va_mask;
	int chtime = 0;
	int checksu = 0;

	/*
	 * Cannot set these attributes
	 */
	if (mask & AT_NOSET)
		return (EINVAL);

	rw_enter(&tp->tn_contents, RW_WRITER);

	get = &tp->tn_attr;
	/*
	 * Change file access modes. Must be owner or super-user.
	 */
	if (mask & AT_MODE) {
		if (cred->cr_uid != 0 && get->va_uid != cred->cr_uid) {
			error = EPERM;
			goto out;
		}
		get->va_mode &= S_IFMT;
		get->va_mode |= vap->va_mode & ~S_IFMT;
		if (cred->cr_uid != 0) {
			if (vp->v_type != VDIR)
				get->va_mode &= ~S_ISVTX;
			if (!groupmember((uid_t)get->va_gid, cred))
				get->va_mode &= ~S_ISGID;
		}
		mutex_enter(&tp->tn_tlock);
		tp->tn_flags |= TCHG;
		mutex_exit(&tp->tn_tlock);
	}
	if (mask & (AT_UID | AT_GID)) {
		if (cred->cr_uid != get->va_uid)
			checksu = 1;
		else {
			if (rstchown) {
				if (((mask & AT_UID) &&
				    vap->va_uid != get->va_uid) ||
				    ((mask & AT_GID) &&
				    !groupmember(vap->va_gid, cred)))
					checksu = 1;
			}
		}
		if (checksu && !suser(cred)) {
			error = EPERM;
			goto out;
		}
		if (cred->cr_uid != 0)
			get->va_mode &= ~(S_ISUID|S_ISGID);
		if (mask & AT_UID)
			get->va_uid = vap->va_uid;
		if (mask & AT_GID)
			get->va_gid = vap->va_gid;
		mutex_enter(&tp->tn_tlock);
		tp->tn_flags |= TCHG;
		mutex_exit(&tp->tn_tlock);
	}
	if (mask & (AT_ATIME | AT_MTIME)) {
		if (cred->cr_uid != get->va_uid && cred->cr_uid != 0) {
			if (flags & ATTR_UTIME)
				error = EPERM;
			else
				error = tmp_taccess(tp, VWRITE, cred);
			if (error)
				goto out;
		}
		if (mask & AT_ATIME) {
			mutex_enter(&tp->tn_tlock);
			get->va_atime.tv_sec = vap->va_atime.tv_sec;
			get->va_atime.tv_nsec = vap->va_atime.tv_nsec;
			tp->tn_flags &= ~TACC;
			mutex_exit(&tp->tn_tlock);
			chtime++;
		}
		if (mask & AT_MTIME) {
			mutex_enter(&tp->tn_tlock);
			get->va_mtime.tv_sec = vap->va_mtime.tv_sec;
			get->va_mtime.tv_nsec = vap->va_mtime.tv_nsec;
			tp->tn_flags &= ~TUPD;
			mutex_exit(&tp->tn_tlock);
			chtime++;
		}
		if (chtime) {
			mutex_enter(&tp->tn_tlock);
			get->va_ctime.tv_sec = hrestime.tv_sec;
			get->va_ctime.tv_nsec = hrestime.tv_nsec;
			mutex_exit(&tp->tn_tlock);
		}
	}
	if (mask & AT_SIZE) {
		if (vp->v_type == VDIR) {
			error =  EISDIR;
			goto out;
		}
		if (error = tmp_taccess(tp, VWRITE, cred))
			goto out;
		error = tmpnode_trunc(tm, tp, vap->va_size, cred);
	}
out:
	rw_exit(&tp->tn_contents);
	return (error);
}

/* ARGSUSED2 */
static int
tmp_access(struct vnode *vp, int mode, int flags, struct cred *cred)
{
	struct tmpnode *tp = (struct tmpnode *)VTOTN(vp);
	int error;

	rw_enter(&tp->tn_contents, RW_READER);
	error = tmp_taccess(tp, mode, cred);
	rw_exit(&tp->tn_contents);
	return (error);
}

/* ARGSUSED3 */
static int
tmp_lookup(
	struct vnode *dvp,
	char *nm,
	struct vnode **vpp,
	struct pathname *pnp,
	int flags,
	struct vnode *rdir,
	struct cred *cred)
{
	struct tmpnode *tp = (struct tmpnode *)VTOTN(dvp);
	struct tmpnode *ntp = NULL;
	int error;

	if (*nm == '\0') {
		VN_HOLD(dvp);
		*vpp = dvp;
		return (0);
	}

	ASSERT(tp);
	rw_enter(&tp->tn_contents, RW_READER);
	error = tdirlookup(tp, nm, &ntp, cred);
	rw_exit(&tp->tn_contents);
	tmp_accessed(tp);
	TMP_PRINT((T_DEBUG | T_DIR), "tmp_lookup: err %d tp %x vpp %x\n",
	    error, ntp, TNTOV(ntp), 0, 0);
	if (error == 0) {
		ASSERT(ntp);
		*vpp = TNTOV(ntp);
		/*
		 * If vnode is a device return special vnode instead
		 */
		if (ISVDEV((*vpp)->v_type)) {
			struct vnode *newvp;

			newvp = specvp(*vpp, (*vpp)->v_rdev, (*vpp)->v_type,
			    cred);
			VN_RELE(*vpp);
			*vpp = newvp;
			TMP_PRINT(T_DIR, "tmp_lookup: returning specvp %x\n",
			    *vpp, 0, 0, 0, 0);
		}
	}
	return (error);
}

static int
tmp_create(
	struct vnode *dvp,
	char *nm,
	struct vattr *vap,
	enum vcexcl exclusive,
	int mode,
	struct vnode **vpp,
	struct cred *cred)
{
	struct tmpnode *parent = (struct tmpnode *)VTOTN(dvp);
	struct tmount *tm = (struct tmount *)VTOTM(dvp);
	struct tmpnode *self;
	int error;
	struct tmpnode *oldtp = NULL;
	extern int fs_vcode();

	TMP_PRINT((T_DEBUG | T_DIR), "tmp_create: parent %x nm %s\n",
	    parent, nm, 0, 0, 0);

	switch (vap->va_type) {
#if 0
	case VBLK:
	case VCHR:
		/*
		 * Only super-user can create non-FIFO special devices.
		 */
		if (cred->cr_uid != 0)
			return (EPERM);
		else
			break;
#endif

	case VREG:
		if (cred->cr_uid != 0)
			vap->va_mode &= ~VSVTX;
		break;

	case VDIR:
		/*
		 * tmp_mkdir is used to create directories.
		 */
		return (EISDIR);
	}

	rw_enter(&parent->tn_contents, RW_WRITER);
	error = tdirlookup(parent, nm, &oldtp, cred);

	if (error == 0) {	/* name found */
		ASSERT(oldtp);
		rw_exit(&parent->tn_contents);
		rw_enter(&oldtp->tn_contents, RW_WRITER);
		if (exclusive == EXCL)
			error = EEXIST;
		else if (oldtp->tn_type == VDIR)
			error = EISDIR;
		else {
			error = tmp_taccess(oldtp, mode, cred);
		}
		if (error) {
			rw_exit(&oldtp->tn_contents);
			tmpnode_rele(oldtp);
			return (error);
		}
		tmp_accessed(oldtp);
		*vpp = TNTOV(oldtp);
		if ((*vpp)->v_type == VREG && (vap->va_mask & AT_SIZE) &&
		    vap->va_size == 0) {
			error = tmpnode_trunc(tm, oldtp, (u_long)0, cred);
			if (error) {
				cmn_err(CE_WARN,
				    "tmp_create: Error %d truncating file.\n",
				    error);
				/*
				 * XXX Should error be returned?
				 */
			}
		}
		rw_exit(&oldtp->tn_contents);
		if (ISVDEV((*vpp)->v_type)) {
			struct vnode *newvp;

			newvp = specvp(*vpp, (*vpp)->v_rdev, (*vpp)->v_type,
			    cred);
			VN_RELE(*vpp);
			if (newvp == NULL)
				return (ENOSYS);
			*vpp = newvp;
			TMP_PRINT(T_DIR, "tmp_create: found dev newvpp %x\n",
			    newvp, 0, 0, 0, 0);
		}
		return (0);
	}
	if (error != ENOENT) {
		rw_exit(&parent->tn_contents);
		return (error);
	}
	self = tmpnode_alloc(tm, vap, cred);
	if (self == NULL) {
		cmn_err(CE_WARN,
		    "%s: File system full, memory limit exceeded\n",
		    tm->tm_mntpath);
		rw_exit(&parent->tn_contents);
		return (ENOSPC);
	}
	error = tdirenter(tm, parent, nm, self, cred);
	tmp_modified(parent);
	rw_exit(&parent->tn_contents);
	if (error) {
		rw_exit(&self->tn_contents);
		tmpnode_rele(self);
		return (error);
	}
	tmp_timestamp(self, self->tn_flags);
	rw_exit(&self->tn_contents);
	/*
	 * XXX Is all this vcode gunk necessary?
	 * XXX locks?
	 */
	if ((self->tn_type == VREG) && (vap->va_mask & AT_SIZE))
		error = fs_vcode(TNTOV(self), &self->tn_vcode);
	*vpp = TNTOV(self);
	TMP_PRINT(T_DIR, "tmp_create: self %x vpp %x err %d\n",
	    self, *vpp, error, 0, 0);
	if (!error && ISVDEV((*vpp)->v_type)) {
		struct vnode *newvp;

		newvp = specvp(*vpp, (*vpp)->v_rdev, (*vpp)->v_type, cred);
		VN_RELE(*vpp);
		if (newvp == NULL)
			return (ENOSYS);
		*vpp = newvp;
		TMP_PRINT(T_DIR, "tmp_create: special dev newvpp %x\n",
		    newvp, 0, 0, 0, 0);
	}
	return (0);
}

static int
tmp_remove(struct vnode *dvp, char *nm, struct cred *cred)
{
	struct tmpnode *parent = (struct tmpnode *)VTOTN(dvp);
	struct tmount *tm = (struct tmount *)VTOTM(dvp);
	int error;
	struct tmpnode *tp = NULL;

	TMP_PRINT((T_DEBUG | T_DIR), "tmp_remove: parent %x nm %s\n",
	    parent, nm, 0, 0, 0);

	/*
	 * get the write lock now since we know we'll probably be
	 * updating the parent to remove the file
	 */
	rw_enter(&parent->tn_contents, RW_WRITER);
	error = tdirlookup(parent, nm, &tp, cred);
	if (error) {
		rw_exit(&parent->tn_contents);
		return (error);
	}
	ASSERT(tp);
	rw_enter(&tp->tn_contents, RW_WRITER);
	if (tp->tn_type == VDIR) {
		error = EISDIR;
		goto done;
	}
	error = tdirdelete(tm, parent, tp, nm, cred);
	if (!error)
		tmp_modified(parent);
done:
	rw_exit(&tp->tn_contents);
	rw_exit(&parent->tn_contents);
	tmpnode_rele(tp);
	return (error);
}

static int
tmp_link(struct vnode *dvp, struct vnode *srcvp, char *tnm, struct cred *cred)
{
	struct tmpnode *parent;
	struct tmpnode *from;
	struct tmount *tm = (struct tmount *)VTOTM(dvp);
	int error;
	struct tmpnode *found = NULL;
	struct vnode *realvp;

	if (VOP_REALVP(srcvp, &realvp) == 0)
		srcvp = realvp;

	parent = (struct tmpnode *)VTOTN(dvp);
	from = (struct tmpnode *)VTOTN(srcvp);

	TMP_PRINT((T_DEBUG | T_DIR), "tmp_link: from %x parent %x tnm %s\n",
	    from, parent, tnm, 0, 0);

	if (srcvp->v_type == VDIR && !suser(cred))
		return (EPERM);

	/*
	 * Get the write lock now because we'll probably be
	 * entering a new file.
	 */
	rw_enter(&parent->tn_contents, RW_WRITER);
	error = tdirlookup(parent, tnm, &found, cred);

	if (error == 0) {
		ASSERT(found);
		tmpnode_rele(found);
		rw_exit(&parent->tn_contents);
		return (EEXIST);
	}

	if (error != ENOENT) {
		rw_exit(&parent->tn_contents);
		return (error);
	}

	rw_enter(&from->tn_contents, RW_WRITER);
	error = tdirenter(tm, parent, tnm, from, cred);
	tmp_modified(from);
	rw_exit(&from->tn_contents);

	tmp_modified(parent);
	rw_exit(&parent->tn_contents);

	return (error);
}

static int
tmp_rename(
	struct vnode *odvp,	/* source parent vnode */
	char *onm,		/* source name */
	struct vnode *ndvp,	/* destination parent vnode */
	char *nnm,		/* destination name */
	struct cred *cred)
{
	struct tmpnode *fromparent;
	struct tmpnode *toparent;
	struct tmpnode *fromtp = NULL;	/* source tmpnode */
	struct tmpnode *totp = NULL;	/* destination tmpnode (if different) */
	struct tmount *tm = (struct tmount *)VTOTM(odvp);
	int error, doingdirectory;
	int samedir = 0;	/* set if odvp == ndvp */
	struct vnode *realvp;

	if (VOP_REALVP(ndvp, &realvp) == 0)
		ndvp = realvp;

	fromparent = (struct tmpnode *)VTOTN(odvp);
	toparent = (struct tmpnode *)VTOTN(ndvp);

	TMP_PRINT((T_DEBUG | T_DIR),
	    "tmp_rename: fromparent %x onm %s toparent %x nnm %s\n",
	    fromparent, onm, toparent, nnm, 0);

	/*
	 * Check for renaming '.' or '..'
	 * This implies that fromtp != fromparent
	 */
	if ((strcmp(onm, ".") == 0) || (strcmp(onm, "..") == 0))
		return (EINVAL);

	/*
	 * The locking strategy is different here if we're
	 * renaming a file within the same directory.
	 * A deadlock can occur since we try to acquire the
	 * write lock on the destination directory after acquiring
	 * the same on the source directory.
	 */
	samedir = (fromparent == toparent);

	/*
	 * Enter the rename mutex for this file system ... sigh.
	 */
	mutex_enter(&tm->tm_renamelck);

	/*
	 * Make sure we can delete the old (source) entry.
	 */
	rw_enter(&fromparent->tn_contents, RW_WRITER);
	error = tmp_taccess(fromparent, VWRITE, cred);
	if (error) {
		rw_exit(&fromparent->tn_contents);
		mutex_exit(&tm->tm_renamelck);
		return (error);
	}

	/*
	 * Make sure we can rename into the new (destination) directory.
	 */
	if (!samedir) {
		rw_enter(&toparent->tn_contents, RW_WRITER);
		error = tmp_taccess(fromparent, VWRITE, cred);
		if (error) {
			rw_exit(&toparent->tn_contents);
			rw_exit(&fromparent->tn_contents);
			mutex_exit(&tm->tm_renamelck);
			return (error);
		}
	}

	/*
	 * Lookup source
	 */
	error = tdirlookup(fromparent, onm, &fromtp, cred);
	if (error) {
		rw_exit(&fromparent->tn_contents);
		if (!samedir)
			rw_exit(&toparent->tn_contents);
		mutex_exit(&tm->tm_renamelck);
		return (error);
	}
	rw_enter(&fromtp->tn_contents, RW_WRITER);

	if ((fromparent->tn_mode & S_ISVTX) && cred->cr_uid != 0 &&
	    cred->cr_uid != fromparent->tn_uid &&
	    fromtp->tn_uid != cred->cr_uid) {
		error = EPERM;
		goto done;
	}

	doingdirectory = (fromtp->tn_type == VDIR);

	/*
	 * At this point we have the writer version of the contents lock
	 * on the source, destination and the file we're renaming
	 */

	if (doingdirectory) {
		struct tmpnode *parent_tp = NULL;
		struct tmpnode *curr_tp = toparent;

		/*
		 * Check that we don't move a parent directory down
		 * to one of its children, or we'd end up removing
		 * this subtree from the directory hierarchy.
		 */
		tmpnode_hold(curr_tp);
		while (fromtp != curr_tp) {
			/*
			 * Only lock curr_tp if we know we're
			 * not going to deadlock.  We already have
			 * the locks on the src and dest dir
			 */
			if (curr_tp != fromparent && curr_tp != toparent)
				rw_enter(&curr_tp->tn_contents, RW_READER);
			error = tdirlookup(curr_tp, "..", &parent_tp, cred);
			if (curr_tp != fromparent && curr_tp != toparent)
				rw_exit(&curr_tp->tn_contents);
			if (error) {
				tmpnode_rele(curr_tp);
				goto done;
			}
			/*
			 * We're okay if we traverse the directory tree up to
			 * the root directory and don't run into the
			 * parent directory.
			 */
			if (curr_tp == parent_tp) { /* at rootdir */
				tmpnode_rele(curr_tp);
				tmpnode_rele(parent_tp);
				goto notparent;
			}
			tmpnode_rele(curr_tp);
			curr_tp = parent_tp;
		}
		tmpnode_rele(curr_tp);
		error = EINVAL;
		goto done;
	}

notparent:
	/*
	 * Look up the target
	 */
	error = tdirlookup(toparent, nnm, &totp, cred);
	/*
	 * entry of name already exists
	 */
	if (error == 0) {
		rw_enter(&totp->tn_contents, RW_WRITER);
		if (totp->tn_type == VDIR) {
			if (!doingdirectory)
				error = ENOTDIR;
			mutex_enter(&totp->tn_tlock);
			if (totp->tn_nlink > 2)
				error = ENOTEMPTY;	/* EEXIST ? */
			else
				error = EEXIST;
			mutex_exit(&totp->tn_tlock);
			rw_exit(&totp->tn_contents);
			goto done;
		} else if (doingdirectory) {
			error = ENOTDIR;
			rw_exit(&totp->tn_contents);
			goto done;
		}

		/*
		 * XXX Can this happen?
		 */
		if (totp == fromtp) {	/* same file */
			rw_exit(&totp->tn_contents);
			goto done;
		}

		/*
		 * Unlink old target
		 */
		error = tdirdelete(tm, toparent, totp, nnm, cred);
		rw_exit(&totp->tn_contents);
		if (error)
			goto done;
	} else if (error != ENOENT)
		goto done;

	/*
	 * Link source to new target
	 */
	error = tdirenter(tm, toparent, nnm, fromtp, cred);
	if (error) {
		/*
		 * Re-enter old target into directory if necessary
		 */
		if (totp) {
			rw_enter(&totp->tn_contents, RW_WRITER);
			if (tdirenter(tm, toparent, nnm, totp, cred))
				cmn_err(CE_PANIC,
"tmp_rename: error reentering old target %s\n", nnm);
			rw_exit(&totp->tn_contents);
		}
		goto done;
	}

	/*
	 * If renaming a directory moves it into a different parent directory,
	 * rename the .. entry to point at new parent.
	 */
	if (doingdirectory) {
		if (!samedir) {
			struct tmpnode *tmptp;

			error = tdirlookup(fromtp, "..", &tmptp, cred);
			if (error) {
				cmn_err(CE_PANIC,
				    "tmp_rename:err %d in finding '..' in %x\n",
					error, (int)fromtp);
				/*NOTREACHED*/
				tmpnode_rele(tmptp);
				goto done;
			}

			ASSERT(tmptp == fromparent);
			error = tdirdelete(tm, fromtp, tmptp, "..", cred);
			if (error)
				cmn_err(CE_PANIC,
"tmp_rename: tdirdelete '..' 0x%x 0x%x\n",
				    (int)fromtp, (int)tmptp);
			tmpnode_rele(tmptp);
			error = tdirenter(tm, fromtp, "..", toparent, cred);
			if (error)
				cmn_err(CE_PANIC,
"tmp_rename: tdirenter '..' 0x%x 0x%x\n",
				    (int)fromtp, (int)toparent);
		}
	}
	tmp_modified(toparent);

	/*
	 * Unlink source
	 */
	error = tdirdelete(tm, fromparent, fromtp, onm, cred);
	tmp_modified(fromparent);

done:
	rw_exit(&fromtp->tn_contents);
	if (!samedir)
		rw_exit(&toparent->tn_contents);
	rw_exit(&fromparent->tn_contents);
	tmpnode_rele(fromtp);
	if (totp)
		tmpnode_rele(totp);
	mutex_exit(&tm->tm_renamelck);
	return (error);
}

static int
tmp_mkdir(
	struct vnode *dvp,
	char *nm,
	struct vattr *va,
	struct vnode **vpp,
	struct cred *cred)
{
	struct tmpnode *parent = (struct tmpnode *)VTOTN(dvp);
	struct tmpnode *self = NULL;
	struct tmount *tm = (struct tmount *)VTOTM(dvp);
	int error;

	TMP_PRINT((T_DEBUG | T_DIR), "tmp_mkdir: parent %x nm %s\n",
	    parent, nm, 0, 0, 0);
	rw_enter(&parent->tn_contents, RW_WRITER);
	/*
	 * Make sure we have write permissions on the current directory
	 * before we allocate anything
	 */
	if (error = tmp_taccess(parent, VWRITE, cred)) {
		rw_exit(&parent->tn_contents);
		return (error);
	}

	error = tdirlookup(parent, nm, &self, cred);
	if (error == 0) {
		ASSERT(self);
		rw_exit(&parent->tn_contents);
		tmpnode_rele(self);
		return (EEXIST);
	}
	if (error != ENOENT) {
		rw_exit(&parent->tn_contents);
		return (error);
	}
	self = tmpnode_alloc(tm, va, cred);
	if (self == NULL) {
		rw_exit(&parent->tn_contents);
		return (ENOSPC);
	}
	*va = self->tn_attr;
	/*
	 * use tdirinit to initialize directory since
	 * tdirenter would unnecessarily check permissions
	 * for '.' and '..'
	 */
	if (error = tdirinit(tm, parent, self, cred)) {
		rw_exit(&self->tn_contents);
		tmpnode_rele(self);
		rw_exit(&parent->tn_contents);
		return (error);
	}
	error = tdirenter(tm, parent, nm, self, cred);
	if (error) {
		rw_exit(&parent->tn_contents);
		tdirtrunc(tm, self, cred);
		rw_exit(&self->tn_contents);
		tmpnode_rele(self);
		return (error);
	}
	tmp_timestamp(self, self->tn_flags);
	rw_exit(&self->tn_contents);
	tmp_modified(parent);
	rw_exit(&parent->tn_contents);
	*vpp = TNTOV(self);
	return (0);
}

static int
tmp_rmdir(
	struct vnode *dvp,
	char *nm,
	struct vnode *cdir,
	struct cred *cred)
{
	struct tmpnode *parent = (struct tmpnode *)VTOTN(dvp);
	struct tmpnode *self = NULL;
	struct tmount *tm = (struct tmount *)VTOTM(dvp);
	int error = 0;

	TMP_PRINT((T_DEBUG | T_DIR), "tmp_rmdir: parent %x nm %s\n",
	    parent, nm, 0, 0, 0);

	/*
	 * return error when removing . and ..
	 */
	if (strcmp(nm, ".") == 0)
		return (EINVAL);
	if (strcmp(nm, "..") == 0)
		return (ENOTEMPTY);
	rw_enter(&parent->tn_contents, RW_WRITER);
	error = tdirlookup(parent, nm, &self, cred);
	if (error) {
		rw_exit(&parent->tn_contents);
		return (error);
	}
	rw_enter(&self->tn_contents, RW_WRITER);
	if ((parent->tn_mode & S_ISVTX) && cred->cr_uid != 0 &&
	    cred->cr_uid != parent->tn_uid && self->tn_uid != cred->cr_uid) {
		error = EPERM;
		goto done;
	}
	if (TNTOV(self) == dvp || TNTOV(self) == cdir) {
		error = EINVAL;
		goto done;
	}
	if (self->tn_type != VDIR) {
		error = ENOTDIR;
		goto done;
	}
	mutex_enter(&self->tn_tlock);
	if (self->tn_nlink > 2) {
		mutex_exit(&self->tn_tlock);
		error = EEXIST;
		goto done;
	}
	mutex_exit(&self->tn_tlock);
	/*
	 * Check for the size of an empty directory
	 * i.e. only includes entries for "." and ".."
	 */
	if (self->tn_size > ((2 * sizeof (struct tdirent)) + 5)) {
		error = ENOTEMPTY;
		goto done;
	}

	error = tdirdelete(tm, parent, self, nm, cred);
	if (error == 0) {
		tdirtrunc(tm, self, cred);
		ASSERT(self->tn_nlink == 0);
		tmp_modified(parent);
	}
done:
	rw_exit(&self->tn_contents);
	rw_exit(&parent->tn_contents);
	tmpnode_rele(self);
	TMP_PRINT(T_DIR, "tmp_rmdir: returning error %d\n",
	    error, 0, 0, 0, 0);
	return (error);
}

/* ARGSUSED2 */
static int
tmp_readdir(struct vnode *vp, struct uio *uiop, struct cred *cred, int *eofp)
{
	struct tmpnode *tp = (struct tmpnode *)VTOTN(vp);
	struct tdirent *tdp;
	int error, direntsz, namelen;
	register struct dirent *dp;
	register u_int offset;
	register u_int total_bytes_wanted;
	register int outcount = 0;
	register int bufsize;
	caddr_t outbuf;
	extern int strlen();
	extern int strcpy();

	TMP_PRINT((T_DEBUG | T_DIR),
	    "tmp_readdir: tp %x offset %ld count %ld\n",
	    tp, uiop->uio_offset, uiop->uio_iov->iov_len, 0, 0);
	/*
	 * assuming system call has already called tmp_rwlock
	 */
	ASSERT(RW_READ_HELD(&tp->tn_rwlock));

	if (uiop->uio_iovcnt != 1)
		return (EINVAL);

	if (vp->v_type != VDIR)
		return (ENOTDIR);

	rw_enter(&tp->tn_contents, RW_READER);
	/*
	 * There's a window here where someone could have removed
	 * all the entries in the directory after we put a hold on the
	 * vnode but before we grabbed the rwlock.  Just return.
	 */
	if (tp->tn_dir == NULL) {
		if (tp->tn_nlink)
			cmn_err(CE_PANIC, "empty directory 0x%x", (int)tp);
		rw_exit(&tp->tn_contents);
		return (0);
	}

	/*
	 * Get space for multiple directory entries
	 */
	total_bytes_wanted = uiop->uio_iov->iov_len;
	bufsize = total_bytes_wanted + sizeof (struct dirent);
	outbuf = (caddr_t)kmem_zalloc(bufsize, KM_SLEEP);
	dp = (struct dirent *)outbuf;
	direntsz = (char *)dp->d_name - (char *)dp;

	offset = 0;
	tdp = tp->tn_dir;
	while (tdp) {
		namelen = strlen(tdp->td_name) + 1;
		if (offset >= uiop->uio_offset) {
			dp->d_reclen = (direntsz + namelen + (NBPW - 1))
			    & ~(NBPW - 1);
			if (outcount + dp->d_reclen > total_bytes_wanted)
				break;
			ASSERT(tdp->td_tmpnode != NULL);
#ifdef TMPFSDEBUG
			/*
			 * We should always be able to find the tmpnode
			 * from the mount list because we always remove
			 * the directory entry before the tmpnode itself
			 */
			if (tmpcheck &&
			    !tmp_findnode(VTOTM(vp), tdp->td_tmpnode)) {
				printf("tmp_readdir: %s doesn't exist\n",
					tdp->td_name);
				ASSERT(tmp_findnode(VTOTM(vp),
				    tdp->td_tmpnode));
			}
#endif /* TMPFSDEBUG */
			rw_enter(&tdp->td_tmpnode->tn_contents, RW_READER);
			dp->d_ino = (u_long)tdp->td_tmpnode->tn_nodeid;
			rw_exit(&tdp->td_tmpnode->tn_contents);
			dp->d_off = tdp->td_offset;
			(void) strcpy(dp->d_name, tdp->td_name);
			outcount += dp->d_reclen;
			ASSERT(outcount <= bufsize);
			dp = (struct dirent *)((int)dp + dp->d_reclen);
		}
		offset = tdp->td_offset;
		tdp = tdp->td_next;
	}
	error = uiomove((char *)outbuf, (long)outcount, UIO_READ, uiop);
	if (!error) {
		TMP_PRINT(T_DIR, "tmp_readdir: setting offset to %ld\n",
		    offset, 0, 0, 0, 0);
		uiop->uio_offset = offset;
		if (tdp == NULL && eofp)
			*eofp = 1;
	}
	tmp_accessed(tp);
	kmem_free((void *)outbuf, bufsize);
	if (eofp && error == 0)
		*eofp = (uiop->uio_offset >= tp->tn_size);
	rw_exit(&tp->tn_contents);
	return (error);
}

static int
tmp_symlink(
	struct vnode *dvp,
	char *lnm,
	struct vattr *tva,
	char *tnm,
	struct cred *cred)
{
	struct tmpnode *parent = (struct tmpnode *)VTOTN(dvp);
	struct tmpnode *self = (struct tmpnode *)NULL;
	struct tmount *tm = (struct tmount *)VTOTM(dvp);
	char *cp = NULL;
	int error, len;
	extern int strlen();
	extern int strcpy();

	TMP_PRINT((T_DEBUG | T_DIR), "tmp_symlink: parent %x lnm %s tnm %s\n",
	    parent, lnm, tnm, 0, 0);

	rw_enter(&parent->tn_contents, RW_WRITER);
	error = tdirlookup(parent, lnm, &self, cred);

	if (error == 0) {
		/*
		 * The entry already exists
		 */
		rw_exit(&parent->tn_contents);
		tmpnode_rele(self);
		return (EEXIST);	/* was 0 */
	}
	if (error != ENOENT) {
		rw_exit(&parent->tn_contents);
		if (self != NULL)
			tmpnode_rele(self);
		return (error);
	}
	self = tmpnode_alloc(tm, tva, cred);
	if (self == NULL) {
		rw_exit(&parent->tn_contents);
		return (ENOSPC);
	}
	len = strlen(tnm) + 1;
	TMP_PRINT(T_ALLOC, "tmp_symlink: allocating symlink\n", 0, 0, 0, 0, 0);
	cp = (char *)tmp_memalloc(tm, (u_int)len);
	if (cp == NULL) {
		rw_exit(&parent->tn_contents);
		rw_exit(&self->tn_contents);
		tmpnode_rele(self);
		return (ENOSPC);
	}
	(void) strcpy(cp, tnm);
	ASSERT(self->tn_type == VLNK);
	self->tn_symlink = cp;
	self->tn_size = len - 1;
	error = tdirenter(tm, parent, lnm, self, cred);
	tmp_modified(parent);
	rw_exit(&parent->tn_contents);
	if (error) {
		TMP_PRINT(T_ALLOC, "tmp_symlink: freeing symlink\n",
		    0, 0, 0, 0, 0);
		rw_exit(&self->tn_contents);
		tmpnode_rele(self);
		return (error);
	}
	rw_exit(&self->tn_contents);
	tmpnode_rele(self);
	return (error);
}

/* ARGSUSED2 */
static int
tmp_readlink(struct vnode *vp, struct uio *uiop, struct cred *cred)
{
	struct tmpnode *tp = (struct tmpnode *)VTOTN(vp);
	int error;

	if (vp->v_type != VLNK)
		return (EINVAL);
	rw_enter(&tp->tn_contents, RW_READER);
	error = uiomove(tp->tn_symlink, (int)tp->tn_size,
	    UIO_READ, uiop);
	tmp_accessed(tp);
	rw_exit(&tp->tn_contents);
	if (error)
		return (error);
	return (0);
}

/* ARGSUSED */
static int
tmp_fsync(struct vnode *vp, struct cred *cred)
{
	return (0);
}

static void
tmp_inactive(struct vnode *vp, struct cred *cred)
{
	struct tmpnode *tp = (struct tmpnode *)VTOTN(vp);
	struct tmount *tm = (struct tmount *)VFSTOTM(vp->v_vfsp);

	TMP_PRINT((T_DEBUG | T_DIR),
	    "tmp_inactive: tm:%x tp %x nlink %d count %d\n",
	    tm, tp, tp->tn_nlink, TNTOV(tp)->v_count, 0);

	rw_enter(&tp->tn_contents, RW_WRITER);
	mutex_enter(&vp->v_lock);
	ASSERT(vp->v_count >= 1);
	if (--vp->v_count > 0) {
		mutex_exit(&vp->v_lock);
		rw_exit(&tp->tn_contents);
		return;
	}
	mutex_exit(&vp->v_lock);

	mutex_enter(&tp->tn_tlock);
	tp->tn_flags &= ~TREF;
	mutex_exit(&tp->tn_tlock);

	DECR_COUNT(&tm->tm_filerefcnt, &tm->tm_contents);

	mutex_enter(&tp->tn_tlock);
	ASSERT(tp->tn_nlink >= 0);
	if (tp->tn_nlink == 0) {
		mutex_exit(&tp->tn_tlock);
#ifdef TMPFSDEBUG
		if (tmpcheck && tmp_findentry(tm, tp)) {
			printf("tmp_inactive: found direntry for tp %x\n", tp);
			ASSERT(!tmp_findentry(tm, tp));
		}
#endif /* TMPFSDEBUG */
		tmpnode_free(tm, tp, cred);
	} else {
		mutex_exit(&tp->tn_tlock);
		rw_exit(&tp->tn_contents);
	}
}

static int
tmp_fid(struct vnode *vp, struct fid **fidpp)
{
	struct tmpnode *tp = (struct tmpnode *)VTOTN(vp);
	struct tfid *tfid;

	tfid = (struct tfid *)kmem_zalloc(sizeof (struct tfid), KM_SLEEP);
	tfid->tfid_len = sizeof (struct tfid) - sizeof (u_short);

	rw_enter(&tp->tn_contents, RW_READER);
	tfid->tfid_ino = tp->tn_nodeid;
	tfid->tfid_gen = tp->tn_gen;
	rw_exit(&tp->tn_contents);
	tmp_accessed(tp);

	*fidpp = (struct fid *)tfid;
	return (0);
}

/* ARGSUSED2 */
static int
tmp_getpage(
	struct vnode *vp,
	offset_t off,
	u_int len,
	u_int *protp,
	struct page *pl[],
	u_int plsz,
	struct seg *seg,
	caddr_t addr,
	enum seg_rw rw,
	struct cred *cred)
{
	struct tmpnode *tp = (struct tmpnode *)VTOTN(vp);

	/*
	 * return EFAULT if there's an anon entry at the specified
	 * offset which points to this tmpnode.  This can only happen
	 * if someone has mmaped the file beyond EOF and is now
	 * trying to access it.  If the access is within the file,
	 * (as could be the case if someone was mounting this as an
	 * exported file system through nfs), return EINVAL.
	 */
	if ((u_int)off + len > tp->tn_size)
		return (EFAULT);
	else
		return (EINVAL);
}

/* ARGSUSED */
static int
tmp_putpage(
	struct vnode *vp,
	offset_t off,
	u_int len,
	int flags,
	struct cred *cred)
{
	cmn_err(CE_PANIC, "tmp_putpage\n");
	/*NOTREACHED*/
	return (0);
}

static int
tmp_map(
	struct vnode *vp,
	offset_t off,
	struct as *as,
	caddr_t *addrp,
	u_int len,
	u_int prot,
	u_int maxprot,
	u_int flags,
	struct cred *cred)
{
	struct segvn_crargs vn_a;
	struct tmpnode *tp = (struct tmpnode *)VTOTN(vp);
	int error;
	extern void map_addr();

	ASSERT(off <= MAXOFF_T);
	TMP_PRINT(T_DEBUG, "tmp_map: tp %x off %x len %x flags %x as %x\n",
	    tp, (u_int)off, len, flags, as);

	if (vp->v_flag & VNOMAP)
		return (ENOSYS);

	if ((int)off < 0 || (int)(off + len) < 0)
		return (EINVAL);

	if (vp->v_type != VREG)
		return (ENODEV);

	rw_enter(&tp->tn_contents, RW_WRITER);
	/*
	 * Don't allow mapping to locked file
	 */
	if (vp->v_filocks != NULL && MANDLOCK(vp, tp->tn_mode)) {
		rw_exit(&tp->tn_contents);
		return (EAGAIN);
	}

	as_rangelock(as);
	if ((flags & MAP_FIXED) == 0) {
		map_addr(addrp, len, (off_t)off, 1);
		if (*addrp == NULL) {
			as_rangeunlock(as);
			rw_exit(&tp->tn_contents);
			return (ENOMEM);
		}
	} else {
		/*
		 * User specified address - blow away any previous mappings
		 */
		(void) as_unmap(as, *addrp, len);
	}

	if (off + len > roundup(tp->tn_size, PAGESIZE)) {
		struct anon *ap;
		int i;
		int end = btopr(off + len);
		int begin = btopr(tp->tn_size);

		/*
		 * Extend the anon array to cover the extra size.
		 */
		tmpnode_growmap(tp, (u_int)(off + len));

		/*
		 * Allocate dummy anon slots to point at this tmpnode
		 * so a call to VOP_GETPAGE allows tmp_getpage to report
		 * a mapped file access beyond EOF.
		 */
		mutex_enter(&tp->tn_amap->serial_lock);
		mutex_enter(&tp->tn_amap->lock);
		for (i = begin; i < end; i++) {
			if ((ap = tp->tn_amap->anon[i]) == NULL) {
				/*
				 * Set TMAP flag as an optimatization in
				 * rwtmp and tmpnode_truncate.  The existance
				 * of fake anon slots is only checked for
				 * if it's set.
				 */
				tp->tn_flags |= TMAP;
				ap = (struct anon *)
				    kmem_zalloc(sizeof (struct anon), KM_SLEEP);
				ap->an_refcnt = 1;
				ap->an_vp = vp;
				ap->an_off = ptob(i);
				tp->tn_amap->anon[i] = ap;
			}
		}
		mutex_exit(&tp->tn_amap->lock);
		mutex_exit(&tp->tn_amap->serial_lock);
	}

	vn_a.vp = NULL;
	vn_a.offset = off;
	vn_a.type = flags & MAP_TYPE;
	vn_a.prot = prot;
	vn_a.maxprot = maxprot;
	vn_a.cred = cred;
	vn_a.amp = tp->tn_amap;

	tmp_accessed(tp);
	rw_exit(&tp->tn_contents);

	error = as_map(as, *addrp, len, segvn_create, (caddr_t)&vn_a);
	as_rangeunlock(as);
	return (error);
}

/*
 * tmp_addmap and tmp_delmap can't be called since the vp
 * maintained in the segvn mapping is NULL.
 */
/* ARGSUSED */
static int
tmp_addmap(
	struct vnode *vp,
	offset_t off,
	struct as *as,
	caddr_t addr,
	u_int len,
	u_int prot,
	u_int maxprot,
	u_int flags,
	struct cred *cred)
{
	return (ENOSYS);
}

/* ARGSUSED */
static int
tmp_delmap(
	struct vnode *vp,
	offset_t off,
	struct as *as,
	caddr_t addr,
	u_int len,
	u_int prot,
	u_int maxprot,
	u_int flags,
	struct cred *cred)
{
	return (ENOSYS);
}

static int
tmp_freesp(struct vnode *vp, struct flock *lp, int flag, struct cred *cred)
{
	register int i;
	register struct tmpnode *tp = VTOTN(vp);
	int error;

	ASSERT(vp->v_type == VREG);
	ASSERT(lp->l_start >= 0);

	if (lp->l_len != 0)
		return (EINVAL);
	rw_enter(&tp->tn_contents, RW_WRITER);
	if (tp->tn_size == lp->l_start) {
		rw_exit(&tp->tn_contents);
		return (0);
	}

	/*
	 * Check for any mandatory locks on the range
	 */
	if (MANDLOCK(vp, tp->tn_mode)) {
		int save_start;

		save_start = lp->l_start;

		if (tp->tn_size < lp->l_start) {
			/*
			 * "Truncate up" case: need to make sure there
			 * is no lock beyond current end-of-file. To
			 * do so, we need to set l_start to the size
			 * of the file temporarily.
			 */
			lp->l_start = tp->tn_size;
		}
		lp->l_type = F_WRLCK;
		lp->l_sysid = ttoproc(curthread)->p_sysid;
		lp->l_pid = ttoproc(curthread)->p_epid;
		i = (flag & (FNDELAY|FNONBLOCK)) ? 0 : SLPFLCK;
		if ((i = reclock(vp, lp, i, 0, lp->l_start)) != 0 ||
		    lp->l_type != F_UNLCK) {
			rw_exit(&tp->tn_contents);
			return (i ? i : EAGAIN);
		}

		lp->l_start = save_start;
	}
	VFSTOTM(vp->v_vfsp);

	error = tmpnode_trunc((struct tmount *)VFSTOTM(vp->v_vfsp),
	    tp, (u_long)lp->l_start, cred);
	rw_exit(&tp->tn_contents);
	return (error);
}

/* ARGSUSED */
static int
tmp_space(
	struct vnode *vp,
	int cmd,
	struct flock *bfp,
	int flag,
	offset_t offset,
	struct cred *cred)
{
	int error;
	extern int convoff();

	if (cmd != F_FREESP)
		return (EINVAL);
	if ((error = convoff(vp, bfp, 0, (off_t)offset)) == 0)
		error = tmp_freesp(vp, bfp, flag, cred);
	return (error);
}

static int
tmp_frlock(
	struct vnode *vp,
	int cmd,
	struct flock *bfp,
	int flag,
	offset_t offset,
	cred_t *cred)
{
	return (fs_frlock(vp, cmd, bfp, flag, offset, cred));
}

/* ARGSUSED */
static int
tmp_seek(struct vnode *vp, offset_t ooff, offset_t *noffp)
{
	TMP_PRINT(T_DEBUG, "tmp_seek: tp %x ooff %x %x newoff %x %x\n",
	    VTOTN(vp),
	    ((off_t *) &ooff)[0], ((off_t *) &ooff)[1],
	    ((off_t *) noffp)[0], ((off_t *) noffp[1]));
	return ((*noffp < 0 || *noffp > MAXOFF_T) ? EINVAL : 0);
}

static void
tmp_rwlock(struct vnode *vp, int write_lock)
{
	struct tmpnode *tp = VTOTN(vp);

	TMP_PRINT(T_DEBUG, "tmp_rwlock: tp:%x\n", tp, 0, 0, 0, 0);
	if (write_lock)
		rw_enter(&tp->tn_rwlock, RW_WRITER);
	else
		rw_enter(&tp->tn_rwlock, RW_READER);
}

/* ARGSUSED1 */
static void
tmp_rwunlock(struct vnode *vp, int write_lock)
{
	struct tmpnode *tp = VTOTN(vp);

	TMP_PRINT(T_DEBUG, "tmp_rwunlock: tp:%x\n", tp, 0, 0, 0, 0);
	rw_exit(&tp->tn_rwlock);
}
