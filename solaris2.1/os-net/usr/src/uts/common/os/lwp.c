/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)lwp.c	1.23	92/08/28 SMI"

#include <sys/param.h>
#include <sys/types.h>
#include <sys/sysmacros.h>
#include <sys/systm.h>
#include <sys/thread.h>
#include <sys/tblock.h>
#include <sys/lwp.h>
#include <sys/proc.h>
#include <sys/signal.h>
#include <sys/errno.h>
#include <sys/vmparam.h>
#include <sys/stack.h>
#include <sys/psw.h>
#include <sys/procfs.h>
#include <sys/cpuvar.h>
#include <sys/kmem.h>
#include <sys/vtrace.h>
#include <vm/seg_kp.h>

#define	NOCLASS	(-1)	/* pseudo-flag to lwp_create() */

/*
 * To perform software checks for red zone violations, allocate
 * an extra page to the swappable portion of each lwp.
 */
#ifdef REDCHECK
#	define	REDSIZE	PAGESIZE
#else
#	define	REDSIZE	0
#endif /* REDCHECK */

void *segkp_lwp;		/* cookie for pool of segkp resources */

extern kmutex_t	reaplock;
extern int lwp_reapcnt;
extern kthread_t *lwp_deathrow;

/*
 * create a thread that appears to be stopped at sys_rtt.
 */
klwp_id_t
lwp_create(proc, arg, len, p, state, pri, smask, cid)
	void (*proc)();
	caddr_t arg;
	int len;
	proc_t *p;
	int state;
	int pri;
	k_sigset_t smask;
	int cid;
{
	klwp_id_t lwp;
	kthread_id_t t;
	caddr_t t_stk;
	int t_stksize;
	struct lwpdata *lwpdata = NULL;
	extern struct seg *segkp;
	extern maxclass_sz;

	if (lwp_reapcnt > 0) {
		mutex_enter(&reaplock);
		if ((t = lwp_deathrow) != NULL) {
			ASSERT(t->t_swap);
			lwp_deathrow = t->t_next;
			lwp_reapcnt--;
			lwpdata = (struct lwpdata *) (t->t_swap + REDSIZE);
		}
		mutex_exit(&reaplock);
		if (t) {
			t->t_swap = NULL;
			t->t_next = NULL;
			thread_free(t);
		}
	}
	if (lwpdata == NULL &&
	    (lwpdata = (struct lwpdata *)segkp_cache_get(segkp_lwp)) == NULL)
		return (NULL);

#ifdef REDCHECK
	lwpdata = (struct lwpdata *)((caddr_t)lwpdata + REDSIZE);
#endif /* REDCHECK */

	t_stksize = TSTKSZ + REDSIZE - (sizeof (struct regs) + MINFRAME);
	t_stk = lwpdata->threadstack - REDSIZE;
	t = thread_create(t_stk, t_stksize, proc, arg, len, p,
	    TS_STOPPED, pri);

	if (t == NULL) {
		segkp_release(segkp, (caddr_t)lwpdata - REDSIZE);
		return (NULL);
	}

	t->t_swap = (caddr_t)lwpdata - REDSIZE;

	if (cid != NOCLASS && CL_ENTERCLASS(t, cid, NULL, NULL)) {
		thread_free(t);
		return (NULL);
	}

	/*
	 * Zero just the lwp structure, not the stack.
	 */
	lwp = t->t_lwp = &lwpdata->lwp;
	bzero((caddr_t)lwp, sizeof (*lwp));

	t->t_hold = smask;
	t->t_pri = pri;		/* CL_ENTERCLASS may have changed it */
	lwp->lwp_thread = t;
	lwp->lwp_ar0 = (int *)(t->t_stk + MINFRAME);
	lwp->lwp_procp = p;
	lwp->lwp_sigaltstack.ss_flags = SS_DISABLE;

	mutex_enter(&p->p_lock);

	/*
	 * Allocate the SIGPROF buffer if ITIMER_REALPROF is in effect.
	 */
	if (timerisset(&p->p_rprof_timer.it_value))
		t->t_rprof = (struct rprof *)
		    kmem_zalloc(sizeof (struct rprof), KM_NOSLEEP);

	if (p->p_tlist == NULL) {
		t->t_back = t;
		t->t_forw = t;
		p->p_tlist = t;
	} else {
		t->t_forw = p->p_tlist;
		t->t_back = p->p_tlist->t_back;
		p->p_tlist->t_back->t_forw = t;
		p->p_tlist->t_back = t;
	}
	/*
	 * lwp/thread id 0 is never valid; reserved for special checks.
	 *
	 * XXX: Need code here to check for wraparound
	 * and to avoid duplicate thread id's.
	 */
	t->t_tid = ++p->p_lwptotal;
	p->p_lwpcnt++;

#ifdef TRACE
	/* relabel thread, now that it has a meaningful tid */
	trace_kthread_label(t, -1);
#endif	/* TRACE */

	/* lwp was created in the stopped state */
	init_mstate(t, LMS_STOPPED);
	t->t_flag |= (TPSTART|TXSTART);
	t->t_whystop = PR_SUSPENDED;
	t->t_whatstop = 0;

	if (state == TS_RUN)
		lwp_continue(t);

	mutex_exit(&p->p_lock);

	return (lwp);
}

