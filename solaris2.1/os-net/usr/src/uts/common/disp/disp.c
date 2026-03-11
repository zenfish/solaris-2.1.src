/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#pragma ident	"@(#)disp.c	1.36	92/08/28 SMI"	/* from SVr4.0 1.30 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/psw.h>
#include <sys/sysmacros.h>
#include <sys/signal.h>
#include <sys/user.h>
#include <sys/immu.h>
#include <sys/systm.h>
#include <sys/sysinfo.h>
#include <sys/var.h>
#include <sys/errno.h>
#include <sys/cmn_err.h>
#include <sys/cred.h>
#include <sys/proc.h>
#include <sys/procset.h>
#include <sys/debug.h>
#include <sys/inline.h>
#include <sys/priocntl.h>
#include <sys/disp.h>
#include <sys/class.h>
#include <sys/bitmap.h>
#include <sys/kmem.h>
#include <sys/cpuvar.h>
#include <sys/modctl.h>
#include <sys/tblock.h>
#include <sys/vtrace.h>

#include <vm/as.h>

#ifdef DEBUG
int idlecntdown = 60;
#endif

int		npwakecnt;	/* count of npwakeups since last pswtch() */
int		maxrunpri;	/* priority of highest priority active queue */
pri_t		kpreemptpri;	/* priority where kernel preemption applies */
pri_t		intr_pri;	/* interrupt thread priority base level */

int		switching;	/* Flag set while in pswtch function */

ulong	*dqactmap;		/* bitmap to keep track of active disp queues */
dispq_t	*dispq;			/* ptr to array of disp queues indexed by pri */
int	nrunnable;		/* total number of runnable threads */
int	nswapped;		/* total number of swapped threads on runq */
u_int	runrun_mask;		/* bit on if cpu has something runnable */

#ifdef MP
u_int	last_idle_cpu = 0;
#endif MP

#if	0
/*
 * Macro to test thread's ability to run on the current CPU.
 * Returns non-zero if the current CPU is suitable.
 */
#define	cpu_affinity(tp)  (tp->t_affinity & (1 << CPU->cpu_id))
#endif

id_t	initcid;


/*
 * Scheduler Initialization
 * 	Called with NULL the first time to initialize all loaded classes,
 *	called with class pointer to initialize for a newly loaded class.
 */
void
dispinit(clp)
	sclass_t *	clp;
{
	register id_t	cid;
	register pri_t	maxglobpri;
	pri_t		cl_maxglobpri;
	int		oldnglobpris;
	int		newnglobpris;
	int		s;

	maxglobpri = -1;
	oldnglobpris = 0;

	/*
	 * Call the class specific initialization functions. We pass the size
	 * of a class specific parameter buffer to each of the initialization
	 * functions to try to catch problems with backward compatibility of
	 * class modules.  For example a new class module running on an old
	 * system which didn't provide sufficiently large parameter buffers
	 * would be bad news.  Class initialization modules can check for
	 * this and take action if they detect a problem.
	 */
	if (clp == NULL) {
		for (cid = 0; cid < nclass; cid++) {
			if (sclass[cid].cl_name[0] == '\0')
				continue;	/* skip this one */

			(*sclass[cid].cl_init)(cid, PC_CLPARMSZ,
			    &sclass[cid].cl_funcs, &cl_maxglobpri);
			if (cl_maxglobpri > maxglobpri)
				maxglobpri = cl_maxglobpri;
		}
		kpreemptpri = (pri_t)v.v_maxsyspri + 1;
		if (maxglobpri == -1)
			return;
	} else {
		maxglobpri = (pri_t)(v.v_nglobpris - LOCK_LEVEL - 1);
		(*clp->cl_init)(clp - sclass, PC_CLPARMSZ, &clp->cl_funcs,
		    &cl_maxglobpri);
		if (cl_maxglobpri > maxglobpri)
			maxglobpri = cl_maxglobpri;

		/*
		 * Save old queue information.  If we're initializing a new
		 * scheduling class which has just been loaded, then
		 * the size of the dispq may have changed.  We need to handle
		 * that here.
		 */
		oldnglobpris = v.v_nglobpris;
	}

	newnglobpris = maxglobpri + 1 + LOCK_LEVEL;

	if (newnglobpris > oldnglobpris) {
		dispq_t *	olddispq;
		dispq_t *	newdispq;
		ulong *		olddqactmap;
		ulong *		newdqactmap;

		/*
		 * Allocate memory for the dispatcher queue headers
		 * and the active queue bitmap.
		 */
		if ((newdispq = (dispq_t *)kmem_zalloc(newnglobpris *
		    sizeof (dispq_t), KM_NOSLEEP)) == NULL)
			cmn_err(CE_PANIC,
			    "Can't allocate memory for dispatcher queues.");

		if ((newdqactmap = (ulong *)kmem_zalloc(((newnglobpris /
		    BT_NBIPUL) + 1) * sizeof (long), KM_NOSLEEP)) == NULL)
			cmn_err(CE_PANIC,
			    "Can't allocate memory for dispq active map.");

		/*
		 * We just loaded a new scheduler class and this
		 * has changed v.v_nglobpris.  We need to copy the
		 * old structures to the new and free the old.
		 * XXX watch out if the structures have shrunk in
		 * size when unloading???
		 */
		s = sched_lock();
		olddispq = dispq;
		olddqactmap = dqactmap;
		if (olddispq != NULL) {
			bcopy((caddr_t)olddispq, (caddr_t)newdispq,
				oldnglobpris * sizeof (dispq_t));
			bcopy((caddr_t)olddqactmap, (caddr_t)newdqactmap,
				((oldnglobpris / BT_NBIPUL) + 1) *
				sizeof (long));
		}
		v.v_nglobpris = newnglobpris;
		dispq = newdispq;
		dqactmap = newdqactmap;
		sched_unlock(s);

		if (olddispq != NULL) {
			kmem_free(olddispq, oldnglobpris * sizeof (dispq_t));
			kmem_free(olddqactmap, ((oldnglobpris /
				BT_NBIPUL) + 1) * sizeof (long));
		}
		/*
		 * compute new interrupt thread base priority
		 */
		intr_pri = maxglobpri;
	}

	if (clp == NULL) {
		maxrunpri = -1;
		getcid(initclass, &initcid);
	}
}

