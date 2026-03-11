/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)slp.c	1.27	92/09/06 SMI"	/* from SVr4.0 1.31 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/psw.h>
#include <sys/immu.h>
#include <sys/sysmacros.h>
#include <sys/pcb.h>
#include <sys/signal.h>
#include <sys/proc.h>
#include <sys/user.h>
#include <sys/cpuvar.h>
#include <sys/systm.h>
#include <sys/sysinfo.h>
#include <sys/map.h>
#include <sys/vfs.h>
#include <sys/cred.h>
#include <sys/vnode.h>
#include <sys/file.h>
#include <sys/cmn_err.h>
#include <sys/debug.h>
#include <sys/inline.h>
#include <sys/disp.h>
#include <sys/class.h>
#include <sys/fault.h>
#include <sys/syscall.h>
#include <sys/ucontext.h>
#include <sys/prsystm.h>
#include <sys/priocntl.h>
#include <sys/vtrace.h>
#include <sys/tblock.h>
#include <sys/sleepq.h>

extern kmutex_t	unsafe_driver;


static void
slp_cv_wait(caddr_t wchan, kmutex_t *lp, short disp)
{
	int s;

	s = sched_lock();
	t_block_chan(wchan);
	sched_unlock(s);
	mutex_exit(lp);
	swtch();
	mutex_enter(lp);
}

static int
slp_cv_wait_sig(caddr_t wchan, kmutex_t *lp, short disp)
{
	register kthread_t *t = curthread;
	register proc_t *p = ttoproc(t);
	register klwp_t *lwp = ttolwp(t);
	int rval = 1;
	int s;

	if (lwp == NULL) {
		slp_cv_wait(wchan, lp, disp);
		return (rval);
	}

	sigwaiting_check(lp);
	s = sched_lock();
	t_block_sig_chan(wchan);
	lwp->lwp_asleep = 1;
	lwp->lwp_sysabort = 0;
	sched_unlock(s);
	mutex_exit(lp);
	if (ISSIG(t, JUSTLOOKING) || ISHOLD(p))
		setrun(t);
	swtch();
	if (ISSIG(t, FORREAL) || lwp->lwp_sysabort || ISHOLD(p))
		rval = 0;
	lwp->lwp_asleep = 0;
	lwp->lwp_sysabort = 0;
	mutex_enter(lp);
	return (rval);
}


/*
 * Give up the processor till a wakeup occurs
 * on chan. The disp argument determines whether
 * the sleep can be interrupted by a signal. If
 * disp & PMASK <= PZERO the SNWAKE bit in p_flag
 * is set and a signal cannot disturb the sleep;
 * if disp & PMASK > PZERO signals will be processed.
 * Callers of this routine must be prepared for
 * premature return, and check that the reason for
 * sleeping has gone away.
 */

int
sleep(caddr_t chan, int disp)
{
	register proc_t		*pp = ttoproc(curthread);
	register klwp_t		*lwp = ttolwp(curthread);
	register kthread_id_t	t = curthread;
	register struct sleepq	*sqp;
	register int		s;
	int			why;
	short			dispwt;
	int			interruptible;
	extern pri_t		ts_maxkmdpri;

	if (panicstr) {
		panic_hook();
		return (0);
	}

	ASSERT(chan != 0);
	if (!UNSAFE_DRIVER_LOCK_HELD())
		cmn_err(CE_PANIC, "sleep() called from an MT-safe driver");

	interruptible = (disp & PMASK) > PZERO;

	s = sched_lock();
	if (interruptible) {
		if (runin != 0) {
			ASSERT(t0.t_state == TS_STOPPED);
			t0.t_state = TS_RUN;
			runin = runout = 0;
			setfrontdq(&t0);
		}
	}
	if (panicstr) {
		sched_unlock(s);
		return (0);
	}
	sched_unlock(s);

	dispwt = ts_maxkmdpri - (short)(disp & PMASK);
	if (dispwt < 0)
		dispwt = 0;
	if (interruptible) {
		/*
		 * Call class specific function to do whatever it deems
		 * appropriate before we give up the processor.
		 */
		if (!slp_cv_wait_sig(chan, &unsafe_driver, dispwt))
			goto psig;
	} else {
		slp_cv_wait(chan, &unsafe_driver, dispwt);
	}
out:
	return (0);

	/*
	 * If priority was low (>PZERO) and there has been a signal,
	 * then if PCATCH is set return 1, otherwise do a non-local
	 * jump to the qsav location.
	 */
psig:
	if (disp & PCATCH)
		return (1);
	/*
	 * Long jump back to the unsafe driver wrapper.
	 * This assumes that MT-unsafe drivers don't use
	 * lwp_qsav for their own (internal) purposes.
	 */
	mutex_exit(&unsafe_driver);
	longjmp(&ttolwp(t)->lwp_qsav);
	/* NOTREACHED */
}

#ifdef DEBUG
int
sanelwpslpq()
{
	register kthread_id_t	nt;	/* next thread on sleep q */
	register struct sleepq	*sqp, *tsqp;
	extern struct sleepq *lwpsqhash();
	extern struct sleepq lwpsleepq[];
	int i;

	ASSERT(SCHEDLOCK_HELD());

	for (i = 0; i < NSLEEPQ; i++) {
		sqp = &lwpsleepq[i];
		if (nt = sqp->sq_first) {
			while (nt) {
				if (nt->t_state != TS_SLEEP)
					return ((int)nt);
				if (nt->t_wchan0 == 0)
					return ((int)nt);
				tsqp = lwpsqhash((quad *)&nt->t_wchan0);
				if (tsqp != sqp)
					return ((int)nt);
				nt = nt->t_link;
			}
		}
	}
	return (0);
}
#endif /* DEBUG */