/*
 * xxx check about cleanup
 * for signals, timers, io, wait conditions
 */

void
lwp_exit()
{
	int s;
	proc_t	*p = curproc;
	klwp_id_t lwp = ttolwp(curthread);
	kthread_t *t = curthread;

	ASSERT(MUTEX_HELD(&p->p_lock));

        /*
	 * Call exit() if this is the last LWP in the process.
	 */
	if (p->p_lwpcnt == 1) {
		if (p->p_flag & EXITLWPS) {
			mutex_exit(&p->p_lock);
			exit (CLD_KILLED, SIGKILL);
		} else {
			mutex_exit(&p->p_lock);
			exit (CLD_EXITED, 0);
		}
		/* Never Returns */
	}

	/*
	 * The LWP is removed from the allthreads list so that
	 * same pointers can be used to form the zombie list.
	 */
	mutex_exit(&p->p_lock);
	mutex_enter(&pidlock);
	if (t->t_next == t) {
		allthreads = NULL;
	} else {
		t->t_next->t_prev = t->t_prev;
		t->t_prev->t_next = t->t_next;
		if (allthreads == t)
			allthreads = t->t_next;
	}
	t->t_next = NULL;
	t->t_prev = NULL;
	mutex_exit(&pidlock);
	/* untimeout the realtime timers */
	if (t->t_alarmid) {
		untimeout(t->t_alarmid);
		t->t_alarmid = 0;
	}
	if (t->t_itimerid) {
		untimeout(t->t_itimerid);
		t->t_itimerid = 0;
	}
	mutex_enter(&p->p_lock);
	t->t_flag |= LWPEXIT;

	term_mstate(t);
	prlwpexit(t);		/* notify /proc */

	if (t->t_sigqueue != NULL)
		sigdelq(p, t, 0);

	/*
	 * When this process is dumping core, its LWPs are held here
	 * until the core dump is finished. Then exitlwps() is called
	 * again to release these LWPs so that they can finish exiting.
	 */
	if (p->p_flag & COREDUMP)
		stop(t, PR_SUSPENDED, 0);
	if (p->p_flag & EXITLWPS)
		t->t_flag &= ~TWAIT;

	/*
	 * Remove LWP from the process's p_tlist.
	 */
	p->p_lwpcnt--;
	t->t_forw->t_back = t->t_back;
	t->t_back->t_forw = t->t_forw;
	if (t == p->p_tlist)
		p->p_tlist = t->t_forw;
	/*
	 * When this is the last running LWP in this process, and
	 * some LWP is waiting for this condition to become true,
	 * then the waiting LWP is awakened.
	 */
	if (--p->p_lwprcnt == 0)
		cv_signal(&p->p_holdlwps);
	/*
	 * If LWP was not created with the LWP_DETACHED flag set,
	 * then the LWP is a zombie LWP and is put onto a per process
	 * zombie list.
	 */
	if (t->t_flag & TWAIT) {
		p->p_zombcnt++;
		if (p->p_zomblist == NULL) {
			p->p_zomblist = t;
			t->t_next = t;
			t->t_prev = t;
		} else {
			p->p_zomblist->t_prev->t_next = t;
			t->t_prev = p->p_zomblist->t_prev;
			t->t_next = p->p_zomblist;
			p->p_zomblist->t_prev = t;
		}
		t->t_flag |= LWPZOMB;
		if (p->p_lwprcnt > 0)
			cv_broadcast(&p->p_lwpexit);
	} else {
		/*
		 * Detached LWPs are associated with process zero
		 * and are put onto death-row by resume().
		 */
		t->t_procp = &p0;
	}

	if (lwp->lwp_curinfo) {
		kmem_free((caddr_t)lwp->lwp_curinfo,
		    sizeof (*lwp->lwp_curinfo));
		lwp->lwp_curinfo = NULL;
	}
	t->t_preempt++;
	s = sched_lock();
	t->t_state = TS_ZOMB;
	sched_unlock(s);
	mutex_exit(&p->p_lock);

	swtch();
	/* never returns */
}

