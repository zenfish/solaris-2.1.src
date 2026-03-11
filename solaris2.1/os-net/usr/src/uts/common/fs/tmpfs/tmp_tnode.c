#ident	"@(#)tmp_tnode.c	1.17	92/10/01 SMI"
/*  tmp_tnode.c 1.20 90/05/10 SMI */

/*
 * Copyright (c) 1989, 1990, 1991 by Sun Microsystems, Inc.
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/t_lock.h>
#include <sys/systm.h>
#include <sys/time.h>
#include <sys/sysmacros.h>
#include <sys/proc.h>
#include <sys/disp.h>
#include <sys/user.h>
#include <sys/time.h>
#include <sys/vfs.h>
#include <sys/vnode.h>
#include <sys/stat.h>
#include <sys/mode.h>
#include <sys/errno.h>
#include <sys/kmem.h>
#include <vm/seg.h>
#include <vm/seg_map.h>
#include <vm/anon.h>
#include <vm/page.h>
#include <sys/fs/tmp.h>
#include <sys/fs/tmpnode.h>
#include <sys/debug.h>
#include <sys/cmn_err.h>
#include <sys/swap.h>

extern int tmp_anonmem;
extern int tmp_files;
extern int tmp_anonalloc;

extern char *tmp_memalloc();
extern void tmp_memfree();
extern void tmp_imapfree();
extern long tmp_imapalloc();
extern void tdirtrunc();

/*
 * Reserve swap space for the size of the file.
 * Called before growing a file (i.e. ftruncate, write)
 * Returns 0 on success.
 */
int
tmp_resv(
	register struct tmount *tm,
	register struct tmpnode *tp,
	register u_int delta,		/* size needed */
	register int pagecreate)	/* call anon_resv if set */
{
	u_int pages = btopr(delta);

	TMP_PRINT(T_DEBUG, "tmp_resv: tm %x tp %x delta %d pagecreate %d\n",
	    tm, tp, delta, pagecreate, 0);
	ASSERT(RW_WRITE_HELD(&tp->tn_contents));
	ASSERT(tp->tn_type == VREG);
	/*
	 * pagecreate is set only if we actually need to call anon_resv
	 * to reserve an additional page of anonymous memory.
	 * Since anon_resv always reserves a page at a time,
	 * it should only get called when we know we're growing the
	 * file into a new page or filling a hole.
	 *
	 * Deny if trying to reserve more than tmpfs can allocate
	 */
	if (pagecreate && ((tm->tm_anonmem + pages > tm->tm_anonmax) ||
	    (!anon_checkspace(ptob(pages + tmpfs_minfree))) ||
	    (anon_resv(delta) == 0))) {
		/* XXX remove for FCS? */
		if (tm->tm_anonmem + pages > tm->tm_anonmax)
			/*EMPTY*/
			TMP_PRINT(T_ALLOC,
			    "anonmem %x + pages %x > anonmax %x\n",
			    tm->tm_anonmem, pages, tm->tm_anonmax, 0, 0);
		if (!anon_checkspace(pages + tmpfs_minfree))
			/*EMPTY*/
			TMP_PRINT(T_ALLOC,
			    "not swap for pages %d + minfree %d\n",
			    pages, tmpfs_minfree, 0, 0, 0);
		return (1);
	}

	if (pagecreate)
		/*EMPTY*/
		TMP_PRINT(T_ALLOC, "tmp_resv: %d pages allocated\n",
		    pages, 0, 0, 0, 0);

	/*
	 * update statistics
	 */
	if (pagecreate) {
		mutex_enter(&tm->tm_contents);
		tm->tm_anonmem += pages;
		mutex_exit(&tm->tm_contents);

		mutex_enter(&tmpfs_mutex);
		tmp_anonmem += pages;
		mutex_exit(&tmpfs_mutex);

		/*
		 * Store the actual number of bytes we've reserved
		 * in the anon_map.  This is different from the file size
		 * since we always reserve in PAGESIZE increments.
		 */
		mutex_enter(&tp->tn_amap->serial_lock);
		tp->tn_amap->swresv += roundup(delta, PAGESIZE);
		mutex_exit(&tp->tn_amap->serial_lock);
		TRACE_5 (TR_FAC_VM, TR_ANON_TMPFS, "anon tmpfs:%u %u %u %u %u",
		    TNTOV(tp), tp->tn_amap, roundup(tp->tn_size, PAGESIZE),
		    roundup(delta, PAGESIZE), 1);
	}
	return (0);
}

