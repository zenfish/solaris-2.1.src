/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)clock.c	1.51	92/10/14 SMI" /* from SVR4.0 1.34 */

#include <sys/param.h>
#include <sys/t_lock.h>
#include <sys/types.h>
#include <sys/tuneable.h>
#include <sys/sysmacros.h>
#include <sys/systm.h>
#include <sys/cpuvar.h>
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/callo.h>
#include <sys/var.h>
#include <sys/cmn_err.h>
#include <sys/map.h>
#include <sys/swap.h>
#include <sys/vmsystm.h>
#include <sys/class.h>
#include <sys/fs/rf_acct.h>
#include <sys/time.h>
#include <sys/debug.h>
#include <sys/vtrace.h>

#include <vm/anon.h>
#include <vm/rm.h>

static int callout_created;	/* Flag used to signal callout thread created */
extern kmutex_t	delay_lock;
extern kmutex_t	adjtime_lock;

/*
 * clock is called straight from
 * the real time clock interrupt.
 *
 * Functions:
 *	reprime clock
 *	implement callouts
 *	maintain date
 *	jab the scheduler
 */

#define	PRF_ON	01
unsigned	prfstat;
extern kcondvar_t	fsflush_cv;
extern int	desfree;
extern int	tickdelta;
extern long	timedelta;
extern int	idleswtch;	/* flag set while idle in pswtch() */
extern int	swapfs_minfree;

/*
 * doresettodr values:
 *   0 -	no set pending
 *   1 -	set when wanting to be sync'd
 *   other -	set clock chip when hrestime.tv_sec greater
 *		than or equal to this value
 */
extern int	doresettodr;

extern int (*io_poll[])();	/* driver entry points to poll every tick */

time_t	time;		/* time in seconds since 1970 */
			/* is here only for compatibility */
timestruc_t hrestime;	/* time in seconds and nsec since since 1970 */
hrtime_t last_tick_hrtime; /* hi-res time (gethrtime()) at last clock tick */

/* The following variables require no explicit locking */
clock_t	lbolt;		/* time in HZ since last boot */
kcondvar_t lbolt_cv;
static int one_sec = 1; /* turned on once every second */
static int fsflushcnt;	/* counter for t_fsflushr */
int	clock_pend;	/* clock pending from the interrupt handler */
lock_t	clock_lock;	/* protects clock_pend */
static int clock_reruns;	 /* how often clock() repeated tick */

int	calllimit	= -1;	/* index of last valid entry in table */
int	rt_calllimit	= -1;	/* index of last valid entry in rt_table */

/*
 * Kludge for SVID-compliance is preferable to allocating the
 * structure in generic code.  rf_init points this at a
 * counter.
 */
time_t	*rfsi_servep;

#ifdef DEBUG
int	catchmenowcnt;		/* counter for debuging interrupt */
int	catchmestart = 60;	/* counter for debuging interrupt */
int	idlecntdown;
int	idlemsg;
#endif

static void clock_tick(kthread_id_t);
static kcondvar_t callout_cv;
static kcondvar_t rt_callout_cv;

extern kmutex_t cleanup_lock;
extern kcondvar_t cleanup_cv;

#ifndef	KSLICE
#define	KSLICE	0
#endif
int kslice = KSLICE;

