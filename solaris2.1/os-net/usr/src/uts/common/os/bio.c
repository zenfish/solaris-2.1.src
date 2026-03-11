/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)bio.c	1.37	92/09/23 SMI"	/* SVr4.0 1.29	*/

#include "sys/types.h"
#include "sys/t_lock.h"
#include "sys/sysmacros.h"
#include "sys/param.h"
#include "sys/conf.h"
#include "sys/proc.h"
#include "sys/disp.h"
#include "sys/systm.h"
#include "sys/cpuvar.h"
#include "sys/errno.h"
#include "sys/signal.h"
#include "sys/debug.h"
#include "sys/user.h"
#include "sys/buf.h"
#include "sys/open.h"
#include "sys/iobuf.h"
#include "sys/var.h"
#include "sys/vfs.h"
#include "sys/cred.h"
#include "sys/vnode.h"
#include "sys/cmn_err.h"
#include "sys/kmem.h"
#include "vm/page.h"
#include <sys/vtrace.h>

static int iocomplt = 0;

static struct buf *bhdrlist;	/* buf header free list */
int nbuf;			/* number of buffer headers allocated */
static int buf_misses;		/* Number of times we waited for wrong buf */

/* locks */
static kmutex_t	bhdr_lock;	/* protects buffer hdr free list */
kmutex_t	blist_lock;	/* protects b_list */
krwlock_t 	buf_cache_lock; /* protects buffer cache hash lists */
kmutex_t	bfree_lock;	/* protects buffer free list */

kcondvar_t bfreelist_cv;

/*
 * The following several routines allocate and free
 * buffers with various side effects.  In general the
 * arguments to an allocate routine are a device and
 * a block number, and the value is a pointer to
 * to the buffer header; the buffer is locked with a binary semaphore
 * so that no one else can touch it.  If the block was
 * already in core, no I/O need be done; if it is
 * already locked, the process waits until it becomes free.
 * The following routines allocate a buffer:
 *	getblk
 *	bread
 *	breada
 * Eventually the buffer must be released, possibly with the
 * side effect of writing it out, by using one of
 *	bwrite
 *	bdwrite
 *	bawrite
 *	brelse
 *
 * The B_WANTED/B_BUSY bits are not used by these routines for synchronization.
 * Instead, a binary semaphore, b_sem is used to gain exclusive access to
 * a buffer and a binary semaphore, b_io is used for I/O synchronization.
 * B_DONE is still used to denote a buffer with I/O complete on it.
 */

/*
 * Read in (if necessary) the block and return a buffer pointer.
 */
struct buf *
bread(dev, blkno, bsize)
	register dev_t dev;
	daddr_t blkno;
	long bsize;
{
	register struct buf *bp;
	proc_t *p = ttoproc(curthread);
	klwp_t *lwp = ttolwp(curthread);

	CPU_STAT_ADD_K(CPU, cpu_sysinfo.lread, 1);
	bp = getblk(dev, blkno, bsize);
	if (bp->b_flags & B_DONE)
		return (bp);
	bp->b_flags |= B_READ;
	bp->b_bcount = bsize;
	bdev_strategy(bp);
	if (lwp != NULL)
		lwp->lwp_ru.inblock++;
	CPU_STAT_ADD_K(CPU, cpu_sysinfo.bread, 1);
	(void) biowait(bp);
	return (bp);
}

/*
 * Read in the block, like bread, but also start I/O on the
 * read-ahead block (which is not allocated to the caller).
 */
struct buf *
breada(dev, blkno, rablkno, bsize)
	register dev_t dev;
	daddr_t blkno, rablkno;
	long bsize;
{
	register struct buf *bp, *rabp;
	register int count;
	proc_t *p = ttoproc(curthread);
	klwp_t *lwp = ttolwp(curthread);

	bp = NULL;
	if (!incore(dev, blkno, bsize)) {
		CPU_STAT_ADD_K(CPU, cpu_sysinfo.lread, 1);
		bp = getblk(dev, blkno, bsize);
		if ((bp->b_flags & B_DONE) == 0) {
			bp->b_flags |= B_READ;
			bp->b_bcount = bsize;
			bdev_strategy(bp);
			if (lwp != NULL)
				lwp->lwp_ru.inblock++;
			CPU_STAT_ADD_K(CPU, cpu_sysinfo.bread, 1);
		}
	}
	if (rablkno && bfreelist.b_bcount > 1 && !incore(dev, rablkno, bsize)) {
		rabp = getblk(dev, rablkno, bsize);
		if (rabp->b_flags & B_DONE)
			brelse(rabp);
		else {
			rabp->b_flags |= B_READ|B_ASYNC;
			rabp->b_bcount = bsize;
			bdev_strategy(rabp);
			if (lwp != NULL)
				lwp->lwp_ru.inblock++;
			CPU_STAT_ADD_K(CPU, cpu_sysinfo.bread, 1);
		}
	}
	if (bp == NULL)
		return (bread(dev, blkno, bsize));
	(void) biowait(bp);
	return (bp);
}

/*
 * Write the buffer, waiting for completion.
 * Then release the buffer.
 */
