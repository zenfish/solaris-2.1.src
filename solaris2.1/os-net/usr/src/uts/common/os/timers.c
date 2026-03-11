#ident	"@(#)timers.c	1.17	92/07/28 SMI"

/*	From	kern_time.c 2.20 90/02/01 SMI; from UCB 7.5 7/21/87	*/

/*
 * Copyright (c) 1982, 1986 Regents of the University of California.
 * All rights reserved.  The Berkeley software License Agreement
 * specifies the terms and conditions for redistribution.
 */


#include <sys/param.h>
#include <sys/user.h>
#include <sys/vnode.h>
#include <sys/proc.h>
#include <sys/time.h>
#include <sys/systm.h>
#include <sys/kmem.h>
#include <sys/cpuvar.h>

/*
 * macro to compare a timeval to a timestruc
 */

#define	TVTSCMP(tvp, tsp, cmp) \
	((tvp)->tv_sec cmp (tsp)->tv_sec || \
	((tvp)->tv_sec == (tsp)->tv_sec && \
	(tvp)->tv_usec*1000 cmp ((tsp)->tv_nsec)))

/*
 * Time of day and interval timer support.
 *
 * These routines provide the kernel entry points to get and set
 * the time-of-day and per-process interval timers.  Subroutines
 * here provide support for adding and subtracting timeval structures
 * and decrementing interval timers, optionally reloading the interval
 * timers when they expire.
 */

struct tofda {
	struct timeval *tp;
};

gettimeofday(uap, rvp)
	register struct tofda *uap;
	rval_t	*rvp;
{
	struct timeval atv;

	if (uap->tp) {
		uniqtime(&atv);
		if (copyout((caddr_t)&atv, (caddr_t)uap->tp, sizeof (atv)))
			return (EFAULT);
	}
	return (0);
}

/*
 * Get value of an interval timer.  The process virtual and
 * profiling virtual time timers are kept in the lwp struct, since
 * they can be swapped out.  These are kept internally in the
 * way they are specified externally: in time until they expire.
 *
 * The real time interval timer is kept in the thread struct
 * for the lwp, and its value (it_value) is kept as an absolute
 * time rather than as a delta, so that it is easy to keep
 * periodic real-time signals from drifting.  The same is true
 * for the real time profiling timer, except that it is kept in
 * the proc structure because it affects all lwps in the process.
 *
 * Virtual time timers are processed in the hardclock() routine of
 * kern_clock.c.  The real time timers are processed by timeout
 * routines, called from the softclock() routine.  Since a callout
 * may be delayed in real time due to interrupt processing in the system,
 * it is possible for the real time timeout routines (realitexpire and
 * realprofexpire, given below), to be delayed in real time past when
 * they are supposed to occur.  It does not suffice, therefore, to reload
 * the real timer .it_value from the real time timers .it_interval.
 * Rather, we compute the next time in absolute time the timer should go off.
 */

struct gtimera {
	u_int	which;
	struct itimerval *itv;
};

getitimer(uap, rvp)
	register struct gtimera *uap;
	rval_t	*rvp;
{
	struct proc *p = curproc;
	struct timeval now;
	struct itimerval aitv;

	if (uap->which > 3)
		return (EINVAL);

	mutex_enter(&p->p_lock);
	if (uap->which == ITIMER_REAL || uap->which == ITIMER_REALPROF) {
		uniqtime(&now);
		/*
		 * Convert from absoulte to relative time in .it_value
		 * part of real time timer.  If time for real time timer
		 * has passed return 0, else return difference between
		 * current time and time for the timer to go off.
		 */
		if (uap->which == ITIMER_REAL)
			aitv = curthread->t_realitimer;
		else
			aitv = p->p_rprof_timer;
		if (timerisset(&aitv.it_value))
			/* CSTYLED */
			if (timercmp(&aitv.it_value, &now, <))
				timerclear(&aitv.it_value);
			else
				timevalsub(&aitv.it_value, &now);
	} else {
		aitv = ttolwp(curthread)->lwp_timer[uap->which];
	}
	mutex_exit(&p->p_lock);
	if (copyout((caddr_t)&aitv, (caddr_t)uap->itv,
	    sizeof (struct itimerval)))
		return (EFAULT);

	return (0);
}