int
clock(pc, ps)
	caddr_t pc;
	psw_t ps;
{
	extern	void	clkreld();
	extern int	panic_timeout;
	extern char*	panicstr;
	register int	i;
#ifdef XENIX_COMPAT
	register int (**pollptr)();	/* pointer to next poll point */
#endif /* XENIX_COMPAT */
	int	pinned_intr;
	int s;
	int waiting;
	int	calloutcheck = 0;

	/*
	 * If we're panicing, return after checking for a panic timeout.
	 */
	if (panicstr) {
		lbolt++;
		if (panic_timeout && (--panic_timeout == 0))
			panic("panic timeout");
		return (0);
	}

	/*
	 * Did we pin another interrupt thread?
	 */
	pinned_intr = (curthread->t_intr->t_flag & T_INTR_THREAD);

tick_again:
	/*
	 * Do tick processing for all the active threads running in
	 * the system.
	 * pidlock prevents lwp's from disappearing (exiting).
	 */
	mutex_enter(&pidlock);
	for (i = 0; i < NCPU; i++) {
		klwp_id_t lwp;
		kthread_id_t t;
		struct cpu *cp;

		/*
		 * Don't do any tick processing on CPUs that
		 * aren't even in the system or aren't up yet.
		 */
		if ((cp = cpu[i]) == NULL || (cp->cpu_flags & CPU_EXISTS) == 0)
			continue;

		t = cp->cpu_thread;		/* Current running thread */
		if (CPU == cp) {
			/*
			 * 't' will be the clock interrupt thread on this
			 * CPU.
			 * Use the base lwp (if any) on this CPU
			 * (if it was running when the clock interrupt
			 * happened) as the target of the clock tick.
			 */
			lwp = cp->cpu_lwp;	/* Base lwp (if any) */
			if (lwp && !pinned_intr)
				t = lwptot(lwp);
		} else {
			lwp = ttolwp(t);
		}
		/*
		 * If the current thread running on the CPU is not
		 * an interrupt thread and if it is not exiting
		 * then do tick processing for it.
		 */
		if (!(t->t_flag & (T_INTR_THREAD|LWPEXIT)) && lwp) {
			/*
			 * If we haven't done tick processing for this
			 * lwp, then do it now. Since we don't hold the
			 * lwp down on a CPU it can migrate and show up
			 * more than once, hence the lbolt check.
			 */
			if (lwp->lwp_lbolt != lbolt) {
				lwp->lwp_lbolt = lbolt;
				clock_tick(t);
			}
		}

		cpu_usage_stats(lwp, i);

		/*
		 * Ah what the heck, give this kid a taste of the real
		 * world and yank the rug out from under it.
		 */
		if (kslice) {
			aston_lwp(lwp);
			cp->cpu_runrun = 1;
			cp->cpu_kprunrun = 1;
		}
	}
	mutex_exit(&pidlock);

#ifdef XENIX_COMPAT
	/*
	 * XENIX Compatibility Change:
	 *  Call the device driver entries for poll on clock ticks,
	 *  if there are any.  This table (io_poll) is created by
	 *  "cunix" for drivers that contain a "poll" routine.
	 */
	for (pollptr = &io_poll[0];  *pollptr;  pollptr++)
		(**pollptr)();
#endif /* XENIX_COMPAT */

#ifdef PROF
	if (prfstat & PRF_ON)
		prfintr((u_int)pc, ps);
#endif /* PROF */

	mutex_enter(&adjtime_lock);
	/*
	 * Increment the time-of-day
	 * we don' drift lbolt, we drift the hrestime only.
	 * lbolt is used to keep a well-spaced time information for sceduling
	 * system events/activities.
	 */
	lbolt++;			/* bump time in ticks */
	last_tick_hrtime = gethrtime();
	if (timedelta == 0 && doresettodr == 0) {
		BUMPTIME(&hrestime, TICK, one_sec);
	} else {
		register long delta;

		if (timedelta < 0) {
			/*
			 * Want more ticks per second, because
			 * we want the clock to advance more
			 * slowly.
			 */
			delta = (MICROSEC/HZ) - tickdelta;
			timedelta += tickdelta;
		} else if (timedelta > 0) {
			/*
			 * Speed up clock: fewer ticks
			 * per second.
			 */
			delta = (MICROSEC/HZ) + tickdelta;
			timedelta -= tickdelta;
		} else {
			/*
			 * No change in timedelta, just set doresettodr.
			 */
			delta = (MICROSEC/HZ);
		}
		/*
		 * Convert from usecs to nsecs
		 */
		delta *= (NANOSEC/MICROSEC);
		if (delta >= 0) {
			BUMPTIME(&hrestime, delta, one_sec);
		} else	{
			BUMPTIMEDOWN(&hrestime, delta);
		}
		if (-tickdelta < timedelta && timedelta < tickdelta) {
			/*
			 * We're close enough.
			 */
			timedelta = 0;
			if (doresettodr == 1) {
				/*
				 * If we are going to reset the clock
				 * hardware to our adjustment value,
				 * set things up so that when we tick
				 * over into the next second we will
				 * do so. This is to handle platforms
				 * that have calender clocks with a
				 * minimum resolution of 1 second.
				 */
				doresettodr = hrestime.tv_sec + 1;
			}
		}
	}
	if (doresettodr > 1 && doresettodr <= hrestime.tv_sec) {
		doresettodr = 0;
		wtodc();
	}
	mutex_exit(&adjtime_lock);

	/*
	 * Service timeout() requests if any are due at this time.
	 * This code is simpler than the original array-based callout
	 * table since we are using absolute times in the table.
	 * No need to decrement relative times; merely see if the first
	 * (earliest) entry is due to be called.
	 */
	mutex_enter(&rt_calloutlock);
	calloutcheck = (rt_calllimit >= 0) && (rt_callout[0].c_time <= lbolt);
	mutex_exit(&rt_calloutlock);

	if (calloutcheck) {
		timepoke();
	}

	if ((calllimit >= 0) && (callout[0].c_time <= lbolt)) {
		cv_signal(&callout_cv);
	}

	if (one_sec) {

		one_sec = 0;
		/*
		 * Some drivers still depend on this... XXX
		 */
		wakeup((caddr_t)&lbolt);
		cv_broadcast(&lbolt_cv);
#ifdef DEBUG
		if (idlemsg && --idlecntdown == 0)
			cmn_err(CE_WARN, "System is idle\n");
#endif
		/*
		 * Count the number of threads waiting for some form
		 * of I/O to complete -- gets added to sysinfo.waiting
		 */
		waiting = 0;
		for (i = 0; i < NCPU; i++) {
			struct cpu *cp;

			if (((cp = cpu[i]) != NULL) &&
			    (cp->cpu_flags & CPU_EXISTS)) {
				waiting += cp->cpu_stat.cpu_syswait.iowait
				    + cp->cpu_stat.cpu_syswait.swap
				    + cp->cpu_stat.cpu_syswait.physio;
			}
		}

		sysinfo.updates++;
		vminfo.freemem += freemem;
		{
			u_long maxswap, resv, free;

			maxswap = MAX(anoninfo.ani_resv, anoninfo.ani_max) +
				(availrmem - swapfs_minfree);
			free = anoninfo.ani_free +
				(availrmem - swapfs_minfree);
			resv = anoninfo.ani_resv;

			vminfo.swap_resv += resv;
			vminfo.swap_alloc += maxswap - free;
			vminfo.swap_avail += maxswap - resv;
			vminfo.swap_free += free;
		}
		if (nrunnable > 0) {
			sysinfo.runque += nrunnable;
			sysinfo.runocc++;
		}
		if (nswapped) {
			sysinfo.swpque += nswapped;
			sysinfo.swpocc++;
		}
		sysinfo.waiting += waiting;
#ifdef DEBUG
		/*
		 * call this routine at regular intervals
		 * to allow debugging.
		 */
		if (--catchmenowcnt <= 0) {
			catchmenowcnt = catchmestart;
			catchmenow();
		}
#endif

		/*
		 * Wake up fsflush to write out DELWRI
		 * buffers, dirty pages and other cached
		 * administrative data, e.g. inodes.
		 */
		if (--fsflushcnt <= 0) {
			fsflushcnt = tune.t_fsflushr;
			cv_signal(&fsflush_cv);
		}

		vmmeter();

		s = sched_lock();
		time++;
		if (runin != 0) {
			runin = 0;
			if (t0.t_state != TS_STOPPED)
				cmn_err(CE_PANIC,
					"clock: t0.t_state != TS_STOPPED %x",
					t0.t_state);
			t0.t_state = TS_RUN;
			setfrontdq(&t0);
		}
		if (((freemem <= tune.t_gpgslo) || nswapped) && runout != 0) {
			runout = 0;
			if (t0.t_state != TS_STOPPED)
				cmn_err(CE_PANIC,
					"clock: t0.t_state != TS_STOPPED %x",
					t0.t_state);
			t0.t_state = TS_RUN;
			setfrontdq(&t0);
		}
		sched_unlock(s);
	}

	/*
	 * If another hardware clock interrupt happenned during our processing,
	 * repeat everything except charging the pinned-thread tick.
	 * It isn't necessary to set clock_lock for the initial inspection of
	 * clock_pend.  If it gets set just after it is checked, the extra
	 * time will be caught on the next tick.
	 *
	 * NOTE:  lock_set_spl() must be used since the priority will not
	 * be at LOCK_LEVEL if the clock thread blocked trying to acquire
	 * some mutex.  This is due to the fact that thread_unpin() doesn't
	 * set "intr_actv" or "priority for the clock interrupt.
	 */
	if (clock_pend > 0) {
		s = lock_set_spl(&clock_lock, ipltospl(LOCK_LEVEL));
		clock_reruns++;
		clock_pend--;
		lock_clear_splx(&clock_lock, s);
		goto tick_again;
	}

	return (0);
}

