/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)sig.c	1.36	92/10/27 SMI"	/* from SVr4.0 1.52 */

#include <sys/param.h>
#include <sys/types.h>
#include <sys/sysmacros.h>
#include <sys/systm.h>
#include <sys/cred.h>
#include <sys/user.h>
#include <sys/errno.h>
#include <sys/proc.h>
#include <sys/signal.h>
#include <sys/siginfo.h>
#include <sys/fault.h>
#include <sys/ucontext.h>
#include <sys/procfs.h>
#include <sys/wait.h>
#include <sys/class.h>
#include <sys/mman.h>
#include <sys/procset.h>
#include <sys/kmem.h>
#include <sys/prsystm.h>
#include <sys/debug.h>
#include <vm/as.h>

#ifdef KPERF
#include <sys/disp.h> 		/* used when compiled with -DKPER */
#endif

				/* MUST be contiguous */
k_sigset_t nullsmask = {0, 0};

k_sigset_t fillset = {0xffffffff, 0x1};

k_sigset_t cantmask = {(sigmask(SIGKILL)|sigmask(SIGSTOP)), 0};

k_sigset_t cantreset = {(sigmask(SIGILL)|sigmask(SIGTRAP)|sigmask(SIGPWR)), 0};

k_sigset_t ignoredefault = {(sigmask(SIGCONT)|sigmask(SIGCLD)|sigmask(SIGPWR)
			|sigmask(SIGWINCH)|sigmask(SIGURG)
			|sigmask(SIGWAITING)), sigmask(SIGLWP)};

k_sigset_t stopdefault = {(sigmask(SIGSTOP)|sigmask(SIGTSTP)
			|sigmask(SIGTTOU)|sigmask(SIGTTIN)), 0};

k_sigset_t coredefault = {(sigmask(SIGQUIT)|sigmask(SIGILL)|sigmask(SIGTRAP)
			|sigmask(SIGIOT)|sigmask(SIGEMT)|sigmask(SIGFPE)
			|sigmask(SIGBUS)|sigmask(SIGSEGV)|sigmask(SIGSYS)
			|sigmask(SIGXCPU)|sigmask(SIGXFSZ)), 0};

k_sigset_t holdvfork = {(sigmask(SIGTTOU)|sigmask(SIGTTIN)|sigmask(SIGTSTP)),
			0};

static int isjobstop(int);


/*
 * Send the specified signal to the specified process.
 */
void
psignal(p, sig)
	register proc_t *p;
	register int sig;
{
	mutex_enter(&p->p_lock);
	sigtoproc(p, NULL, sig, 0);
	mutex_exit(&p->p_lock);
}

/*
 * Direct the specified signal to the specified lwp.
 */
void
tsignal(t, sig)
	register kthread_t *t;
	register int sig;
{
	register proc_t *p = ttoproc(t);

	ASSERT(p == curproc);
	mutex_enter(&p->p_lock);
	sigtoproc(p, t, sig, 0);
	mutex_exit(&p->p_lock);
}

sigalarm(t)
	kthread_t *t;
{
	proc_t *p = ttoproc(t);

	mutex_enter(&p->p_lock);
	t->t_alarmid = 0;
	sigtoproc(p, t, SIGALRM, 0);
	mutex_exit(&p->p_lock);
}

/*
 * return 1 when all lwps in process have signal masked otherwise
 * return 0.
 */
sigisheld(p, sig)
	proc_t *p;
	int sig;
{
	kthread_id_t t;

	if ((t = p->p_tlist) != NULL) {
		do {
			if (!sigismember(&t->t_hold, sig))
				return (0);
		} while ((t = t->t_forw) != p->p_tlist);
	}
	return (1);
}

/*
 * Return true if this thread is going to eat this signal soon.
 */
static int
eat_signal(t, sig)
	register kthread_t *t;
	register int sig;
{
	register int rval = 0;

	ASSERT(SCHEDLOCK_HELD());

	if (!sigismember(&t->t_hold, sig)) {
		if (t->t_state == TS_SLEEP && (t->t_schedflag & WAKEABLE)) {
			setrun_locked(t);
			rval = 1;
		} else if (t->t_state == TS_STOPPED && sig == SIGKILL) {
			t->t_flag |= TXSTART|TPSTART;
			setrun_locked(t);
		} else if (t != curthread && t->t_state == TS_ONPROC) {
#ifdef MP
			aston(t);
			if ((t != curthread) && (t->t_cpu != CPU))
				poke_cpu(t->t_cpu->cpu_id);
#endif /* MP */
			rval = 1;
		} else if (t->t_state == TS_RUN) {
			t->t_sigpending = 1;
			rval = 1;
		}
	}

	return (rval);
}

/*
 * Post a signal.
 * If a non-null thread pointer is passed, then post the signal
 * to the thread/lwp, otherwise post the signal to the process.
 */