void
bwrite(bp)
	register struct buf *bp;
{
	register flag;
	proc_t *p = ttoproc(curthread);
	klwp_t *lwp = ttolwp(curthread);
	struct cpu *cpup;

	ASSERT(SEMA_HELD(&bp->b_sem));
	flag = bp->b_flags;
	bp->b_flags &= ~(B_READ | B_DONE | B_ERROR | B_DELWRI);
	if (lwp != NULL)
		lwp->lwp_ru.oublock++;
	CPU_STAT_ENTER_K(CPU);
	cpup = CPU;	/* in case we changed before disabling preemption */
	CPU_STAT_ADDQ(cpup, cpu_sysinfo.lwrite, 1);
	CPU_STAT_ADDQ(cpup, cpu_sysinfo.bwrite, 1);
	CPU_STAT_EXIT_K(cpup);
	bdev_strategy(bp);
#ifdef LOCKNEST
	/* Assume all synchronous writes for locknest */
	biowait(bp);
	brelse(bp);
#else
	if ((flag & B_ASYNC) == 0) {
		(void) biowait(bp);
		brelse(bp);
	}
#endif
}

/*
 * Write the buffer, waiting for completion.
 * But don't release the buffer afterwards.
 */
void
bwrite2(bp)
	register struct buf *bp;
{
	register flag;
	proc_t *p = ttoproc(curthread);
	klwp_t *lwp = ttolwp(curthread);
	struct cpu *cpup;

	ASSERT(SEMA_HELD(&bp->b_sem));
	flag = bp->b_flags;
	bp->b_flags &= ~(B_READ | B_DONE | B_ERROR | B_DELWRI);
	if (lwp != NULL)
		lwp->lwp_ru.oublock++;
	CPU_STAT_ENTER_K(CPU);
	cpup = CPU;		/* get CPU pointer AFTER disabling preemption */
	CPU_STAT_ADDQ(cpup, cpu_sysinfo.lwrite, 1);
	CPU_STAT_ADDQ(cpup, cpu_sysinfo.bwrite, 1);
	CPU_STAT_EXIT_K(cpup);
	bdev_strategy(bp);
	(void) biowait(bp);
}

/*
 * Release the buffer, marking it so that if it is grabbed
 * for another purpose it will be written out before being
 * given up (e.g. when writing a partial block where it is
 * assumed that another write for the same block will soon follow).
 * Also save the time that the block is first marked as delayed
 * so that it will be written in a reasonable time.
 */
void
bdwrite(bp)
	register struct buf *bp;
{
	ASSERT(SEMA_HELD(&bp->b_sem));
	CPU_STAT_ADD_K(CPU, cpu_sysinfo.lwrite, 1);
	if ((bp->b_flags & B_DELWRI) == 0)
		bp->b_start = lbolt;
	bp->b_flags |= B_DELWRI | B_DONE;
	bp->b_resid = 0;
	brelse(bp);
}

/*
 * Release the buffer, start I/O on it, but don't wait for completion.
 */
void
bawrite(bp)
	register struct buf *bp;
{
	ASSERT(SEMA_HELD(&bp->b_sem));

	/* Use bfreelist.b_bcount as a hueristic */
	if (bfreelist.b_bcount > 4)
		bp->b_flags |= B_ASYNC;
	bwrite(bp);
}

/*
 * Release the buffer, with no I/O implied.
 */
void
brelse(bp)
	register struct buf *bp;
{
	register struct buf **backp;

	ASSERT(SEMA_HELD(&bp->b_sem));
	if (bp->b_flags & B_ERROR) {
		bp->b_flags |= B_STALE|B_AGE;
		bp->b_flags &= ~(B_ERROR|B_DELWRI);
		bp->b_error = 0;
		bp->b_oerror = 0;
	}
	mutex_enter(&bfree_lock);
	if (bp->b_flags & B_AGE) {
		backp = &bfreelist.av_forw;
		(*backp)->av_back = bp;
		bp->av_forw = *backp;
		*backp = bp;
		bp->av_back = &bfreelist;
	} else {
		backp = &bfreelist.av_back;
		(*backp)->av_forw = bp;
		bp->av_back = *backp;
		*backp = bp;
		bp->av_forw = &bfreelist;
	}
	if (bfreelist.b_flags & B_WANTED) {
		bfreelist.b_flags &= ~B_WANTED;
		cv_broadcast(&bfreelist_cv);
	}
	bfreelist.b_bcount++;

	bp->b_flags &= ~(B_WANTED|B_BUSY|B_ASYNC);
	bp->b_reltime = (unsigned long)lbolt;
	/*
	 * Don't let anyone get the buffer off the freelist before we
	 * release our hold on it.
	 */
	sema_v(&bp->b_sem);
	mutex_exit(&bfree_lock);
}

/*
 * See if the block is associated with some buffer
 * (mainly to avoid getting hung up on a wait in breada).
 */