void
lwp_free(lwp)
	klwp_id_t lwp;
{
	proc_t *p = lwptoproc(lwp);
	kthread_id_t t = lwptot(lwp);
	int s;

	if (t->t_sigqueue != NULL)
		sigdelq(p, t, 0);
	if (lwp->lwp_curinfo) {
		kmem_free((caddr_t)lwp->lwp_curinfo,
		    sizeof (*lwp->lwp_curinfo));
		lwp->lwp_curinfo = NULL;
	}

	s = sched_lock();
	ASSERT(SUSPENDED(t));
	t->t_state = TS_ZOMB;
	sched_unlock(s);
	thread_free(t);
}

int
lwp_suspend(t)
	kthread_id_t t;
{
	proc_t *p = ttoproc(t);
	klwp_id_t lwp = ttolwp(t);
	int s;

	ASSERT(MUTEX_HELD(&p->p_lock));

	/*
	 * Set the thread's HOLDLWP flag so it will stop in holdlwp().
	 * If an lwp is stopping itself, there is no need to wait.
	 */
	t->t_flag |= HOLDLWP;
	if (t != curthread) {
		/*
		 * Make sure the lwp stops promptly.
		 */
		s = sched_lock();
		if (t->t_state == TS_SLEEP && (t->t_schedflag & WAKEABLE)) {
			setrun_locked(t);
		} else {
#ifdef MP
			if (t->t_state == TS_ONPROC && t->t_cpu != CPU) {
				aston(t);
				poke_cpu(t->t_cpu->cpu_id);
			}
#endif /* MP */
		}
		sched_unlock(s);
	}
	return (0);
}

/*
 * continue a lwp that's been stopped by lwp_stop().
 */
int
lwp_continue(t)
	kthread_id_t t;
{
	proc_t *p = ttoproc(t);
	int rc;
	int s;

	ASSERT(MUTEX_HELD(&p->p_lock));

	t->t_flag &= ~HOLDLWP;
	s = sched_lock();
	if (SUSPENDED(t)) {
		if (!(p->p_flag & HOLDLWPS)) {
			p->p_lwprcnt++;
			t->t_flag |= TCSTART;
			setrun_locked(t);
		}
	}
	sched_unlock(s);
	return (0);
}

/*
 * ********************************
 *  Miscellaneous lwp routines	  *
 * ********************************
 */
/*
 * When a process is undergoing a fork, its p_flag is set to HOLDLWPS.
 * This will cause the process's lwps to stop at a hold point.  A hold
 * point is where a kernel thread has a flat stack.  This is at the
 * return from a system call and at the return from a user level trap.
 *
 * An lwp can also be held.  This is identified by the HOLDLWP flag on
 * the lwp.  The HOLDLWP flag is set in lwp_stop(), where the active
 * lwp is waiting for the target lwp to be stopped.
 */
void
holdlwp()
{
	proc_t *p = curproc;
	klwp_id_t lwp = ttolwp(curthread);

	mutex_enter (&p->p_lock);
	/* terminate if process is not dumping core */
	if ((p->p_flag & (EXITLWPS|COREDUMP)) == EXITLWPS)
		lwp_exit();
	if (!(ISHOLD(p))) {
		mutex_exit(&p->p_lock);
		return;
	}
	/*
	 * stop() decrements p->p_lwprcnt and cv_signal()s &p->p_holdlwps
	 * when p->p_lwprcnt becomes zero.
	 */
	stop(curthread, PR_SUSPENDED, 0);
	if (p->p_flag & EXITLWPS)
		lwp_exit();
	mutex_exit (&p->p_lock);
}

/*
 * Have all lwps within a process stop at a point where they are
 * cloneable.
 */