void
sigtoproc(p, t, sig, fromuser)
	register proc_t *p;
	register kthread_t *t;
	register int sig;
	register int fromuser;
{
	int s;

	ASSERT(MUTEX_HELD(&p->p_lock));

	if (sig <= 0 || sig >= NSIG)
		return;

	/*
	 * Regardless of origin or directedness,
	 * jobcontrol signals affect all lwps in the process
	 * and are posted to the process, not to an individual lwp.
	 */
	if (sig == SIGCONT) {
		sigdelq(p, NULL, SIGSTOP);
		sigdelq(p, NULL, SIGTSTP);
		sigdelq(p, NULL, SIGTTOU);
		sigdelq(p, NULL, SIGTTIN);
		sigdiffset(&p->p_sig, &stopdefault);

		s = sched_lock();
		if ((t = p->p_tlist) != NULL) {
			do {
				if (t->t_state == TS_STOPPED &&
				    t->t_whystop == PR_JOBCONTROL) {
					t->t_flag |= TXSTART;
					setrun_locked(t);
				}
			} while ((t = t->t_forw) != p->p_tlist);
		}
		sched_unlock(s);

		t = NULL;
	} else if (sigismember(&stopdefault, sig)) {
		sigdelq(p, NULL, SIGCONT);
		sigdelset(&p->p_sig, SIGCONT);

		t = NULL;
	}

	if (!tracing(p, sig) && sigismember(&p->p_ignore, sig))
		return;

	s = sched_lock();
	if (t != (kthread_t *)NULL) {
		/*
		 * This is a directed signal, wake up the lwp.
		 */
		sigaddset(&t->t_sig, sig);
		(void) eat_signal(t, sig);
	} else if ((t = p->p_tlist) != NULL) {
		/*
		 * This is a signal to the process.
		 * Make sure some lwp in the process fields the signal soon.
		 * Wake up an interruptibly sleeping lwp if necessary.
		 */
		int su = 0;
		sigaddset(&p->p_sig, sig);
		do {
			if (eat_signal(t, sig))
				break;
			if (sig == SIGKILL && SUSPENDED(t))
				su++;
		} while ((t = t->t_forw) != p->p_tlist);
		/*
		 * If the process is deadlocked, make somebody run and die.
		 */
		if (sig == SIGKILL && p->p_lwprcnt == 0 && p->p_lwpcnt == su) {
			t->t_flag |= TCSTART;
			setrun_locked(t);
		}

	}
	sched_unlock(s);
}

static int
isjobstop(sig)
	register int sig;
{
	register proc_t *p = ttoproc(curthread);

	ASSERT(MUTEX_HELD(&p->p_lock));

	if (u.u_signal[sig-1] == SIG_DFL && sigismember(&stopdefault, sig)) {
		/*
		 * If SIGCONT has been posted since we promoted this signal
		 * from pending to current, then don't do a jobcontrol stop.
		 * Also discard SIGCONT, since it would not have been sent
		 * if a debugger had not been holding the process stopped.
		 */
		if (sigismember(&p->p_sig, SIGCONT)) {
			sigdelset(&p->p_sig, SIGCONT);
			sigdelq(p, NULL, SIGCONT);
		} else if (sig == SIGSTOP || p->p_detached == 0) {
			stop(curthread, PR_JOBCONTROL, sig);
			mutex_exit(&p->p_lock);
			mutex_enter(&pidlock);
			/* XXX: send only one SIGCLD to the parent process */
			p->p_wcode = CLD_CONTINUED;
			p->p_wdata = SIGCONT;
			sigcld(p);
			mutex_exit(&pidlock);
			mutex_enter(&p->p_lock);
		}
		return (1);
	}
	return (0);
}

/*
 * Returns true if the current process has a signal to process, and
 * the signal is not held.  The signal to process is put in p_cursig.
 * This is asked at least once each time a process enters the system
 * (though this can usually be done without actually calling issig by
 * checking the pending signal masks).  A signal does not do anything
 * directly to a process; it sets a flag that asks the process to do
 * something to itself.
 *
 * The "why" argument indicates the allowable side-effects of the call:
 *
 * FORREAL:  Extract the next pending signal from p_sig into p_cursig;
 * stop the process if a stop has been requested or if a traced signal
 * is pending.
 *
 * JUSTLOOKING:  Don't stop the process, just indicate whether or not
 * a signal is pending.
 */

static int issig_forreal(void);
static int issig_justlooking(void);

int
issig(why)
	int why;
{
	ASSERT(why == FORREAL || why == JUSTLOOKING);

	return ((why == FORREAL)? issig_forreal() : issig_justlooking());
}

static int
issig_justlooking()
{
	/*
	 * This function answers the question:
	 * "Is there any reason to call issig_forreal()?"
	 *
	 * We have to answer the question w/o grabbing any locks
	 * because we are (most likely) being called after we
	 * put ourself on the sleep queue.
	 */

	register klwp_t *lwp = ttolwp(curthread);
	register proc_t *p = ttoproc(curthread);
	k_sigset_t set;

	if ((lwp->lwp_asleep && ISHOLD(p)) ||
	    (p->p_flag & EXITLWPS) ||
	    (lwp->lwp_nostop == 0 &&
	    ((p->p_flag & SPRSTOP) | (curthread->t_flag & TPRSTOP))) ||
	    lwp->lwp_cursig)
		return (1);

	set = p->p_sig;
	sigorset(&set, &curthread->t_sig);
	sigdiffset(&set, &curthread->t_hold);
	if (p->p_flag & SVFORK)
		sigdiffset(&set, &holdvfork);
	if (!sigisempty(&set)) {
		register int sig;

		for (sig = 1; sig < NSIG; sig++) {
			if (sigismember(&set, sig) &&
			    (tracing(p, sig) ||
			    !sigismember(&p->p_ignore, sig)))
				return (1);
		}
	}

	return (0);
}