/*
 * Handle clock tick processing for a thread.
 * Check for timer action, enforce CPU rlimit, do profiling etc.
 */
void
clock_tick(t)
	kthread_id_t t;
{
	register struct proc *pp;
	register struct user *up;
	register klwp_id_t    lwp;
	register rlim_t rlim_cur;
	struct as *as;
	clock_t	utime;
	clock_t	stime;
	int	poke = 0;		/* notify another CPU */
	int	do_timers = 0;
	int	user_mode;

	/* pidlock guarentees that thread will not disappear */
	ASSERT(MUTEX_HELD(&pidlock));

	/* Must be operating on a lwp/thread */
	if ((lwp = ttolwp(t)) == NULL)
		cmn_err(CE_PANIC, "clock_tick: no lwp");

	CL_TICK(t);	/* Class specific tick processing */

	pp = ttoproc(t);
	user_mode = (lwp->lwp_state == LWP_USER);

	mutex_enter(&pp->p_lock);
	/*
	 * Update process times. Should use high res clock and state
	 * changes instead of statistical sampling method. XXX
	 */
	if (user_mode) {
		pp->p_utime++;
		lwp->lwp_utime++;
	} else {
		pp->p_stime++;
		lwp->lwp_stime++;
	}
	up = PTOU(pp);
	as = pp->p_as;
	/*
	 * Update user profiling statistics. Get the pc from the
	 * lwp when the AST happens.
	 */
	if (user_mode && lwp->lwp_prof.pr_scale & ~1) {
		lwp->lwp_oweupc = 1;
		poke = 1;
		aston(t);
	}
	utime = pp->p_utime;
	stime = pp->p_stime;
	if (pp->p_cpu < 80)
		pp->p_cpu++;
	/*
	 * If CPU was in user state, process lwp-virtual time
	 * interval timer.
	 */
	if (user_mode &&
	    timerisset(&lwp->lwp_timer[ITIMER_VIRTUAL].it_value) &&
	    itimerdecr(&lwp->lwp_timer[ITIMER_VIRTUAL], usec_per_tick) == 0) {
		poke = 1;
		sigtoproc(pp, t, SIGVTALRM, 0);
	}

	if (timerisset(&lwp->lwp_timer[ITIMER_PROF].it_value) &&
	    itimerdecr(&lwp->lwp_timer[ITIMER_PROF], usec_per_tick) == 0) {
		poke = 1;
		sigtoproc(pp, t, SIGPROF, 0);
	}

	/*
	 * Enforce CPU rlimit.
	 */
	rlim_cur = up->u_rlimit[RLIMIT_CPU].rlim_cur;
	if ((rlim_cur != RLIM_INFINITY) &&
	    ((utime/HZ) + (stime/HZ) > rlim_cur)) {
		poke = 1;
		sigtoproc(pp, NULL, SIGXCPU, 0);
	}
	mutex_exit(&pp->p_lock);

	/*
	 * Update memory usage for the currently running process.
	 */
	up->u_mem = rm_asrss(as);
#ifdef MP
	/*
	 * Notify the CPU the thread is running on.
	 */
	if (poke && t->t_cpu != CPU)
		poke_cpu(t->t_cpu->cpu_id);
#endif
}