int
incore(dev, blkno, bsize)
	register dev_t dev;
	register daddr_t blkno;
	register long bsize;
{
	register struct buf *bp;
	register struct buf *dp;

	dp = bhash(dev, blkno);
	rw_enter(&buf_cache_lock, RW_READER);
	for (bp = dp->b_forw; bp != dp; bp = bp->b_forw) {
		if (bp->b_blkno == blkno && bp->b_edev == dev) {
			if (!sema_tryp(&bp->b_sem)) {
				/* bp is locked. Assume it's in core */
				rw_exit(&buf_cache_lock);
				return (1);
			}
			if ((bp->b_flags & B_STALE) == 0) {
				sema_v(&bp->b_sem);
				rw_exit(&buf_cache_lock);
				return (1);
			}
			sema_v(&bp->b_sem);
		}
	}
	rw_exit(&buf_cache_lock);
	return (0);
}


/*
 * getfreeblk() is called from getblk() or ngeteblk()
 * It runs down the free buffer list to free up
 * buffers when total number of buffer hdrs or total memory used
 * by buffers exceeds thresholds. If there is a buffer which matches
 * the request size, reuse that buffer. Otherwise, free buffers
 * and re-allocate a new buffer.
 *
 * Returns a locked buf.
 */
static struct buf *
getfreeblk(bsize)
	long bsize;
{
	register struct buf *bp, *savebp = NULL;

top:
	/* We may have to remove some buffers from the hash table */
	rw_enter(&buf_cache_lock, RW_WRITER);

	mutex_enter(&bhdr_lock);
	mutex_enter(&bfree_lock);
	bp = bfreelist.av_forw;
	/*
	 * If there is something on freelist and any of:
	 *	a) not enough memory available for request
	 *	b) not enough buffer headers available
	 *	c) AGED buffers have worked their way up
	 * Then start cleaning up old buffers that aren't wanted.
	 */
	while (bp != &bfreelist) {

		ASSERT(bp != NULL);
		if (!sema_tryp(&bp->b_sem)) {
			/*
			 * Somebody is waiting to use this bp (and haven't
			 * been scheduled so bp is still on freelist).
			 * Try the next bp on the freelist.
			 */
			bp = bp->av_forw;
			continue;
		}

		if ((bp->b_flags & B_AGE) == 0 &&
		    bfreelist.b_bufsize >= bsize && bhdrlist != NULL) {
			/* It's o.k. to allocate another bp */
			sema_v(&bp->b_sem);
			break;
		}
		notavail(bp);
		bp->av_forw = bp->av_back = NULL;
		/*
		 * This buffer hasn't been written to disk yet.
		 * Do it now and free it later.
		 */
		if (bp->b_flags & B_DELWRI) {
			bp->b_flags |= B_ASYNC | B_AGE;
			mutex_exit(&bfree_lock);
			bwrite(bp);
			mutex_enter(&bfree_lock);
		} else {
			bremhash(bp);
			if (savebp == NULL && bp->b_bufsize == bsize) {
				savebp = bp;
			} else {
				/*
				 * If size doesn't match, free it.
				 *
				 * A thread may (soon) be blocked on
				 * this buffer in getblk.
				 */
				kmem_free(bp->b_un.b_addr, bp->b_bufsize);
				bfreelist.b_bufsize += bp->b_bufsize;
				/*
				 * Destroy buf identity
				 */
				bp->b_dev = (o_dev_t)NODEV;
				bp->b_edev = (dev_t)NODEV;
				bp->b_flags = B_KERNBUF;

				bp->av_forw = bhdrlist;
				bhdrlist = bp;
				sema_v(&bp->b_sem);
			}
		}
		bp = bfreelist.av_forw;
	}
	mutex_exit(&bfree_lock);
	mutex_exit(&bhdr_lock);
	rw_exit(&buf_cache_lock);

	if (savebp != NULL) {
		return (savebp);
	}
	/*
	 * If there's not enough memory for this buffer, wait until buffers
	 * have been added to the freelist and start recycling them
	 * from the top.
	 */
	mutex_enter(&bfree_lock);
	if (bfreelist.b_bufsize < bsize) {
		bfreelist.b_flags |= B_WANTED;
		cv_wait(&bfreelist_cv, &bfree_lock);
		mutex_exit(&bfree_lock);
		goto top;
	}
	bfreelist.b_bufsize -= bsize;
	mutex_exit(&bfree_lock);
	/*
	 * Allocate a new buffer.  Get a buffer header first.
	 * If no free buffer header, allocate a chunk of new
	 * buffer headers.
	 */
	mutex_enter(&bhdr_lock);
	if (bhdrlist == NULL) {
		struct buf *dp;
		int i;

		/* XXX Holding bhdr_lock during kmem_zalloc sleep */
		dp = (struct buf *)kmem_zalloc(sizeof (struct buf) * v.v_buf,
					KM_SLEEP);
		bhdrlist = dp;
		nbuf += v.v_buf;

		for (i = 0; i < v.v_buf-1; i++, dp++) {
			dp->b_dev = (o_dev_t)NODEV;
			dp->b_edev = (dev_t)NODEV;
			dp->av_forw = dp + 1;
			dp->b_flags = B_KERNBUF;
			sema_init(&dp->b_sem, 1, "bp owner",
						SEMA_DEFAULT, DEFAULT_WT);
			sema_init(&dp->b_io, 0, "bp io",
						SEMA_DEFAULT, DEFAULT_WT);
		}
		dp->b_dev = (o_dev_t)NODEV;
		dp->b_edev = (dev_t)NODEV;
		dp->av_forw = NULL;
		dp->b_flags = B_KERNBUF;
		sema_init(&dp->b_sem, 1, "bp owner",
				SEMA_DEFAULT, DEFAULT_WT);
		sema_init(&dp->b_io, 0, "bp io",
				SEMA_DEFAULT, DEFAULT_WT);
	}
	bp = bhdrlist;
	bhdrlist = bp->av_forw;
	mutex_exit(&bhdr_lock);

	sema_p(&bp->b_sem);
	bp->av_forw = bp->av_back = NULL;
	bp->b_un.b_addr = (caddr_t)kmem_zalloc(bsize, KM_SLEEP);
	bp->b_bufsize = bsize;
	return (bp);
}