static int
issig_forreal()
{
	register int sig = 0;
	register kthread_id_t t = curthread;
	register klwp_id_t lwp = ttolwp(t);
	register proc_t *p = ttoproc(t);
	int toproc = 0;

	ASSERT(t->t_state == TS_ONPROC);

	mutex_enter(&p->p_lock);

	for (;;) {
		if (lwp->lwp_asleep && ISHOLD(p)) {
			mutex_exit(&p->p_lock);
			return (lwp->lwp_cursig);
		}
		if (p->p_flag & EXITLWPS) {
			mutex_exit(&p->p_lock);
			return (lwp->lwp_cursig = SIGKILL);
		}

		/*
		 * Honor requested stop before dealing with the
		 * current signal; a debugger may change it.
		 */
		if ((t->t_flag & TPRSTOP) || (p->p_flag & SPRSTOP))
			stop(t, PR_REQUESTED, 0);

		/*
		 * If a debugger wants us to take a signal it will
		 * have left it in lwp->lwp_cursig.  If lwp_cursig has
		 * been cleared or if it's being ignored, we continue on
		 * looking for another signal.  Otherwise we return
		 * the specified signal, provided it's not a signal
		 * that causes a job control stop.
		 *
		 * When stopped on PR_JOBCONTROL, there is no current
		 * signal; we cancel lwp->lwp_cursig temporarily before
		 * calling isjobstop().  The current signal may be reset
		 * by a debugger while we are stopped in isjobstop().
		 */
		if (sig = lwp->lwp_cursig) {
			lwp->lwp_cursig = 0;
			if (!sigismember(&p->p_ignore, sig) &&
			    !isjobstop(sig)) {
				mutex_exit(&p->p_lock);
				return (lwp->lwp_cursig = (u_char)sig);
			}
			/*
			 * The signal is being ignored or it caused a
			 * job-control stop.  If another current signal
			 * has not been established, return the current
			 * siginfo, if any, to the memory manager.
			 */
			if (lwp->lwp_cursig == 0 && lwp->lwp_curinfo != NULL) {
				kmem_free((caddr_t)lwp->lwp_curinfo,
				    sizeof (*lwp->lwp_curinfo));
				lwp->lwp_curinfo = NULL;
			}
			/*
			 * Loop around again in case we were stopped
			 * on a job control signal and a /proc stop
			 * request was posted or another current signal
			 * was established while we were stopped.
			 */
			continue;
		}
		/*
		 * Loop on the pending signals until we find a
		 * non-held signal that is traced or not ignored.
		 * First check the signals pending for the lwp,
		 * then the signals pending for the process as a whole.
		 *
		 */
		for (;;) {
			if ((sig = fsig(&t->t_sig, t))) {
				toproc = 0;
				if (tracing(p, sig) ||
				    !sigismember(&p->p_ignore, sig))
					break;
				sigdelset(&t->t_sig, sig);
				sigdelq(p, t, sig);
			} else if ((sig = fsig(&p->p_sig, t))) {
				toproc = 1;
				if (tracing(p, sig) ||
				    !sigismember(&p->p_ignore, sig))
					break;
				sigdelset(&p->p_sig, sig);
				sigdelq(p, NULL, sig);
			} else {
				mutex_exit(&p->p_lock);
				return (0);
			}
		}

		/*
		 * If we have been informed not to stop (i.e., we are being
		 * called from within a network operation), then don't promote
		 * the signal at this time, just return the signal number.
		 * We will call issig() again later when it is safe.
		 */
		if (lwp->lwp_nostop) {
			mutex_exit(&p->p_lock);
			return (sig);
		}

		/*
		 * Promote the signal from pending to current.
		 *
		 * Note that sigdeq() will set lwp->lwp_curinfo to NULL
		 * if no siginfo_t exists for this signal.
		 */
		lwp->lwp_cursig = (u_char)sig;
		ASSERT(lwp->lwp_curinfo == NULL);
		if (toproc) {
			sigdelset(&p->p_sig, sig);
			sigdeq(p, NULL, sig, &lwp->lwp_curinfo);
		} else {
			sigdelset(&t->t_sig, sig);
			sigdeq(p, t, sig, &lwp->lwp_curinfo);
		}

		if (tracing(p, sig))
			stop(t, PR_SIGNALLED, sig);

		/*
		 * Loop around to check for requested stop before
		 * performing the usual current-signal actions.
		 */
	}
}

/*
 * Return true if the process is currently stopped showing PR_JOBCONTROL.
 * This is true only if all of the process's lwp's are so stopped.
 * If this is asked by one of the lwps in the process, exclude that lwp.
 */
int
jobstopped(p)
	register proc_t *p;
{
	register kthread_t *t;

	ASSERT(MUTEX_HELD(&p->p_lock));
	ASSERT(SCHEDLOCK_HELD());

	if ((t = p->p_tlist) == NULL)
		return (0);

	do {
		/* ignore current, zombie and suspended lwps in the test */
		if (t == curthread || t->t_state == TS_ZOMB || SUSPENDED(t))
			continue;
		if (t->t_state != TS_STOPPED || t->t_whystop != PR_JOBCONTROL)
			return (0);
	} while ((t = t->t_forw) != p->p_tlist);

	return (1);
}

