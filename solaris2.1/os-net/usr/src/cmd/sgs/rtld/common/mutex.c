/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */
#ident	"@(#)mutex.c	1.5	92/07/14 SMI"

/*
 * This file contains the basic functions to implement mutex's in ld.so.1.
 * The code is borrowed from libthread.a, but is simplified as only mutex's
 * of the type `THREAD_SYNC_SHARED' are used.  Mutex's are used for two
 * purposes:
 *	i.	to insure link map consistancy while traversing to lookup
 *		symbols for a multi-threaded application, and
 *	ii.	to maintain profile buffer data consistancy when multiple
 *		processes are profiling the same library.
 *
 * The first case is supported using a single readers/writers lock.  Readers
 * are the binder functions and dlsym, these functions travers the link maps
 * but don't alter them.  Writers are dlopen and dlclose.  To insure writers
 * have exclusive access to the link maps, all signals are blocked while
 * they are active.
 *
 * The second case is supported by maintaining a mutex within the output
 * data buffer.  Again, signals are blocked to prevent deadlock conditions.
 *
 * Static data declarations are used to initialize the mutex structures (see
 * globals.c).
 */
#include	<thread.h>
#include	"rtld.h"
#include	"externs.h"


static int
_rt_cv_wait(condvar_t * cvp, mutex_t * mp)
{
	(void) lwp_cond_wait(cvp, mp, 0);
	_rt_mutex_enter(mp);
	return (0);
}

static void
_rt_cv_signal(condvar_t * cvp)
{
	if (cvp->wanted) {
		(void) lwp_cond_signal(cvp);
	}
}

static void
_rt_cv_broadcast(condvar_t * cvp)
{
	if (cvp->wanted) {
		(void) lwp_cond_broadcast(cvp);
	}
}

void
_rt_mutex_enter(mutex_t * mp)
{
	if (!_lock_try(&mp->lock))
		lwp_mutex_lock(mp);
}

void
_rt_mutex_exit(mutex_t * mp)
{
	_lock_clear(&mp->lock);
	if (mp->wanted && _lock_try(&mp->lock))
		lwp_mutex_unlock(mp);
}

void
_rt_rw_enter(rwlock_t * rwlp, rw_type_t type)
{
	_rt_mutex_enter(&rwlp->rwlock);
	if (type == RW_READER) {
		while (rwlp->writer || rwlp->writewanted)
			(void) _rt_cv_wait(&rwlp->rcv, &rwlp->rwlock);
		rwlp->readers++;
	} else if (type == RW_WRITER) {
		if (rwlp->writewanted) {
			rwlp->writewanted++;
			(void) _rt_cv_wait(&rwlp->wcv, &rwlp->rwlock);
			rwlp->writewanted--;
		}
		while (rwlp->readers || rwlp->writer) {
			rwlp->writewanted++;
			(void) _rt_cv_wait(&rwlp->wcv, &rwlp->rwlock);
			rwlp->writewanted--;
		}
		rwlp->writer = 1;
	}
	_rt_mutex_exit(&rwlp->rwlock);
}

void
_rt_rw_exit(rwlock_t * rwlp)
{
	_rt_mutex_enter(&rwlp->rwlock);
	if (rwlp->writer == 1) {
		if (rwlp->writewanted > 0) {
			_rt_cv_signal(&rwlp->wcv);
		} else if (rwlp->writewanted == 0)
			_rt_cv_broadcast(&rwlp->rcv);
		rwlp->writer = 0;
	} else {
		rwlp->readers--;
		if (!(rwlp->readers) && rwlp->writewanted > 0) {
			_rt_cv_signal(&rwlp->wcv);
		}
	}
	_rt_mutex_exit(&rwlp->rwlock);
}


/*
 * If a returning system call fails (see SYSPANIC_ONERR in include/SYS.h)
 * we get here.  The error message is hard coded in case we get into more
 * problems trying to construct a message.
 */
void
_halt()
{
	_rtfprintf(1, "ld.so.1: internal: mutex syscall restart\n");
	/* LINTED */
	while (1)
		;
}
