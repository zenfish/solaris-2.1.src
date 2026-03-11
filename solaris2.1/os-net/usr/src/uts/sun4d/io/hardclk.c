/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ident	"@(#)hardclk.c	1.48	92/09/26 SMI"

#include <sys/param.h>
#include <sys/time.h>
#include <sys/systm.h>
#include <sys/clock.h>
#include <sys/pte.h>
#include <sys/scb.h>
#include <sys/debug.h>

#define	CLOCK	system_tod

/*
 * Machine-dependent clock routines.
 *	Mostek 48T02 time-of-day for date functions
 *	"tick" timer for kern_clock.c interrupt events
 *	"profile" timer
 */

extern kmutex_t adjtime_lock;
extern time_t time;
extern long timedelta;
extern int tickadj;
extern int tickdelta;
extern int doresettodr;

#ifdef	MOSTEK_WRITE_PROTECTED
extern void mmu_getpte();
extern void mmu_setpte();
#endif	MOSTEK_WRITE_PROTECTED

/*
 * These runtime values control the clock drift mechanism
 *	clkdrift: non-zero enables printing of drift adjustments
 *	dosynctodr: zero disables synchronization
 *	synctodrval: <int> number of seconds between sync's
 */
int clkdrift = 0;
int dosynctodr = 1;
int synctodrval = 30;

struct mostek48T02 *system_tod = 0;

#define	ABS(x)	((x) < 0? -(x) : (x))

/*
 * Use a Mostek 48T02 for the time-of-day device, and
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
 * These macros convert between binary and bcd representation.
 * They only work on 8 bit unsigned values.
 */
#define	bcdtob(x)	(((x) & 0xF) + 10 * ((int)(x) >> 4))
#define	btobcd(x)	(((int)((x) / 10) << 4) + ((x) % 10))

/*
 * change access protections
 */
static u_int
mostek_writable(mostek_regs)
	struct mostek48T02 *mostek_regs;
{
	struct pte pte;
	u_int saveprot = 0;

#ifdef	MOSTEK_WRITE_PROTECTED
	/* write-enable the eeprom */
	mutex_enter(&mm_lock);
	mmu_getpte((caddr_t)mostek_regs, &pte);
	saveprot = pte.AccessPermissions;
	pte.AccessPermissions = MMU_STD_SRWUR;
	mmu_setpte((caddr_t)mostek_regs, pte);
#endif	MOSTEK_WRITE_PROTECTED
	return (saveprot);
}

static
mostek_restore(mostek_regs, saveprot)
	struct mostek48T02 *mostek_regs;
	u_int saveprot;
{
#ifdef	MOSTEK_WRITE_PROTECTED
	/* Now write protect it, preserving the new modify/ref bits */
	mmu_getpte((caddr_t)mostek_regs, &pte);
	pte.AccessPermissions = saveprot;
	mmu_setpte((caddr_t)mostek_regs, pte);
	mutex_exit(&mm_lock);
#endif	MOSTEK_WRITE_PROTECTED
}

/*
 * mostek_read - access the actual hardware
 */
static void
mostek_read(mostek_regs, now)
	struct mostek48T02 *mostek_regs;
	struct mostek48T02 *now;

{
	u_int saveprot = mostek_writable(mostek_regs);

	/*
	 * Turn off updates so we can read the clock cleanly. Then read
	 * all the registers into a temp, and reenable updates.
	 */
	mostek_regs->clk_ctrl |= CLK_CTRL_READ;
	now->clk_sec = bcdtob(mostek_regs->clk_sec & CLK_SEC_MASK);
	now->clk_min = bcdtob(mostek_regs->clk_min & CLK_MIN_MASK);
	now->clk_hour = bcdtob(mostek_regs->clk_hour & CLK_HOUR_MASK);
	now->clk_weekday = bcdtob(mostek_regs->clk_weekday & CLK_WEEKDAY_MASK);
	now->clk_day = bcdtob(mostek_regs->clk_day & CLK_DAY_MASK);
	now->clk_month = bcdtob(mostek_regs->clk_month & CLK_MONTH_MASK);
	now->clk_year = bcdtob(mostek_regs->clk_year);
	mostek_regs->clk_ctrl &= ~CLK_CTRL_READ;