/*
 * Assign a buffer for the given block.  If the appropriate
 * block is already associated, return it; otherwise search
 * for the oldest non-busy buffer and reassign it.
 */
struct buf *
getblk(dev, blkno, bsize)
	register dev_t dev;
	register daddr_t blkno;	/* physical block number */
	long bsize;
{
	register struct buf *bp;
	register struct buf *nbp;
	register struct buf *dp;

	if (getmajor(dev) >= devcnt)
		cmn_err(CE_PANIC, "blkdev");

loop:
	rw_enter(&buf_cache_lock, RW_READER);
	if ((dp = bhash(dev, blkno)) == NULL)
		cmn_err(CE_PANIC, "devtab");

	for (bp = dp->b_forw; bp != dp; bp = bp->b_forw) {
		if (bp->b_blkno != blkno || bp->b_edev != dev)
			continue;
		/*
		 * Avoid holding the buf_cache_lock in the event that
		 * the buffer is locked by someone. Since the hash chain
		 * may change when we drop the buf_cache_lock
		 * we have to start at the beginning of the chain if the
		 * buffer identity/contents aren't valid.
		 */
		if (sema_tryp(&bp->b_sem)) {
			if (bp->b_flags & B_STALE) {
				sema_v(&bp->b_sem);
				continue;
			} else {
				rw_exit(&buf_cache_lock);
			}
		} else {
			rw_exit(&buf_cache_lock);
			sema_p(&bp->b_sem);
			if (bp->b_blkno != blkno || bp->b_edev != dev ||
			    (bp->b_flags & B_STALE)) {
				sema_v(&bp->b_sem);
				goto loop;	/* start over */
			}
		}
		bp->b_flags &= ~B_AGE;
		mutex_enter(&bfree_lock);
		notavail(bp);
		mutex_exit(&bfree_lock);
		return (bp);
	}
	/*
	 * Get a free buf and upgrade to a write lock on the cache.
	 * Make sure the buf wasn't entered into the cache during
	 * the lock upgrade.
	 */
	rw_exit(&buf_cache_lock);
	/*
	 * getfreeblk may block waiting for memory, so don't hold
	 * cache lock here. This means we always have to search
	 * the cache again.
	 */
	nbp = getfreeblk(bsize);

loop2:
	rw_enter(&buf_cache_lock, RW_WRITER);
	for (bp = dp->b_forw; bp != dp; bp = bp->b_forw) {
		if (bp->b_blkno != blkno || bp->b_edev != dev)
			continue;
		if (sema_tryp(&bp->b_sem)) {
			if (bp->b_flags & B_STALE) {
				sema_v(&bp->b_sem);
				continue;
			} else
				rw_exit(&buf_cache_lock);
		} else {
			rw_exit(&buf_cache_lock);
			sema_p(&bp->b_sem);
			if (bp->b_blkno != blkno || bp->b_edev != dev ||
			    (bp->b_flags & B_STALE)) {
				sema_v(&bp->b_sem);
				goto loop2;	/* start over */
			}
		}
		/*
		 * The buffer must have entered during the lock upgrade
		 * so free the new buffer we allocated and return the
		 * found buffer.
		 */
		kmem_free(nbp->b_un.b_addr, nbp->b_bufsize);

		mutex_enter(&bfree_lock);
		notavail(bp);
		bfreelist.b_bufsize += nbp->b_bufsize;
		mutex_exit(&bfree_lock);

		/*
		 * Destroy buf identity, and place on avail list
		 */
		nbp->b_dev = (o_dev_t)NODEV;
		nbp->b_edev = (dev_t)NODEV;
		nbp->b_flags = B_KERNBUF;

		mutex_enter(&bhdr_lock);
		nbp->av_forw = bhdrlist;
		bhdrlist = nbp;
		sema_v(&nbp->b_sem);
		mutex_exit(&bhdr_lock);

		bp->b_flags &= ~B_AGE;

		return (bp);
	}

	nbp->b_flags = B_KERNBUF | B_BUSY;

	/* Add new buffer to hash chain */
	nbp->b_forw = dp->b_forw;
	nbp->b_back = dp;
	dp->b_forw->b_back = nbp;
	dp->b_forw = nbp;

	nbp->b_edev = dev;
	nbp->b_dev = (o_dev_t)cmpdev(dev);
	nbp->b_blkno = blkno;
	nbp->b_iodone = NULL;
	nbp->b_bcount = bsize;
	rw_exit(&buf_cache_lock);
	return (nbp);
}

