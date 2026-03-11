#pragma ident	"@(#)semaphore.c	1.13	92/08/28 SMI"
/*
 * This file contains the semaphore operations.
 */

#include <sys/param.h>
#include <sys/types.h>
#include <sys/t_lock.h>
#include <sys/thread.h>
#include <sys/proc.h>
#include <sys/cmn_err.h>
#include <sys/tblock.h>

extern char *panicstr;
extern void panic_hook();

/* ARGSUSED */
void
sema_init(sp, count, name, type, arg)
	ksema_t *sp;
	unsigned int count;
	char *name;
	ksema_type_t type;
	void *arg;
{
	sp->type = (unsigned char)type;

	switch (type) {

	case SEMA_DEFAULT:
	case SEMA_DRIVER:
		sp->count = count;
		sp->waiters = 0;
		break;

	default:
		cmn_err(CE_PANIC, "sema_init: bad type %d, sema = 0x%x\n",
				type, sp);
		break;
	}
}

void
sema_destroy(sp)
	ksema_t *sp;
{
}

/*
 * the semaphore is granted when the semaphore's
 * count is greater than zero and blocks when equal
 * to zero.
 */
void
sema_p(sp)
	ksema_t *sp;
{
	int s;


	s = sched_lock();
	if (sp->count-- > 0)
		sched_unlock(s);
	else {
		if (panicstr) {
			sched_unlock(s);
			panic_hook();
			return;
		}
		t_block((caddr_t)sp, &sp->waiters, SOBJ_SEM);
		sched_unlock(s);
		if (UNSAFE_DRIVER_LOCK_HELD()) {
			mutex_exit(&unsafe_driver);
			swtch();
			mutex_enter(&unsafe_driver);
		} else {
			swtch();
		}
	}
}

/*
 * similiar to sema_p except that it blocks at an interruptible
 * priority. if a signal is present then return 1 otherwise 0.
 *
 * XXX: THIS IS BROKEN. The semaphore count can become inconsistent when
 * the semaphore is interrupted.
 */
int
sema_p_sig(sp)
	ksema_t *sp;
{
	register kthread_t *t = curthread;
	register proc_t *p = ttoproc(t);
	register klwp_t *lwp = ttolwp(t);
	int s;


	if (lwp == NULL) {
		sema_p(sp);
		return (0);
	}

	s = sched_lock();
	sp->count--;
	while (sp->count < 0) {
		t_block_sig((caddr_t)sp, &sp->waiters, SOBJ_SEM);
		lwp->lwp_asleep = 1;
		lwp->lwp_sysabort = 0;
		sched_unlock(s);
		if (ISSIG(t, JUSTLOOKING) || ISHOLD(p))
			setrun(t);
		swtch();
		if (ISSIG(t, FORREAL) || lwp->lwp_sysabort || ISHOLD(p)) {
			lwp->lwp_asleep = 0;
			lwp->lwp_sysabort = 0;
			s = sched_lock();
			sp->count++;
			sched_unlock(s);
			return (1);
		}
		lwp->lwp_asleep = 0;
		s = sched_lock();
	}
	sched_unlock(s);
	return (0);
}

/*
 * the semaphore's count is incremented by one. a blocked thread
 * is awakened and re-tries to acquire the semaphore.
 */
void
sema_v(sp)
	ksema_t *sp;
{
	int s;


	s = sched_lock();
	if (panicstr) {
		sched_unlock(s);
		return;
	}
	if (sp->count++ < 0) {
		if (!t_release(&sp->waiters, QOBJ_SEM)) {
			sched_unlock(s);
			cmn_err(CE_PANIC, "sema_v");
		}
	}
	sched_unlock(s);
}

/*
 * try to acquire the semaphore. if the semaphore is greater than
 * zero, then semaphore is granted and returns 1. otherwise return
 * 0.
 */
int
sema_tryp(sp)
	ksema_t *sp;
{
	int 	s;
	int	gotit = 0;

	s = sched_lock();
	if (sp->count > 0) {
		sp->count--;
		gotit = 1;
	}
	sched_unlock(s);
	return (gotit);
}

sema_held(ksema_t *sp)
{
	if (panicstr)
		return (1);
	else
		return (sp->count <= 0);
}

/*
 * Currently, we don't have a good way of determining
 * the "owner" of a semaphore, since ownership
 * for these objects is generally a very vague concept.
 * So just say, "no owner."
 */
kthread_t *
sema_owner(ksema_t *cv)
{
	return ((kthread_t *)NULL);
}	/* end of sema_owner */