#if defined(DEBUG)
static void
CHECK_RUNNABLE()
{
	register kthread_t	*tp;
	register int		n;
	register dispq_t	*dq;
	register dispq_t	*enddq;
	register int		maxpri = -1;
	register int		nrun = 0;

	for (dq = &dispq[0], enddq = &dispq[v.v_nglobpris]; dq < enddq; dq++) {
		ASSERT(dq->dq_sruncnt >= 0);
		for (n = 0, tp = dq->dq_first; tp != NULL; tp = tp->t_link) {
			ASSERT(tp->t_state == TS_RUN);
			if (tp->t_schedflag & TLOAD)
				n++;
		}
		ASSERT(n == dq->dq_sruncnt);
		if (n) {
			nrun += n;
			maxpri = dq - &dispq[0];
		}
	}
	ASSERT(nrun == nrunnable && maxpri == maxrunpri);
}
#else
#	define	CHECK_RUNNABLE()
#endif


void
idle()
{
	struct cpu	*cp = CPU;

#ifdef MP
	set_last_idle_cpu();
#endif

	for (;;) {
		if (CPU_IN_SET(runrun_mask, cp->cpu_id) &&
		    !(cp->cpu_flags & CPU_QUIESCED)) {
			swtch();
		}
	}
}

/*
 * Preempt the currently running thread in favor of the highest
 * priority thread.  The class of the current thread controls
 * where it goes on the dispatcher queues. If panicking, turn
 * preemption off.
 */
void
preempt()
{
	register kthread_t *t = curthread;
	register klwp_t *lwp = ttolwp(curthread);
	int s;

	if (panicstr)
		return;

	TRACE_0 (TR_FAC_DISP, TR_PREEMPT_START, "preempt_start");
	s = sched_lock();
	ASSERT(t->t_state == TS_ONPROC);
	t->t_state = TS_RUN;
	if (lwp != NULL)
		lwp->lwp_ru.nivcsw++;
	CL_PREEMPT(t);
	CPU->cpu_kprunrun = 0;
	CPU->cpu_runrun = 0;
	sched_unlock(s);
	TRACE_0 (TR_FAC_DISP, TR_PREEMPT_END, "preempt_end");
	swtch();
}

extern kthread_id_t	thread_unpin();