/*
 * tmp_unresv - called when truncating a file
 * Only called if we're freeing at least pagesize bytes
 * because anon_unresv does a btopr(delta)
 */
static void
tmp_unresv(
	register struct tmount *tm,
	register struct tmpnode *tp,
	register u_int delta)
{
	TMP_PRINT((T_DEBUG | T_ALLOC), "tmp_unresv: tm %x tp %x delta %d\n",
	    tm, tp, delta, 0, 0);
	ASSERT(RW_WRITE_HELD(&tp->tn_contents));
	ASSERT(tp->tn_type == VREG);
	ASSERT(MUTEX_HELD(&tp->tn_amap->serial_lock));

	anon_unresv(delta);

	mutex_enter(&tm->tm_contents);
	tm->tm_anonmem -= btopr(delta);
	mutex_exit(&tm->tm_contents);

	mutex_enter(&tmpfs_mutex);
	tmp_anonmem -= btopr(delta);
	mutex_exit(&tmpfs_mutex);

	tp->tn_amap->swresv -= roundup(delta, PAGESIZE);
	TRACE_5 (TR_FAC_VM, TR_ANON_TMPFS, "anon tmpfs:%u %u %u %u %u",
	    TNTOV(tp), tp->tn_amap, roundup(tp->tn_size - delta, PAGESIZE),
	    roundup(delta, PAGESIZE), 0);
}

/*
 * Called when referencing a tmpnode
 */
void
tmpnode_hold(struct tmpnode *tp)
{
	struct vnode *vp = TNTOV(tp);
	struct tmount *tm = VTOTM(TNTOV(tp));

	TMP_PRINT((T_DEBUG | T_ALLOC), "tmpnode_hold: tp %x\n", tp, 0, 0, 0, 0);

	VN_HOLD(vp);
	/*
	 * If tmpnode wasn't referenced, we mark it as such here and
	 * record the fact in the tmount structure for this file system
	 */
	mutex_enter(&tp->tn_tlock);
	if ((tp->tn_flags & TREF) == 0) {
		tp->tn_flags |= TREF;
		INCR_COUNT(&tm->tm_filerefcnt, &tm->tm_contents);
	}
	mutex_exit(&tp->tn_tlock);
}

void
tmpnode_rele(struct tmpnode *tp)
{
	struct vnode *vp = TNTOV(tp);

	/*
	 * tm_filerefcnt is decremented in tmpnode_inactive
	 */

	TMP_PRINT((T_DEBUG | T_ALLOC),
	    "tmpnode_rele: tp %x nlink %d count %d\n",
	    tp, tp->tn_nlink, vp->v_count, 0, 0);

	/*
	 * This thread shouldn't be holding the contents lock
	 * on this tmpnode because inactive could be called
	 * via vn_rele
	 */
	VN_RELE(vp);
}

/*
 * TMAP_ALLOC is the number of bytes to grow the size of an anon array
 * when needed.  The anon array is bigger than needed so we don't need
 * to allocate a new one every time we grow the file.
 */
#define	TMAP_ALLOC (128 * 1024)

/*
 * Grow the anon pointer array to cover 'offset' bytes plus slack.
 * The anon_map is always locked before allocating a new anon array
 * and copying the old anon array contents into it.  This is necessary
 * to prevent the `seg_vn' fault handling routine from using the old
 * anon array as a result of a fault on a memory mapped tmpfs file.
 */
