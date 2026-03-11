/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ident	"@(#)hardclk.c	1.35	92/09/04 SMI"

#include <sys/param.h>
#include <sys/time.h>
#include <sys/systm.h>

#include <sys/clock.h>
#include <sys/eeprom.h>		/* to get definition of mm_lock */
#include <sys/intreg.h>
#include <sys/pte.h>
#include <sys/cpuvar.h>

extern kmutex_t hat_mutex;
extern kmutex_t adjtime_lock;
extern time_t time;
static timestruc_t todget();

extern void mmu_getpte();
extern void mmu_setpte();

/*
 * Machine-dependent clock routines.
 *
 * Startrtclock restarts the real-time clock, which provides
 * hardclock interrupts to kern_clock.c.
 *
 * clkset() initializes the time of day hardware which provides
 * date functions. Its primary function is to use some file
 * system information in case the hardare clock lost state.
 *
 * wtodc() restores the time of day hardware after a time change.
 */

/*
 * These defines convert between binary and bcd representation. They only
 * work on 8 bit unsigned values.
 */
#define	bcdtob(x)	(((x) & 0xF) + 10 * ((int)(x) >> 4))
#define	btobcd(x)	(((int)((x) / 10) << 4) + ((x) % 10))

/*
 * Start the real-time clock.
 */
clkstart()
{
	/*
	 * Start counter in a loop to interrupt hz times/second.
	 */
	v_level10clk_addr->limit10 = (((1000000 / HZ) + 1) << CTR_USEC_SHIFT)
		& CTR_USEC_MASK;
	/*
	 * Turn on level 10 clock intr.
	 */
	set_clk_mode(IR_ENA_CLK10, 0);
}

/*
 * Enable/disable interrupts for level 10 and/or 14 clock.
 */

u_int	clk14_config = 0, clk14_avail = 0, clk10_limit = 0;
u_int	clk14_lim[4];

set_clk_mode(on, off)
	u_int on, off;
{
	register u_char intreg, dummy;
	register int s;
	int	cpuix, i;

	s = splclock();
	/*
	 * Turn off level 10 clock interrupts by setting limit to 0.

	 */
	if (off & IR_ENA_CLK10) {
		clk10_limit = v_level10clk_addr->limit10;
		v_level10clk_addr->limit10 = 0;
	}

	/*
	 * Turn off level 14 clock interrupts by making them user counters.

	 */
	if (off & IR_ENA_CLK14) {
		int new_clk14_avail = 0;
		clk14_config = v_level10clk_addr->config;
		for (i = 0; i < NCPU; i++) {
			if (cpu[i] != NULL &&
			    (cpu[i]->cpu_flags & CPU_EXISTS)) {
				clk14_lim[i] = v_counter_addr[i]->timer_msw;
				new_clk14_avail |= (TMR0_CONFIG << i);
			}
		}
		v_level10clk_addr->config = TMRALL_CONFIG;
		clk14_avail = new_clk14_avail;
	}

	/*
	 * Clear all interrupts.

	 */


	dummy = v_level10clk_addr->limit10;
	for (cpuix = 0; cpuix < NCPU; cpuix++) {
		if (cpu[cpuix] != NULL && (cpu[cpuix]->cpu_flags & CPU_EXISTS))
			dummy = v_counter_addr[cpuix]->timer_msw;
	}
#ifdef lint
	dummy = dummy;
#endif lint

	/*
	 * Turn on level 10 clock interrupts by restoring limit.

	 */
	if (on & IR_ENA_CLK10) {
		if (clk10_limit)
			v_level10clk_addr->limit10 = clk10_limit;
	}

	/*
	 * Turn on level 14 clock interrupts by restoring contiguration.
	 */
	if (on & IR_ENA_CLK14) {
		clk14_avail = clk14_config;
		v_level10clk_addr->config = clk14_config;
		for (i = 0; i < NCPU; i++) {
			if (cpu[i] != NULL && (cpu[i]->cpu_flags & CPU_EXISTS))
				v_counter_addr[i]->timer_msw = clk14_lim[i];
		}
	}
	(void) splx(s);
}


/*
 * setup profiling timer
 */


void
enable_profiling(cpuid)
	int	cpuid;
{
	/* every 10 milli seconds */
	u_int profiling_ticks  = (10000 << CTR_USEC_SHIFT) & CTR_USEC_MASK;

	clk14_avail = 0;
	clk14_config = v_level10clk_addr->config;
	clk14_lim[cpuid] = v_counter_addr[cpuid]->timer_msw;

	v_level10clk_addr->config = 0;
	v_counter_addr[cpuid]->timer_msw = profiling_ticks;
}