kthread_id_t
disp()
{
	register kthread_id_t	tp;
	register kthread_id_t	prev;
	register dispq_t	*dq;
	register int		maxrunword;
	register struct cpu	*cpup;
	int			pri;
	int			drunnable;
	static int		skip_locked(kthread_id_t);


	ASSERT(SCHEDLOCK_HELD());

	TRACE_0 (TR_FAC_DISP, TR_DISP_START, "disp_start");
	switching = 1;

	/*
	 * Find the highest priority loaded, runnable thread.
	 */
	cpup = CPU;
	cpup->cpu_runrun = cpup->cpu_kprunrun = npwakecnt = 0;
	cpup->cpu_chosen_level = -1;
	if (maxrunpri == -1 || (cpup->cpu_flags & CPU_QUIESCED)) {
		CPUSET_DEL(runrun_mask, cpup->cpu_id);
		TRACE_3 (TR_FAC_DISP, TR_DISP_END,
			"disp_end:pri %d tid %x (%T)",
			-1, cpup->cpu_idle_thread, cpup->cpu_idle_thread);
		cpup->cpu_idle_thread->t_state = TS_ONPROC;
		return ((cpup->cpu_dispthread = cpup->cpu_idle_thread));
	}
	dq = &dispq[maxrunpri];
	tp = dq->dq_first;
	drunnable = dq->dq_sruncnt;
	pri = maxrunpri;

	ASSERT(tp != NULL);
again:
	while (!(tp->t_schedflag & TLOAD)) {
		prev = tp;
		tp = tp->t_link;
		ASSERT(tp != NULL);
	}

	/*
	 * If "t_lock" is set, it implies that the thread is still
	 * in the process of giving up the CPU, and hence is not a
	 * good candidate to select (the field is cleared in resume).
	 */
	if (!cpu_affinity(tp, CPU) ||
	    (LOCK_HELD(&tp->t_lock) && tp != curthread && skip_locked(tp))) {
		ASSERT(tp->t_affinity != 0);	/* some other CPU can run it */
		if (--drunnable != 0) {
			/*
			 * Get the next candidate from the same queue.
			 */
			prev = tp;
			tp = tp->t_link;
			ASSERT(tp != NULL);
		} else {		/* search next highest queue */
			int	word;
			int	mask;

			maxrunword = pri >> BT_ULSHIFT;
			mask = BT_BIW(pri) - 1;
			word = dqactmap[maxrunword];

			/*
			 * Temporarily mask out all priorities above "pri"
			 * in the word before searching the bitmap.
			 */
			dqactmap[maxrunword] &= mask;
			bt_gethighbit(dqactmap, maxrunword, &pri);
			dqactmap[maxrunword] = word;

			/*
			 * Return idle thread if there aren't any
			 * other threads to run.
			 */
			if (pri == -1) {
				CPUSET_DEL(runrun_mask, cpup->cpu_id);
				cpup->cpu_idle_thread->t_state = TS_ONPROC;
				return (cpup->cpu_dispthread =
					cpup->cpu_idle_thread);
			}
			dq = &dispq[pri];
			tp = dq->dq_first;
			drunnable = dq->dq_sruncnt;
			ASSERT(tp != NULL);
		}
		goto again;
	}

	/*
	 * Past this point we have a candidate but its priority may
	 * not be maxrunpri because the first thread chosen on dispq[maxrunpri]
	 * may not have had a matching affinity.
	 *
	 * Found it so remove it from queue.
	 */
	if (tp == dq->dq_first) {

		/*
		 * We are dequeuing the first thread on the list.
		 * Check for creating a null list.
		 */
		if ((dq->dq_first = tp->t_link) == NULL)
			dq->dq_last = NULL;
	} else {

		/*
		 * We are not dequeuing the first thread on the list.
		 * Check for dequeuing the last one.
		 */
		if ((prev->t_link = tp->t_link) == NULL)
			dq->dq_last = prev;
	}
	nrunnable--;

	/*
	 * If runcnt == 0, bit still needs to be turned off in dqactmap.
	 * If nrunnable != 0 and pri == maxrunpri, then we just took the
	 * last runnable thread off the highest queue, so recompute maxrunpri.
	 */
	if (--dq->dq_sruncnt == 0) {
		maxrunword = pri >> BT_ULSHIFT;
		dqactmap[maxrunword] &= ~BT_BIW(pri);
		if (nrunnable == 0)
			maxrunpri = -1;
		else if (pri == maxrunpri)
			bt_gethighbit(dqactmap, maxrunword, &maxrunpri);
	}

	tp->t_state = TS_ONPROC;
	CPU->cpu_dispthread = tp;
	tp->t_link = 0;

	if (ttolwp(tp) != NULL)
		restore_mstate(tp);
	switching = 0;
	/* CHECK_RUNNABLE(); */
	ASSERT(tp != NULL);
	ASSERT(cpu_affinity(tp, CPU));
	TRACE_3 (TR_FAC_DISP, TR_DISP_END,
		"disp_end:pri %d tid %x (%T)", pri, tp, tp);
	return (tp);
}

/*
 * mark a skipped thread so that resume will force cpu_rechoose()
 */
static int
skip_locked(kthread_id_t tp)
{
	(void) lock_try(&tp->t_dispskip);
	if (LOCK_HELD(&tp->t_lock))
		return (1);
	tp->t_dispskip = 0;
	return (0);
}

/*
 * swtch()
 */