/*
 * Timeout(), untimeout(), timein(), heap_up(), heap_down():
 *
 * These routines manage the callout table as a heap.  The interfaces
 * and table structure are identical to the standard array-based version;
 * the routines impose the heap structure internally to improve
 * the overhead of using timein(), timeout(), and untimeout() when the
 * table has more than 2 or 3 entries.  See T. P. Lee and R. E. Barkley,
 * "A Heap-Based Callout Table for the UNIX Operating System," July 1987.
 */

#define	MAXID	0x3fffffff	/* maximum value timeid can go to */
int	timeid	= 0;		/* unique sequence number for entry id */


/*
 * setcallout() is called to arrange that fun(arg) be called at time "t".
 * An entry is added to the callout heap structure.  The time in each structure
 * entry is the absolute time at which the function should be called (compare
 * with the relative timing scheme used in the standard array-based version).
 *
 * The panic is there because there is nothing intelligent to be done if
 * an entry won't fit.
 */
static int
setcallout(fun, arg, tim)
	void (*fun)();
	caddr_t arg;
	long *tim;	/* clock time when "fun" is called */
{
	register struct	callo	*p1;	/* pointer to entry we are adding */
	register int	j;		/* index to entry we are adding */
	int	id;			/* id of the entry added */
	long 	t = *tim;		/* relative time */

	ASSERT(MUTEX_HELD(&calloutlock));

	/* Protect against overflow */
	if (lbolt + t < 0)
		t = INT_MAX;

	if ((j = calllimit + 1) == v.v_call)
		cmn_err(CE_PANIC, "Timeout table overflow");

	/*
	 * We add the new entry into the next empty slot in the
	 * array representation of the heap.  heap_up() will
	 * restore the heap by moving the new entry up until
	 * it lies in a valid position.
	 */

	t += lbolt;
	*tim = t;
	calllimit = j;
	j = heap_up(t, j, callout);

	/*
	 * j is the index of the new entry in the correct
	 * (legal heap) position.  Fill in the particulars
	 * of the request.
	 */

	p1		= &callout[j];
	p1->c_time	= t;
	p1->c_func	= fun;
	p1->c_arg	= arg;
	p1->c_id	= id = ++timeid;
	p1->c_executor	= 0;

	if (timeid == MAXID)
		timeid = 0;

	/*
	 * If the thread was holding the unsafe driver mutex, arrange for
	 * it to be acquired when the timeout function is called.
	 */
	if (UNSAFE_DRIVER_LOCK_HELD())
		p1->c_mutex = &unsafe_driver;
	else
		p1->c_mutex = NULL;

	/*
	 * Return the id, suitable for a call to relcallout().
	 */

	return (id);
}

