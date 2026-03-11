/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)prioinherit.c	1.8	92/07/14 SMI"

#include <sys/param.h>
#include <sys/t_lock.h>
#include <sys/sysmacros.h>
#include <sys/systm.h>
#include <sys/thread.h>
#include <sys/reboot.h>
#include <sys/debug.h>
#include <sys/debug/debug.h>
#include <sys/disp.h>
#include <sys/cpuvar.h>
#include <sys/pirec.h>
#include <sys/sleepq.h>
#include <sys/tblock.h>
#include <sys/prioinherit.h>

#ifdef	PISTATS

typedef struct pi_stats
{
	u_int	pi_inversions;
	u_int	pi_expostfacto;
	u_int	pi_onrunq;
	u_int	pi_onsleepq;
	u_int	pi_running;
} pi_stats_t;

pi_stats_t	pi_stats =
	{ 0, 0, 0, 0, 0 };
#endif	/* PISTATS */

static void	pi_on(kthread_t *, pri_t);
static void	pi_cancel(kthread_t *);
static void	pi_enqueue(kthread_t *);
static int	pi_dequeue(kthread_t *);

/*
 * Operations to perform when a thread wishes to
 * "will" its dispatch priority to all the threads
 * blocking it, directly or indirectly.
 *
 * This is generally called by a thread that has
 * already inserted itself into the turnstile/sleepq
 * for a particular synchronization object and is
 * about to call swtch().
 *
 * We save information in the thread structure about
 * the synchronization object we are blocking on, so
 * that the priority inheritance mechanisms can get
 * it to resolve indirect blocking scenarios.
 *
 * If the synchronization object is "priority inverted"
 * (i.e., the assigned priority of the thread holding
 * the synchronization object is less than the dispatch
 * priority of the requesting thread), we apply priority
 * inheritance to the thread holding the synchronization
 * object, and potentially do the same for every thread
 * in the blocking chain.
 */

void
pi_willto(kthread_t *blocked)
{
	register kthread_t	*blocking;

	/*
	 * Get a pointer to the thread that is blocking
	 * the execution of "blocked".
	 */
	blocking = SOBJ_OWNER(blocked->t_sobj_type, blocked->t_wchan);
	/*
	 * Follow the blocking chain to its end.
	 */
	while ((blocked != NULL) && (blocking != NULL))
	{
		pri_t		disp_pri;
		turnstile_id_t	tstile_id;
		pirec_t		*p;

		/*
		 * Assert that we don't have a cyclic
		 * blocking chain.
		 */
		ASSERT(curthread != blocking);

		disp_pri = DISP_PRIO(blocked);

		/*
		 * If "blocking" is not priority inverted
		 * with respect to "blocked", then we don't
		 * need to follow the blocking chain any
		 * farther--so let's bail out.
		 */
		if (disp_pri <= ASSIGNED_PRIO(blocking))
			return;
#ifdef	PISTATS
		++pi_stats.pi_inversions;
#endif	/* PISTATS */
		tstile_id = *blocked->t_tstile_id;
		if (tstile_prio_inverted(tstile_id))
			tstile_raisepri(tstile_id, disp_pri);
		else tstile_setinv(tstile_id, blocking, disp_pri);
		pi_on(blocking, disp_pri);
		blocked = blocking;
		blocking = SOBJ_OWNER(blocking->t_sobj_type, blocking->t_wchan);
	}
}	/* end of pi_willto */


/*
 * Ex post facto priority inheritance. When a thread
 * acquires a synchronization object on which there
 * are other threads already blocked, priority inversion
 * can occur. We provide a mechanism for letting the
 * acquiring thread inherit from the blocked threads,
 * when necessary.
 *
 * Calling pi_inheritfrom() makes thread "t" inherit a
 * dispatch (effective) priority equal to the maximum
 * dispatch priority of all the threads waiting in the
 * sleep queues of "tstile_id."
 *
 * Note that it is possible that "t" may already have
 * an inherited priority.
 *
 * It is assumed that "t" doesn't already have a pirec_t
 * structure for the lock that contains "tstile_id" in its list
 * of priority inverted locks.
 *
 * Thus, no checks need to be made to see whether this lock
 * is already in t's pirec_t list.
 */