void
swtch()
{
	register kthread_id_t	t = curthread;
	register kthread_id_t	next;
	register int		s;
	register int		lock_held;
	extern	kthread_id_t	thread_unpin();

	TRACE_0 (TR_FAC_DISP, TR_SWTCH_START, "swtch_start");
	s = sched_lock();
	CPU_STAT_ADDQ(CPU, cpu_sysinfo.pswitch, 1);
	ASSERT(CPU->cpu_on_intr == 0);	/* not called from with PIL > 10 */
	if (t->t_intr != NULL) {
		/*
		 * We are an interrupt thread.  Setup and return
		 * the interrupted thread to be resumed.
		 */
		next = thread_unpin();
		lock_held = 1;
	} else {
		register proc_t * p;

		/*
		 * Thread is now safe to swap out.
		 */
		t->t_schedflag |= TSWAPOK;
		next = disp();
		lock_held = 0;
		next->t_schedflag &= ~TSWAPOK;
		ASSERT(next->t_schedflag & TLOAD);
	}
	sched_unlock(s);
	if (next != curthread) {
extern int IGNORE_KERNEL_PREEMPTION;
		/*
		 * splhigh since resume() is not re-entrant on the same CPU.
		 * XXX - spl8() maybe needed to prevent cross-calls?
		 */
		(void) splhigh();
		/*
		 * if a kernel preemption request appeared between
		 *	the sched_unlock and the splhigh,
		 *	set soft interrupt to force preemption after resume
		 */
if (!IGNORE_KERNEL_PREEMPTION)
		if (CPU->cpu_kprunrun && !panicstr)
			siron();
		TRACE_0 (TR_FAC_DISP, TR_RESUME_START, "resume_start");
		resume(next, lock_held);
		/*
		 * The TR_RESUME_END and TR_SWTCH_END trace points appear
		 * at the end of resume(), because we may not return here
		 */
	} else {
		TRACE_0 (TR_FAC_DISP, TR_SWTCH_END, "swtch_end");
	}
}

/*
 * Put the specified thread on the back of the dispatcher
 * queue corresponding to its current priority.
 */
void
setbackdq(tp)
	register kthread_id_t	tp;
{
	register dispq_t	*dq;
#ifdef DEBUG
	register kthread_id_t	rp;
#endif
	register int		tpri;

	ASSERT(SCHEDLOCK_HELD());
	ASSERT(tp->t_state == TS_RUN);
	ASSERT((tp->t_flag & (TXSTART|TPSTART|TCSTART)) == 0);

	if (hrtiszero(&tp->t_waitrq))
		tp->t_waitrq = gethrtime();

#ifdef DEBUG
	for (dq = &dispq[0]; dq < &dispq[v.v_nglobpris]; dq++) {
		ASSERT(dq->dq_last == NULL || dq->dq_last->t_link == NULL);
		for (rp = dq->dq_first; rp; rp = rp->t_link) {
			if (tp == rp)
				cmn_err(CE_PANIC, "setbackdq - thread on q.");
		}
	}
#endif
	tpri = DISP_PRIO(tp);

	TRACE_3 (TR_FAC_DISP, TR_BACKQ, "setbackdq:pri %d tid %x (%T)",
		tpri, tp, tp);

	ASSERT(tpri >= 0 && tpri < v.v_nglobpris);
	dq = &dispq[tpri];
	if (dq->dq_last == NULL) {
		ASSERT(dq->dq_first == NULL);
		tp->t_link = NULL;
		dq->dq_first = dq->dq_last = tp;
	} else {
		ASSERT(dq->dq_first != NULL);
		tp->t_link = NULL;
		dq->dq_last->t_link = tp;
		dq->dq_last = tp;
	}

	if (tp->t_schedflag & TLOAD) {
		nrunnable++;
		runrun_mask |= tp->t_affinity;
		if (++dq->dq_sruncnt == 1) {
			BT_SET(dqactmap, tpri);
			if (tpri > maxrunpri)
				maxrunpri = tpri;
		}
		cpu_choose(tp);
	} else {
		/* kick the scheduler */
		if (t0.t_state == TS_STOPPED) {
			t0.t_state = TS_RUN;
			runin = runout = 0;
			setfrontdq(&t0);
		}
	}
	/* CHECK_RUNNABLE(); */
}


/*
 * Put the specified thread on the front of the dispatcher
 * queue corresponding to its current priority.
 */