/*
 * Put the specified lwp into the stopped state and notify tracers.
 */
void
stop(t, why, what)
	register kthread_t *	t;
	register int		why;
	register int		what;
{
	register proc_t *	p = ttoproc(t);
	register klwp_t *	lwp = ttolwp(t);
	register kthread_t *	tx;
	register int		procstop;
	register int		s;
	register int		flags = (TPSTART|TXSTART|TCSTART);

	ASSERT(t == curthread);

	/*
	 * Can't stop a system process.
	 */
	if (p == NULL || lwp == NULL || (p->p_flag & SSYS) || p->p_as == NULL)
		return;

	ASSERT(MUTEX_HELD(&p->p_lock));

	if (why != PR_SUSPENDED) {
		/*
		 * Don't stop an lwp with SIGKILL pending.
		 * Don't stop if the process or lwp is exiting.
		 */
		if (lwp->lwp_cursig == SIGKILL ||
		    sigismember(&t->t_sig, SIGKILL) ||
		    sigismember(&p->p_sig, SIGKILL) ||
		    (t->t_flag & LWPEXIT) ||
		    (p->p_flag & EXITLWPS))
			return;
	}

	/*
	 * Make sure we don't deadlock on a recursive call to prstop().
	 * prstop() sets the lwp_nostop flag.
	 */
	if (lwp->lwp_nostop)
		return;

	/*
	 * Make sure the lwp is in an orderly state for inspection
	 * by a debugger through /proc or for dumping via core().
	 */
	mutex_exit(&p->p_lock);
	prstop(lwp, why, what);
	mutex_enter(&p->p_lock);
	if (why == PR_SUSPENDED && (--p->p_lwprcnt == 0))
		cv_signal(&p->p_holdlwps);
	s = sched_lock();
	ASSERT(t->t_state == TS_ONPROC);

	switch (why) {
	case PR_JOBCONTROL:
		flags &= ~TXSTART;
		break;

	case PR_SUSPENDED:
		flags &= ~TCSTART;
		break;

	default:	/* /proc stop */
		flags &= ~TPSTART;
		/*
		 * Do synchronous stop unless the async-stop flag is set.
		 */
		if (why != PR_REQUESTED && !(p->p_flag & (SPASYNC|SPRSTOP))) {
			p->p_flag |= SPRSTOP;
			for (tx = t->t_forw; tx != t; tx = tx->t_forw) {
				if (!ISTOPPED(tx) && !(tx->t_flag & TPRSTOP)) {
					if (tx->t_state == TS_SLEEP &&
					    (tx->t_schedflag & WAKEABLE)) {
						/*
						 * Don't actually wake it up
						 * if it's in lwp_cond_wait()
						 * or lwp_mutex_enter().
						 * Make it virtually stopped.
						 */
						if (tx->t_wchan0)
							tx->t_flag |= TPRSTOP;
						else
							setrun_locked(tx);
					}
#ifdef MP
					/*
					 * force the thread into the kernel
					 * if it is not already there.
					 */
					if (tx->t_state == TS_ONPROC &&
					    tx->t_cpu != CPU) {
						aston(tx);
						poke_cpu(tx->t_cpu->cpu_id);
					}
#endif /* MP */
				}
			}
		}
		break;
	}

	if (why == PR_JOBCONTROL) {
		/*
		 * Determine if the whole process is jobstopped.
		 */
		procstop = jobstopped(p);
		sched_unlock(s);
		if (procstop) {
			mutex_exit(&p->p_lock);
			mutex_enter(&pidlock);
			p->p_wcode = CLD_STOPPED;
			p->p_wdata = what;	/* XXX: varied? */
			sigcld(p);
			mutex_exit(&pidlock);
			mutex_enter(&p->p_lock);
		} else {
			/*
			 * Keep applying the stopping signal to the process
			 * until all lwps that are willing to stop do stop.
			 */
			sigtoproc(p, NULL, what, 0);
		}
		s = sched_lock();
	} else {
		/*
		 * Do process-level notification when all lwps are
		 * either stopped on events of interest to /proc
		 * or are stopped showing PR_SUSPENDED or are zombies.
		 */
		procstop = 1;
		for (tx = t->t_forw; procstop && tx != t; tx = tx->t_forw) {
			switch (tx->t_state) {
			case TS_ZOMB:
				break;
			case TS_SLEEP:
				/* not virtually stopped? */
				if (!tx->t_wchan0 ||
				    !(tx->t_schedflag & WAKEABLE) ||
				    !(tx->t_flag & TPRSTOP))
					procstop = 0;
				break;
			case TS_STOPPED:
				/* jobcontrol stopped? */
				if ((tx->t_flag & (TCSTART|TPSTART))
				    == (TCSTART|TPSTART))
					procstop = 0;
				break;
			default:
				procstop = 0;
				break;
			}
		}
		if (procstop || why != PR_SUSPENDED) {
			sched_unlock(s);
			if (procstop) {
				if (p->p_flag & STRC) {
					/* ptrace() compatibility */
					mutex_exit(&p->p_lock);
					mutex_enter(&pidlock);
					p->p_wcode = CLD_TRAPPED;
					p->p_wdata = (why == PR_SIGNALLED)?
					    what : SIGTRAP;
					cv_broadcast(&p->p_cv);
					cv_broadcast(&p->p_parent->p_cv);
					mutex_exit(&pidlock);
					mutex_enter(&p->p_lock);
				}
				if (p->p_trace)		/* /proc */
					prnotify(p->p_trace);
				p->p_flag &= ~SPRSTOP;
			}
			if (why != PR_SUSPENDED) {
				if (t->t_trace)		/* /proc */
					prnotify(t->t_trace);
				t->t_flag &= ~TPRSTOP;
				prnostep(lwp);
			}
			s = sched_lock();
		}
	}

	t->t_state = TS_STOPPED;
	t->t_flag |= flags;
	t->t_whystop = (short)why;
	t->t_whatstop = (short)what;
	CL_STOP(t, why, what);
	(void) new_mstate(t, LMS_STOPPED);

	if (why != PR_SUSPENDED) {
		/*
		 * We may have gotten a SIGKILL when we
		 * released p->p_lock; make one last check.
		 */
		if (sigismember(&t->t_sig, SIGKILL) ||
		    sigismember(&p->p_sig, SIGKILL) ||
		    (t->t_flag & LWPEXIT) ||
		    (p->p_flag & EXITLWPS)) {
			t->t_flag |= TXSTART|TPSTART;
			setrun_locked(t);
		}
	}

	sched_unlock(s);

	mutex_exit(&p->p_lock);
	swtch();
	mutex_enter(&p->p_lock);
}