/*
 * Remove a process from its sleep queue.
 */
void
unsleep(kthread_id_t t)
{
	register sleepq_t	*sqp;
	register turnstile_id_t	*tstile_id;

	extern sleepq_t	*lwpsqhash();

	ASSERT(SCHEDLOCK_HELD());

	if (tstile_id = t->t_tstile_id)
	{
		if (tstile_unsleep(tstile_id, t) == NULL)
			panic("unsleep: not in turnstile");
		tstile_free(tstile_id);
		return;
	} else if (t->t_wchan0)
		sqp = lwpsqhash(*(quad *)(&t->t_wchan0));
	else if (t->t_wchan)
		sqp = sqhash(t->t_wchan);
	else {
		ASSERT(t->t_wchan0 == 0 && t->t_wchan == NULL);
		return;
	}
	if (sleepq_unsleep(sqp, t) == NULL)
		panic("unsleep: not on sleepq", t, sqp);
}


/*
 * Wake up all processes sleeping on chan.  Note that a process on a
 * sleep queue may be either in state SSLEEP or in state SSTOP; if it
 * was stopped we remove it from its sleep queue but we don't set it
 * running here.
 */
void
wakeprocs(caddr_t chan)
{
	register kthread_id_t	t;	/* thread */
	register kthread_id_t	lt;	/* last thread */
	register kthread_id_t	*ptp;	/* pointer to next thread */
	register struct sleepq	*sqp;
	register int		s;

	s = sched_lock();
	sqp = sqhash(chan);
	lt = NULL;
	for (ptp = &sqp->sq_first; (t = *ptp) != NULL; /* empty */) {
#if 0
		ASSERT(t->t_state == TS_SLEEP || t->t_state == TS_STOP);
#endif
		if (t->t_wchan == chan && t->t_wchan0 == 0) {
			/*
			 * Take off sleep queue, put on dispatcher queue
			 * if not SSTOP.
			 */
			t->t_wchan = NULL;
			*ptp = t->t_link;
			if (t->t_state == TS_SLEEP) {
				if (t->t_schedflag & WAKEABLE) {
					register proc_t *p;
					t->t_schedflag &= ~WAKEABLE;
					if ((p = ttoproc(t)) != NULL)
						p->p_lwpblocked--;
				}
				t->t_state = TS_RUN;
				/*
				 * Call class specific wakeup function.
				 */
				CL_WAKEUP(t);

			}
		} else {
			lt = t;
			ptp = &t->t_link;
		}
	}
	sched_unlock(s);
}


/*
 * Set the thread running; arrange for it to be swapped in if necessary.
 */
void
setrun_locked(kthread_id_t t)
{
	ASSERT(SCHEDLOCK_HELD());

	if (t->t_state == TS_SLEEP || t->t_state == TS_STOPPED) {
		/*
		 * Take off sleep queue.
		 */
		unsleep(t);
	} else if (t->t_state == TS_RUN || t->t_state == TS_ONPROC) {
		/*
		 * Already on dispatcher queue.
		 */
		return;
	}

	if (t->t_state == TS_STOPPED) {
		register proc_t * p = ttoproc(t);

		/*
		 * All of the sending of SIGCONT (TXSTART) and /proc
		 * (TPSTART) and lwp_continue() (TCSTART) must have
		 * requested that the thread be run.
		 * Just calling setrun() is not sufficient to set a stopped
		 * thread running.  TXSTART is always set if the thread
		 * is not stopped by a jobcontrol stop signal.
		 * TPSTART is always set if /proc is not controlling it.
		 * TCSTART is always set if lwp_stop() didn't stop it.
		 * The thread won't be stopped unless one of these
		 * three mechanisms did it.
		 *
		 * These flags must be set before calling setrun(t).
		 * They can't be passed as arguments because the streams
		 * code calls setrun() indirectly and the mechanism for
		 * doing so admits only one argument.
		 */
		if ((t->t_flag & (TXSTART|TPSTART|TCSTART))
		    != (TXSTART|TPSTART|TCSTART))
			return;
		/*
		 * Process is no longer stopped (a thread is running).
		 * Make sure wait(2) will not see it until it stops again.
		 */
		p->p_wcode = 0;
		p->p_wdata = 0;
		t->t_whystop = 0;
		t->t_whatstop = 0;
		/*
		 * Strictly speaking, we do not have to clear these
		 * flags here; they are cleared on entry to stop().
		 * However, they are confusing when doing kernel
		 * debugging or when they are revealed by ps(1).
		 */
		t->t_flag &= ~(TXSTART|TPSTART|TCSTART);
	}

	ASSERT(t->t_state == TS_SLEEP || t->t_state == TS_STOPPED);
	ASSERT(t->t_wchan0 == 0 && t->t_wchan == NULL);

	/*
	 * Let the class put the process on the dispatcher queue.
	 */
	CL_SETRUN(t);
}

void
setrun(kthread_id_t t)
{
	int s = sched_lock();
	setrun_locked(t);
	sched_unlock(s);
}

void
wakeup(caddr_t chan)
{
	wakeprocs(chan);
}