void
setfrontdq(tp)
	register kthread_id_t	tp;
{
	register dispq_t	*dq;
#ifdef DEBUG
	register kthread_id_t	rp;
#endif
	register int		tpri;

	ASSERT(SCHEDLOCK_HELD());
	ASSERT(tp->t_state == TS_RUN);
	ASSERT((tp->t_flag & (TXSTART|TPSTART|TCSTART)) == 0);

	if (hrtiszero(&tp->t_waitrq))
		tp->t_waitrq = gethrtime();

#ifdef DEBUG
	for (dq = &dispq[0]; dq < &dispq[v.v_nglobpris]; dq++) {
		ASSERT(dq->dq_last == NULL || dq->dq_last->t_link == NULL);
		for (rp = dq->dq_first; rp; rp = rp->t_link) {
			if (tp == rp)
				cmn_err(CE_PANIC, "setfrontdq - thread on q.");
		}
	}
#endif
	tpri = DISP_PRIO(tp);

	TRACE_3 (TR_FAC_DISP, TR_FRONTQ, "setfrontdq:pri %d tid %x (%T)",
		tpri, tp, tp);

	ASSERT(tpri >= 0 && tpri < v.v_nglobpris);
	dq = &dispq[tpri];
	if (dq->dq_first == NULL) {
		ASSERT(dq->dq_last == NULL);
		tp->t_link = NULL;
		dq->dq_first = dq->dq_last = tp;
	} else {
		ASSERT(dq->dq_last != NULL);
		tp->t_link = dq->dq_first;
		dq->dq_first = tp;
	}

	if (tp->t_schedflag & TLOAD) {
		nrunnable++;
		runrun_mask |= tp->t_affinity;
		if (++dq->dq_sruncnt == 1) {
			BT_SET(dqactmap, tpri);
			if (tpri > maxrunpri)
				maxrunpri = tpri;
		}
		cpu_choose(tp);
	} else {
		/* kick the scheduler */
		if (t0.t_state == TS_STOPPED) {
			t0.t_state = TS_RUN;
			runin = runout = 0;
			setfrontdq(&t0);
		}
	}
	/* CHECK_RUNNABLE(); */
}


/*
 * Remove a thread from the dispatcher queue if it is on it.
 * It is not an error if it is not found but we return whether
 * or not it was found in case the caller wants to check.
 */
boolean_t
dispdeq(tp)
register kthread_id_t	tp;
{
	register dispq_t	*dq;
	register kthread_id_t	rp;
	register kthread_id_t	trp;
	register int		tpri;

	ASSERT(SCHEDLOCK_HELD());

	if (tp->t_state != TS_RUN)
		return (B_FALSE);

	tpri = DISP_PRIO(tp);
	ASSERT(tpri <= v.v_nglobpris);

	dq = &dispq[tpri];
	rp = dq->dq_first;
	trp = NULL;

	ASSERT(dq->dq_last == NULL || dq->dq_last->t_link == NULL);

	while (rp != tp && rp != NULL) {
		trp = rp;
		rp = trp->t_link;
	}
	if (rp == NULL) {

#ifdef DEBUG
/*
		for (dq = &dispq[0]; dq < &dispq[v.v_nglobpris]; dq++) {
			ASSERT(dq->dq_last == NULL ||
				dq->dq_last->t_link == NULL);
			for (rp = dq->dq_first; rp; rp = rp->t_link) {
				if (tp == rp)
					cmn_err(CE_PANIC,
					"dispdeq - thread %x on wrong q %x.",
						tp, dq);
			}
		}
*/
#endif
		return (B_FALSE);
	}

	/*
	 * Found it so remove it from queue.
	 */
	ASSERT(dq - dispq == DISP_PRIO(rp));

	if (trp == NULL) {

		/*
		 * We are dequeueing the first thread on the list.
		 * Check for creating a null list.
		 */
		if ((dq->dq_first = rp->t_link) == NULL)
			dq->dq_last = NULL;
	} else {

		/*
		 * We are not dequeueing the first thread on the list.
		 * Check for dequeueing the last one.
		 */
		if ((trp->t_link = rp->t_link) == NULL)
			dq->dq_last = trp;
	}

	if (rp->t_schedflag & TLOAD) {
		nrunnable--;
		if (--dq->dq_sruncnt == 0) {
			dqactmap[tpri >> BT_ULSHIFT] &= ~BT_BIW(tpri);
			if (nrunnable == 0)
				maxrunpri = -1;
			else if (tpri == maxrunpri)
				bt_gethighbit(dqactmap, maxrunpri >> BT_ULSHIFT,
				    &maxrunpri);
		}
	}
	/* CHECK_RUNNABLE(); */

	return (B_TRUE);
}


/*
 * dq_sruninc and dq_srundec are public functions for
 * incrementing/decrementing the sruncnts when a thread on
 * a dispatcher queue is made schedulable/unschedulable by
 * resetting the TLOAD flag.
 * The caller MUST set spl7() such that the operation which changes
 * the flag, the operation that checks the status of the thread to
 * determine if it's on a disp queue AND the call to this function
 * are one atomic operation with respect to interrupts.
 * We don't set spl7() only because we trust that the caller has.
 */
void
dq_sruninc(pri_t pri)
{
	register dispq_t	*dq;

	ASSERT(SCHEDLOCK_HELD());

	nrunnable++;
	dq = &dispq[pri];
	if (++dq->dq_sruncnt == 1) {
		BT_SET(dqactmap, pri);
		if (pri > maxrunpri)
			maxrunpri = pri;
	}
	/* CHECK_RUNNABLE(); */
}


/*
 * See comment on calling conventions above.
 */