void
tmpnode_growmap(struct tmpnode *tp, u_int offset)
{
	register int i, end, oldsize, newsize;
	register struct anon **newapp, **oldapp;

	ASSERT(RW_WRITE_HELD(&tp->tn_contents));

	/*
	 * Calculate new length, rounding up in TMAP_ALLOC clicks
	 * to avoid reallocating the anon array each time the file grows.
	 */
	newsize = ((offset + TMAP_ALLOC) / TMAP_ALLOC) * TMAP_ALLOC;

	/*
	 * Get the amap lock to do some checking and possible allocation.
	 */
	ASSERT(tp->tn_type == VREG);
	mutex_enter(&tp->tn_amap->serial_lock);
	oldsize = tp->tn_amap->size;
	TMP_PRINT(T_DEBUG, "tmpnode_growmap: tp %x oldsize %x newsize %x\n",
	    tp, oldsize, newsize, 0, 0);

	/*
	 * If we still have space in the anonmap, just return.
	 */
	if (newsize <= oldsize) {
		mutex_exit(&tp->tn_amap->serial_lock);
		return;
	}
	newapp = (struct anon **)
	    kmem_zalloc(btopr(newsize) * sizeof (struct anon *), KM_SLEEP);
	TMP_PRINT(T_ALLOC,
	    "tmpnode_growmap allocate new anonarray %x size %d\n",
	    newapp, btopr(newsize) * sizeof (struct anon *), 0, 0, 0);

	oldapp = tp->tn_amap->anon;

	/*
	 * Copy old array (if it exists).
	 *
	 * We need the serial lock to make sure nobody allocates
	 * any anon slots for this array while we're copying.
	 */
	mutex_enter(&tp->tn_amap->lock);
	tp->tn_amap->anon = newapp;
	tp->tn_amap->size = newsize;
	if (oldapp != NULL) {
		end = btopr(oldsize);
		for (i = 0; i < end;  i++)
			newapp[i] = oldapp[i];
		TMP_PRINT(T_ALLOC,
		    "tmpnode_growmap: freeing old anonarray %x size %d\n",
		    oldapp, btopr(oldsize) * sizeof (struct anon *), 0, 0, 0);
		kmem_free((char *)oldapp, end * sizeof (struct anon *));
	}
	mutex_exit(&tp->tn_amap->lock);
	mutex_exit(&tp->tn_amap->serial_lock);
}

/*
 * Allocate a tmpnode and add it to file list under mount point.
 *
 * Returns initialized locked and held tmpnode on success.
 */