struct stimera {
	u_int	which;
	struct itimerval *itv;
	struct itimerval *oitv;
};

setitimer(uap, rvp)
	register struct stimera *uap;
	rval_t	*rvp;
{
	struct itimerval aitv, *aitvp;
	struct timeval now;
	register struct proc *p = curproc;
	register int tmp_id;
	void realitexpire();
	void realprofexpire();

	if (uap->which > 3)
		return (EINVAL);

	aitvp = uap->itv;
	if (uap->oitv) {
		uap->itv = uap->oitv;
		if (getitimer(uap, rvp))
			return (EFAULT);	/* only possible error */
	}
	if (aitvp == 0)
		return (0);

	if (copyin((caddr_t)aitvp, (caddr_t)&aitv,
	    sizeof (struct itimerval)))
		return (EFAULT);

	if (itimerfix(&aitv.it_value) ||
	    (itimerfix(&aitv.it_interval) && timerisset(&aitv.it_value))) {
		return (EINVAL);
	}

	mutex_enter(&p->p_lock);
	switch (uap->which) {
	case ITIMER_REAL:
		if (curthread->t_itimerid > 0) {
			/*
			 * Avoid deadlock in rt_relcallout (called from
			 * untimeout) which may go to sleep (while holding
			 * p_lock). Drop p_lock and re-acquire it after
			 * untimeout returns. Need to clear t_itimerid
			 * while holding lock.
			 */
			tmp_id = curthread->t_itimerid;
			curthread->t_itimerid = 0;
			mutex_exit(&p->p_lock);
			untimeout(tmp_id);
			mutex_enter(&p->p_lock);
		}
		if (timerisset(&aitv.it_value)) {
			uniqtime(&now);
			timevaladd(&aitv.it_value, &now);
			curthread->t_itimerid = realtime_timeout(realitexpire,
			    (caddr_t)curthread, hzto(&aitv.it_value));
		}
		curthread->t_realitimer = aitv;
		break;
	case ITIMER_REALPROF:
		if (p->p_rprof_timerid > 0) {
			tmp_id = p->p_rprof_timerid;
			p->p_rprof_timerid = 0;
			mutex_exit(&p->p_lock);
			untimeout(tmp_id);
			mutex_enter(&p->p_lock);
		}
		if (timerisset(&aitv.it_value)) {
			uniqtime(&now);
			timevaladd(&aitv.it_value, &now);
			p->p_rprof_timerid = realtime_timeout(realprofexpire,
					(caddr_t)p, hzto(&aitv.it_value));
		}
		p->p_rprof_timer = aitv;
		/* cancel any outstanding ITIMER_PROF */
		aitvp = &ttolwp(curthread)->lwp_timer[ITIMER_PROF];
		timerclear(&aitvp->it_interval);
		timerclear(&aitvp->it_value);
		if (timerisset(&aitv.it_value)) {
			register kthread_t *t;

			/*
			 * Allocate the SIGPROF buffers, if possible.
			 * Sleeping here could lead to deadlock.
			 */
			t = p->p_tlist;
			do {
				if (t->t_rprof == NULL) {
					t->t_rprof = (struct rprof *)
					    kmem_zalloc(sizeof (struct rprof),
					    KM_NOSLEEP);
				}
			} while ((t = t->t_forw) != p->p_tlist);
		}
		break;
	case ITIMER_VIRTUAL:
		ttolwp(curthread)->lwp_timer[ITIMER_VIRTUAL] = aitv;
		break;
	case ITIMER_PROF:
		/* silently ignore if ITIMER_REALPROF is in effect */
		if (p->p_rprof_timerid == 0)
			ttolwp(curthread)->lwp_timer[ITIMER_PROF] = aitv;
		break;
	}
	mutex_exit(&p->p_lock);
	return (0);
}