/*
 * Perform the action specified by the current signal.
 * The usual sequence is:
 * 	if (issig())
 * 		psig();
 * The signal bit has already been cleared by issig(),
 * the current signal number has been stored in lwp_cursig,
 * and the current siginfo is now referenced by lwp_curinfo.
 */

void
psig()
{
	register kthread_t *t = curthread;
	register proc_t *p = ttoproc(t);
	register klwp_t *lwp = ttolwp(t);
	register int sig = lwp->lwp_cursig;
	void (*func)();
	int rc, code;

	mutex_enter(&p->p_lock);
	code = CLD_KILLED;

	if (p->p_flag & EXITLWPS) {
		lwp_exit();
#ifdef LOCKNEST	/* Unlocked in lwp_exit */
		mutex_exit(&p->p_lock);
#endif
		return;			/* not reached */
	}

	ASSERT(sig);
	ASSERT(!sigismember(&p->p_ignore, sig));

	if ((func = u.u_signal[sig-1]) == SIG_DFL)
		mutex_exit(&p->p_lock);
	else {
		k_siginfo_t *sip = NULL;

		/*
		 * save siginfo pointer here, in case the
		 * the signal's reset bit is on
		 *
		 * The presence of a current signal prevents paging
		 * from succeeding over a network.  We copy the current
		 * signal information to the side and cancel the current
		 * signal so that sendsig() will succeed.
		 */
		if (sigismember(&p->p_siginfo, sig)) {
			if (lwp->lwp_curinfo) {
				bcopy((caddr_t)&lwp->lwp_curinfo->sq_info,
				    (caddr_t)&lwp->lwp_siginfo,
				    sizeof (k_siginfo_t));
				sip = &lwp->lwp_siginfo;
			} else if (sig == SIGPROF &&
			    t->t_rprof != NULL &&
			    t->t_rprof->rp_anystate &&
			    lwp->lwp_siginfo.si_signo == SIGPROF)
				sip = &lwp->lwp_siginfo;
		}

		if (t->t_flag & TOMASK)
			t->t_flag &= ~TOMASK;
		else
			lwp->lwp_sigoldmask = t->t_hold;
		sigorset(&t->t_hold, &u.u_sigmask[sig-1]);
		if (!sigismember(&u.u_signodefer, sig))
			sigaddset(&t->t_hold, sig);
		if (sigismember(&u.u_sigresethand, sig))
			setsigact(sig, SIG_DFL, nullsmask, 0);
		lwp->lwp_cursig = 0;
		if (lwp->lwp_curinfo) {
			kmem_free((caddr_t)lwp->lwp_curinfo,
			    sizeof (*lwp->lwp_curinfo));
			lwp->lwp_curinfo = NULL;
		}
		mutex_exit(&p->p_lock);
		lwp->lwp_ru.nsignals++;
		rc = sendsig(sig, sip, func);
		if (rc)
			return;
		sig = lwp->lwp_cursig = SIGSEGV;
	}

	if (sigismember(&coredefault, sig)) {
		p->p_flag |= COREDUMP;
		/* terminate all LWPs but don't discard them */
		exitlwps(p);
#ifdef C2_AUDIT
		if (audit_active)		/* audit core dump */
			audit_core_start(sig);
#endif
		if (core("core", ttoproc(t), CRED(),
		    u.u_rlimit[RLIMIT_CORE].rlim_cur, sig) == 0)
			code = CLD_DUMPED;
#ifdef C2_AUDIT
		if (audit_active)		/* audit core dump */
			audit_core_finish(code);
#endif
		p->p_flag &= ~COREDUMP;
	}

	exit(code, sig);
}

/*
 * Find next unheld signal in ssp for thread t.
 */