/*
 * relcallout(id) is called to remove an entry in the callout
 * table that was originally placed there by a call to setcallout().
 * id is the unique identifier returned by setcallout().
 */
static int
relcallout(id)
	int id;
{
	register struct	callo	*p1;	/* pointer to entry with proper id */
	register struct	callo	*pend;	/* pointer to last valid table entry */
	register int	f;		/* index to entry with proper id */
	int	j;			/* index for last element in reheap */
	int	timval;
	int	unsafe = 0;		/* saved copy of unsafe driver */

	ASSERT(MUTEX_HELD(&calloutlock));
	/*
	 * Linear search through table looking for an entry
	 * with an id that matches the id requested for removal.
	 */

	f = -1;
	pend = &callout[calllimit];
	for (p1 = callout; p1 <= pend; p1++) {
		++f;
		if (p1->c_id == id) {
			if (p1->c_executor != NULL) {
				if (p1->c_executor != curthread) {
					if (p1->c_mutex == &unsafe_driver) {
						unsafe = 1;
						ASSERT(
						    MUTEX_HELD(&unsafe_driver));
						mutex_exit(&unsafe_driver);
					}
					while (p1->c_executor != NULL)
						cv_wait(&callout_cv,
							&calloutlock);
					if (unsafe) {
						mutex_exit(&calloutlock);
						mutex_enter(&unsafe_driver);
						mutex_enter(&calloutlock);
					}
				}
				return (-1);
			} else
				goto found;
		}
	}
	return (-1);

	/*
	 * We have the entry at f; delete it, move the last entry
	 * of the table into this location, and reheap.
	 */

found:
	timval = p1->c_time - lbolt;

	if (f != calllimit--) {	/* last entry in table; no reheap necessary */
		if (calllimit >= 0) {
			j = (f-1) >> 1;	/* j is the parent of f */

			if (f > 0 && callout[j].c_time > pend->c_time)
				j = heap_up(pend->c_time, f, callout);
			else
				j = heap_down(pend->c_time, f,
						callout, calllimit);

			callout[j] = *pend;
		}
	}

	return (timval);
}

int
dupcallout(id, fun, arg)
	int id;
	void (*fun)();
	caddr_t arg;
{
	register struct	callo	*p1;	/* pointer to entry with proper id */
	long timval;
	int did = 0;

	mutex_enter(&calloutlock);
	for (p1 = callout; p1 <= &callout[calllimit]; p1++) {
		if (p1->c_id == id) {
			if (timval = (p1->c_time - lbolt))
				did = setcallout(fun, arg, &timval);
		}
	}
	mutex_exit(&calloutlock);
	return (did);
}

int
abstimeout(fun, arg, tim)
	void (*fun)();
	caddr_t arg;
	long *tim;
{
	int	id;			/* id of the entry added */

	mutex_enter(&calloutlock);
	id = setcallout(fun, arg, tim);
	mutex_exit(&calloutlock);

	return (id);
}

int
timeout(fun, arg, tim)
	void (*fun)();
	caddr_t arg;
	long tim;
{
	int	id;			/* id of the entry added */
	long	timval = tim;

	mutex_enter(&calloutlock);
	id = setcallout(fun, arg, &timval);
	mutex_exit(&calloutlock);

	return (id);
}

int
ttimeout(fun, arg, tim)
	void (*fun)();
	caddr_t  arg;
	int tim;
{
	int	id;
	long	timval = (long)tim;

	mutex_enter(&calloutlock);
	if (calllimit + 1 == v.v_call) {
		id = -1;
	} else {
		id = setcallout(fun, arg, &timval);
	}
	mutex_exit(&calloutlock);
	return (id);
}