/*
 * Real interval timer expired:
 * send process whose timer expired an alarm signal.
 * If time is not set up to reload, then just return.
 * Else compute next time timer should go off which is > current time.
 * This is where delay in processing this timeout causes multiple
 * SIGALRM calls to be compressed into one.
 */
static void
realitexpire(t)
	register kthread_t *t;
{
	register struct proc *p = ttoproc(t);

	mutex_enter(&p->p_lock);
	sigtoproc(p, t, SIGALRM, 0);
	if (!timerisset(&t->t_realitimer.it_interval)) {
		timerclear(&t->t_realitimer.it_value);
		t->t_itimerid = 0;
		mutex_exit(&p->p_lock);
		return;
	}

	for (;;) {
		timevaladd(&t->t_realitimer.it_value,
		    &t->t_realitimer.it_interval);
		/* CSTYLED */
		if (TVTSCMP(&t->t_realitimer.it_value, &hrestime, >)) {
			t->t_itimerid = realtime_timeout(realitexpire,
				(caddr_t)t, hzto(&t->t_realitimer.it_value));
			mutex_exit(&p->p_lock);
			return;
		}
	}
	/* NOTREACHED */
}

/*
 * Real time profiling interval timer expired:
 * Increment microstate counters for each lwp in the process
 * and ensure that running lwps are kicked into the kernel.
 * If time is not set up to reload, then just return.
 * Else compute next time timer should go off which is > current time,
 * as above.
 */
static void
realprofexpire(p)
	register struct proc *p;
{
	register kthread_t *t;
	int s;

	mutex_enter(&p->p_lock);
	s = sched_lock();
	if ((t = p->p_tlist) == NULL) {
		sched_unlock(s);
		mutex_exit(&p->p_lock);
		return;
	}
	do {
		register int mstate;

		/*
		 * Attempt to allocate the SIGPROF buffer, but don't sleep.
		 */
		if (t->t_rprof == NULL)
			t->t_rprof = (struct rprof *)
			    kmem_zalloc(sizeof (struct rprof), KM_NOSLEEP);
		if (t->t_rprof == NULL)
			continue;

		switch (t->t_state) {
		case TS_SLEEP:
			/*
			 * Don't touch the lwp is it is swapped out.
			 */
			if (!(t->t_schedflag & TLOAD)) {
				mstate = LMS_SLEEP;
				break;
			}
			switch (mstate = ttolwp(t)->lwp_mstate.ms_prev) {
			case LMS_TFAULT:
			case LMS_DFAULT:
			case LMS_KFAULT:
			case LMS_USER_LOCK:
				break;
			default:
				mstate = LMS_SLEEP;
				break;
			}
			break;
		case TS_RUN:
			mstate = LMS_WAIT_CPU;
			break;
		case TS_ONPROC:
			switch (mstate = t->t_mstate) {
			case LMS_USER:
			case LMS_SYSTEM:
			case LMS_TRAP:
				break;
			default:
				mstate = LMS_SYSTEM;
				break;
			}
			break;
		default:
			mstate = t->t_mstate;
			break;
		}
		t->t_rprof->rp_anystate = 1;
		t->t_rprof->rp_state[mstate]++;
		t->t_sigpending = 1;	/* XXX: aston(t) */
#ifdef MP
		/*
		 * force the thread into the kernel
		 * if it is not already there.
		 */
		if (t->t_state == TS_ONPROC &&
		    t->t_cpu != CPU)
			poke_cpu(t->t_cpu->cpu_id);
#endif /* MP */
	} while ((t = t->t_forw) != p->p_tlist);
	sched_unlock(s);

	if (!timerisset(&p->p_rprof_timer.it_interval)) {
		timerclear(&p->p_rprof_timer.it_value);
		p->p_rprof_timerid = 0;
		mutex_exit(&p->p_lock);
		return;
	}

	for (;;) {
		timevaladd(&p->p_rprof_timer.it_value,
		    &p->p_rprof_timer.it_interval);
		/* CSTYLED */
		if (TVTSCMP(&p->p_rprof_timer.it_value, &hrestime, >)) {
			p->p_rprof_timerid = realtime_timeout(realprofexpire,
			    (caddr_t)p, hzto(&p->p_rprof_timer.it_value));
			mutex_exit(&p->p_lock);
			return;
		}
	}
	/* NOTREACHED */
}