void
dq_srundec(pri_t pri)
{
	register dispq_t	*dq;

	ASSERT(SCHEDLOCK_HELD());

	nrunnable--;
	dq = &dispq[pri];
	if (--dq->dq_sruncnt == 0) {
		dqactmap[pri >> BT_ULSHIFT] &= ~BT_BIW(pri);
		if (nrunnable == 0)
			maxrunpri = -1;
		else if (pri == maxrunpri)
			bt_gethighbit(dqactmap, maxrunpri >> BT_ULSHIFT,
			    &maxrunpri);
	}
	/* CHECK_RUNNABLE(); */
}

/*
 * Allocate a cid given a class name if one is not already allocated.
 * Returns 0 if the cid was already exists or if the allocation of a new
 * cid was successful. Nonzero return indicates error.
 */
int
alloc_cid(clname, cidp)
char	*clname;
id_t	*cidp;
{
	register sclass_t	*clp;
	extern kmutex_t		class_lock;

	/*
	 * If the clname doesn't already have a cid, allocate one.
	 */
	mutex_enter(&class_lock);
	if (getcidbyname(clname, cidp) != 0) {
		/*
		 * Allocate a class entry and a lock for it.
		 */
		for (clp = sclass; clp < &sclass[nclass]; clp++)
			if (clp->cl_name[0] == '\0' && clp->cl_lock == NULL)
				break;

		if (clp == &sclass[nclass]) {
			mutex_exit(&class_lock);
			return (ENOSPC);
		}
		*cidp = clp - &sclass[0];
		clp->cl_lock = (krwlock_t *)kmem_alloc(sizeof (krwlock_t),
		    KM_SLEEP);
		clp->cl_name = kmem_alloc(strlen(clname) + 1, KM_SLEEP);
		strcpy(clp->cl_name, clname);
		rw_init(clp->cl_lock, clp->cl_name, RW_DEFAULT, DEFAULT_WT);
	}
	mutex_exit(&class_lock);

	/*
	 * At this point, *cidp will contain the index into the class
	 * array for the given class name.
	 */
	return (0);
}

int
scheduler_load(char *clname, sclass_t *clp)
{
	if (LOADABLE_SCHED(clp)) {
		rw_enter(clp->cl_lock, RW_READER);
		while (!SCHED_INSTALLED(clp)) {
			rw_exit(clp->cl_lock);
			if (modload("sched", clname) == -1)
				return (EINVAL);
			rw_enter(clp->cl_lock, RW_READER);
		}
		rw_exit(clp->cl_lock);
	}
	return (0);
}	/* end of scheduler_load */

/*
 * Get class ID given class name.
 */
int
getcid(clname, cidp)
char	*clname;
id_t	*cidp;
{
	register sclass_t	*clp;
	register int		retval;

	if ((retval = alloc_cid(clname, cidp)) == 0)
		clp = &sclass[*cidp];

	if (retval != 0)
		return (retval);

	/*
	 * If it returns zero, it's loaded & locked
	 * or we found a statically installed scheduler
	 * module.
	 * If it returns EINVAL, modload() failed when
	 * it tried to load the module.
	 */
	retval = scheduler_load(clname, clp);
	if (retval != 0) {
		kmem_free(clp->cl_name, strlen (clname) + 1);
		kmem_free(clp->cl_lock, sizeof (krwlock_t));
		clp->cl_name = "";
		clp->cl_lock = (krwlock_t *) NULL;
	}
	return (retval);

}

/*
 * Lookup a module by name.
 */
getcidbyname(clname, cidp)
char *clname;
id_t	*cidp;
{
	register sclass_t	*clp;
	extern kmutex_t		class_lock;

	if (*clname == NULL)
		return (EINVAL);

	ASSERT(MUTEX_HELD(&class_lock));

	for (clp = &sclass[0]; clp < &sclass[nclass]; clp++) {
		if (strcmp(clp->cl_name, clname) == 0) {
			*cidp = clp - &sclass[0];
			return (0);
		}
	}
	return (EINVAL);
}


/*
 * Get the global scheduling priority associated with a set of
 * scheduling parameters.  The global priority is returned
 * in *globprip.  As you can see the class specific code does
 * the work.  This function simply provides a class independent
 * interface.
 */
void
getglobpri(parmsp, globprip)
pcparms_t	*parmsp;
pri_t		*globprip;
{
	CL_GETGLOBPRI(&sclass[parmsp->pc_cid], parmsp->pc_clparms, globprip);
}


/*
 * Get the scheduling parameters of the thread pointed to by
 * tp into the buffer pointed to by parmsp.
 */
void
parmsget(kthread_id_t tp, pcparms_t *parmsp)
{
	parmsp->pc_cid = tp->t_cid;
	CL_PARMSGET(tp, parmsp->pc_clparms);
}