int
untimeout(id)
	int id;
{
	int	timval;

	if (id == 0)
		return (0);

	if (id > MAXID) {
		mutex_enter(&rt_calloutlock);
		timval = rt_relcallout(id);
		mutex_exit(&rt_calloutlock);
	} else {
		mutex_enter(&calloutlock);
		timval = relcallout(id);
		mutex_exit(&calloutlock);
	}

	return (timval);
}

/*
 * callout_thread() is the daemon that does callout processing.
 */
int
callout_thread()
{
	register struct	callo	*p0;	/* pointer to first entry in table */
	register struct	callo	*plast;	/* pointer to last entry in table */
	int	t;			/* time of current entry */
	int	j;			/* index of current entry */

	mutex_enter(&calloutlock);
	callout_created = 1;
loop:
	cv_wait(&callout_cv, &calloutlock);

	p0 = callout;
	while (p0->c_executor != NULL)
		cv_wait(&callout_cv, &calloutlock);
	while ((p0->c_time <= lbolt) && (calllimit >= 0)) {
		p0->c_executor = curthread;
		mutex_exit(&calloutlock);
		if (p0->c_mutex != NULL)
			mutex_enter(p0->c_mutex);
		(p0->c_func)(p0->c_arg);
		if (p0->c_mutex != NULL)
			mutex_exit(p0->c_mutex);
		mutex_enter(&calloutlock);
		p0->c_executor = 0;
		cv_broadcast(&callout_cv);

		/*
		 * Move the last entry down, and reheap.
		 */
		plast = &callout[calllimit--];
		if (calllimit >= 0) {
			t = plast->c_time;
			j = heap_down(t, 0, callout, calllimit);
			callout[j] = *plast;
		}

	}
	goto loop;
}

/*
 * heap_up and heap_down are internal support functions that
 * maintain the heap structure of the callout table.
 * heap_up will take an illegal entry and percolate it up until
 * it lies in a legal position; heap_down will percolate an
 * illegal entry down until it falls in a legal position.
 */

static int
heap_up(t, j, queue)
	int t, j;
	struct	callo	*queue;
{
	register int	k;		/* index of parent of entry j */
	register struct	callo *p1;	/* pointer to parent of entry j */

	while (j-- > 0) {
		k = j >> 1;
		p1 = &queue[k];
		if (p1->c_time > t) {
			queue[++j] = *p1;
			j = k;
		} else
			break;
	}
	return (1+j);
}

static int
heap_down(t, j, queue, limit)
	int t, j;
	struct	callo	*queue;
	int	limit;
{
	register int	k;		/* index of child to exchange */
	register struct callo	*pk;	/* pointer to child to exchange */

	for (;;) {
		if ((k = 1 + (j << 1)) > limit)	/* left child ? */
			break;
		pk = &queue[k];
		if ((k < limit) &&		/* right child? */
		    ((pk + 1)->c_time < pk->c_time)) {
			pk++;
			k++;
		}
		if (pk->c_time >= t)
			break;
		queue[j] = *pk;
		j = k;
	}
	return (j);
}

#define	PDELAY	(PZERO-1)

static void
delay_wakeup(t)
	kthread_id_t	t;
{
	mutex_enter(&delay_lock);
	cv_signal(&t->t_delay_cv);
	mutex_exit(&delay_lock);
}

void
delay(ticks)
	long ticks;
{
	int s;
	kthread_id_t	t = curthread;
	kmutex_t		*mp = NULL;

	if (ticks <= 0)
		return;
	if (UNSAFE_DRIVER_LOCK_HELD()) {
		mp = &unsafe_driver;
		mutex_exit(mp);
	}
	mutex_enter(&delay_lock);
	(void) timeout(delay_wakeup, (caddr_t)t, ticks);
	(void) cv_wait(&t->t_delay_cv, &delay_lock);
	mutex_exit(&delay_lock);
	if (mp != NULL)
		mutex_enter(mp);
}

/*
 * SunOS function to generate monotonically increasing time values.
 */