struct tmpnode *
tmpnode_alloc(struct tmount *tm, struct vattr *vap, struct cred *cred)
{
	struct tmpnode *t;
	extern struct vnodeops tmp_vnodeops;
	struct vnode *vp;

	TMP_PRINT(T_DEBUG, "tmpnode_alloc: tm %x type %d\n",
	    tm, vap->va_type, 0, 0, 0);
	ASSERT(vap != NULL);
	ASSERT(cred != NULL);

	/*
	 * No tm locks should be held by this thread.
	 */
	t = (struct tmpnode *)tmp_memalloc(tm, sizeof (struct tmpnode));
	if (t == NULL)
		return (NULL);
	rw_init(&t->tn_contents, "tmpnode contents rwlock",
	    RW_DEFAULT, DEFAULT_WT);
	rw_init(&t->tn_rwlock, "tmpnode rwlock", RW_DEFAULT, DEFAULT_WT);
	mutex_init(&t->tn_tlock, "tmpnode modtime lock",
	    MUTEX_DEFAULT, DEFAULT_WT);
	t->tn_mode = MAKEIMODE(vap->va_type, vap->va_mode);
	t->tn_mask = 0;
	t->tn_type = vap->va_type;
	t->tn_nodeid = tmp_imapalloc(tm);
	t->tn_nlink = 0;
	t->tn_size = 0;
	t->tn_uid = cred->cr_uid;
	t->tn_gid = cred->cr_gid;

	t->tn_fsid = tm->tm_dev;
	t->tn_rdev = vap->va_rdev;
	t->tn_blksize = PAGESIZE;
	t->tn_nblocks = 0;
	t->tn_flags = TACC | TUPD | TCHG;
	t->tn_dir = NULL;

	vp = TNTOV(t);
	mutex_init(&vp->v_lock, "tmpfs v_lock", MUTEX_DEFAULT, DEFAULT_WT);
	vp->v_flag = 0;
	vp->v_count = 0;	/* incremented in tmpnode_hold */
	vp->v_vfsmountedhere = 0;
	vp->v_op = &tmp_vnodeops;
	vp->v_vfsp = tm->tm_vfsp;
	vp->v_stream = (struct stdata *)NULL;
	vp->v_pages = (struct page *)NULL;
	vp->v_type = vap->va_type;
	vp->v_rdev = vap->va_rdev;
	vp->v_data = (caddr_t)t;
	vp->v_filocks = (struct filock *)0;

	/*
	 * Only need anon map for regular files
	 */
	if (t->tn_type == VREG) {
		t->tn_amap = (struct anon_map *)
		    tmp_memalloc(tm, sizeof (struct anon_map));
		if (t->tn_amap == NULL) {
			tmp_memfree(tm, (char *)t, sizeof (struct tmpnode));
			return (NULL);
		}
		TMP_PRINT(T_ALLOC, "tmpnode_alloc: allocated anonmap %x\n",
		    t->tn_amap, 0, 0, 0, 0);
		mutex_init(&t->tn_amap->lock, "tmpfs anon_map lock",
		    MUTEX_DEFAULT, DEFAULT_WT);
		mutex_init(&t->tn_amap->serial_lock,
		    "tmpfs anon_map serial lock", MUTEX_DEFAULT, DEFAULT_WT);
		t->tn_amap->refcnt = 1;	/* kept while linked OR mapped */
		t->tn_amap->size = 0;
		t->tn_amap->swresv = 0;
		t->tn_amap->anon = (struct anon **)NULL;
	}

	mutex_enter(&tm->tm_contents);
	/*
	 * Increment the pseudo generation number for this tmpnode.
	 * Since tmpnodes are allocated and freed, there really is no
	 * particular generation number for a new tmpnode.  Just fake it
	 * by using a counter in each file system.
	 */
	t->tn_gen = tm->tm_gen++;

	switch (t->tn_type) {
	case VDIR:
		tm->tm_directories++;
		break;
	case VREG:
	case VBLK:
	case VCHR:
	case VLNK:
	case VFIFO:
	case VXNAM:
		tm->tm_files++;
		break;
	default:
		cmn_err(CE_PANIC, "tmpnode_alloc: unknown file type 0x%x\n",
		    (int)t);
		/*NOTREACHED*/
		break;
	}

	/*
	 * This assertion verifies that there is no way someone could
	 * unmount this filesystem while we are allocating a new file
	 */
	if (tm->tm_rootnode != NULL)
		ASSERT(tm->tm_filerefcnt >= 1);

	/*
	 * Add new tmpnode to end of linked list of tmpnodes for this tmpfs
	 * Root directory is handled specially in tmp_mount.
	 */
	if (tm->tm_rootnode != (struct tmpnode *)NULL) {
		t->tn_forw = NULL;
		t->tn_back = tm->tm_rootnode->tn_back;
		t->tn_back->tn_forw = tm->tm_rootnode->tn_back = t;
	}
	mutex_exit(&tm->tm_contents);

	INCR_COUNT(&tmp_files, &tmpfs_mutex);

	TMP_PRINT(T_ALLOC, "tmpnode_alloc: returning tp %x\n", t, 0, 0, 0, 0);
	/*
	 * Return it locked, held and referenced.
	 */
	tmpnode_hold(t);
	rw_enter(&t->tn_contents, RW_WRITER);
	return (t);
}

/*
 * tmpnode_rmanon - remove dummy anon slots from the page after oldsize to
 * the page including newsize.
 * oldsize and newsize are sizes (not offsets) in bytes.
 * if oldsize >= newsize there are no slots to remove.
 */