int
holdlwps(p)
	proc_t *p;
{
	ASSERT(p == curproc);
	mutex_enter (&p->p_lock);
	if (p->p_flag & HOLDLWPS) {
		mutex_exit(&p->p_lock);
		return (0);
	}
	p->p_flag |= HOLDLWPS;
	pokelwps(p);
	--p->p_lwprcnt;
	/*
	 * Wait for process to become quiescent.
	 * (p->p_lwpcnt == 0)
	 */
	while (p->p_lwprcnt > 0) {
		/*
		 * Check if aborted by exitlwps().
		 */
		if (p->p_flag & EXITLWPS) {
			p->p_lwprcnt++;
			p->p_flag &= ~HOLDLWPS;
			cv_signal(&p->p_holdlwps);
			lwp_exit();
		}
		if (p->p_trace)		/* /proc */
			prnotify(p->p_trace);
		cv_wait(&p->p_holdlwps, &p->p_lock);
	}
	p->p_lwprcnt++;
	p->p_flag &= ~HOLDLWPS;
	mutex_exit (&p->p_lock);
	return (1);
}

/*
 * force all interruptible lwps to trap into the kernel.
 */
void
pokelwps(p)
	proc_t *p;
{
	kthread_id_t t;
	int s;

	ASSERT (MUTEX_HELD(&p->p_lock));

	if (p == curproc && p->p_lwpcnt == 1)
		return;

	s = sched_lock();
	t = p->p_tlist;
	do {
		if (t->t_state == TS_SLEEP && (t->t_schedflag & WAKEABLE)) {
			setrun_locked(t);
		} else {
			t->t_sigpending = 1; /* XXX: aston(t) */
#ifdef MP
			if (t->t_state == TS_ONPROC && t->t_cpu != CPU)
				poke_cpu(t->t_cpu->cpu_id);
#endif /* MP */
		}
	} while ((t = t->t_forw) != p->p_tlist);
	sched_unlock(s);
}

/*
 * undo the effects of holdlwps().
 */
void
continuelwps(p)
	proc_t *p;
{
	kthread_id_t t;
	int s;

	ASSERT(MUTEX_HELD(&p->p_lock));
	/* ASSERT(p->p_flag & HOLDLWPS); */

	p->p_flag &= ~HOLDLWPS;

	s = sched_lock();
	t = p->p_tlist;
	do {
		if (SUSPENDED(t)) {
			if (!(t->t_flag & HOLDLWP)) {
				p->p_lwprcnt++;
				t->t_flag |= TCSTART;
				setrun_locked(t);
			}
		}
	} while ((t = t->t_forw) != p->p_tlist);
	sched_unlock(s);
}

/*
 * every lwp within the process except for the current one must stop
 * before the process can be turned into a zombie. when the lwps have
 * stopped they can be rendered.
 */