void
pi_inheritfrom(kthread_t *t, turnstile_id_t tstile_id)
{
	pri_t	disp_pri;
	pirec_t	*p;

	disp_pri = tstile_maxpri(tstile_id);
	if (disp_pri > ASSIGNED_PRIO(t))
	{
#ifdef	PISTATS
		++pi_stats.pi_inversions;
		++pi_stats.pi_expostfacto;
#endif	/* PISTATS */
		tstile_setinv(tstile_id, t, disp_pri);
		pi_on(t, disp_pri);
	}
}	/* end of pi_inheritfrom */

/*
 * Operations to perform when we wish to cancel
 * any priority inheritance that a thread may
 * have obtained via a particular synchronization
 * object.
 *
 * This primitive is generally called when a thread
 * is releasing a synchronization object.
 *
 * The operations are:
 *
 * o Clear the pirec_t structure in the turnstile_t,
 *   so that the synchronization object being released
 *   is no longer marked as "priority inverted."
 *
 * o Remove the pirec_t structure from the releasing
 *   thread's ("owner"'s) list of pirecs for held priority
 *   inverted synchronization objects. If this is the last
 *   pirec_t in the releasing thread's list, then cancel
 *   priority inheritance for the releasing thread.
 */
void
pi_waive(kthread_t *owner, turnstile_id_t tstile_id)
{
	pirec_t	*p = NULL;

	if (tstile_id == 0)
		return;
	if (owner == NULL)
	{
		ASSERT(tstile_inheritor(tstile_id) == NULL);
		return;
	}
	/*
	 * Clear the inheritance information attached to
	 * the synchronization object and the owning thread.
	 */
	tstile_clrinv(tstile_id, owner);
}	/* end of pi_waive */

/*
 * If some other thread is currently inheriting through
 * a synchronization object, change beneficiary to "owner".
 */
void
pi_amend(kthread_t *owner, turnstile_id_t tstile_id)
{
	kthread_t	*ot;

	if (tstile_id == 0)
		return;

	ot = tstile_inheritor(tstile_id);
	if (ot != owner)
	{
		if (ot != NULL)
			pi_waive(ot, tstile_id);
		pi_inheritfrom(owner, tstile_id);
	}
}	/* end of pi_amend */

/*
 * Return whether thread "t" is inheriting
 * a priority via the lock that contains the
 * sleep queue record "tstile_id."
 */
int
pi_inheritor(kthread_t *t, turnstile_id_t tstile_id)
{
	return (tstile_inheritor(tstile_id) == t);
}	/* end of pi_inheritor */

/*
 * The thread referenced by "blocking" owns
 * a priority inverted synchronization object.
 * Inform "blocking" of this condition by putting
 * a pirec_t in its priority-inverted s-obj. list.
 */
void
pi_setinv(kthread_t *blocking, pirec_t *p)
{
	if (blocking->t_prioinv == NULL)
	{
		blocking->t_prioinv = p->pi_forw = p->pi_back = p;
	} else pirec_insque(p, blocking->t_prioinv);
#ifdef PIREC_VERIFY
	pirec_verify(blocking->t_prioinv, blocking);
#endif /* PIREC_VERIFY */
}	/* end of pi_setinv */

/*
 * Clear the priority inheritance obtained by
 * "t" from holding the synchronization object
 * associated with "pirec."
 *
 * o Remove a pirec_t from thread "t"'s list of
 *   priority inverted locks.
 *
 * o If this is the last pirec_t in the thread's
 *   list, cancel priority inheritance for this
 *   thread.
 *
 * o Otherwise, traverse thread "t"'s pirec_t list,
 *   recalculating the thread's dispatch (effective)
 *   priority.
 */