void
uniqtime(tv)
	register struct timeval *tv;
{
	static timestruc_t last;	/* last value returned */
	static timestruc_t now;		/* current time value */
	hrtime_t nsec_since_last_tick;	/* nsec since last clock tick */
	int s;

	/*
	 * protect modification of last and now
	 */
	mutex_enter(&adjtime_lock);
	now = hrestime;
	nsec_since_last_tick = gethrtime() - last_tick_hrtime;
	if (nsec_since_last_tick >= 0 && nsec_since_last_tick < nsec_per_tick)
		now.tv_nsec += nsec_since_last_tick;

	/*
	 * Try to keep the return value of uniqtime() monotonically
	 * increasing in the face of repeated calls, but don't be
	 * obsessive about it in the face of large differences.
	 */
	if ((now.tv_sec > last.tv_sec) ||	/* higher second, or */
	    ((now.tv_sec == last.tv_sec) &&	/* same second and */
	    (now.tv_nsec > last.tv_nsec)) ||	/* higher nanosecond, or */
	    ((last.tv_sec - now.tv_sec) > 5)) {	/* definitely back in time */
		last = now;
	} else {
		register int flag;
		/*
		 * keep it monotonicly ascending
		 */
		BUMPTIME(&last, 1000, flag);
	}

	tv->tv_sec = last.tv_sec;
	tv->tv_usec = last.tv_nsec / 1000;
	mutex_exit(&adjtime_lock);
}

/*
 * Rt_timeout(), rt_timein():
 *
 * These routines manage the realtime callout queue. The processing
 * of realtime_callout is still done at softint level 1. These are not
 * exported inteface and should only be used to call functions which
 * are time critical. These functions should go away once timeout is
 * fixed to take priority as one of the arguments.  XXXXXXXX
 */

#define	MAXRTID		INT_MAX		/* maximum an id value can go to */
int	rt_timeid	= MAXID;	/* timeid for realtime starts here */

int
realtime_timeout(fun, arg, tim)
	void (*fun)();
	caddr_t arg;
	long tim;
{
	int	id;			/* id of the entry added */

	mutex_enter(&rt_calloutlock);
	id = rt_setcallout(fun, arg, tim);
	mutex_exit(&rt_calloutlock);

	return (id);
}

/*
 * rt_setcallout() is called to arrange that fun(arg) be called at time "t".
 * An entry is added to the callout heap structure.  The time in each structure
 * entry is the absolute time at which the function should be called (compare
 * with the relative timing scheme used in the standard array-based version).
 *
 * The panic is there because there is nothing intelligent to be done if
 * an entry won't fit.
 * It returns negative unique id which is used in relcallout to figure
 * out which callout queue the id belongs to.
 */

static int
rt_setcallout(fun, arg, t)
	void (*fun)();
	caddr_t arg;
	long t;		/* clock time when "fun" is called */
{
	register struct	callo	*p1;	/* pointer to entry we are adding */
	register int	j;		/* index to entry we are adding */
	int	id;			/* id of the entry added */

	ASSERT(MUTEX_HELD(&rt_calloutlock));

	/* Protect against overflow */
	if (lbolt + t < 0)
		t = INT_MAX;

	if ((j = rt_calllimit + 1) == v.v_call)
		cmn_err(CE_PANIC, "Realtime timeout table overflow");

	/*
	 * We add the new entry into the next empty slot in the
	 * array representation of the heap.  heap_up() will
	 * restore the heap by moving the new entry up until
	 * it lies in a valid position.
	 */

	t += lbolt;
	rt_calllimit = j;
	j = heap_up(t, j, rt_callout);

	/*
	 * j is the index of the new entry in the correct
	 * (legal heap) position.  Fill in the particulars
	 * of the request.
	 */

	p1		= &rt_callout[j];
	p1->c_time	= t;
	p1->c_func	= fun;
	p1->c_arg	= arg;
	p1->c_id	= id = ++rt_timeid;
	p1->c_executor	= 0;

	if (rt_timeid == MAXRTID)
		rt_timeid = MAXID;
	/*
	 * If the thread was holding the unsafe driver mutex, arrange for
	 * it to be acquired when the timeout function is called.
	 */
	if (UNSAFE_DRIVER_LOCK_HELD())
		p1->c_mutex = &unsafe_driver;
	else
		p1->c_mutex = NULL;

	/*
	 * Return the id, suitable for a call to relcallout().
	 */

	return (id);
}

/*
 * rt_relcallout(id) is called to remove an entry in the rt_callout
 * table that was originally placed there by a call to rt_setcallout().
 * id is the unique identifier returned by rt_setcallout().
 */