void
tmpnode_rmanon(
	struct tmpnode *tp,
	u_long oldsize,
	u_long newsize)
{
	int i;
	int begin, end;
	struct anon *ap, **app;

	if (!(tp->tn_flags & TMAP))
		return;

	begin = btopr(oldsize);
	end = btopr(newsize);
	/* Optimization: check if anything to do without acquiring locks */
	if (begin >= end)
		return;

	mutex_enter(&tp->tn_amap->serial_lock);
	mutex_enter(&tp->tn_amap->lock);
	ASSERT(oldsize <= tp->tn_amap->size && newsize <= tp->tn_amap->size);
	app = &(tp->tn_amap->anon[begin]);

	for (i = begin; i < end; i++, app++) {
		/* A non-NULL slot with vp matching the tmpnode is a dummy */
		if (((ap = *app) != NULL) && (ap->an_vp == TNTOV(tp))) {
			anlock_enter(ap);
			ASSERT(ap->an_off == ptob(i));
			if (--(ap->an_refcnt) == 0) {
				anlock_exit(ap);
				anlock_destroy(ap);
				kmem_free((char *) ap, sizeof (struct anon));
			} else {
				ap->an_vp = NULL;
				anlock_exit(ap);
			}
			*app = NULL;
		}
	}
	mutex_exit(&tp->tn_amap->lock);
	mutex_exit(&tp->tn_amap->serial_lock);
}

/*
 * tmpnode_trunc - set length of tmpnode and deal with resources
 */
int
tmpnode_trunc(
	struct tmount *tm,
	struct tmpnode *tp,
	u_long newsize,
	struct cred *cred)
{
	register u_int oldsize = tp->tn_size;
	register u_int delta;
	register struct anon_map *amp = NULL;
	struct anon *ap;
	struct vnode *vp = TNTOV(tp);
	int i, begin, end;
	extern void page_unlock();
	extern int kzero();

	TMP_PRINT((T_DEBUG | T_ALLOC),
	    "tmpnode_trunc: tp %x oldsz %d newsz %d type %d\n",
	    tp, oldsize, newsize, tp->tn_type, 0);
	ASSERT(RW_WRITE_HELD(&tp->tn_contents));