/* Every 2 second */
int snoop_lim = (2000000 << CTR_USEC_SHIFT) & CTR_USEC_MASK;

/*
 * Set up level14 clock on 'cpuid'
 */
void
start_snooping(cpuid)
int	cpuid;
{
	clk14_avail = 0;
	v_level10clk_addr->config = 0;
	v_counter_addr[cpuid]->timer_msw = snoop_lim;
}

static int olbolt[4];

/*
 * This function is called from the level14 clock handler to
 * make sure the level10 clock handler is still running. If
 * it isn't, we are probably deadlocked somewhere so enter
 * the debugger.
 *
 * We use CPU 0's level 14 clock for this purpose.
 */
void
deadman()
{
	u_char	dummy;
	extern  int sync_cpus;

	dummy = v_counter_addr[CPU->cpu_id]->timer_msw;	/* Clear interrupt */
	if (sync_cpus)
		return;
	if (lbolt == olbolt[CPU->cpu_id]) {
		flush_windows();
		debug_enter(0);		/* We're dead */
	}
	olbolt[CPU->cpu_id] = lbolt;
}

int dosynctodr = 1;		/* if true, sync UNIX time to TOD */
int clkdrift = 0;		/* if true, show UNIX & TOD sync differences */
int synctodrval = 30;		/* number of seconds between synctodr */
extern long timedelta;
extern int tickadj;
extern int tickdelta;
extern int doresettodr;

#define	ABS(x)	((x) < 0 ? -(x) : (x))

int todsyncat = 0;

synctodr()
{
	timestruc_t tv;
	int deltat;
	long sch = synctodrval * HZ - 2;

	mutex_enter(&adjtime_lock);
	/*
	 * If timedelta is non-zero, assume someone who knows better is
	 * already adjusting the time. Don't assume that this nice person is
	 * going to hang around forever, tho.
	 */

	if (dosynctodr && timedelta == 0 && doresettodr == 0) {
		/*
		 * Threads holding onto mm_lock can go to sleep (e.g., mmrw
		 * grabs mm_lock and performs uiomove which can take a page
		 * fault on the user address and sleep if we are out of memory).
		 * We've already grabbed adjtime_lock which the clock handler
		 * may try to grab (on another cpu). Avoid causing a deadlock
		 * by conditionally grabbing mm_lock. If we can't get the lock,
		 * reschedule a timeout for the next clock tick.
		 */
		if (mutex_tryenter(&mm_lock) == 0) {
			sch = 1;
			goto out;
		}
		tv = todget();
		mutex_exit(&mm_lock);

		/*
		 * Sorry about the gotos, but in this case they are more
		 * clear than nested conditionals or a do { ... } while (0);
		 * construct with multiple break statements, or replication
		 * of the splx() and timeout() code.  All of the gotos here
		 * branch down to the bottom of the current conditional, just
		 * above where the priority is restored.
		 */

		/*
		 * Several machines have clock chips that only give us one
		 * second of precision; for them, we must hang out until the
		 * clock changes. When this happens, we can assume we are
		 * near (within 10ms) the beginning of the second, and apply
		 * the normal algorithm.
		 *
		 * Systems with higher precision clocks are not hurt by having
		 * this run, the overhead is nearly zero.
		 */

		if (!todsyncat)
			todsyncat = tv.tv_sec;
		if (todsyncat == tv.tv_sec) {
			sch = 1;
			goto out;
		}

		/*
		 * Sanity check: if todget is returning zeros, bitch and turn
		 * off clock synchronization. The old code would flail about
		 * madly.
		 */

		if (tv.tv_sec == 0) {
			printf("synctodr: unable to read clock chip\n");
			dosynctodr = 0;
			goto out;
		}

		/*
		 * Sanity check: if the two clocks are out of sync by more
		 * than about 2000 seconds, complain and turn off sync;
		 * continuing would result in integer overflows resulting in
		 * synchronizing to the wrong time.
		 */

		deltat = tv.tv_sec - hrestime.tv_sec;
		if (ABS(deltat) > 2000) {
			printf("synctodr: unable to sync\n");
			dosynctodr = 0;
			goto out;
		}

		/*
		 * Calculate how far off we are. If we are out by more than
		 * one clock tick, set up timedelta and tickdelta so that
		 * hardclock() will increment the software clock a bit fast
		 * or a bit slow. How fast or how slow is determined by
		 * tickadj, the number of microseconds of correction applied
		 * each tick.
		 */

		deltat = deltat * 1000000 +
		    (tv.tv_nsec - hrestime.tv_nsec)/1000;

		if (ABS(deltat) > 1000000 / HZ) {
			timedelta = deltat;
			tickdelta = tickadj;	/* standard slew rate */
			if (clkdrift)
				printf("<[%d]> ", deltat / 1000);
		}
		todsyncat = 0;
	} else
		todsyncat = 0;
out:
	mutex_exit(&adjtime_lock);
	timeout((void (*)())synctodr, (caddr_t)0, sch);
}

