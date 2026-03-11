/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ident	"@(#)hardclk.c	1.16	92/08/17 SMI"

#include <sys/param.h>
#include <sys/time.h>
#include <sys/systm.h>

#include <sys/clock.h>
#include <sys/eeprom.h>		/* to get definition of mm_lock */
#include <sys/intreg.h>
#include <sys/pte.h>
#include <sys/debug.h>

extern kmutex_t adjtime_lock;
extern time_t time;
static timestruc_t todget();

#ifndef KADB

void mmu_getpte();
void mmu_setpte();
void enable_profiling();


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
	COUNTER->limit10 = (((1000000 / HZ) + 1) << CTR_USEC_SHIFT)
		& CTR_USEC_MASK;
	/*
	 * Turn on level 10 clock intr.
	 */
	set_clk_mode(IR_ENA_CLK10, 0);
}


void
enable_profiling(int cpu_id)
{
	int s;

	/*
	 * set interval timer to go off ever 10 ms
	 */
	COUNTER->limit14 = ((1000000 / HZ) << CTR_USEC_SHIFT) & CTR_USEC_MASK;
	/*
	 * Turn on level 14 clock for profiling
	 */
	set_clk_mode(IR_ENA_CLK14, 0);
}

#endif KADB

/*
 * Set and/or clear the desired clock bits in the interrupt
 * register. Because the counter interrupts are level sensitive, not
 * edge sensitive, we no longer have to be careful about wedging time.
 * We clear outstanding clock interrupts since they will surely be
 * piled up. However, our first interval is still of random length, since
 * we do not reset the counters.
 */
set_clk_mode(on, off)
	u_char on, off;
{
	register u_char intreg, dummy;
	register int s;

	/*
	 * make sure that we are only playing w/
	 * clock interrupt register bits
	 */
	on &= (IR_ENA_CLK14 | IR_ENA_CLK10);
	off &= (IR_ENA_CLK14 | IR_ENA_CLK10);

	/*
	 * Get a copy of current interrupt register,
	 * turning off any undesired bits (aka `off')
	 */
#ifndef KADB
	s = spl7();
#endif
	intreg = *INTREG & ~(off | IR_ENA_INT);

	/*
	 * Next we turns off the CLK10 and CLK14 bits to avoid any
	 * triggers, and clear any outstanding clock interrupts.
	 */
	*INTREG &= ~(IR_ENA_CLK14 | IR_ENA_CLK10);
	/* SAS simulates the counters, so okay to clear any interrupt */
	dummy = COUNTER->limit10;
	dummy = COUNTER->limit14;
#ifdef lint
	dummy = dummy;
#endif

	/*
	 * Now we set all the desired bits
	 * in the interrupt register.
	 */
	*INTREG |= (intreg | on);		/* enable interrupts */
#ifndef KADB
	(void) splx(s);
#endif
}


#ifndef KADB			/* to EOF */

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
		tv = todget();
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
	hrestime = todget();
	time = hrestime.tv_sec;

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

#if !defined(SAS) && !defined(MPSAS)
	/*
	 * The eeprom (which also contains the tod clock) is normally
	 * marked read only, change it temporarily it update tod.
	 * Mm_lock serializes access to /dev/{mem, kmem, eeprom}.
	 */
	mutex_enter(&mm_lock);
	mmu_getpte((caddr_t)CLOCK, &pte);
	saveprot = pte.pg_prot;
	pte.pg_prot = KW;
	mmu_setpte((caddr_t)CLOCK, pte);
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
	mmu_getpte((caddr_t)CLOCK, &pte);
	pte.pg_prot = saveprot;
	mmu_setpte((caddr_t)CLOCK, pte);
	mutex_exit(&mm_lock);
#endif

	timedelta = 0;		/* destroy any time delta */
	doresettodr = 0;	/* destroy any pending resets */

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
	 * Turn off updates so we can read the clock cleanly. Then read
	 * all the registers into a temp, and reenable updates.
	 */
	mutex_enter(&mm_lock);
	mmu_getpte((caddr_t)CLOCK, &pte);
	saveprot = pte.pg_prot;
	pte.pg_prot = KW;
	mmu_setpte((caddr_t)CLOCK, pte);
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
	mmu_getpte((caddr_t)CLOCK, &pte);
	pte.pg_prot = saveprot;
	mmu_setpte((caddr_t)CLOCK, pte);
	mutex_exit(&mm_lock);
#endif !SAS

	/*
	 * Note: since the chip only keeps time to the nearest second, we
	 * have no guess as to where within the second we actually fall. The
	 * sync algorithm has been modified to handle this.
	 */
	nsec = 0;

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
#endif KADB