/*
 * Get an empty block, not assigned to any particular device.
 * Returns a locked buffer that is on the freelist.
 */
struct buf *
ngeteblk(bsize)
	long bsize;
{
	register struct buf *bp;
	register struct buf *dp;

	bp = getfreeblk(bsize);
	bp->b_flags = B_KERNBUF | B_BUSY | B_AGE;
	bp->b_dev = (o_dev_t)NODEV;
	bp->b_edev = (dev_t)NODEV;
	bp->b_lblkno = 0;
	bp->b_bcount = bsize;
	bp->b_iodone = NULL;

	dp = &bfreelist;

	mutex_enter(&bfree_lock);
	bp->b_forw = dp->b_forw;
	bp->b_back = dp;
	dp->b_forw->b_back = bp;
	dp->b_forw = bp;
	mutex_exit(&bfree_lock);
	return (bp);
}

/*
 * Interface of geteblk() is kept intact to maintain driver compatibility.
 * Use ngeteblk() to allocate block size other than 1 KB.
 */
struct buf *
geteblk()
{
	return (ngeteblk((long)1024));
}

/*
 * Return a buffer w/o sleeping
 */
struct buf *
trygetblk(dev, blkno)
	register dev_t dev;
	register daddr_t blkno;
{
	register struct buf *bp;
	register struct buf *nbp;
	register struct buf *dp;

	if (!rw_tryenter(&buf_cache_lock, RW_READER))
		return (NULL);

	if ((dp = bhash(dev, blkno)) == NULL)
		cmn_err(CE_PANIC, "devtab");

	for (bp = dp->b_forw; bp != dp; bp = bp->b_forw) {
		if (bp->b_blkno != blkno || bp->b_edev != dev)
			continue;
		/*
		 * Get access to a valid buffer without sleeping
		 */
		if (sema_tryp(&bp->b_sem)) {
			if (((bp->b_flags & B_DONE) == 0) ||
			    (bp->b_flags & B_STALE)) {
				sema_v(&bp->b_sem);
				continue;
			} else {
				rw_exit(&buf_cache_lock);
			}
		} else
			goto out;

		if (!mutex_tryenter(&bfree_lock)) {
			sema_v(&bp->b_sem);
			return (NULL);
		}
		notavail(bp);
		mutex_exit(&bfree_lock);
		return (bp);
	}
out:
	rw_exit(&buf_cache_lock);
	return (NULL);
}


/*
 * Wait for I/O completion on the buffer; return errors
 * to the user.
 */
int
iowait(bp)
	struct buf *bp;
{
	ASSERT(SEMA_HELD(&bp->b_sem));
	return (biowait(bp));
}

/*
 * Mark I/O complete on a buffer, release it if I/O is asynchronous,
 * and wake up anyone waiting for it.
 */
void
iodone(bp)
	struct buf *bp;
{
	ASSERT(SEMA_HELD(&bp->b_sem));
	(void) biodone(bp);
}

/*
 * Zero the core associated with a buffer.
 */
void
clrbuf(bp)
	struct buf *bp;
{
	ASSERT(SEMA_HELD(&bp->b_sem));
	bzero((caddr_t)bp->b_un.b_words, bp->b_bcount);
	bp->b_resid = 0;
}

/*
 * Make sure all write-behind blocks on dev (or NODEV for all)
 * are flushed out.
 */
void
bflush(dev)
	register dev_t dev;
{
	register struct buf *bp;
	register int index = 0;
	register int i;
	struct	buf *delwri_list = NULL;

	mutex_enter(&blist_lock);
	/*
	 * Step 1. Gather up all the potential dirty buffers for this
	 * device. We can't do a sema_p holding the bfree_lock
	 * due to lock ordering problems.
	 *
	 * N.B. This code relies on the fact that we never kmem_free
	 * buf headers!
	 */
	mutex_enter(&bfree_lock);
	for (bp = bfreelist.av_forw; bp != &bfreelist; bp = bp->av_forw) {
		if (dev == NODEV || dev == bp->b_edev) {
			if (!(bp->b_flags & B_DELWRI))
				continue;
			bp->b_list = delwri_list;
			delwri_list = bp;
		}
	}
	mutex_exit(&bfree_lock);
	/*
	 * Step 2. Write back all the buffers that have B_DELWRI set.
	 */
	while (delwri_list != NULL) {
		bp = delwri_list;
		delwri_list = bp->b_list;
		bp->b_list = NULL;

		sema_p(&bp->b_sem);	/* may block */
		if (dev != bp->b_edev && dev != NODEV) {
			sema_v(&bp->b_sem);
			continue;	/* No longer a candidate */
		}
		if (bp->b_flags & B_DELWRI) {
			bp->b_flags |= B_ASYNC;
			mutex_enter(&bfree_lock);
			notavail(bp);
			mutex_exit(&bfree_lock);
			bwrite(bp);
		} else {
			sema_v(&bp->b_sem);
		}
	}
	mutex_exit(&blist_lock);
}