void
pi_clrinv(kthread_t *t, pirec_t *p)
{
	int		on_queue;
	kthread_t	*ot;

	ot = p->pi_owner;
	if (p->pi_forw == p)
	{
		on_queue = pi_dequeue(ot);
		pi_cancel(ot);
		if (on_queue)
			pi_enqueue(ot);
	}
	else
	{
		pri_t		disp_pri;

		if (ot->t_prioinv == p)
			ot->t_prioinv = p->pi_forw;
		pirec_remque(p);
		disp_pri = pirec_calcpri(ot->t_prioinv, ot->t_pri);
		if (disp_pri != DISP_PRIO(ot))
		{
			on_queue = pi_dequeue(ot);
			ot->t_epri = disp_pri;
			if (on_queue)
				pi_enqueue(ot);
		}
	}
	pirec_clear(p);
#ifdef PIREC_VERIFY
	if (ot->t_prioinv != NULL)
		pirec_verify(ot->t_prioinv, ot);
#endif /* PIREC_VERIFY */
	if (DISP_PRIO(ot) < maxrunpri)
		cpu_surrender(ot);
}	/* end of pi_clrinv */

/*
 * Thread "t" is priority-inverted.
 *
 * o Let "t" inherit the priority "disp_pri" if
 *   the current dispatch priority of "t" is less
 *   than "disp_pri".
 *
 * o If "t" is on a queue (dispq, sleepq) somewhere,
 *   move "t" to the the appropriate queue/position
 *   in the queue.
 */
static void
pi_on(kthread_t *t, pri_t disp_pri)
{
	if (disp_pri > DISP_PRIO(t))
	{
		int	on_queue;

		on_queue = pi_dequeue(t);
		t->t_epri = disp_pri;
		t->t_schedflag |= T_INHERITED;
		if (on_queue)
			pi_enqueue(t);
	} else t->t_schedflag |= T_INHERITED;
}	/* end of pi_on */

/*
 * Cancel priority inheritance for thread "t"
 *
 * We assume that t's list of pirec_t's has
 * been already deleted.
 */
static void
pi_cancel(kthread_t *t)
{
	t->t_prioinv = NULL;
	t->t_schedflag &= ~T_INHERITED;
	t->t_epri = 0;
}	/* end of pi_cancel */

/*
 * Called when we are changing the dispatch (effective)
 * priority of a thread.
 *
 * If the thread has a t_state value that indicates it belongs
 * in a priority based queue (sleep queue/dispatch queue),
 * insert the thread in the queue/queue position appropriate
 * to the thread's dispatch priority.
 */
static void
pi_enqueue(kthread_t	*t)
{
	switch (t->t_state)
	{
		case TS_SLEEP:
			tstile_insert(*t->t_tstile_id, (qobj_t)t->t_qnum, t);
			break;
		case TS_RUN:
			setbackdq(t);
			break;
		case TS_ONPROC:
		default:
			break;
	}
}	/* end of pi_enqueue */

/*
 * Called when we are changing the dispatch (effective)
 * priority of a thread.
 *
 * If the thread has a t_state value that indicates it is
 * in a priority based queue (sleep queue/dispatch queue),
 * remove the thread from its current queue/queue position.
 * The thread will be requeued after its dispatch priority
 * has been modified.
 */
static int
pi_dequeue(kthread_t	*t)
{
	int	result;

	switch (t->t_state)
	{
		case TS_SLEEP:
#ifdef	PISTATS
			++pi_stats.pi_onsleepq;
#endif	/* PISTATS */
			return (tstile_deq(t));
		case TS_RUN:
#ifdef	PISTATS
			++pi_stats.pi_onrunq;
#endif	/* PISTATS */
			result = dispdeq(t);
			ASSERT(result == B_TRUE);
			return (1);
		case TS_ONPROC:
#ifdef	PISTATS
			++pi_stats.pi_running;
#endif	/* PISTATS */
		default:
			return (0);
	}
}	/* end of pi_dequeue */