static int
rt_relcallout(id)
	int id;
{
	register struct	callo	*p1;	/* pointer to entry with proper id */
	register struct	callo	*pend;	/* pointer to last valid table entry */
	register int	f;		/* index to entry with proper id */
	int	j;			/* index for last element in reheap */
	int	timval;

	ASSERT(MUTEX_HELD(&rt_calloutlock));
	/*
	 * Linear search through table looking for an entry
	 * with an id that matches the id requested for removal.
	 */

	f = -1;
	pend = &rt_callout[rt_calllimit];
	for (p1 = rt_callout; p1 <= pend; p1++) {
		++f;
		if (p1->c_id == id) {
			if (p1->c_executor != NULL) {
				if (p1->c_executor != curthread) {
					if (p1->c_mutex == &unsafe_driver) {
						ASSERT(
						    MUTEX_HELD(&unsafe_driver));
						mutex_exit(&unsafe_driver);
					}
					while (p1->c_executor != NULL)
						cv_wait(&rt_callout_cv,
						    &rt_calloutlock);
					if (p1->c_mutex == &unsafe_driver) {
						mutex_exit(&calloutlock);
						mutex_enter(&unsafe_driver);
						mutex_enter(&calloutlock);
					}
				}
				return (-1);
			} else
				goto found;
		}
	}
	return (-1);

	/*
	 * We have the entry at f; delete it, move the last entry
	 * of the table into this location, and reheap.
	 */

found:
	timval = p1->c_time - lbolt;

	/* last entry in table; no reheap necessary */
	if (f != rt_calllimit--) {
		if (rt_calllimit >= 0) {
			j = (f-1) >> 1;	/* j is the parent of f */

			if (f > 0 && rt_callout[j].c_time > pend->c_time)
				j = heap_up(pend->c_time, f,
							rt_callout);
			else
				j = heap_down(pend->c_time, f,
					rt_callout, rt_calllimit);

			rt_callout[j] = *pend;
		}
	}

	return (timval);
}

/*
 * rt_timein() is called via a soft interrupt set by timepoke().
 */
int
rt_timein()
{
	register struct	callo	*p0;	/* pointer to first entry in table */
	register struct	callo	*plast;	/* pointer to last entry in table */
	int	t;			/* time of current entry */
	int	j;			/* index of current entry */

	mutex_enter(&rt_calloutlock);

	p0 = rt_callout;
	while (p0->c_executor != NULL)
		cv_wait(&rt_callout_cv, &rt_calloutlock);
	while ((p0->c_time <= lbolt) && (rt_calllimit >= 0)) {
		p0->c_executor = curthread;
		mutex_exit(&rt_calloutlock);
		if (p0->c_mutex != NULL)
			mutex_enter(p0->c_mutex);
		(p0->c_func)(p0->c_arg);
		if (p0->c_mutex != NULL)
			mutex_exit(p0->c_mutex);
		mutex_enter(&rt_calloutlock);
		p0->c_executor = 0;
		cv_broadcast(&rt_callout_cv);

		/*
		 * timein() deletes the first entry in the table.
		 * Move the last entry up, and reheap.
		 */

		plast = &rt_callout[rt_calllimit--];
		if (rt_calllimit >= 0) {
			t = plast->c_time;
			j = heap_down(t, 0, rt_callout, rt_calllimit);
			rt_callout[j] = *plast;
		}
	}
	mutex_exit(&rt_calloutlock);
	return (0);
}

/*
 * Update user, system, and idle cpu times.
 * Lock not required, because these fields are only
 * updated when pidlock is held.
 */
int
cpu_usage_stats(lwp, i)
	klwp_id_t lwp;
	int	 i;
{
	struct cpu *cpup;
	cpu_syswait_t *syswaitp;
	cpu_sysinfo_t *sysinfop;
	long w_io, w_swap, w_pio;

	cpup = cpu[i];
	syswaitp = &cpup->cpu_stat.cpu_syswait;
	sysinfop = &cpup->cpu_stat.cpu_sysinfo;

	w_io	= syswaitp->iowait;
	w_swap	= syswaitp->swap;
	w_pio	= syswaitp->physio;

	sysinfop->wait[W_IO]	+= (w_io > 0);
	sysinfop->wait[W_SWAP]	+= (w_swap > 0);
	sysinfop->wait[W_PIO]	+= (w_pio > 0);

	if ((cpup->cpu_dispthread->t_pri == -1) ||
	    (cpup->cpu_flags & CPU_QUIESCED)) {
		if (w_io | w_swap | w_pio)
			sysinfop->cpu[CPU_WAIT]++;
		else
			sysinfop->cpu[CPU_IDLE]++;
	} else {
		if (lwp && (lwp->lwp_state == LWP_USER))
			sysinfop->cpu[CPU_USER]++;
		else
			sysinfop->cpu[CPU_KERNEL]++;
	}
}