	if (newsize == oldsize) {
		/* Required by POSIX */
		mutex_enter(&tp->tn_tlock);
		tp->tn_flags |= (TUPD | TCHG);
		mutex_exit(&tp->tn_tlock);
		tmp_timestamp(tp, tp->tn_flags);
		return (0);
	}
	switch (tp->tn_type) {
	case VREG:
		amp = tp->tn_amap;
		mutex_enter(&amp->serial_lock);
		/*
		 * Growing the file
		 *
		 * Growing a tmpfs file even though someone might have
		 * a mapping to it is allowed.
		 */
		if (newsize > oldsize) {
			mutex_exit(&amp->serial_lock);
			delta = roundup(newsize, PAGESIZE) -
					roundup(oldsize, PAGESIZE);
			/*
			 * Grow the size of the anonmap in case
			 * someone maps the file.  Count the space we're
			 * growing the file here because we can't detect
			 * the actual allocation through a page fault.
			 * rwtmp or segvn_fault will fill in the holes
			 * in anonmap as needed.
			 * XXX Unfortunately, when the holes are filled in
			 * via segvn_fault, ani_free is decremented changing
			 * the percentage of anonymous memory tmpfs has
			 * actually allocated without alerting tmpfs.
			 */

			TMP_PRINT(T_ALLOC, "ttrunc: growing %d bytes\n",
			    newsize - oldsize, 0, 0, 0, 0);
			/*
			 * tmp_resv calls anon_resv only if we're extending
			 * the file into a new page
			 */
			if (tmp_resv(tm, tp, delta,
			    (btopr(newsize) != btopr(oldsize))))
				return (ENOSPC);
			tmpnode_growmap(tp, (u_int)newsize);

			/* Remove any fake anon slots in area grown into */
			tmpnode_rmanon(tp, oldsize, newsize);
			break;
		}
		/*
		 * XXX - We need to fail here if someone has a mapping to
		 * this tmpnode.  This is because there is no way to alert
		 * the segment layer that the file has shrunk wreaking
		 * havoc if one were to decide to access the anonmap
		 * past its current size after it was shrunk.
		 * XXX substitute dummy anon slots if already referenced
		 */
		if (amp->refcnt > 1) {
			mutex_exit(&amp->serial_lock);
			return (EBUSY);
		}

		begin = btopr(newsize);
		end = btopr(amp->size);

		/*
		 * Check for and delete dummy anon slots allocated
		 * to detect mmap access beyond EOF.
		 */
		if (tp->tn_flags & TMAP) {
			for (i = end - 1; i >= begin; --i) {
				/*
				 * If the vnode in the anon slots matches
				 * this tmpnode (impossible unless tmpfs
				 * had actually allocated it), remove it here
				 * if no one is sharing it. If someone is
				 * sharing it we just decrement our count
				 * and let them free it up, but we NULL
				 * out its vnode so they won't try to get
				 * to the file from now on.
				 */
				ap = amp->anon[i];
				if (ap != NULL && ap->an_vp == vp) {
					anlock_enter(ap);
					if (--ap->an_refcnt > 0) {
						ap->an_vp = NULL;
						anlock_exit(ap);
					} else {
						ASSERT(ap->an_off == ptob(i));
						anlock_exit(ap);
						anlock_destroy(ap);
						kmem_free((char *)amp->anon[i],
						    sizeof (struct anon));
					}
					amp->anon[i] = NULL;
				}
			}
		}

		if (newsize == 0 && amp->refcnt == 1) {
			/*
			 * Delete entire anonmap for tmpnode.
			 */
			TMP_PRINT(T_ALLOC, "ttrunc: shrinking %d bytes to 0\n",
			    oldsize, 0, 0, 0, 0);
			/*
			 * It's not currently possible to accurately keep
			 * track of how much is allocated to a tmpfs file
			 * because if the file has holes or unallocated
			 * anon slots, a mapping to the file can actually
			 * allocate anon pages without tmpfs' knowledge.
			 * XXX we don't take into account the exact number of
			 * anon slots allocated. Just assume that we've
			 * allocated everything that was reserved by tmpfs.
			 */
			mutex_enter(&tmpfs_mutex);
			/*
			 * XXX tmp_anonalloc can shrink to < 0
			 */
			tmp_anonalloc -= btopr(oldsize);
			mutex_exit(&tmpfs_mutex);

			mutex_enter(&amp->lock);
			anon_free(amp->anon, oldsize);
			TMP_PRINT(T_ALLOC,
			    "tmpnode_trunc: freeing old anonarray %x size %d\n",
			    amp->anon,
			    btopr(amp->size) * sizeof (struct anon *), 0, 0, 0);
			kmem_free((char *)amp->anon,
			    btopr(amp->size) * sizeof (struct anon *));

			/*
			 * XXX Panic?
			 */
			if (amp->swresv != roundup(oldsize, PAGESIZE))
				cmn_err(CE_WARN,
				    "tmpnode_trunc:swresv %d<oldsize %d 0x%x\n",
				    amp->swresv, oldsize, (int)tp);
			tmp_unresv(tm, tp, amp->swresv);
			if (amp->swresv != 0)
				/*
				 * potential swap leak here
				 * XXX Panic?
				 */
				cmn_err(CE_WARN,
"tmpnode_trunc: anon_map reservation size %d != 0\n",
				    amp->size);
			amp->size = 0;
			amp->anon = NULL;
			tp->tn_nblocks = 0;
			mutex_exit(&amp->lock);
			mutex_exit(&amp->serial_lock);
			break;
		}
		/*
		 * Free anon pages if shrinking file over page boundary.
		 */
		if (btopr(newsize) != btopr(oldsize)) {
			delta = roundup(oldsize, PAGESIZE) -
				roundup(newsize, PAGESIZE);
			TMP_PRINT(T_ALLOC, "ttrunc: shrinking %d bytes",
			    delta, 0, 0, 0, 0);
			tp->tn_nblocks -= btopr(delta);
			anon_free(&amp->anon[btopr(newsize)], (u_int)delta);
			tmp_unresv(tm, tp, delta);
			mutex_enter(&tmpfs_mutex);
			tmp_anonalloc -= btopr(delta);
			mutex_exit(&tmpfs_mutex);
		}
		/*
		 * Zero new size of file to page boundary.
		 */
		if (amp->anon[btop(newsize)] != NULL) {
			struct anon *ap = amp->anon[btop(newsize)];
			struct vnode *swapvp;
			u_int swapoff;
			register struct page *pp;
			u_int offset = newsize & PAGEOFFSET;

			anlock_enter(ap);
			swap_xlate(ap, &swapvp, &swapoff);
			pp = page_lookup(swapvp, swapoff, SE_EXCL);

			if (pp == NULL) {
				char *base;

				/*
				 * we have to call getpage here to bring the
				 * page into the system
				 */
				base = segmap_getmap(segkmap, swapvp,
				    swapoff & MAXBMASK);
				(void) kzero(base + (swapoff & MAXBOFFSET) +
				    offset, PAGESIZE - offset);
				(void) segmap_release(segkmap, base, 0);
			} else {
				pagezero(pp, offset, PAGESIZE - offset);
				page_unlock(pp);
			}
			anlock_exit(ap);
		}
		mutex_exit(&amp->serial_lock);
		break;
	case VLNK:
		/*
		 * Don't do anything here
		 * tmpnode_free frees the memory
		 */
		if (newsize != 0)
			return (EINVAL);
		return (0);
	case VDIR:
		/*
		 * Remove all the directory entries under this directory.
		 */
		if (newsize != 0)
			return (EINVAL);
		tdirtrunc(tm, tp, cred);
		ASSERT(tp->tn_nlink == 0);
		break;
	default:
		return (0);
	}
	tmp_modified(tp);
	tp->tn_size = newsize;
	return (0);
}