/*
 * Ensure that a specified block is up-to-date on disk.
 */
void
blkflush(dev, blkno)
	dev_t dev;
	daddr_t blkno;
{
	register struct buf *bp, *dp;
	register struct buf *sbp = NULL;
	register int index = 0;
	register int i;
	int s;

	dp = bhash(dev, blkno);

	/*
	 * Step 1. Identify the buffer in the cache belonging to
	 * this device and blkno (if any).
	 */
	rw_enter(&buf_cache_lock, RW_READER);
	for (bp = dp->b_forw; bp != dp; bp = bp->b_forw) {
		if (bp->b_blkno != blkno || bp->b_edev != dev)
			continue;
		sbp = bp;
		break;
	}
	rw_exit(&buf_cache_lock);
	if (sbp == NULL)
		return;
	/*
	 * Step 2. Now check the buffer we have identified and
	 * make sure it still belongs to the device and is B_DELWRI
	 */
	sema_p(&sbp->b_sem);
	if (sbp->b_blkno != blkno || sbp->b_edev != dev ||
	    (sbp->b_flags & B_STALE)) {
		sema_v(&sbp->b_sem);
	} else if (sbp->b_flags & B_DELWRI) {
		mutex_enter(&bfree_lock);
		notavail(sbp);
		mutex_exit(&bfree_lock);
		bwrite(sbp);	/* synchronous write */
	} else
		sema_v(&sbp->b_sem);
}


/*
 * Invalidate blocks for a dev after last close.
 */
void
binval(dev)
	register dev_t dev;
{
	register struct buf *dp;
	register struct buf *bp;
	register int index = 0;
	register i;

	rw_enter(&buf_cache_lock, RW_READER);
	/*
	 * Find all the potential buffers associated with dev
	 */
	for (i = 0; i < v.v_hbuf; i++) {
		dp = (struct buf *)&hbuf[i];
		for (bp = dp->b_forw; bp != dp; bp = bp->b_forw) {
			if (bp->b_edev == dev) {
				sema_p(&bp->b_sem);
				bp->b_flags |= B_STALE|B_AGE;
				sema_v(&bp->b_sem);
			}
		}
	}
	rw_exit(&buf_cache_lock);
}

/* Use up to this much (%) of physmem for buffer cache */
int	buf_percent = (100/2); 	/* 2 percent of memory */
int	max_bufhwm = 1024;		/* Prevents exhausted kernelmap */

/*
 * Initialize the buffer I/O system by freeing
 * all buffers and setting all device hash buffer lists to empty.
 */
void
binit()
{
	register struct buf *bp;
	register struct buf *dp;
	register unsigned i;
	extern int physmem;
	extern int bufhwm;

	/*
	 * Change buffer memory usage high-water-mark from kbytes
	 * to bytes.
	 */
	rw_init(&buf_cache_lock, "buffer cache rwlock",
					RW_DEFAULT, DEFAULT_WT);
	mutex_init(&bfree_lock, "buffer freelist lock",
						MUTEX_DEFAULT, DEFAULT_WT);
	mutex_init(&bhdr_lock, "buffer hdr lock", MUTEX_DEFAULT, DEFAULT_WT);
	mutex_init(&blist_lock, "blist_lock", MUTEX_DEFAULT, DEFAULT_WT);

	rw_enter(&buf_cache_lock, RW_WRITER);

	/*
	 * Determine the high water mark for buffer headers if
	 * it hasn't been explicitly set. Make sure we don't set
	 * it so high that we use too much virtual address space
	 * from kmem_alloc (kernelmap).
	 */
	if (bufhwm == 0)
		v.v_bufhwm = ((u_int)physmem * PAGESIZE)/buf_percent/1024;
	else
		v.v_bufhwm = bufhwm;
	v.v_bufhwm = min(max_bufhwm, v.v_bufhwm);

	mutex_enter(&bfree_lock);
	bfreelist.b_bufsize = v.v_bufhwm * 1024;
	bp = &bfreelist;
	bp->b_forw = bp->b_back = bp->av_forw = bp->av_back = bp;
	mutex_exit(&bfree_lock);

	for (i = 0; i < v.v_hbuf; i++)
		hbuf[i].b_forw = hbuf[i].b_back = (struct buf *)&hbuf[i];
	rw_exit(&buf_cache_lock);
}

/*
 * Wait for I/O completion on the buffer; return error code.
 * If bp was for synchronous I/O, bp is invalid and associated
 * resources are freed on return.
 */