/*
 * Check the validity of the scheduling parameters in the buffer
 * pointed to by parmsp. If our caller passes us non-NULL process
 * pointers we are also being asked to verify that the requesting
 * process (pointed to by reqpp) has the necessary permissions to
 * impose these parameters on the target process (pointed to by
 * targpp).
 * We check validity before permissions because we assume the user
 * is more interested in finding out about invalid parms than a
 * permissions problem.
 * Note that the format of the parameters may be changed by class
 * specific code which we call.
 */
int
parmsin(parmsp, reqtp, targtp)
register pcparms_t	*parmsp;
register kthread_id_t	reqtp;
register kthread_id_t	targtp;
{
	register int		error;
	id_t			reqpcid;
	id_t			targpcid;
	register cred_t		*reqpcredp;
	register cred_t		*targpcredp;
	register caddr_t	targpclpp;
	register proc_t		*reqpp = NULL;
	register proc_t		*targpp = NULL;
	extern int 		loaded_classes;

	if (parmsp->pc_cid >= loaded_classes || parmsp->pc_cid < 1)
		return (EINVAL);

	if (reqtp != NULL)
		reqpp = ttoproc(reqtp);
	if (targtp != NULL)
		targpp = ttoproc(targtp);
	if (reqpp != NULL && targpp != NULL) {
		reqpcid = reqpp->p_cid;
		mutex_enter(&reqpp->p_crlock);
		crhold(reqpcredp = reqpp->p_cred);
		mutex_exit(&reqpp->p_crlock);
		targpcid = targpp->p_cid;
		mutex_enter(&targpp->p_crlock);
		crhold(targpcredp = targpp->p_cred);
		mutex_exit(&targpp->p_crlock);
		targpclpp = proctot(targpp)->t_cldata;
	} else {
		reqpcredp = targpcredp = NULL;
		targpclpp = NULL;
	}

	/*
	 * Call the class specific routine to validate class
	 * specific parameters.  Note that the data pointed to
	 * by targpclpp is only meaningful to the class specific
	 * function if the target process belongs to the class of
	 * the function.
	 */
	error = CL_PARMSIN(&sclass[parmsp->pc_cid], parmsp->pc_clparms,
		reqpcid, reqpcredp, targpcid, targpcredp, targpclpp);
	if (error) {
		if (reqpcredp != NULL) {
			crfree(reqpcredp);
			crfree(targpcredp);
		}
		return (error);
	}

	if (reqpcredp != NULL) {
		/*
		 * Check the basic permissions required for all classes.
		 */
		if (!hasprocperm(targpcredp, reqpcredp)) {
			crfree(reqpcredp);
			crfree(targpcredp);
			return (EPERM);
		}
		crfree(reqpcredp);
		crfree(targpcredp);
	}
	return (0);
}


/*
 * Call the class specific code to do the required processing
 * and permissions checks before the scheduling parameters
 * are copied out to the user.
 * Note that the format of the parameters may be changed by the
 * class specific code.
 */
int
parmsout(parmsp, targtp)
register pcparms_t	*parmsp;
register kthread_id_t	targtp;
{
	register int	error;
	id_t		reqtcid;
	id_t		targtcid;
	register cred_t	*reqpcredp;
	register cred_t	*targpcredp;
	register proc_t	*reqpp = ttoproc(curthread);
	register proc_t	*targpp = ttoproc(targtp);

	reqtcid = curthread->t_cid;
	targtcid = targtp->t_cid;
	mutex_enter(&reqpp->p_crlock);
	crhold(reqpcredp = reqpp->p_cred);
	mutex_exit(&reqpp->p_crlock);
	mutex_enter(&targpp->p_crlock);
	crhold(targpcredp = targpp->p_cred);
	mutex_exit(&targpp->p_crlock);

	error = CL_PARMSOUT(&sclass[parmsp->pc_cid], parmsp->pc_clparms,
		reqtcid, reqpcredp, targtcid, targpcredp, targpp);

	crfree(reqpcredp);
	crfree(targpcredp);
	return (error);
}


/*
 * Set the scheduling parameters of the thread pointed to by
 * targtp to those specified in the pcparms structure pointed
 * to by parmsp.  If reqtp is non-NULL it points to the thread
 * that initiated the request for the parameter change and indicates
 * that our caller wants us to verify that the requesting thread
 * has the appropriate permissions.
 */