int
fsig(ssp, t)
	register k_sigset_t *ssp;
	register kthread_id_t t;
{
	register i, sig;
	k_sigset_t temp;

	temp = *ssp;
	sigdiffset(&temp, &t->t_hold);
	if (ttoproc(t)->p_flag & SVFORK)
		sigdiffset(&temp, &holdvfork);
	if (sigismember(&temp, SIGKILL))
		return (SIGKILL);
	if (sigismember(&temp, SIGPROF))
		return (SIGPROF);
	for (i = 0; i < sizeof (k_sigset_t)/sizeof (int); i++) {
		if (temp.__sigbits[i])
			return (i*32 + highbit(temp.__sigbits[i]));
	}
	return (0);
}

void
setsigact(sig, disp, mask, flags)
	register int sig;
	register void (*disp)();
	k_sigset_t mask;
	register int flags;
{
	register proc_t *pp = ttoproc(curthread);
	int s;

	ASSERT(MUTEX_HELD(&pp->p_lock));

	u.u_signal[sig - 1] = disp;

	if (disp != SIG_DFL && disp != SIG_IGN) {
		sigdelset(&pp->p_ignore, sig);
		sigdiffset(&mask, &cantmask);
		u.u_sigmask[sig - 1] = mask;
		if (!sigismember(&cantreset, sig)) {
			if (flags & SA_RESETHAND)
				sigaddset(&u.u_sigresethand, sig);
			else
				sigdelset(&u.u_sigresethand, sig);
		}
		if (flags & SA_NODEFER)
			sigaddset(&u.u_signodefer, sig);
		else
			sigdelset(&u.u_signodefer, sig);
		if (flags & SA_RESTART)
			sigaddset(&u.u_sigrestart, sig);
		else
			sigdelset(&u.u_sigrestart, sig);
		if (flags & SA_ONSTACK)
			sigaddset(&u.u_sigonstack, sig);
		else
			sigdelset(&u.u_sigonstack, sig);
		if (flags & SA_SIGINFO)
			sigaddset(&pp->p_siginfo, sig);
		else if (sigismember(&pp->p_siginfo, sig))
			sigdelset(&pp->p_siginfo, sig);
	} else if (disp == SIG_IGN ||
	    (disp == SIG_DFL && sigismember(&ignoredefault, sig))) {
		sigaddset(&pp->p_ignore, sig);
		sigdelset(&pp->p_sig, sig);
		sigdelq(pp, NULL, sig);
	} else
		sigdelset(&pp->p_ignore, sig);

	switch (sig) {
	case SIGCLD:
		if (flags & SA_NOCLDWAIT) {
			register proc_t *cp, *tp;

			pp->p_flag |= SNOWAIT;
			mutex_exit(&pp->p_lock);
			mutex_enter(&pidlock);
			for (cp = pp->p_child; cp != NULL; cp = tp) {
				tp = cp->p_sibling;
				if (cp->p_stat == SZOMB)
					freeproc(cp);
			}
			mutex_exit(&pidlock);
			mutex_enter(&pp->p_lock);
		} else {
			pp->p_flag &= ~SNOWAIT;
		}
		if (flags & SA_NOCLDSTOP)
			pp->p_flag &= ~SJCTL;
		else
			pp->p_flag |= SJCTL;
		break;

	case SIGWAITING:
		if (flags & SA_WAITSIG) {
			if (!(pp->p_flag & SWAITSIG)) {
				pp->p_flag |= SWAITSIG;
				s = sched_lock();
				pp->p_lwpblocked += 1;
				sched_unlock(s);
			}
		} else if (pp->p_flag & SWAITSIG) {
			pp->p_flag &= ~SWAITSIG;
			s = sched_lock();
			pp->p_lwpblocked -= 1;
			sched_unlock(s);
		}
		break;
	}
}

void
sigcld(cp)
	register proc_t *cp;
{
	register proc_t *pp = cp->p_parent;
	k_siginfo_t info;

	ASSERT(MUTEX_HELD(&pidlock));

	switch (cp->p_wcode) {

		case CLD_EXITED:
		case CLD_DUMPED:
		case CLD_KILLED:
			ASSERT(cp->p_stat == SZOMB);
			cv_broadcast(&pp->p_cv);
			cv_broadcast(&cp->p_cv);
			if (!(pp->p_flag & SNOWAIT))
				break;
			freeproc(cp);
			return;

		case CLD_STOPPED:
		case CLD_CONTINUED:
			cv_broadcast(&pp->p_cv);
			cv_broadcast(&cp->p_cv);
			if (pp->p_flag & SJCTL)
				break;
			return;

		default:
			return;
	}

	winfo(cp, &info, 0);
	mutex_enter(&pp->p_lock);
	sigaddq(pp, NULL, &info, KM_SLEEP);
	mutex_exit(&pp->p_lock);
}

int
sigsendproc(p, pv)
	register proc_t *p;
	register sigsend_t *pv;
{
	register struct cred *cr;

	ASSERT(MUTEX_HELD(&pidlock));

	if (p->p_pid == 1 && pv->sig && sigismember(&cantmask, pv->sig))
		return (EPERM);

	cr = CRED();

	mutex_enter(&p->p_crlock);
	if (pv->checkperm == 0 || hasprocperm(p->p_cred, cr) ||
	    (pv->sig == SIGCONT && p->p_sessp == ttoproc(curthread)->p_sessp)) {
		mutex_exit(&p->p_crlock);
		pv->perm++;
		if (pv->sig) {
			k_siginfo_t info;
			struct_zero((caddr_t)&info, sizeof (info));
			info.si_signo = pv->sig;
			info.si_code = SI_USER;
			info.si_pid = ttoproc(curthread)->p_pid;
			info.si_uid = cr->cr_ruid;
			mutex_enter(&p->p_lock);
			sigaddq(p, NULL, &info, KM_SLEEP);
			mutex_exit(&p->p_lock);
		}
	} else
		mutex_exit(&p->p_crlock);

	return (0);
}