/*
 * Initialize the system time, based on the time base which is, e.g. from
 * a filesystem.  A base of -1 means the file system doesn't keep time.
 */
clkset(base)
	time_t base;
{
	register long deltat;

#if	defined(SAS) || defined(MPSAS)
	hrestime.tv_sec = base;
	hrestime.tv_nsec = 0;
#else /* !SAS */

	mutex_enter(&adjtime_lock);

	mutex_enter(&mm_lock);
	hrestime = todget();
	time = hrestime.tv_sec;
	mutex_exit(&mm_lock);

	if (time < SECYR) {
		if (base == -1)
			time = (87 - YRREF) * SECYR;	/* ~1987 */
		else
			time = base;
		hrestime.tv_sec = time;
		hrestime.tv_nsec = 0;
		printf("WARNING: TOD clock not initialized");
		wtodc();
		goto check;
	}
	if (base == -1)
		goto out;
	if (base < (87 - YRREF) * SECYR) {			/* ~1987 */
		printf("WARNING: preposterous time in file system");
		goto check;
	}

	deltat = time - base;
	/*
	 * See if we gained/lost two or more days;
	 * if so, assume something is amiss.
	 */
	if (deltat < 0)
		deltat = -deltat;
	if (deltat < 2*SECDAY)
		goto out;
	printf("WARNING: clock %s %d days",
	    time < base ? "lost" : "gained", deltat / SECDAY);

check:
	printf(" -- CHECK AND RESET THE DATE!\n");

out:
	if (dosynctodr)
		timeout((void(*)())synctodr, (caddr_t)0,
		    synctodrval * HZ);
	mutex_exit(&adjtime_lock);
#endif /* !SAS && !MPSASAS */
}

/*
 * For Sun-4c, we use the Mostek 48T02 for the time-of-day device, and
 * a separate timer circuit for real time interrupts.
 */

static u_int monthsec[12] = {
	31 * SECDAY,	/* Jan */
	28 * SECDAY,	/* Feb */
	31 * SECDAY,	/* Mar */
	30 * SECDAY,	/* Apr */
	31 * SECDAY,	/* May */
	30 * SECDAY,	/* Jun */
	31 * SECDAY,	/* Jul */
	31 * SECDAY,	/* Aug */
	30 * SECDAY,	/* Sep */
	31 * SECDAY,	/* Oct */
	30 * SECDAY,	/* Nov */
	31 * SECDAY	/* Dec */
};

#define	MONTHSEC(mon, yr)	\
	(((((yr) % 4) == 0) && ((mon) == 2))? 29*SECDAY : monthsec[(mon) - 1])

/*
 * Set the TOD based on the argument value; used when the TOD
 * has a preposterous value and also when the time is reset
 * by the settimeofday system call.
 * We hold the adjtime_lock mutex to
 * avoid synctodr() from running and getting confused.
 */
wtodc()
{
	register int t;
	u_short sec, min, hour, day, mon, weekday, year;
	struct pte pte;
	unsigned int saveprot;

	ASSERT(MUTEX_HELD(&adjtime_lock));

	/*
	 * Figure out the (adjusted) year
	 */
	t = time;
	for (year = (YRREF - YRBASE); t > SECYEAR(year); year++)
		t -= SECYEAR(year);

	/*
	 * Figure out what month this is by subtracting off
	 * time per month, adjust for leap year if appropriate.
	 */
	for (mon = 1; t >= 0; mon++)
		t -= MONTHSEC(mon, year);

	mon--;				/* back off one month */
	t += MONTHSEC(mon, year);

	sec = t % 60;			/* seconds */
	t /= 60;
	min = t % 60;			/* minutes */
	t /= 60;
	hour = t % 24;			/* hours (24 hour format) */
	day = t / 24;			/* day of the month */
	day++;				/* adjust to start at 1 */
	weekday = day % 7 + 1;		/* not right, but it doesn't matter */

#if	!defined(SAS) && !defined(MPSAS)
	/*
	 * The eeprom (which also contains the tod clock) is normally
	 * marked read only, change it temporarily it update tod.
	 * Mm_lock serializes access to /dev/{mem, kmem, eeprom}.
	 */
	mutex_enter(&mm_lock);
	CLOCK->clk_ctrl |= CLK_CTRL_WRITE;	/* allow writes */
	CLOCK->clk_sec = btobcd(sec) & CLK_SEC_MASK;
	CLOCK->clk_min = btobcd(min) & CLK_MIN_MASK;
	CLOCK->clk_hour = btobcd(hour) & CLK_HOUR_MASK;
	CLOCK->clk_weekday = btobcd(weekday) & CLK_WEEKDAY_MASK;
	CLOCK->clk_day = btobcd(day) & CLK_DAY_MASK;
	CLOCK->clk_month = btobcd(mon) & CLK_MONTH_MASK;
	CLOCK->clk_year = btobcd(year);
	CLOCK->clk_ctrl &= ~CLK_CTRL_WRITE;	/* load values */
	/*
	 * Now write protect it, preserving the new modify/ref bits
	 */
	mutex_exit(&mm_lock);
#endif

	timedelta = 0;		/* destroy any time delta */

}