	mostek_restore(mostek_regs, saveprot);

#ifdef	SAS
	if (now->clk_year <= YRBASE)
		return;
	printf(">>> mostek_read: sas bug <<<\n");
	printf(">>>\tadjusting now->clk_year (was: %d, now: %d) <<<\n",
		now->clk_year, (now->clk_year - YRBASE));
	now->clk_year -= YRBASE;
#endif	SAS
}

/*
 * mostek_write - access the actual hardware
 */
static void
mostek_write(mostek_regs, now)
	struct mostek48T02 *mostek_regs;
	struct mostek48T02 now;
{
	struct pte pte;
	unsigned int saveprot;

#ifdef	MOSTEK_WRITE_PROTECTED
	mutex_enter(&mm_lock);
	/* write-enable the eeprom */
	mmu_getpte((caddr_t)mostek_regs, &pte);
	saveprot = pte.AccessPermissions;
	pte.AccessPermissions = MMU_STD_SRWUR;
	mmu_setpte((caddr_t)mostek_regs, pte);
#endif	MOSTEK_WRITE_PROTECTED

	mostek_regs->clk_ctrl |= CLK_CTRL_WRITE;	/* allow writes */
	mostek_regs->clk_sec = btobcd(now.clk_sec) & CLK_SEC_MASK;
	mostek_regs->clk_min = btobcd(now.clk_min) & CLK_MIN_MASK;
	mostek_regs->clk_hour = btobcd(now.clk_hour) & CLK_HOUR_MASK;
	mostek_regs->clk_weekday = btobcd(now.clk_weekday) & CLK_WEEKDAY_MASK;
	mostek_regs->clk_day = btobcd(now.clk_day) & CLK_DAY_MASK;
	mostek_regs->clk_month = btobcd(now.clk_month) & CLK_MONTH_MASK;
	mostek_regs->clk_year = btobcd(now.clk_year);
	mostek_regs->clk_ctrl &= ~CLK_CTRL_WRITE;	/* load values */

#ifdef	MOSTEK_WRITE_PROTECTED
	/* Now write protect it, preserving the new modify/ref bits */
	mmu_getpte((caddr_t)mostek_regs, &pte);
	pte.AccessPermissions = saveprot;
	mmu_setpte((caddr_t)mostek_regs, pte);
	mutex_exit(&mm_lock);
#endif	MOSTEK_WRITE_PROTECTED
}

/*
 * print_time - a little debugging routine for bring-up
 */
static void
print_time(now)
	struct mostek48T02 *now;
{
	printf("time-of-day(mostek48T02): [weekday: %d\n",
		now->clk_weekday);
	printf("\t month: %d, day: %d, year: %d\n",
		now->clk_month, now->clk_day, now->clk_year);
	printf("\t hour: %d, min: %d, sec: %d]\n",
		now->clk_hour, now->clk_min, now->clk_sec);
}

/*
 * tod_stamp - a(nother) little debugging routine for bring-up
 */
static void
tod_stamp()
{
	struct mostek48T02 *mostek_regs = CLOCK;
	struct mostek48T02 now;

	mostek_read(mostek_regs, &now);
	print_time(&now);
}

static int deja_vu = 1;

/*
 * todget
 *
 * Read the time-of-day clock and convert to UNIX form.
 */