int
sigsendset(psp, sig)
	register procset_t *psp;
	register sig;
{
	sigsend_t v;
	register int error;

	v.sig = sig;
	v.perm = 0;
	v.checkperm = 1;

	error = dotoprocs(psp, sigsendproc, (char *)&v);
	if (error == 0 && v.perm == 0)
		return (EPERM);

	return (error);
}

/*
 * Dequeue a queued siginfo structure.
 * If a non-null thread pointer is passed then dequeue from
 * the thread queue, otherwise dequeue from the process queue.
 */
void
sigdeq(p, t, sig, qpp)
	register proc_t *p;
	register kthread_t *t;
	int sig;
	sigqueue_t **qpp;
{
	register sigqueue_t **psqp, *sqp;

	ASSERT(MUTEX_HELD(&p->p_lock));

	*qpp = NULL;

	if (t != (kthread_t *)NULL)
		psqp = &t->t_sigqueue;
	else
		psqp = &p->p_sigqueue;

	for (;;) {
		if ((sqp = *psqp) == NULL)
			return;
		if (sqp->sq_info.si_signo == sig)
			break;
		else
			psqp = &sqp->sq_next;
	}
	*qpp = sqp;
	*psqp = sqp->sq_next;
	for (sqp = *psqp; sqp; sqp = sqp->sq_next) {
		if (sqp->sq_info.si_signo == sig) {
			if (t != (kthread_t *)NULL)
				sigaddset(&t->t_sig, sig);
			else
				sigaddset(&p->p_sig, sig);
			break;
		}
	}
}

/*
 * Delete queued siginfo structures.
 * If a non-null thread pointer is passed then delete from
 * the thread queue, otherwise delete from the process queue.
 */
void
sigdelq(p, t, sig)
	proc_t *p;
	kthread_t *t;
	int sig;
{
	register sigqueue_t **psqp, *sqp;

	/* ASSERT(MUTEX_HELD(&p->p_lock)); */

	if (t != (kthread_t *)NULL)
		psqp = &t->t_sigqueue;
	else
		psqp = &p->p_sigqueue;

	while (*psqp) {
		sqp = *psqp;
		if (sig == 0 || sqp->sq_info.si_signo == sig) {
			*psqp = sqp->sq_next;
			kmem_free(sqp, sizeof (sigqueue_t));
		} else
			psqp = &sqp->sq_next;
	}
}

/*
 * Add a siginfo structure to a queue.
 * If a non-null thread pointer is passed then add to
 * the thread queue, otherwise add to the process queue.
 * jobcontrol signals are sent to the process regardless.
 */
void
sigaddq(p, t, infop, km_flags)
	proc_t *p;
	kthread_t *t;
	k_siginfo_t *infop;
	int km_flags;
{
	register sigqueue_t *sqp, **psqp;
	register int sig = infop->si_signo;

	ASSERT(MUTEX_HELD(&p->p_lock));
	ASSERT(sig >= 1 && sig < NSIG);

	if (!tracing(p, sig)) {
		if (sigismember(&p->p_ignore, sig))
			goto postsig;
		/*
		 * If the process isn't requesting siginfo and it isn't
		 * blocking the signal (it *could* change it's mind while
		 * the signal is pending) then don't bother creating one.
		 */
		if (!sigismember(&p->p_siginfo, sig) &&
		    !sigismember(&p->p_user.u_signodefer, sig))
			goto postsig;
	}

	sqp = (sigqueue_t *)kmem_alloc(sizeof (sigqueue_t), km_flags);
	if (sqp == NULL)
		goto postsig;

	if (t == NULL || sig == SIGCONT || sigismember(&stopdefault, sig))
		psqp = &p->p_sigqueue;
	else
		psqp = &t->t_sigqueue;

	for (; *psqp != NULL; psqp = &(*psqp)->sq_next)
		if ((*psqp)->sq_info.si_signo == sig) {
			kmem_free(sqp, sizeof (sigqueue_t));
			return;
		}

	*psqp = sqp;
	sqp->sq_next = NULL;

	bcopy((caddr_t)infop, (caddr_t)&sqp->sq_info, sizeof (k_siginfo_t));

postsig:
	sigtoproc(p, t, sig, infop->si_code <= 0);
}

sigqueue_t	*
sigappend(toks, toqueue, fromks, fromqueue)
	register k_sigset_t	*toks;
	register sigqueue_t	*toqueue;
	register k_sigset_t	*fromks;
	register sigqueue_t	*fromqueue;
{
	register sigqueue_t	**endsq;

	/*
	 * Assume that the caller locked the process that the
	 * signals are being sent to.
	 */

	sigorset(toks, fromks);
	if (fromqueue != NULL) {
		if (toqueue == NULL)
			toqueue = fromqueue;
		else {
			for (endsq = &toqueue->sq_next;
			    *endsq != NULL;
			    endsq = &(*endsq)->sq_next)
				;
			*endsq = fromqueue;
		}
	}
	return (toqueue);
}