/*
 * Check that a proposed value to load into the .it_value or
 * .it_interval part of an interval timer is acceptable, and
 * fix it to have at least minimal value (i.e. if it is less
 * than the resolution of the clock, round it up.)
 */
itimerfix(tv)
	struct timeval *tv;
{
	if (tv->tv_sec < 0 || tv->tv_sec > 100000000 ||
	    tv->tv_usec < 0 || tv->tv_usec >= 1000000)
		return (EINVAL);
	if (tv->tv_sec == 0 && tv->tv_usec != 0 && tv->tv_usec < usec_per_tick)
		tv->tv_usec = usec_per_tick;
	return (0);
}

/*
 * Decrement an interval timer by a specified number
 * of microseconds, which must be less than a second,
 * i.e. < 1000000.  If the timer expires, then reload
 * it.  In this case, carry over (usec - old value) to
 * reducint the value reloaded into the timer so that
 * the timer does not drift.  This routine assumes
 * that it is called in a context where the timers
 * on which it is operating cannot change in value.
 */
itimerdecr(itp, usec)
	register struct itimerval *itp;
	int usec;
{

	if (itp->it_value.tv_usec < usec) {
		if (itp->it_value.tv_sec == 0) {
			/* expired, and already in next interval */
			usec -= itp->it_value.tv_usec;
			goto expire;
		}
		itp->it_value.tv_usec += 1000000;
		itp->it_value.tv_sec--;
	}
	itp->it_value.tv_usec -= usec;
	usec = 0;
	if (timerisset(&itp->it_value))
		return (1);
	/* expired, exactly at end of interval */
expire:
	if (timerisset(&itp->it_interval)) {
		itp->it_value = itp->it_interval;
		itp->it_value.tv_usec -= usec;
		if (itp->it_value.tv_usec < 0) {
			itp->it_value.tv_usec += 1000000;
			itp->it_value.tv_sec--;
		}
	} else
		itp->it_value.tv_usec = 0;		/* sec is already 0 */
	return (0);
}

/*
 * Add and subtract routines for timevals.
 * N.B.: subtract routine doesn't deal with
 * results which are before the beginning,
 * it just gets very confused in this case.
 * Caveat emptor.
 */
timevaladd(t1, t2)
	struct timeval *t1, *t2;
{

	t1->tv_sec += t2->tv_sec;
	t1->tv_usec += t2->tv_usec;
	timevalfix(t1);
}

timevalsub(t1, t2)
	struct timeval *t1, *t2;
{

	t1->tv_sec -= t2->tv_sec;
	t1->tv_usec -= t2->tv_usec;
	timevalfix(t1);
}

timevalfix(t1)
	struct timeval *t1;
{

	if (t1->tv_usec < 0) {
		t1->tv_sec--;
		t1->tv_usec += 1000000;
	}
	if (t1->tv_usec >= 1000000) {
		t1->tv_sec++;
		t1->tv_usec -= 1000000;
	}
}

/*
 * Convert a timeval to 60ths of a second, for the benefit of old-style UNIX
 * interfaces that expect times in clock ticks.
 */
scale60(tvp)
	register struct timeval *tvp;
{
	return (tvp->tv_sec * 60 + tvp->tv_usec / 16667);
}

/*
 * MICROFUDGE is used by "hzto" to relax its calculation
 * just a little bit; if an integer number of ticks take
 * us to less than MICROFUDGE microseconds before the
 * destination time, we call it "enough" and do not wait
 * the extra tick.
 */
#ifndef MICROFUDGE
#define	MICROFUDGE	10
#endif

/*
 * Compute number of hz until specified time.
 * Used to compute third argument to timeout() from an
 * absolute time.
 */
hzto(tv)
	struct timeval *tv;
{
	register long ticks, sec, usec;
	int s = splclock();