void
exitlwps(p)
	proc_t *p;
{
	kthread_t *t, *first, *next;
	int heldcnt;

	ASSERT(p == curproc);

	mutex_enter (&p->p_lock);
	if (p->p_lwpcnt == 1 && !p->p_zombcnt) {
		mutex_exit (&p->p_lock);
		return;
	}
	if (p->p_lwpcnt > 1) {
		if ((p->p_flag & (EXITLWPS|COREDUMP)) == EXITLWPS)
			lwp_exit();
		else
			p->p_flag |= EXITLWPS;
		/*
		 * Give precedence to exitlwps() if a holdlwps() is
		 * in progress. The LWP doing the holdlwps() operation
		 * is aborted when it is awakened.
		 */
		while (p->p_flag & HOLDLWPS) {
			cv_signal(&p->p_holdlwps);
			cv_wait(&p->p_holdlwps, &p->p_lock);
		}
		p->p_flag |= HOLDLWPS;
		pokelwps(p);
		--p->p_lwprcnt;
		/*
		 * Wait for process to become quiescent.
		 * (p->p_lwprcnt == 0)
		 */
		while (p->p_lwprcnt > 0) {
			if (p->p_trace)		/* /proc */
				prnotify(p->p_trace);
			cv_wait(&p->p_holdlwps, &p->p_lock);
		}
		p->p_lwprcnt++;
		ASSERT(p->p_lwprcnt == 1);
		/*
		 * The COREDUMP flag puts the process into a quiescent
		 * state. The process's LWPs remain attached to this
		 * process until exitlwps() is called again without
		 * the COREDUMP flag set, then the LWPs are terminated
		 * and the process can exit.
		 */
		if (p->p_flag & COREDUMP) {
			p->p_flag &= ~(HOLDLWPS|EXITLWPS);
			mutex_exit (&p->p_lock);
			return;
		}
		/*
		 * Determine if there are any LWPs left dangling in
		 * the stopped state. This happens when exitlwps()
		 * aborts a holdlwps() operation.
		 */
		p->p_flag &= ~HOLDLWPS;
		if ((heldcnt = p->p_lwpcnt) > 1) {
			t = curthread->t_forw;
			while (--heldcnt > 0) {
				if (t->t_state == TS_STOPPED) {
					t->t_flag &= ~TWAIT;
					lwp_continue(t);
				}
				t = t->t_forw;
			}
		}
	} else if (p->p_flag & COREDUMP) {
		p->p_flag &= ~(HOLDLWPS|EXITLWPS);
		mutex_exit (&p->p_lock);
		return;
	}
	/*
	 * Wait for non detached LWPs to become zombies so
	 * that they can be freed up below.
	 */
	--p->p_lwprcnt;
	while (p->p_lwprcnt > 0)
		cv_wait(&p->p_holdlwps, &p->p_lock);
	++p->p_lwprcnt;
	ASSERT(p->p_lwpcnt == 1 && p->p_lwprcnt == 1);
	p->p_flag &= ~EXITLWPS;
	curthread->t_flag &= ~TWAIT;
	mutex_exit(&p->p_lock);
	/*
	 * If there are zombies left in this process then detach
	 * them and put them onto death-row.
	 */
	if (t = p->p_zomblist) {
		mutex_enter(&reaplock);
		lwp_reapcnt += p->p_zombcnt;
		p->p_zombcnt = 0;
		t->t_prev->t_next = lwp_deathrow;
		lwp_deathrow = t;
		mutex_exit(&reaplock);
	}
}

/*
 * duplicate a lwp.
 */
klwp_id_t
forklwp(lwp, cp)
	klwp_id_t lwp;
	proc_t *cp;
{
	klwp_id_t clwp;
	int tlwpid, *tlwpar0, *tlwpap;
	kthread_id_t t = lwptot(lwp);
	kthread_id_t ct;
	extern void lwp_rtt();
	extern void sigalarm();

	if (t == curthread)
		flush_user_windows();

	clwp = lwp_create(lwp_rtt, 0, 0, cp, TS_STOPPED,
	    t->t_pri, t->t_hold, NOCLASS);
	if (clwp == NULL)
		return (NULL);
	/*
	 * most of the parent's lwp can be copied to its duplicate,
	 * except for the fields that are unique to each lwp, like
	 * lwp_thread, lwp_procp, lwp_ar0, and lwp_ap.
	 */
	ct = clwp->lwp_thread;
	tlwpar0 = clwp->lwp_ar0;
	tlwpap = clwp->lwp_ap;

	/* copy parent lwp to child lwp */
	*clwp = *lwp;

	/* fix up child's lwp */
	clwp->lwp_cursig = 0;
	clwp->lwp_curinfo = (struct sigqueue *)0;
	clwp->lwp_thread = ct;
	ct->t_tid = t->t_tid;
	ct->t_sysnum = t->t_sysnum;
	clwp->lwp_ar0 = tlwpar0;
	clwp->lwp_ap = tlwpap;
	clwp->lwp_procp = cp;
	bzero((caddr_t)clwp->lwp_timer, sizeof (clwp->lwp_timer));
	init_mstate(ct, LMS_STOPPED);
	bzero((caddr_t)&clwp->lwp_ru, sizeof (clwp->lwp_ru));
	clwp->lwp_lastfault = 0;
	clwp->lwp_lastfaddr = 0;

	/* copy parent's struct regs to child. */
	*(struct regs *)clwp->lwp_ar0 = *(struct regs *)lwp->lwp_ar0;

	/* fork device context, if any */
	if (t->t_ctx)
		forkctx(t, ct);

	ct->t_clfuncs = t->t_clfuncs;
	CL_FORK(t, ct);
	ct->t_cid = t->t_cid;	/* after data allocated so prgetpsinfo works */

	return (clwp);
}