sigqueue_t	*
sigprepend(toks, toqueue, fromks, fromqueue)
	register k_sigset_t	*toks;
	register sigqueue_t	*toqueue;
	register k_sigset_t	*fromks;
	register sigqueue_t	*fromqueue;
{
	register sigqueue_t	*endqueue;

	/*
	 * Assume that the caller locked the process that the
	 * signals are being sent to.
	 */

	sigorset(toks, fromks);
	if (fromqueue != NULL) {
		for (endqueue = fromqueue; endqueue->sq_next;
		    endqueue = endqueue->sq_next)
			;
		endqueue->sq_next = toqueue;
		toqueue = fromqueue;
	}
	return (toqueue);
}

/*
 * Handle stop-on-fault processing for the debugger.  Returns 0
 * if the fault is cleared during the stop, nonzero if it isn't.
 */
int
stop_on_fault(fault, sip)
	register u_int  fault;
	register k_siginfo_t *sip;
{
	register proc_t *p = ttoproc(curthread);
	register klwp_t	*lwp = ttolwp(curthread);

	ASSERT(prismember(&p->p_fltmask, fault));

	/*
	 * Record current fault and siginfo structure so debugger can
	 * find it.
	 */
	mutex_enter(&p->p_lock);
	lwp->lwp_curflt = (u_char)fault;
	lwp->lwp_siginfo = *sip;

	stop(curthread, PR_FAULTED, fault);

	fault = lwp->lwp_curflt;
	lwp->lwp_curflt = 0;
	mutex_exit(&p->p_lock);
	return (fault);
}

sigorset(s1, s2)
	k_sigset_t *s1, *s2;
{
	s1->__sigbits[0] |= s2->__sigbits[0];
	s1->__sigbits[1] |= s2->__sigbits[1];
}

sigandset(s1, s2)
	k_sigset_t *s1, *s2;
{
	s1->__sigbits[0] &= s2->__sigbits[0];
	s1->__sigbits[1] &= s2->__sigbits[1];
}

sigdiffset(s1, s2)
	k_sigset_t *s1, *s2;
{

	s1->__sigbits[0] &= ~(s2->__sigbits[0]);
	s1->__sigbits[1] &= ~(s2->__sigbits[1]);
}
void
sigintr(smask, intable)
	k_sigset_t	*smask;
	int		intable;	/* reset if nointr specified. */
{
	proc_t *p;

	/*
	 * Mask out all signals except SIGHUP, SIGINT, SIGQUIT
	 *    and SIGTERM. (Preserving the existing masks).
	 *    This function supports the -intr nfs and ufs mount option.
	 */

	/*
	 * don't do kernel threads
	 */
	if (ttolwp(curthread) == NULL)
		return;

	/*
	 * get access to signal mask
	 */
	p = ttoproc(curthread);
	mutex_enter(&p->p_lock);

	/*
	 * remember the current mask
	 */
	*smask = curthread->t_hold;

	/*
	 * mask out all signals
	 */
	sigfillset(&curthread->t_hold);

	/*
	 * unmask the signals that can't be masked (e.g., KILL)
	 */
	sigdiffset(&curthread->t_hold, &cantmask);

	/*
	 * Re-enable HUP, QUIT, and TERM iff they were originally enabled
	 * Re-enable INT iff it's originally enabled and the NFS mount option
	 * nointr is not set.
	 */
	if (!sigismember(smask, SIGHUP))
		sigdelset(&curthread->t_hold, SIGHUP);
	if (!sigismember(smask, SIGINT) && intable)
		sigdelset(&curthread->t_hold, SIGINT);
	if (!sigismember(smask, SIGQUIT))
		sigdelset(&curthread->t_hold, SIGQUIT);
	if (!sigismember(smask, SIGTERM))
		sigdelset(&curthread->t_hold, SIGTERM);

	/*
	 * release access to signal mask
	 */
	mutex_exit(&p->p_lock);
}

void
sigunintr(smask)
	k_sigset_t	*smask;
{
	proc_t *p;
	/*
	 * Reset previous mask (See sigintr() above)
	 */
	if (ttolwp(curthread) != NULL) {
		p = ttoproc(curthread);
		mutex_enter(&p->p_lock);
		curthread->t_hold = *smask;
		mutex_exit(&p->p_lock);
	}
}

/*
 * check if process should be sent a SIGWAITING signal.
 * this happens when the number of LWPs that are indefinately
 * blocked equals the number of LWPs in the process.
 */
sigwaiting_check(lp)
	kmutex_t *lp;
{
	proc_t *p = ttoproc(curthread);
	int s;

	if (p != NULL) {
		if (lp != &p->p_lock)
			mutex_enter(&p->p_lock);
		s = sched_lock();
		++p->p_lwpblocked;
		sched_unlock(s);
		if (p->p_lwpblocked == p->p_lwpcnt) {
			if (!sigismember(&p->p_ignore, SIGWAITING) &&
			    !sigisheld(p, SIGWAITING))
				sigtoproc(p, NULL, SIGWAITING, 0);
		}
		if (lp != &p->p_lock)
			mutex_exit(&p->p_lock);
	}
}