int
biowait(bp)
	register struct buf *bp;
{
	int error = 0;

	ASSERT(SEMA_HELD(&bp->b_sem));
	CPU_STAT_ADD_K(CPU, cpu_syswait.iowait, 1);

	/*
	 * In case of panic, busy wait at low ipl
	 */
	if (panicstr) {
		while ((bp->b_flags & B_DONE) == 0)
			panic_hook();
	} else
		sema_p(&bp->b_io);

	/*
	 * We could now be on a different CPU than we started the I/O
	 * but we decrement that CPUs iowait, so we can just disable
	 * preemption to protect the iowait field.  Otherwise we'd need
	 * locks around both stats changes.
	 *
	 * Any program that wants to know if the system is waiting
	 * for I/O will have to add up the iowait fields from all CPUs.
	 */
	CPU_STAT_ADD_K(CPU, cpu_syswait.iowait, -1);

#ifdef LOCKNEST
	/* Assume the interrupt happens now */
	sema_v(&bp->b_io);
#endif
	error = geterror(bp);

	if ((bp->b_flags & B_ASYNC) == 0) {
		if (bp->b_flags & B_REMAPPED)
			bp_mapout(bp);
	}
	return (error);
}

/*
 * Mark I/O complete on a buffer, release it if I/O is asynchronous,
 * and wake up anyone waiting for it.
 */
void
biodone(bp)
	register struct buf *bp;
{
	if (bp->b_iodone && (bp->b_flags & B_KERNBUF)) {
		(*(bp->b_iodone))(bp);
		return;
	}
	ASSERT((bp->b_flags & B_DONE) == 0);
	ASSERT(SEMA_HELD(&bp->b_sem));
	bp->b_flags |= B_DONE;
	if (bp->b_flags & B_ASYNC) {
		if (bp->b_flags & (B_PAGEIO|B_REMAPPED))
			swdone(bp);
		else
			brelse(bp);		/* release bp to 1k freelist */
	} else {
		sema_v(&bp->b_io);
	}
}

/*
 * Pick up the device's error number and pass it to the user;
 * if there is an error but the number is 0 set a generalized code.
 */

#undef geterror

int
geterror(bp)
	register struct buf *bp;
{
	int error = 0;

	if (bp->b_flags & B_ERROR) {
		if (bp->b_flags & B_KERNBUF)
			error = bp->b_error;
		if (!error)
			error = bp->b_oerror;
		if (!error)
			error = EIO;
	}
	return (error);
}

/*
 * Support for pageio buffers.
 *
 * This stuff should be generalized to provide a generalized bp
 * header facility that can be used for things other than pageio.
 */

/*
 * Variables for maintaining the free list of buf structures.
 */
static struct buf *pageio_freelist;
static kcondvar_t pageio_freelist_cv;
static int npageio_incr = 0x20;
static char pageio_wakeup;	/* XXX - wakeup thread */
/*
 * Lock (mutex) to protect pageio buffer free list.
 */
extern kmutex_t pageio_kmemlock;

/*
 * Allocate and initialize a buf struct for use with pageio.
 */
struct buf *
pageio_setup(pp, len, vp, flags)
	struct page *pp;
	u_int len;
	struct vnode *vp;
	int flags;
{
	register struct buf *bp;
	struct cpu *cpup;

	if (flags & B_READ) {
		CPU_STAT_ENTER_K(CPU);
		cpup = CPU;	/* get cpup AFTER disabling preemption */
		CPU_STAT_ADDQ(cpup, cpu_vminfo.pgin, 1);
		CPU_STAT_ADDQ(cpup, cpu_vminfo.pgpgin, btopr(len));
		if ((flags & B_ASYNC) == 0) {
			klwp_t *lwp = ttolwp(curthread);
			if (lwp != NULL)
				lwp->lwp_ru.majflt++;
			CPU_STAT_ADDQ(cpup, cpu_vminfo.maj_fault, 1);
		}
		CPU_STAT_EXIT_K(cpup);
		TRACE_3 (TR_FAC_VM, TR_PAGE_WS_IN,
			"page_ws_in:pp %x vp %x offset %x",
			pp, pp->p_vnode, pp->p_offset);
	}

	mutex_enter(&pageio_kmemlock);
	while ((bp = (struct buf *)
	    kmem_fast_zalloc((caddr_t *)&pageio_freelist,
	    sizeof (*pageio_freelist), npageio_incr, KM_NOSLEEP)) == NULL) {
		pageio_wakeup = 1;
		cv_wait(&pageio_freelist_cv, &pageio_kmemlock);
	}
	mutex_exit(&pageio_kmemlock);

	bp->b_bcount = len;
	bp->b_bufsize = len;
	bp->b_pages = pp;
	bp->b_flags = B_KERNBUF | B_PAGEIO | B_NOCACHE | B_BUSY | flags;
	sema_init(&bp->b_io, 0, "bp pageio io", SEMA_DEFAULT, DEFAULT_WT);

	/* Initialize bp->b_sem in "locked" state */
	sema_init(&bp->b_sem, 0, "bp pageio owner", SEMA_DEFAULT, DEFAULT_WT);

	VN_HOLD(vp);
	bp->b_vp = vp;

	/*
	 * Caller sets dev & blkno and can adjust
	 * b_addr for page offset and can use bp_mapin
	 * to make pages kernel addressable.
	 */
	return (bp);
}