static timestruc_t
todget()
{
	struct mostek48T02 *mostek_regs = CLOCK;
	timestruc_t tv;
	struct mostek48T02 now;
	int year;
	int i;
	int t = 0;
	u_int nsec = 0;

	/*
	 * Note: since the chip only keeps time to the nearest second, we
	 * have no guess as to where within the second we actually fall. The
	 * sync algorithm has been modified to handle this.
	 */

	mostek_read(mostek_regs, &now);

	if (deja_vu == 0) {
		print_time(&now);
		deja_vu = 1;
	}

	/*
	 * If any of the values are bogus, the tod is not initialized.
	 */
	if (now.clk_month < 1 || now.clk_month > 12 ||
	    now.clk_day < 1 || now.clk_day > 31 ||
	    now.clk_min > 59 || now.clk_sec > 59 ||
	    (int)now.clk_year < (YRREF - YRBASE)) {
		printf("todget: WARNING - tod not initialized\n");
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
	 * This gets us pseudo-leap years, and we don't iterate very much.
	 */
	for (year = YRREF - YRBASE; year < (int)now.clk_year; year++)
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

/*
 * wtodc_inner - record time "t" in time-of-day clock
 */
static void
wtodc_inner(t)
	int t;
{
	struct mostek48T02 *mostek_regs = CLOCK;
	struct mostek48T02 now;

	/*
	 * Figure out the (adjusted) year
	 */
	for (now.clk_year = (YRREF - YRBASE); t > SECYEAR(now.clk_year);
			now.clk_year++)
		t -= SECYEAR(now.clk_year);

	/*
	 * Figure out what month this is by subtracting off
	 * time per month, adjust for leap year if appropriate.
	 */
	for (now.clk_month = 1; t >= 0; now.clk_month++)
		t -= MONTHSEC(now.clk_month, now.clk_year);

	now.clk_month--;		/* back off one month */
	t += MONTHSEC(now.clk_month, now.clk_year);

	now.clk_sec = t % 60;		/* seconds */
	t /= 60;
	now.clk_min = t % 60;		/* minutes */
	t /= 60;
	now.clk_hour = t % 24;		/* hours (24 hour format) */
	now.clk_day = t / 24;		/* day of the month */
	now.clk_day++;			/* adjust to start at 1 */

	/* not correct, but it doesn't matter (much?) */
	now.clk_weekday = now.clk_day % 7 + 1;

	mostek_write(mostek_regs, now);
}

/*
 * wtodc - writes the time-of-day clock after a time change.
 *
 * Set the TOD based on the current "time"; used when the TOD
 * has a preposterous value and also when the time is reset
 * by the settimeofday system call.
 */
void
wtodc()
{
	int t = time;
	ASSERT(MUTEX_HELD(&adjtime_lock));
	wtodc_inner(t);
	timedelta = 0;		/* destroy any time delta */
	doresettodr = 0;	/* destroy any pending resets */
}

static int todsyncat = 0;

/*
 * synctodr - syncronize tod clock with "tick" timer
 */
static void
synctodr()
{
	long sch = synctodrval * HZ - 2;
	mutex_enter(&adjtime_lock);

	/*
	 * If timedelta is non-zero, assume someone who knows better is
	 * already adjusting the time. Don't assume that this nice person is
	 * going to hang around forever, tho.
	 */
	if (dosynctodr && timedelta == 0 && doresettodr == 0) {
		timestruc_t tv = todget();
		int deltat;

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

		if (!todsyncat) {
			todsyncat = tv.tv_sec;
		}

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

		/*
		 * Set up new timedelta value if
		 * we have drifted over a clock tick.
		 */
		if (ABS(deltat) > 1000000 / HZ) {
#ifndef	SAS
			timedelta = deltat;
			tickdelta = tickadj;	/* standard slew rate */
#endif	SAS
			if (clkdrift)
				printf("<[%d]> ", deltat / 1000);
		}
		todsyncat = 0;
	} else
		todsyncat = 0;
out:
	/*
	 * reschedule ourself to run a little later.
	 */
	mutex_exit(&adjtime_lock);
	timeout((void (*)())synctodr, (caddr_t)0, sch);
}

/*
 * This section provides support for the "tick" timer.
 */
#define	CTR_LIMIT_BIT	0x80000000	/* bit mask */
#define	CTR_USEC_MASK	0x7FFFFC00	/* bit mask */
#define	CTR_USEC_SHIFT	10		/* shift count */

u_int tick_limit_value = (((1000000 / HZ) + 1) << CTR_USEC_SHIFT)
				& CTR_USEC_MASK;
u_int clk10_limit = 0;

#if	0
#define	TICKER	system_tick

typedef	struct {
	u_int limit;
	u_int counter;
	u_int nd_limit;
} tick_timer_t;

tick_timer_t *system_tick = 0;

void
tick_timer_calibrate(ticks)
	int ticks;
{
	TICKER->nd_limit = ticks;
	tick_limit_value = ticks;
}

void
tick_timer_enable()
{
	int s = splclock();
	if (clk10_limit) {	/* is this useful? */
		TICKER->limit = clk10_limit;
	}
	(void) splx(s);
}

void
tick_timer_disable()
{
	int s = splclock();

	clk10_limit = TICKER->limit;
	TICKER->limit = 0;	/* free running */
	(void) splx(s);
}
#endif	0

extern void intr_tick_setlimit(int value);

/*
 * clkstart - (re)starts the "tick" timer,
 * which provides interrupts to kern_clock.c.
 */
void
clkstart()
{
	clk10_limit = tick_limit_value;
	intr_tick_setlimit(tick_limit_value);
}

/*
 * clkset - initialize time-of-day hardware which provides date functions.
 * Its primary function is to use some file system
 * information in case the hardare clock lost state.
 * A base of -1 means the file system doesn't keep time.
 */
void
clkset(base)
	time_t base;
{
	int s;
	timestruc_t tv;
	long deltat;

	mutex_enter(&adjtime_lock);
	tv = todget();
	time = tv.tv_sec;	/* reset kernel time? */

	if (time < SECYR) {
		if (base == -1)
			time = (87 - YRREF) * SECYR;	/* ~1987 */
		else
			time = base;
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
	printf("WARNING: clock %s %d days\n",
	    time < base ? "lost" : "gained", deltat / SECDAY);

	goto out;	/* skip the following message */

check:
	printf(" -- CHECK AND RESET THE DATE!\n");

out:
	mutex_exit(&adjtime_lock);
	hrestime.tv_sec = time;
	hrestime.tv_nsec = 0;

	if (dosynctodr) {
		timeout((void(*)())synctodr, (caddr_t)0, synctodrval * HZ);
	}
}


/*
 * This section provides support for sharing the "profile" timer
 * with OBP which uses it as a safety net to poll devices.
 */
extern trapvec kclock14_vec;	/* kernel vector */
extern trapvec mon_clock14_vec;	/* monitor vector */

/*
 * read_scb_int - dumb little routine to read from trap vectors
 */
void
read_scb_int(int level, trapvec *vec)
{
	*vec = scb.interrupts[level - 1];
}

/*
 * User timer enable
 */
#define	BW_CNTRL_UTE	(1 << 2)
#define	TIMER_FREERUN(cntrl)	((cntrl & BW_CNTRL_UTE) != 0)
#define	TIMER_SETFREE(cntrl)	(cntrl | BW_CNTRL_UTE)
#define	TIMER_CLRFREE(cntrl)	(cntrl & ~BW_CNTRL_UTE)

#define	BW_WALL_UCEN	(1 << 0)
#define	WALL_FREERUN(frozen)	((frozen & BW_WALL_UCEN) != 0)
#define	WALL_SETFREE(rsvd)	(rsvd | BW_WALL_UCEN)
#define	WALL_CLRFREE(rsvd)	(rsvd & ~BW_WALL_UCEN)

extern u_int intr_usercntrl_get(void);
extern void intr_usercntrl_set(u_int);
extern longlong_t intr_usertimer_get(void);
extern void intr_usertimer_set(longlong_t);
extern hrtime_t hrtimestamp = 0;

static int wall_broken = 1;

void
wall_timer_recalibrate(void)
{
	u_int cntrl = intr_bwb_cntrl_get();
	u_int frozen = intr_usercntrl_get();
	hrtime_t hardware = intr_usertimer_get();
	hrtime_t software = hrtimestamp;
	u_int recalibrate = 0;

	if (wall_broken) {
		return;
	}

	if (!TIMER_FREERUN(cntrl)) {
		u_int new_mode = TIMER_SETFREE(cntrl);
		intr_bwb_cntrl_set(new_mode);
		recalibrate = 1;
	}

	if (!WALL_FREERUN(frozen)) {
		u_int unfrozen = WALL_SETFREE(frozen);
		intr_usercntrl_set(unfrozen);
		recalibrate = 1;
	}

	if (hardware < software) {
		recalibrate = 1;
	}

	if (recalibrate) {
		prom_printf("wall_timer_recalibrate: %d\n", software);
		intr_usertimer_set(software);
	}
}

hrtime_t
wall_timer_get(void)
{
	hrtime_t now = intr_usertimer_get();
	return (now);
}

#define	BW_TIMER_BUG
#ifdef	BW_TIMER_BUG
hrtime_t
gethrtime(void)
{
	extern u_int clk_intr;
	hrtime_t now = (hrtime_t) clk_intr * TICK;	/* TICK=NANOSEC/HZ */
	return (now);
}
#endif	/* BW_TIMER_BUG */

/*
 * result may point to the same storage as either a or b.
 */
void
hrtadd(hrtime_t *result, hrtime_t *a, hrtime_t *b)
{
	hrtime_t sum = *a + *b;
	*result = sum;
}

void
hrtsub(hrtime_t *result, hrtime_t *a, hrtime_t *b)
{
	hrtime_t diff = *a - *b;
	*result = diff;
}

void
hrtzero(hrtime_t *result)
{
	*result = 0;
}

int
hrtiszero(hrtime_t *a)
{
	return (*a == 0);
}

int
hrtcmp(hrtime_t *a, hrtime_t *b)
{
	hrtime_t delta = *a - *b;

	if (delta > 0) return (1);
	if (delta < 0) return (-1);
	return (0);
}

void
hrtinit()
{
	wall_timer_recalibrate();
}

/*
 * This section provides support for the "profile" timer(s).
 */
static int prof_free_run = 0;
static u_int clk14_limit = (2000000 << 10) & 0x7ffffc00; /* aka 0x7a12.0000 */

static void
profile_timer_clrintr()
{
	int pend;

	/* ASSERT(spl'ed to 14) */

	intr_prof_setlimit(0);
	(void) intr_prof_getlimit();
	pend = intr_get_pend();

	if ((pend & (1 << 14)) != 0) {
		intr_clear_pend(14);
	}
}

static void
profile_timer_enable()
{
	int s = spl8();	/* should be spl_prof()?! */
	u_int cntrl = intr_bw_cntrl_get();

	/* disabled? - i.e. running in freescan mode */
	if (TIMER_FREERUN(cntrl)) {
		u_int new_mode = TIMER_CLRFREE(cntrl);

		if (prof_free_run != 0) {
			intr_bw_cntrl_set(new_mode);
		}

	}

	(void) profile_timer_clrintr();
	intr_prof_setlimit(clk14_limit);
	(void) splx(s);
}

static void
profile_timer_disable()
{
	int s = spl8();	/* should be spl_prof()?! */
	u_int cntrl = intr_bw_cntrl_get();

	/* enabled? - i.e. running in timer(interrupt) mode */
	if (!TIMER_FREERUN(cntrl)) {
		u_int new_mode = TIMER_SETFREE(cntrl);

		if (prof_free_run != 0) {
			intr_bw_cntrl_set(new_mode);
		}

	}

	(void) profile_timer_clrintr();
	(void) splx(s);
}

/*
 * at startup, we have the kernel vector installed in
 * the scb, but the hardware is like when the monitor
 * clock is going, so we need to make it all consistent.
 * when we are done, things are turned off, because we
 * can't change the mappings on the scb (yet).
 */
extern trapvec mon_clock14_vec;
extern trapvec kclock14_vec;
static char mon_clock_on = 0;	/* disables profiling */

void
init_mon_clock()
{
	mon_clock_on = 0;	/* disabled */
	read_scb_int(14, &kclock14_vec);
	profile_timer_disable();
}

void
start_mon_clock(void)
{
	if (mon_clock_on == 0) {
		mon_clock_on = 1;
		write_scb_int(14, &mon_clock14_vec);
		profile_timer_enable();
	}
}

void
stop_mon_clock(void)
{
	if (mon_clock_on != 0) {
		mon_clock_on = 0;
		profile_timer_disable();
		write_scb_int(14, &kclock14_vec);
	}
}

/*
 * timer_panic - do timer cleanup needed within panic()
 */
void
timer_panic()
{
	extern void sun4d_stub_nopanic(void);
	int s = splclock();
	sun4d_stub_nopanic();	/* so we'll have something else to ignore */
	(void) splx(s);
}
