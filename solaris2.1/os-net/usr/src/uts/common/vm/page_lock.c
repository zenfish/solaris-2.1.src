/*
 * Copyright (c) 1988, 1989, 1990, by Sun Microsystems, Inc.
 */

#ident	"@(#)page_lock.c	1.13	92/09/23 SMI"

/*
 * VM - page locking primitives
 */

#include <sys/param.h>
#include <sys/t_lock.h>
#include <sys/vtrace.h>
#include <sys/debug.h>
#include <sys/cmn_err.h>
#include <vm/page.h>

/*
 * This is a global shared/exlusive lock which protects the identities
 * of all pages in the system.  The exclusive version of this lock is
 * required to change the identity of any page in the system, while
 * the shared version is required to lookup up a page based on its
 * name [vp, off].  Thus, this lock protects the global hash lists for
 * pages as well as all per-vnode page lists (i.e., pages associated
 * with each vnode).
 *
 * The following fields in the page structure are protected (i.e., locked)
 * by this lock:
 *
 *	p_vnode
 *	p_offset
 *	p_hash
 *	p_vpnext
 *	p_vpprev
 */
selock_t  page_idlock;
kcondvar_t page_idlock_cv;

/*
 * This is a gloval mutex for logical page locking.
 * The following fields in the page structure are protected (i.e., locked)
 * by this lock:
 *
 *	p_lckcnt
 *	p_cowcnt
 */
kmutex_t page_llock;

/*
 * This is a global lock for the logical page free list.  The
 * logical free list, in this implementation, is maintained as two
 * separate physical lists - the cache list and the free list.
 *
 * The following fields in the page structure are protected (i.e., locked)
 * by this lock:
 *
 *	p_free
 *	p_age
 */
kmutex_t  page_freelock;

/*
 * This global mutex controls the use of the "page locking monitor" and
 * is used to implement the "primitives" for page sleep/wakeup.
 */
kmutex_t  page_sync_lock;

/*
 * Initialize various global locks used by the Virtual Memory
 * Management system.
 */
void
page_lock_init()
{
	/*
	 * Initialize the global shared/exclusive "page_idlock" lock.
	 */
	se_init(&page_idlock, "page_idlock", SE_DEFAULT, DEFAULT_WT);

	/*
	 * Initialize the global "page_freelock" lock.
	 */
	mutex_init(&page_freelock, "page_freelock", MUTEX_DEFAULT, DEFAULT_WT);

	/*
	 * Initialize the global "page_sync_lock".
	 */
	mutex_init(&page_sync_lock, "page_sync_lock",
	    MUTEX_DEFAULT, DEFAULT_WT);
	/*
	 * Initialize the global "page_llock"
	 */
	mutex_init(&page_llock, "page struct lock", MUTEX_DEFAULT, DEFAULT_WT);
}

/*
 * Acquire the global "page_idlock" shared/exclusive lock.  This
 * lock must be acquired while holding the "page_sync_lock" to
 * prevent races where a thread can change the identity of a page
 * before another thread can sleep on the same page in page_lock(),
 * thereby causing it to wait for the wrong page.  This can happen
 * if a thread acquires the "page_idlock" between the time it is
 * given up by some other thread in page_lock(), and the time page_lock()
 * sleeps on the page structure in cv_wait().
 */
void
page_idlock_enter(se)
	register se_t se;
{
	ASSERT(se == SE_SHARED || se == SE_EXCL);

	mutex_enter(&page_sync_lock);
	while (!se_trylock(&page_idlock, se))
		cv_wait(&page_idlock_cv, &page_sync_lock);

	/*
	 * Bump "t_dontswap" on the current thread since we now have
	 * the "page_idlock".  This is necessary to prevent deadlocks
	 * if sched tries to swap out this thread after it has been
	 * preempted while still holding "page_idlock".
	 */
	curthread->t_dontswap++;
	mutex_exit(&page_sync_lock);
}

static void
page_idlock_exit_internal()
{
	ASSERT(MUTEX_HELD(&page_sync_lock));

	/*
	 * Wakeup any thread waiting for the "page_idlock", if
	 * necessary.
	 */
	if (--page_idlock <= 0) {
		page_idlock = 0;
		cv_broadcast(&page_idlock_cv);
	}

	/*
	 * Clear "t_dontswap" since the "page_idlock" lock
	 * is no longer held by this thread.
	 */
	curthread->t_dontswap--;
}

void
page_idlock_exit()
{
	ASSERT(se_assert(&page_idlock));

	mutex_enter(&page_sync_lock);
	page_idlock_exit_internal();
	mutex_exit(&page_sync_lock);
}

/*ARGSUSED*/
void
se_init(lock, str, type, arg)
	selock_t *lock;
	caddr_t str;
	se_type_t type;
	void *arg;
{
	*lock = 0;
}

/*
 * Try to get the appropriate shared or exclusive lock.
 * Return 1 on success, 0 on failure.
 *
 * This routine should really be an inline function or
 * macro, it can't be used "standalone".
 */
static int
se_trylock(lock, se)
	selock_t *lock;
	se_t se;
{
	register int retval = 0;	/* assume failure */

	ASSERT(MUTEX_HELD(&page_sync_lock));
	ASSERT(se == SE_EXCL || se == SE_SHARED);

	if (se == SE_EXCL) {
		if (*lock == 0) {	/* no one has it */
			*lock = -1;	/* acquire exclusive lock */
			retval = 1;
		}
	} else {
		if (*lock >= 0) {	/* no one has exclusive lock */
			(*lock)++;	/* acquire shared lock */
			retval = 1;
		}
	}
	return (retval);
}