int
parmsset(parmsp, targtp)
	register pcparms_t	*parmsp;
	kthread_id_t		targtp;
{
	caddr_t			clprocp;
	register int		error;
	register cred_t		*reqpcredp;
	register proc_t		*reqpp = ttoproc(curthread);
	register proc_t		*targpp = ttoproc(targtp);
	id_t			oldcid;

	ASSERT(MUTEX_HELD(&targpp->p_lock));
	if (reqpp != NULL) {
		mutex_enter(&reqpp->p_crlock);
		crhold(reqpcredp = reqpp->p_cred);
		mutex_exit(&reqpp->p_crlock);

		/*
		 * Check basic permissions.
		 */
		mutex_enter(&targpp->p_crlock);
		if (!hasprocperm(targpp->p_cred, reqpcredp)) {
			mutex_exit(&targpp->p_crlock);
			crfree(reqpcredp);
			return (EPERM);
		}
		mutex_exit(&targpp->p_crlock);
	} else {
		reqpcredp = NULL;
	}

	if (parmsp->pc_cid != targtp->t_cid) {
		/*
		 * Target thread must change to new class.
		 */
		clprocp = (caddr_t)targtp->t_cldata;
		oldcid  = targtp->t_cid;
		error = CL_ENTERCLASS(targtp, parmsp->pc_cid,
				parmsp->pc_clparms, reqpcredp);
		crfree(reqpcredp);
		if (error) {
			return (error);
		}
		CL_EXITCLASS(oldcid, clprocp);
	} else {

		/*
		 * Not changing class
		 */
		error = CL_PARMSSET(targtp, parmsp->pc_clparms,
					curthread->t_cid, reqpcredp);
		crfree(reqpcredp);
		if (error)
			return (error);
	}
	return (0);
}

/*
 *	This thread was skipped by disp() while still in resume().
 *	Redo the cpu selection for it.
 */
void
cpu_rechoose(register kthread_id_t tp)
{
	tp->t_dispskip = 0;
	if (tp->t_state != TS_RUN)
		return;
	cpu_choose(tp);
}

/*
 *	Find a processor for a thread to run on.  Choose the processor
 *	running the lowest priority thread, and ask that processor
 *	to preempt.
 *	XXX keep a mincpupri to eliminate futile searching?
 *	XXX if a thread's previous cpu is idle, send it there?
 *	XXX keep a list of idle processors?
 */
void
cpu_choose(register kthread_id_t tp)
{
	struct cpu	*cpup, *bestcpu;
	int		i;
	pri_t		tpri, cpupri, bestpri;

	ASSERT(SCHEDLOCK_HELD());
	tpri = DISP_PRIO(tp);
	/*
	 *	scan for a cpu within the thread's affinity,
	 *	having the lowest priority thread in that set
	 */
	bestcpu = NULL;
	bestpri = (pri_t)v.v_nglobpris;
	for (i = 0; i < NCPU; i++) {
		cpup = cpu[i];
		if (cpup == NULL)
			continue;
		if ((cpup->cpu_flags & (CPU_QUIESCED | CPU_EXISTS)) !=
		    CPU_EXISTS)
			continue;
		cpupri = DISP_PRIO(cpup->cpu_dispthread);
		if (cpup->cpu_chosen_level > cpupri)
			cpupri = cpup->cpu_chosen_level;
		if (cpupri < bestpri && cpu_affinity(tp, cpup)) {
			bestcpu = cpup;
			bestpri = cpupri;
		}
	}

	/*
	 *	if we have a suitable candidate processor,
	 *	make it swtch().
	 */
	if (bestcpu != NULL && bestpri < tpri) {
		if (tpri >= kpreemptpri)
			bestcpu->cpu_kprunrun = 1;
		bestcpu->cpu_runrun = 1;
		aston(bestcpu->cpu_dispthread);
		bestcpu->cpu_chosen_level = tpri;
#ifdef MP
		if (bestcpu != CPU)
			poke_cpu(bestcpu->cpu_id);
#endif	/* MP */
	}
}

/*
 *	Make a thread give up its processor.  Find the processor on
 *	which this thread is executing, and have that processor
 *	preempt.
 */
void
cpu_surrender(register kthread_id_t tp)
{
	struct cpu	*cpup;
	int		i;

	ASSERT(SCHEDLOCK_HELD());
	if (tp->t_state != TS_ONPROC)
		return;
	cpup = tp->t_cpu;
	if (tp != curthread && cpup->cpu_dispthread != tp) {
		for (i = 0; i < NCPU; i++) {
			cpup = cpu[i];
			if (cpup == NULL)
				continue;
			if (!(cpup->cpu_flags & CPU_EXISTS))
				continue;
			if (cpup->cpu_dispthread == tp)
				goto found;
		}
		/*
		 *	can't find the processor running this thread,
		 *	it must already have been chosen to redispatch
		 */
		return;
	}
found:
	if (cpup->cpu_chosen_level >= maxrunpri)
		return;		/* processor is due for rescheduling */
	if (maxrunpri >= kpreemptpri)
		cpup->cpu_kprunrun = 1;
	cpup->cpu_runrun = 1;
	aston(tp);
#ifdef MP
	if (cpup != CPU)
		poke_cpu(cpup->cpu_id);
#endif	/* MP */
}
