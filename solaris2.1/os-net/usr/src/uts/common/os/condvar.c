/*
 * Copyright (c) 1991, Sun Microsystems, Inc.
 *
 * This file contains the intrinsic condition variable routines.
 */

#pragma ident	"@(#)condvar.c	1.18	92/08/28 SMI"

#include	<sys/thread.h>
#include	<sys/proc.h>
#include	<sys/debug.h>
#include	<sys/debug/debug.h>
#include	<sys/cmn_err.h>
#include	<sys/t_lock.h>
#include	<sys/systm.h>
#include	<sys/kmem.h>
#include	<sys/tblock.h>
#include	<sys/sleepq.h>
#include	<sys/kmem.h>

extern char *panicstr;
extern void panic_hook();

/*
 * condition variables are built from a standard set of routines
 * defined in file "t_misc.o". the t_block routine blocks a thread
 * on a wchan. the t_release routine puts a blocked thread back on
 * a dispatch queue. these routines must be down under the scheduler's
 * mutex.
 */

void
cv_wait(kcondvar_t *cvp, kmutex_t *lp)
{
	int s;

	if (panicstr) {
		panic_hook();
		return;
	};

	s = sched_lock();
	t_block((caddr_t)cvp, &cvp->waiters, SOBJ_CV);
	sched_unlock(s);
	mutex_exit(lp);
	swtch();
	mutex_enter(lp);
}


/*
 * Same as cv_wait except the thread will unblock at 'tim'
 * (an absolute time) if it hasn't already unblocked.
 *
 * Returns the amount of time left from the original 'tim' value
 * when it was unblocked.
 */
int
cv_timedwait(kcondvar_t *cvp, kmutex_t *lp, long tim)
{
	int		s;
	int		id;
	int		timeleft;

	if (panicstr) {
		panic_hook();
		return (0);
	}
	if (tim <= lbolt)
		return (0);
	id = realtime_timeout(setrun, (caddr_t)curthread, tim - lbolt);
	s = sched_lock();
	t_block((caddr_t)cvp, &cvp->waiters, SOBJ_CV);
	sched_unlock(s);
	mutex_exit(lp);
	if (tim <= lbolt)
		setrun(curthread);
	swtch();
	timeleft = untimeout(id);
	mutex_enter(lp);
	return (timeleft);
}

/* ARGSUSED */
void
cv_init(kcondvar_t *cvp, char *name, kcv_type_t type, void *arg)
{
	switch (type) {

	case CV_DEFAULT:
	case CV_DRIVER:
		cvp->waiters = 0;
		break;
	default:
		cmn_err(CE_PANIC, "cv_init: bad type %d", type);
		break;
	}
}

/*
 * cv_destroy is not currently needed, but is part of the DDI.
 * This is in case cv_init ever needs to allocate something for a cv.
 */
/* ARGSUSED */
void
cv_destroy(kcondvar_t *cvp)
{
}

void
cv_signal(kcondvar_t *cvp)
{
	int s;

	if (cvp->waiters != 0) {
		s = sched_lock();
		(void) t_release(&cvp->waiters, QOBJ_CV);
		sched_unlock(s);
	}
}

void
cv_broadcast(kcondvar_t *cvp)
{
	int s;

	if (cvp->waiters != 0) {
		s = sched_lock();
		t_release_all(&cvp->waiters, QOBJ_CV);
		sched_unlock(s);
	}
}

int
cv_wait_sig(kcondvar_t *cvp, kmutex_t *lp)
{
	register kthread_t *t = curthread;
	register proc_t *p = ttoproc(t);
	register klwp_t *lwp = ttolwp(t);
	int rval = 1;
	int s;

	if (panicstr) {
		panic_hook();
		return (rval);
	}

	if (lwp == NULL) {
		cv_wait(cvp, lp);
		return (rval);
	}

	sigwaiting_check(lp);
	s = sched_lock();
	t_block_sig((caddr_t)cvp, &cvp->waiters, SOBJ_CV);
	lwp->lwp_asleep = 1;
	lwp->lwp_sysabort = 0;
	sched_unlock(s);
	mutex_exit(lp);
	if (ISSIG(t, JUSTLOOKING) || ISHOLD(p))
		setrun(t);
	/* ASSERT(no locks are held) */
	swtch();
	if (ISSIG(t, FORREAL) || lwp->lwp_sysabort || ISHOLD(p))
		rval = 0;
	lwp->lwp_asleep = 0;
	lwp->lwp_sysabort = 0;
	mutex_enter(lp);
	return (rval);
}

/*
 * Allocation routine allows drivers to be binary compatible even
 * if the size of kcondvar_t changes.  This will be part of the Sun DDI.
 */
kcondvar_t *
cv_alloc(char *name, kcv_type_t type, void *arg)
{
	register kcondvar_t *cv;

	cv = (kcondvar_t *)kmem_alloc(sizeof (kcondvar_t), KM_SLEEP);
	cv_init(cv, name, type, arg);
	return (cv);
}

void
cv_free(kcondvar_t *cv)
{
	kmem_free((caddr_t)cv, sizeof (kcondvar_t));
}

/*
 * Currently, we don't have a good way of determining
 * the "owner" of a condition variable, since ownership
 * for these objects is generally a very vague concept.
 * So just say, "no owner."
 */
kthread_t *
cv_owner(kcondvar_t *cv)
{
	return ((kthread_t *)NULL);
}	/* end of cv_owner */