/*
 * Free tmpnode and all its associated anonymous memory (if any).
 *
 * This thread can't come in holding tm_contents mutex.
 */
void
tmpnode_free(struct tmount *tm, struct tmpnode *tp, struct cred *cred)
{
	struct vnode *vp = TNTOV(tp);

	TMP_PRINT((T_DEBUG | T_ALLOC),
	    "tmpnode_free: tp %x nlink %d vcount %d type %d\n",
	    tp, tp->tn_nlink, vp->v_count, tp->tn_type, 0);
	ASSERT(RW_WRITE_HELD(&tp->tn_contents));
	ASSERT(tp->tn_nlink == 0);

#ifdef TMPFSDEBUG
	/*
	 * We shouldn't be able to find a directory entry pointing to
	 * this tmpnode
	 */
	if (tmpcheck && tmp_findentry(tm, tp)) {
		printf("tmpnode_free: found direntry for tp %x\n", tp);
		ASSERT(!tmp_findentry(tm, tp));
	}
#endif TMPFSDEBUG

	ASSERT(vp->v_count == 0);
	switch (tp->tn_type) {
	case VDIR:
		/* directory should already have been truncated */
		ASSERT(tp->tn_dir == NULL);
		DECR_COUNT(&tm->tm_directories, &tm->tm_contents);
		break;
	case VLNK:
		TMP_PRINT(T_ALLOC, "tmpnode_free: freeing symlink\n",
		    0, 0, 0, 0, 0);
		if (tp->tn_size)
			tmp_memfree(tm, (char *)tp->tn_symlink,
			    (u_int)tp->tn_size + 1);
		tp->tn_size = 0;
		DECR_COUNT(&tm->tm_files, &tm->tm_contents);
		break;
	case VREG:
		/*
		 * If we have the only refcnt on the anonmap, then just
		 * blow it away. If someone else has one as well, there
		 * are still mappings to the file so just release our
		 * refcnt, decrement our notion of how much anonymous
		 * memory we're using, and rely on segvn_free() to destroy
		 * the anonmap when the last refcnt is released.
		 * XXX note that in the latter case someone can hang on to a
		 * mapping to a tmpfs file after the filesystem has been
		 * unmounted!
		 */
		mutex_enter(&tp->tn_amap->lock);
		if (tp->tn_amap->refcnt == 1) {
			int error;

			mutex_exit(&tp->tn_amap->lock);
			if (error = tmpnode_trunc(tm, tp, (u_long)0, cred))
				cmn_err(CE_PANIC,
"tmpnode_free: error %d trunc file %x type %d\n",
				    error, (int)tp, tp->tn_type);
			ASSERT(tp->tn_size == 0);
			ASSERT(tp->tn_nblocks == 0);
			mutex_destroy(&tp->tn_amap->lock);
			mutex_destroy(&tp->tn_amap->serial_lock);
			tmp_memfree(tm, (char *)tp->tn_amap,
				sizeof (struct anon_map));
			TMP_PRINT(T_ALLOC, "tmpnode_free: freeing anonmap\n",
				0, 0, 0, 0, 0);
		} else {
			u_int delta = btopr(tp->tn_amap->swresv);

			tp->tn_amap->refcnt--;
			mutex_exit(&tp->tn_amap->lock);

			mutex_enter(&tm->tm_contents);
			tm->tm_anonmem -= delta;
			tm->tm_kmemspace -= sizeof (struct anon_map);
			mutex_exit(&tm->tm_contents);
			mutex_enter(&tmpfs_mutex);
			tmp_anonmem -= delta;
			mutex_exit(&tmpfs_mutex);
			tmpnode_rmanon(tp, 0, tp->tn_amap->size);
		}
		/*FALLTHROUGH*/
	case VFIFO:
	case VBLK:
	case VCHR:
	case VXNAM:
		DECR_COUNT(&tm->tm_files, &tm->tm_contents);
		break;
	default:
		cmn_err(CE_PANIC, "tmpnode_free: unknown file type 0x%x\n",
		    (int)tp);
		/*NOTREACHED*/
		break;
	}

	DECR_COUNT(&tmp_files, &tmpfs_mutex);

	/*
	 * adjust links in file list hanging off tmpfs mount
	 */
	ASSERT(tp->tn_back);
	mutex_enter(&tm->tm_contents);
	if (tp->tn_forw == NULL) {
		/*
		 * We must be removing last node of list
		 */
		ASSERT(tp->tn_back != NULL);
		tm->tm_rootnode->tn_back = tp->tn_back;
	} else
		tp->tn_forw->tn_back = tp->tn_back;
	tp->tn_back->tn_forw = tp->tn_forw;

	if (tm->tm_rootnode == tp) {
		/*
		 * This is the only tmpnode in the list (i.e. the rootnode)
		 * This can only happen if we're umounting this tmpfs
		 */
		tm->tm_rootnode = NULL;
	}
	mutex_exit(&tm->tm_contents);

#ifdef TMPFSDEBUG
	/*
	 * Since we've taken tp off the tmount file list,
	 * we shouldn't be able to find it.
	 */
	if (tmpcheck && tmp_findnode(tm, tp)) {
		printf("tmpnode_free: tmpnode %x still on list\n", tp);
		ASSERT(!tmp_findnode(tm, tp));
	}
#endif TMPFSDEBUG

	tmp_imapfree(tm, tp->tn_nodeid);

	rw_exit(&tp->tn_contents);

	/*
	 * Destroy all the locks associated with this tmpnode
	 */
	rw_destroy(&tp->tn_contents);
	rw_destroy(&tp->tn_rwlock);
	mutex_destroy(&tp->tn_tlock);
	mutex_destroy(&vp->v_lock);
	TMP_PRINT(T_ALLOC, "tmpnode_free: freeing tmpnode\n", 0, 0, 0, 0, 0);
	tmp_memfree(tm, (char *)tp, sizeof (struct tmpnode));
}