	/*
	 * Compute number of ticks we will see between now and
	 * the target time; returns "1" if the destination time
	 * is before the next tick, so we always get some delay,
	 * and returns 0x7fffffff ticks if we would overflow.
	 */
	sec = tv->tv_sec - hrestime.tv_sec;
	usec = tv->tv_usec - (hrestime.tv_nsec/1000);
	if (usec < 0) {
		sec--;
		usec += 1000000;
	}
	ticks = usec * hz / 1000000;    /* integer ticks in usec delay */
	usec -= (ticks * 1000000) / hz; /* microseconds remaining */

	if (usec >= 1000000 - MICROFUDGE)
		ticks++;
	/*
	 * Compute ticks, accounting for negative and overflow as above.
	 * Overflow protection kicks in at about 70 weeks for hz=50
	 * and at about 35 weeks for hz=100.
	 */
	if ((sec < 0) || ((sec == 0) && (ticks < 1)))
		ticks = 1;			/* protect vs nonpositive */
	else if (sec > (0x7fffffff - ticks) / hz)
		ticks = 0x7fffffff;		/* protect vs overflow */
	else
		ticks += sec * hz;		/* common case */

	(void) splx(s);
	return (ticks);
}

/*
 * hrt2ts(): convert from hrtime_t to timestruc_t.
 *
 * All this routine really does is:
 *
 *	tsp->sec  = hrt / NANOSEC;
 *	tsp->nsec = hrt % NANOSEC;
 *
 * The black magic below avoids doing a 64-bit by 32-bit integer divide.
 * There's actually much more going on here than it might first appear --
 * don't try this at home.
 *
 * For the curious, here's an explanation of how it works.
 *
 * Multiplication by a fixed constant is easy -- you just do the appropriate
 * shifts and adds.  For example, to multiply by 10, we observe that
 *
 *	x * 10	= x * (8 + 2)
 *		= (x * 8) + (x * 2)
 *		= (x << 3) + (x << 1).
 *
 * In general, you can read the algorithm right off the bits: the number 10
 * is 1010 in binary; bits 1 and 3 are ones, so x * 10 = (x << 1) + (x << 3).
 *
 * Sometimes you can do better.  For example, 15 is 1111 binary, so the normal
 * shift/add computation is x * 15 = (x << 0) + (x << 1) + (x << 2) + (x << 3).
 * But, it's cheaper if you capitalize on the fact that you have a run of ones:
 * 1111 = 10000 - 1, hence x * 15 = (x << 4) - (x << 0).  [You would never
 * actually perform the operation << 0, since it's a no-op; I'm just writing
 * it that way for clarity.]
 *
 * The other way you can win is if you get lucky with the prime factorization
 * of your constant.  The number 1,000,000,000, which we have to multiply
 * by below, is a good example.  One billion is 111011100110101100101000000000
 * in binary.  If you apply the bit-grouping trick, it doesn't buy you very
 * much, because it's only a win for groups of three or more equal bits:
 *
 * 111011100110101100101000000000 = 1000000000000000000000000000000
 *				  -  000100011001010011011000000000
 *
 * Thus, instead of the 13 shift/add pairs (26 operations) implied by the LHS,
 * we have reduced this to 10 shift/add pairs (20 operations) on the RHS.
 * This is better, but not great.
 *
 * However, we can factor 1,000,000,000 = 2^9 * 5^9 = 2^9 * 125 * 125 * 125,
 * and multiply by each factor.  Multiplication by 125 is particularly easy,
 * since 128 is nearby: x * 125 = (x << 7) - x - x - x, which is just four
 * operations.  So, to multiply by 1,000,000,000, we perform three multipli-
 * cations by 125, then << 9, a total of only 3 * 4 + 1 = 13 operations.
 * This is the algorithm we actually use in both hrt2ts() and ts2hrt().
 *
 * Division is harder; there is no equivalent of the simple shift-add algorithm
 * we used for multiplication.  However, we can convert the division problem
 * into a multiplication problem by pre-computing the binary representation
 * of the reciprocal of the divisor.  For the case of interest, we have
 *
 *	1 / 1,000,000,000 = 1.0001001011100000101111101000001B-30,
 *
 * to 32 bits of precision.  (The notation B-30 means "* 2^-30", just like
 * E-18 means "* 10^-18".)
 *
 * So, to compute x / 1,000,000,000, we just multiply x by the 32-bit
 * integer 10001001011100000101111101000001, then normalize (shift) the
 * result.  This constant has several large bits runs, so the multiply
 * is relatively cheap:
 *
 *	10001001011100000101111101000001 = 10001001100000000110000001000001
 *					 - 00000000000100000000000100000000
 *
 * Again, you can just read the algorithm right off the bits:
 *
 *			sec = hrt;
 *			sec += (hrt << 6);
 *			sec -= (hrt << 8);
 *			sec += (hrt << 13);
 *			sec += (hrt << 14);
 *			sec -= (hrt << 20);
 *			sec += (hrt << 23);
 *			sec += (hrt << 24);
 *			sec += (hrt << 27);
 *			sec += (hrt << 31);
 *			sec >>= (32 + 30);
 *
 * Voila!  The only problem is, since hrt is 64 bits, we need to use 96-bit
 * arithmetic to perform this calculation.  That's a waste, because ultimately
 * we only need the highest 32 bits of the result.
 *
 * The first thing we do is to realize that we don't need to use all of hrt
 * in the calculation.  The lowest 30 bits can contribute at most 1 to the
 * quotient (2^30 / 1,000,000,000 = 1.07...), so we'll deal with them later.
 * The highest 2 bits have to be zero, or hrt won't fit in a timestruc_t.
 * Thus, the only bits of hrt that matter for division are bits 30..61.
 * These 32 bits are just the lower-order word of (hrt >> 30).  This brings
 * us down from 96-bit math to 64-bit math, and our algorithm becomes:
 *
 *			tmp = (u_long) (hrt >> 30);
 *			sec = tmp;
 *			sec += (tmp << 6);
 *			sec -= (tmp << 8);
 *			sec += (tmp << 13);
 *			sec += (tmp << 14);
 *			sec -= (tmp << 20);
 *			sec += (tmp << 23);
 *			sec += (tmp << 24);
 *			sec += (tmp << 27);
 *			sec += (tmp << 31);
 *			sec >>= 32;
 *
 * Next, we're going to reduce this 64-bit computation to a 32-bit
 * computation.  We begin by rewriting the above algorithm to use relative
 * shifts instead of absolute shifts.  That is, instead of computing
 * tmp << 6, tmp << 8, tmp << 13, etc, we'll just shift incrementally:
 * tmp <<= 6, tmp <<= 2 (== 8 - 6), tmp <<= 5 (== 13 - 8), etc:
 *
 *			tmp = (u_long) (hrt >> 30);
 *			sec = tmp;
 *			tmp <<= 6; sec += tmp;
 *			tmp <<= 2; sec -= tmp;
 *			tmp <<= 5; sec += tmp;
 *			tmp <<= 1; sec += tmp;
 *			tmp <<= 6; sec -= tmp;
 *			tmp <<= 3; sec += tmp;
 *			tmp <<= 1; sec += tmp;
 *			tmp <<= 3; sec += tmp;
 *			tmp <<= 4; sec += tmp;
 *			sec >>= 32;
 *
 * Now for the final step.  Instead of throwing away the low 32 bits at
 * the end, we can throw them away as we go, only keeping the high 32 bits
 * of the product at each step.  So, for example, where we now have
 *
 *			tmp <<= 6; sec = sec + tmp;
 * we will instead have
 *			tmp <<= 6; sec = (sec + tmp) >> 6;
 * which is equivalent to
 *			sec = (sec >> 6) + tmp;
 *
 * The final shift ("sec >>= 32") goes away.
 *
 * All we're really doing here is long multiplication, just like we learned in
 * grade school, except that at each step, we only look at the leftmost 32
 * columns.  The cumulative error is, at most, the sum of all the bits we
 * throw away, which is 2^-32 + 2^-31 + ... + 2^-2 + 2^-1 == 1 - 2^-32.
 * Thus, the final result ("sec") is correct to +/- 1.
 *
 * It turns out to be important to keep "sec" positive at each step, because
 * every bit is significant.  Therefore, starting with the last line of code
 * above, each line that would have read "sec = (sec >> n) - tmp" must be
 * changed to "sec = tmp - (sec >> n)", and the operators (+ or -) in all
 * previous lines must be toggled accordingly.  Thus, we end up with:
 *
 *			tmp = (u_long) (hrt >> 30);
 *			sec = tmp + (sec >> 6);
 *			sec = tmp - (tmp >> 2);
 *			sec = tmp - (sec >> 5);
 *			sec = tmp + (sec >> 1);
 *			sec = tmp - (sec >> 6);
 *			sec = tmp - (sec >> 3);
 *			sec = tmp + (sec >> 1);
 *			sec = tmp + (sec >> 3);
 *			sec = tmp + (sec >> 4);
 *
 * This yields a value for sec that is accurate to +1/-1, so we have two
 * cases to deal with.  The mysterious-looking "+ 7" in the code below biases
 * the rounding toward zero, so that sec is always less than or equal to
 * the correct value.  With this modified code, sec is accurate to +0/-2, with
 * the -2 case being very rare in practice.  With this change, we only have to
 * deal with one case (sec too small) in the cleanup code.
 *
 * The other other modification we make is to delete the second line above
 * ("sec = tmp + (sec >> 6);"), since it only has an effect when bit 31 is
 * set, and the cleanup code can handle that rare case.  This reduces the
 * *guaranteed* accuracy of sec to +0/-3, but speeds up the common cases.
 *
 * Finally, we compute nsec = hrt - (sec * 1,000,000,000).  nsec will always
 * be positive (since sec is never too large), and will at most be equal to
 * the error in sec (times 1,000,000,000) plus the low-order 30 bits of hrt.
 * Thus, nsec < 3 * 1,000,000,000 + 2^30, which is less than 2^32, so we can
 * safely assume that nsec fits in 32 bits.  Consequently, when we compute
 * sec * 1,000,000,000, we only need the low 32 bits, so we can just do 32-bit
 * arithmetic and let the high-order bits fall off the end.
 *
 * Since nsec < 3 * 1,000,000,000 + 2^30 == 4,073,741,824, the cleanup loop:
 *
 *			while (nsec >= NANOSEC) {
 *				nsec -= NANOSEC;
 *				sec++;
 *			}
 *
 * is guaranteed to complete in at most 4 iterations.  In practice, the loop
 * completes in 0 or 1 iteration over 95% of the time.
 */