/*
 * Acquire the "shared/exclusive" lock on a page.  Returns
 * 1 on success and locks the page appropriately, 0 on failure and
 * does not lock the page.  The "page_idlock" should always
 * be acquired before calling this routine to prevent the page
 * identity from changing.  This routine can block, and if it does
 * it will always return a failure since the page identity [vp, off]
 * or state may have changed.
 */
int
page_lock(pp, se)
	register page_t *pp;
	register se_t se;
{
	register int retval;

	ASSERT(se_assert(&page_idlock));

	/*
	 * Acquire "page_sync_lock" to prevent the identity of the page
	 * from changing after releasing the "page_idlock" but
	 * before waiting on the page.
	 */
	mutex_enter(&page_sync_lock);

	if (!se_trylock(&pp->p_selock, se)) {
		register se_t selock_type;

		/*
		 * Release the "page_idlock" since we are going
		 * to wait for the lock on the page.
		 */
		if (se_shared_lock(&page_idlock))
			selock_type = SE_SHARED;
		else
			selock_type = SE_EXCL;

		/*
		 * Wakeup anybody waiting for "page_idlock" and
		 * release the "page_sync_lock" atomically before
		 * waiting on the page.
		 */
		page_idlock_exit_internal();
		cv_wait(&pp->p_cv, &page_sync_lock);

		/*
		 * The page identity could have changed since we
		 * were blocked.  If we are willing to depend on "pp"
		 * still pointing to a valid page structure (i.e.,
		 * assuming page structures are not dynamically allocated
		 * or freed), we could try to lock the page if its
		 * identity hasn't changed.
		 */
		mutex_exit(&page_sync_lock);
		page_idlock_enter(selock_type);
		retval = 0;
	} else {
		mutex_exit(&page_sync_lock);
		retval = 1;

		/*
		 * We now have the "page_idlock" and the "shared/exclusive"
		 * lock on the page, so its identity cannot change.  The
		 * page, however, could have been freed before we acquired
		 * its lock, so reclaim it if free.  If the page can't be
		 * reclaimed, return failure so that the caller can start
		 * all over again.
		 *
		 * NOTE:  page_reclaim() releases the lock on the page if
		 *	  it can't be reclaimed.
		 */
		if (pp->p_free) {
			page_freelock_enter();
			if (pp->p_free && !page_reclaim(pp))
				retval = 0;
			page_freelock_exit();
		}
	}
	return (retval);
}

/*
 * Acquire the "shared/exclusive" lock on the page but never block.
 * Returns 1 on success, 0 on failure.
 */
int
page_trylock(pp, se)
	register page_t *pp;
	register se_t se;
{
	register int retval;

	ASSERT(se_assert(&page_idlock) || MUTEX_HELD(&page_freelock));

	mutex_enter(&page_sync_lock);
	retval = se_trylock(&pp->p_selock, se);
	mutex_exit(&page_sync_lock);
	return (retval);
}

/*
 * Release the page's "shared/exclusive" lock and wake up anyone
 * who might be waiting for it.
 */
void
page_unlock(pp)
	register page_t *pp;
{
	if (pp->p_selock == 0)
		cmn_err(CE_PANIC, "page_unlock: page %x is not locked", pp);

	mutex_enter(&page_sync_lock);
	if (--pp->p_selock <= 0) {
		pp->p_selock = 0;
		cv_broadcast(&pp->p_cv);
	}
	mutex_exit(&page_sync_lock);
}

/*
 * Try to upgrade the lock on the page from a "shared" to an
 * "exclusive" lock.  Since this upgrade operation is done while
 * holding the "page_sync_lock", no one else can acquire or release
 * page locks of any kind.  Thus, it is safe to drop the "shared"
 * lock and attempt to acquire the "exclusive" lock because no one
 * else can lock that page without first acquiring the "page_sync_lock".
 * Returns 1 on success, 0 on failure.
 */
int
page_tryupgrade(pp)
	register page_t *pp;
{
	register int retval;

	ASSERT(se_shared_assert(&pp->p_selock));

	mutex_enter(&page_sync_lock);
	if (pp->p_selock == 1) {
		pp->p_selock = -1;	/* convert to exclusive lock */
		retval = 1;
	} else {
		retval = 0;
	}
	mutex_exit(&page_sync_lock);
	return (retval);
}

/*
 * Downgrade the "exclusive" lock on the page to a "shared" lock
 * while holding the "page_sync_lock".
 */
void
page_downgrade(pp)
	register page_t *pp;
{
	ASSERT(se_excl_assert(&pp->p_selock));

	mutex_enter(&page_sync_lock);
	pp->p_selock = 1;
	cv_broadcast(&pp->p_cv);
	mutex_exit(&page_sync_lock);
}

/*
 * Acquire the i/o lock on a page.
 */
void
page_io_lock(pp)
	register page_t *pp;
{
	sema_p(&pp->p_iolock);
}

/*
 * Release the i/o lock on a page.
 */
void
page_io_unlock(pp)
	register page_t *pp;
{
	sema_v(&pp->p_iolock);
}

/*
 * Try to acquire the i/o lock on a page without blocking.
 * Returns 1 on success, 0 on failure.
 */
int
page_io_trylock(pp)
	register page_t *pp;
{
	return (sema_tryp(&pp->p_iolock));
}

/*
 * Assert that the i/o lock on a page is held.
 * Returns 1 on success, 0 on failure.
 */
int
page_iolock_assert(pp)
	register page_t *pp;
{
	return (SEMA_HELD(&pp->p_iolock));
}