void
pageio_done(bp)
	register struct buf *bp;
{
	ASSERT(SEMA_HELD(&bp->b_sem));
	if (bp->b_flags & B_REMAPPED)
		bp_mapout(bp);
	VN_RELE(bp->b_vp);
	mutex_enter(&pageio_kmemlock);
	if (pageio_wakeup) {
		pageio_wakeup = 0;
		cv_broadcast(&pageio_freelist_cv);
	}

	/* A sema_v(bp->b_sem) is implied if we are destorying it */
	kmem_fast_free((caddr_t *)&pageio_freelist, (caddr_t)bp);
	mutex_exit(&pageio_kmemlock);
}

#ifdef	notdef

/*
 * XXX	If this routine is part of someones DDI, then it probably
 *	belongs in a vendor-specific DDI file, not here.
 */

/*
 * Break up the request that came from bread/bwrite into chunks of
 * contiguous memory so we can get around the DMAC limitations
 */

/*
 * Determine number of bytes to page boundary.
 */
#define	pgbnd(a)	(NBPP - ((NBPP - 1) & (int)(a)))

void
buf_breakup(strat, obp)
	int (*strat)();
	register struct buf *obp;
{
	register int cc, iocount, s;
	register struct buf *bp;


	/*	ASSERT((obp->b_flags & B_PAGEIO)== NULL); */
	bp = (struct buf *)kmem_zalloc(sizeof (*bp), KM_SLEEP);
	bcopy((caddr_t)obp, (caddr_t)bp, sizeof (*bp));
	sema_init(&bp->b_io, 0, "bp buf_breakup io semaphore",
					SEMA_DEFAULT, DEFAULT_WT);
	sema_init(&bp->b_sem, 1, "bp buf_breakup semaphore",
					SEMA_DEFAULT, DEFAULT_WT);
	sema_p(&bp->b_sem);

	iocount = obp->b_bcount;
	bp->b_iodone = NULL;
	bp->b_flags &= ~B_ASYNC;

#ifndef sun
	/*
	 * The buffer is on a sector boundary but not necessarily
	 * on a page boundary.
	 */
	if ((bp->b_bcount = cc =
	    min(iocount, pgbnd(bp->b_un.b_addr))) < NBPP) {
		/*
		 * Do the fragment of the buffer that's in the
		 * first page.
		 */
		bp->b_flags &= ~B_DONE;
		(*strat)(bp);
		while ((bp->b_flags & B_DONE) == 0) {
			bp->b_flags |= B_WANTED;
			sleep((caddr_t)bp, PRIBIO);
		}
		if (bp->b_flags & B_ERROR) {
			goto out;
		}
		bp->b_blkno += btod(cc);
		bp->b_un.b_addr += cc;
		iocount -= cc;
	}
#endif

	/*
	 * Now do the DMA a page at a time.
	 */
	while (iocount > 0) {
		bp->b_bcount = cc = min(iocount, NBPP);
		bp->b_flags &= ~B_DONE;
		(*strat)(bp);
		sema_p(&bp->b_io);

		if (bp->b_flags & B_ERROR)
			goto out;
		bp->b_blkno += btod(cc);
		bp->b_un.b_addr += cc;
		iocount -= cc;
	}

	sema_v(&bp->b_sem);
	kmem_free((caddr_t)bp, sizeof (*bp));
	biodone(obp);
	return;
out:
	if (bp->b_error)
		obp->b_error = bp->b_error;
	else if (bp->b_oerror)
		obp->b_error = bp->b_oerror;
	obp->b_flags |= B_ERROR;
	sema_v(&bp->b_sem);
	kmem_free((caddr_t)bp, sizeof (*bp));
	biodone(obp);
}

#endif	/* notdef */

/*
 * Check to see whether the buffers, except the one pointed by sbp,
 * associated with the device are busy.
 * NOTE: This expensive operation shall be improved together with ufs_icheck().
 */
int
bcheck(dev, sbp)
	register dev_t		dev;
	register struct buf	*sbp;
{
	register struct buf	*bp;
	register struct buf	*dp;
	register i;

	rw_enter(&buf_cache_lock, RW_READER);
	/*
	 * check for busy bufs for this filesystem
	 */
	for (i = 0; i < v.v_hbuf; i++) {
		dp = (struct buf *)&hbuf[i];
		for (bp = dp->b_forw; bp != dp; bp = bp->b_forw) {
			/*
			 * if buf is busy or dirty, then filesystem is busy
			 */
			if ((bp->b_edev == dev) &&
			    ((bp->b_flags & B_STALE) == 0) &&
			    (bp->b_flags & (B_DELWRI|B_BUSY)) &&
			    (bp != sbp)) {
				rw_exit(&buf_cache_lock);
				return (1);
			}
		}
	}
	rw_exit(&buf_cache_lock);
	return (0);
}

/*
 * Hash two 32 bit entities.
 */

int
hash2ints(int x, int y)
{
	int hash = 0;

	hash = x - 1;
	hash = ((hash * 7) + (x >> 8)) - 1;
	hash = ((hash * 7) + (x >> 16)) - 1;
	hash = ((hash * 7) + (x >> 24)) - 1;
	hash = ((hash * 7) + y) - 1;
	hash = ((hash * 7) + (y >> 8)) - 1;
	hash = ((hash * 7) + (y >> 16)) - 1;
	hash = ((hash * 7) + (y >> 24)) - 1;

	return (hash);
}