void
hrt2ts(hrtime_t hrt, timestruc_t *tsp)
{
	u_long sec, nsec, tmp;

	tmp = (u_long) (hrt >> 30);
	sec = tmp - (tmp >> 2);
	sec = tmp - (sec >> 5);
	sec = tmp + (sec >> 1);
	sec = tmp - (sec >> 6) + 7;
	sec = tmp - (sec >> 3);
	sec = tmp + (sec >> 1);
	sec = tmp + (sec >> 3);
	sec = tmp + (sec >> 4);
	tmp = (sec << 7) - sec - sec - sec;
	tmp = (tmp << 7) - tmp - tmp - tmp;
	tmp = (tmp << 7) - tmp - tmp - tmp;
	nsec = (u_long) hrt - (tmp << 9);
	while (nsec >= NANOSEC) {
		nsec -= NANOSEC;
		sec++;
	}
	tsp->tv_sec = sec;
	tsp->tv_nsec = nsec;
}

/*
 * Convert from timestruc_t to hrtime_t.
 *
 * The code below is equivalent to:
 *
 *	hrt = tsp->tv_sec * NANOSEC + tsp->tv_nsec;
 *
 * but requires no integer multiply.
 */

hrtime_t
ts2hrt(timestruc_t *tsp)
{
	hrtime_t hrt;

	hrt = tsp->tv_sec;
	hrt = (hrt << 7) - hrt - hrt - hrt;
	hrt = (hrt << 7) - hrt - hrt - hrt;
	hrt = (hrt << 7) - hrt - hrt - hrt;
	hrt = (hrt << 9) + tsp->tv_nsec;
	return (hrt);
}