/*
 * Read the current time from the clock chip and convert to UNIX form.
 * Assumes that the year in the clock chip is valid.
 * Assumes we're called at splclock().
 */
static timestruc_t
todget()
{
	timestruc_t tv;
	struct mostek48T02 now;
	u_int nsec;
	register int i, t = 0;
	u_short year;
	struct pte pte;
	unsigned int saveprot;

#if	!defined(SAS) && !defined(MPSAS)
	/*
	 * The PROM leaves this write protected XXX
	 */
	mmu_getpte(CLOCK, &pte);
	saveprot = pte.AccessPermissions;
	pte.AccessPermissions = MMU_STD_SRWX;
	mutex_enter(&hat_mutex);
	mmu_setpte(CLOCK, pte);
	mutex_exit(&hat_mutex);

	CLOCK->clk_ctrl |= CLK_CTRL_READ;
	now.clk_sec = bcdtob(CLOCK->clk_sec & CLK_SEC_MASK);
	now.clk_min = bcdtob(CLOCK->clk_min & CLK_MIN_MASK);
	now.clk_hour = bcdtob(CLOCK->clk_hour & CLK_HOUR_MASK);
	now.clk_weekday = bcdtob(CLOCK->clk_weekday & CLK_WEEKDAY_MASK);
	now.clk_day = bcdtob(CLOCK->clk_day & CLK_DAY_MASK);
	now.clk_month = bcdtob(CLOCK->clk_month & CLK_MONTH_MASK);
	now.clk_year = bcdtob(CLOCK->clk_year);
	CLOCK->clk_ctrl &= ~CLK_CTRL_READ;
	/*
	 * Now write protect it, preserving the new modify/ref bits
	 */
	mmu_getpte(CLOCK, &pte);
	pte.AccessPermissions = saveprot;
#endif !SAS

	/*
	 * Note: since the chip only keeps time to the nearest second, we
	 * have no guess as to where within the second we actually fall. The
	 * sync algorithm has been modified to handle this.
	 */
	nsec = hrestime.tv_nsec;

	/*
	 * If any of the values are bogus, the tod is not initialized.
	 */
	if (now.clk_month < 1 || now.clk_month > 12 ||
	    now.clk_day < 1 || now.clk_day > 31 ||
	    now.clk_min > 59 || now.clk_sec > 59 ||
	    (int)now.clk_year < (YRREF - YRBASE)) {
		tv.tv_sec = 0;
		tv.tv_nsec = 0;
		return (tv);
	}

	/*
	 * Add the number of seconds for each year onto our time t.
	 * We start at YRREF - YRBASE (which is the chip's value
	 * for UNIX's YRREF year), and count up to the year value given
	 * by the chip, adding each years seconds value to the Unix
	 * time value we are calculating.
	 */
	for (year = YRREF - YRBASE; (int)year < (int)now.clk_year; year++)
		t += SECYEAR(year);

	/*
	 * Now add in the seconds for each month that has gone
	 * by this year, adjusting for leap year if appropriate.
	 */
	for (i = 1; i < (int)now.clk_month; i++)
		t += MONTHSEC(i, year);

	t += (now.clk_day - 1) * SECDAY;
	t += now.clk_hour * (60*60);
	t += now.clk_min * 60;
	t += now.clk_sec;

	/*
	 * If t is negative, assume bogus time
	 * (year was too large) and use 0 seconds.
	 * XXX - tv_sec and tv_nsec should be unsigned.
	 */
	if (t < 0) {
		tv.tv_sec = 0;
		tv.tv_nsec = 0;
	} else {
		tv.tv_sec = t;
		tv.tv_nsec = nsec;
	}
	return (tv);
}
