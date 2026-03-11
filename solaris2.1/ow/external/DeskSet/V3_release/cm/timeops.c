#ifndef lint
static  char sccsid[] = "@(#)timeops.c 2.45 92/04/14 Copyr 1991 Sun Microsystems, Inc.";
#endif

/* timeops.c */

#include <stdio.h>
#include "appt.h"      /* leave before <sys/param.h> [vmh] */
#include <sys/param.h>
#include <sys/time.h>
#include <rpc/rpc.h>
#include "util.h"
#include "timeops.h"
#include <tzfile.h>

extern int debug;
#ifdef SVR4
extern time_t mktime(); /* LINT */
#else
extern time_t timelocal();      /* LINT */
#endif "SVR4"

#ifdef SVR4
extern int sprintf(char *, const char *, ...); 
#else 
extern char *sprintf();         /* LINT */
#endif SVR4

typedef enum {dstoff, dston, nochange} DSTchange;

Tick bot, eot;

char *months[] = {"",
	   (char *)NULL, (char *)NULL, (char *)NULL, (char *)NULL,
	   (char *)NULL, (char *)NULL, (char *)NULL, (char *)NULL,
	   (char *)NULL, (char *)NULL, (char *)NULL, (char *)NULL
};

char *months2[] = {"",
	   (char *)NULL, (char *)NULL, (char *)NULL, (char *)NULL,
	   (char *)NULL, (char *)NULL, (char *)NULL, (char *)NULL,
	   (char *)NULL, (char *)NULL, (char *)NULL, (char *)NULL
};

int monthdays[12] = {
	31,	28,	31,
	30,	31,	30,
	31,	31,	30,
	31,	30,	31
};

int monthsecs[12] = {
	31*daysec,	28*daysec,	31*daysec,
	30*daysec,	31*daysec,	30*daysec,
	31*daysec,	31*daysec,	30*daysec,
	31*daysec,	30*daysec,	31*daysec
};

char *days[8] = {(char *)NULL, (char *)NULL, (char *)NULL, (char *)NULL, (char *)NULL, (char *)NULL, (char *)NULL, (char *)NULL};

char *days2[8] = {(char *)NULL, (char *)NULL, (char *)NULL, (char *)NULL, (char *)NULL, (char *)NULL, (char *)NULL, (char *)NULL};

char *days3[8] = {(char *)NULL, (char *)NULL, (char *)NULL, (char *)NULL, (char *)NULL, (char *)NULL, (char *)NULL, (char *)NULL};

char *days4[8] = {(char *)NULL, (char *)NULL, (char *)NULL, (char *)NULL, (char *)NULL, (char *)NULL, (char *)NULL, (char *)NULL};

char *numbers[32] = {"",
        " 1 ", " 2 ", " 3 ", " 4 ", " 5 ", " 6 ", " 7 ",
        " 8 ", " 9 ", "10", "11", "12", "13", "14",
        "15", "16", "17", "18", "19", "20", "21",
        "22", "23", "24", "25", "26", "27", "28",
        "29", "30", "31"
};

char *hours[24] = {
	"12", " 1", " 2", " 3", " 4", " 5", " 6", " 7", " 8", " 9", "10", "11",
	"12", " 1", " 2", " 3", " 4", " 5", " 6", " 7", " 8", " 9", "10", "11"
};

extern void
get_label_separator(sep_val, separator)
        Separator_Type sep_val;
        char *separator;
{
        switch (sep_val) {
                case Separator_Blank:
                        cm_strcpy(separator, SEPARATOR_BLANK);
                       break;
                case Separator_Slash:
                        cm_strcpy(separator, SEPARATOR_SLASH);
                        break;
                case Separator_Dot:
                        cm_strcpy(separator, SEPARATOR_DOT);
                        break;
                case Separator_Dash:
                        cm_strcpy(separator, SEPARATOR_DASH);
                        break;
                default:
                        cm_strcpy(separator, SEPARATOR_SLASH);
                        break;
                }
}


/*      Remove after v3 release */
extern Boolean
magic_time(t)
        Tick t;
{
        Boolean magic=false;
        struct tm *tm;

        tm = localtime(&t);

        if (tm->tm_hour == 3 && tm->tm_min == 41)
                 magic=true;
        return(magic);
}
/* for 12 hour clock, if 24 subtract 12 */
extern Boolean
adjust_hour(hr)
	int *hr;
{
	Boolean am = true;

	if (*hr == 0)
		*hr = 12;
	else if (*hr >= 12) {
		if (*hr > 12)
			*hr -= 12;
		am = false;
	}
	return am;
}


extern int
timeok(t)
	Tick t;
{
	int r =((t >= bot) &&(t < eot));
	return(r);
}

static DSTchange
dst_changed(old, new) 
	Tick old, new;
{	
	struct tm oldtm;
	struct tm newtm;
	oldtm	= *localtime(&old);
	newtm	= *localtime(&new);
	
	if(oldtm.tm_isdst ==  newtm.tm_isdst) return(nochange);
	switch(oldtm.tm_isdst) {
		case 1:
			return(dstoff);
		case 0:
			return(dston);
		default:
			return(nochange);
	}
}

	
extern int
year(t)
	Tick t;
{
	struct tm *tm;
	tm = localtime(&t);
	return(tm->tm_year + 1900);
}


extern int
month(t)
	Tick t;
{
	struct tm *tm;
	tm = localtime(&t);
	return(tm->tm_mon+1);
}

extern int
hour(t)
	Tick t;
{
	struct tm *tm;
	tm = localtime(&t);
	return(tm->tm_hour);
}

extern int
minute(t)
	Tick t;
{
	struct tm *tm;
	tm = localtime(&t);
	return(tm->tm_min);
}

static int
leapyr(y)
	int y;
{
	return
	 (y % 4 == 0 && y % 100 !=0 || y % 400 == 0);
}

extern int
monthlength(t)
	Tick t;
{
	int mon;
	struct tm tm;

	tm = *localtime(&t);
	mon = tm.tm_mon;
	return(((mon==1) && leapyr(tm.tm_year))? 29 : monthdays[mon]);
}

extern int
monthseconds(t)
	Tick t;
{
	int mon;
	struct tm tm;
	
	tm = *localtime(&t);
	mon = tm.tm_mon;
	return(((mon==1) && leapyr(tm.tm_year))? 29*daysec : monthsecs[mon]);
}

extern int
dom(t)
	Tick t;
{
	struct tm *tm;
	tm = localtime(&t);
	return(tm->tm_mday);
}

extern int
wom(t)
	Tick t;
{
	struct tm *tm;
	tm = localtime(&t);
	return((12 + tm->tm_mday - tm->tm_wday)/7);
}

extern int
dow(t)
	Tick t;
{
	struct tm tm;
	tm = *localtime(&t);
	return(tm.tm_wday);
}

extern int /* find dow(0-6) that 1st dom falls on */
fdom(t)
	Tick t;  
{
	struct tm tm;
	tm		= *localtime(&t);
	tm.tm_mday	= 1;
#ifdef SVR4
	tm.tm_isdst	= -1;
	t               = mktime(&tm);
#else
	t               = timelocal(&tm);
#endif "SVR4"
	tm		= *localtime(&t);
	return(tm.tm_wday);
}

extern int
ldom(t) /* find dow(0-6) that last dom falls on */
	Tick t;
{
	struct tm tm;
	tm		= *localtime(&t);
	tm.tm_mday	= monthlength(t);
#ifdef SVR4
	tm.tm_isdst	= -1;
	t               = mktime(&tm);
#else
	t		= timelocal(&tm);
#endif "SVR4"
	tm		= *localtime(&t);
	return(tm.tm_wday);
}

/* returns tick of last day of month */
extern Tick
last_dom(tick)
        Tick tick;
{
        return(upperbound(next_ndays(tick, monthlength(tick) - dom(tick))));
}

/* returns tick of first day of month */
extern Tick
first_dom(tick)
        Tick tick;
{
        return(lowerbound(last_ndays(tick, dom(tick)-1)));
}

/* returns tick of first day of week */
extern Tick
first_dow(tick)
        Tick tick;
{
	int d;

	if ((d = dow(tick)) == 0)
		d = 6;
	else 
		d--;

        return(lowerbound(last_ndays(tick, d)));
}

/* returns tick of first day of week */
extern Tick
last_dow(tick)
        Tick tick;
{
	int d;

	if ((d = dow(tick)) == 0)
		d = 6;
	else 
		d--;
	d = 6 - d;

        return(upperbound(next_ndays(tick, d)));
}
/* returns number of weeks in month */
extern int
numwks(tick)  
        Tick tick;
{
        return (wom(last_dom(tick)));
}

extern int
adjust_dst(start, next)
	Tick start, next; 
{
	DSTchange change;
	change = dst_changed(start, next);
	switch(change) {
		case nochange:
		break;
		case dstoff:
			next+=(int) hrsec;
		break;
		case dston:
			next-=(int) hrsec;
		break;
	}
	return(next);
}

extern int
seconds(n, unit)
	int n; Unit unit;
{
	return(n *(int)unit);
}

extern Tick
next_nhours(t, n)
	Tick t; int n;
{
	Tick next;
	struct tm tm;
        tm              = *localtime(&t);
        tm.tm_sec       = 0;
        tm.tm_min       = 0;
 
#ifdef SVR4
	next            = mktime(&tm);
#else
        next            = timelocal(&tm);
#endif SVR4"
	next		= next + seconds(n, hrsec);
	next		= adjust_dst(t, next);
	return(next);
}

extern Tick
last_ndays(t, n)
	Tick t; int n;
{
	Tick last;
	struct tm tm;

	tm		= *localtime(&t);
	tm.tm_sec	= 0;
	tm.tm_min	= 0;
	tm.tm_hour	= 0;

#ifdef SVR4
	last            = mktime(&tm);
#else
	last		= timelocal(&tm);
#endif SVR4
	last		= last - seconds(n, daysec);
	last		= adjust_dst(t, last);
	return(last);
}

extern Tick
next_ndays(t, n)
	Tick t; int n;
{
	Tick next;
	struct tm tm;

	tm		= *localtime(&t);
	tm.tm_sec	= 0;
	tm.tm_min	= 0;
	tm.tm_hour	= 0;

#ifdef SVR4
	next            = mktime(&tm);
#else
	next		= timelocal(&tm);
#endif "SVR4"
	next		= next + seconds(n, daysec);
	next		= adjust_dst(t, next);
	return(next);
}

extern Tick
nextday(t)
	Tick t;
{
	Tick next;

	next	= t +(int)daysec;
	next	= adjust_dst(t, next);
	return(next);
}

extern Tick
nextweek(t)
	Tick t;
{
	Tick next;

	next	= t + seconds(7, daysec);
	next	= adjust_dst(t, next);
	return(next);
}

extern Tick
next2weeks(t)
	Tick t;
{
	Tick next;

	next	= t + seconds(14, daysec);
	next	= adjust_dst(t, next);
	return(next);
}
extern Tick
monthdayyear(m,d,y)
	int m, d, y;
{
	int t;
	char buf[10];

	(void) sprintf(buf, "%d/%d/%d", m, d, y);
	t = cm_getdate(buf, NULL);
	return(t);
}

extern Tick
nextmonth(t)
	Tick t;
{
	struct tm tm;
	tm = *localtime(&t);
	tm.tm_hour=0;
	tm.tm_min=0;
	tm.tm_sec=0;
	if(tm.tm_mon==11) {
		tm.tm_mon=0;
		tm.tm_mday=1;
		tm.tm_year++;
	}
	else {
		tm.tm_mday=1;
		tm.tm_mon++;
	}
#ifdef SVR4
	tm.tm_isdst = -1;
	return(mktime(&tm));
#else
	return(timelocal(&tm));
#endif "SVR4"
}
	
/*		WORK OUT A BETTER WAY TO DO THIS!!	*/
extern Tick
prevmonth_exactday(t)
	Tick t;
{
	Tick prev; int day;
	struct tm tm;

	tm = *localtime(&t);
	day = tm.tm_mday;
	if((tm.tm_mday < 31 && tm.tm_mon != 0) ||	/* at least 30 days everywhere, except Feb.*/
 	   (tm.tm_mday==31 && tm.tm_mon==6)    ||	/* two 31s -- Jul./Aug.		*/
	   (tm.tm_mday==31 && tm.tm_mon==11)   ||	/* two 31s -- Dec./Jan.		*/
	   (tm.tm_mon == 0 &&(tm.tm_mday < 29  ||(tm.tm_mday==29 && leapyr(tm.tm_year))))) {	
		prev = t-monthseconds(previousmonth(t));
		prev = adjust_dst(t, prev);
	}
	else {  /* brute force */
		prev = previousmonth(previousmonth(t));		/* hop over the month */
		tm = *localtime(&prev);
		tm.tm_mday = day;
#ifdef SVR4
		tm.tm_isdst = -1;
		prev =(mktime(&tm));
#else
		prev =(timelocal(&tm));
#endif "SVR4"

	}
	return(prev);
}
/*		WORK OUT A BETTER WAY TO DO THIS!!	*/
extern Tick
nextmonth_exactday(t)
	Tick t;
{
	Tick next; int day;
	struct tm tm;

	tm = *localtime(&t);
	day = tm.tm_mday;
	if((tm.tm_mday < 31 && tm.tm_mon != 0) ||	/* at least 30 days everywhere, except Feb.*/
 	   (tm.tm_mday==31 && tm.tm_mon==6)    ||	/* two 31s -- Jul./Aug.		*/
	   (tm.tm_mday==31 && tm.tm_mon==11)   ||	/* two 31s -- Dec./Jan.		*/
	   (tm.tm_mon == 0 &&(tm.tm_mday < 29  ||(tm.tm_mday==29 && leapyr(tm.tm_year))))) {	
		next = t+monthseconds(t);
		next = adjust_dst(t, next);
	}
	else {  /* brute force */
		next = nextmonth(nextmonth(t));		/* hop over the month */
		tm = *localtime(&next);
		tm.tm_mday = day;
#ifdef SVR4
		tm.tm_isdst = -1;
		next = mktime(&tm);
#else
		next =(timelocal(&tm));
#endif "SVR4"
	}
	return(next);
}

extern Tick
nextyear(t)
	Tick t;
{
	struct tm tm;

	tm	= *localtime(&t);
	tm.tm_year++;
#ifdef SVR4
	return(mktime(&tm));
#else
	return(timelocal(&tm));
#endif "SVR4"
}

extern Tick
previousmonth(t)
	Tick t;
{
	struct tm tm;

	tm = *localtime(&t);
	tm.tm_hour=0;
	tm.tm_min=0;
	tm.tm_sec=0;
	if(tm.tm_mon==0) {
		tm.tm_mon=11;
		tm.tm_mday=1;
		tm.tm_year--;
	}
	else {
		tm.tm_mday=1;
		tm.tm_mon--;
	}
#ifdef SVR4
	tm.tm_isdst = -1;
	return(mktime(&tm));
#else
	return(timelocal(&tm));
#endif "SVR4"
}

extern Tick
jan1(t)
	Tick t;
{
	struct tm tm;
	tm		= *localtime(&t);
	tm.tm_mon	= 0;
	tm.tm_mday	= 1;
#ifdef SVR4
	tm.tm_isdst = -1;
	return(mktime(&tm));
#else
	return(timelocal(&tm));
#endif "SVR4"
}

extern Tick
nextjan1(t)
	Tick t;
{
	struct tm tm;
	tm		= *localtime(&t);
	tm.tm_mon	= 0;
	tm.tm_mday	= 1;
	tm.tm_year++;	 
#ifdef SVR4
	tm.tm_isdst = -1;
	return(mktime(&tm));
#else
	return(timelocal(&tm));
#endif "SVR4"
}

extern Tick
lastjan1(t)
	Tick t;
{
	struct tm tm;
	tm		= *localtime(&t);
	tm.tm_mon	= 0;
	tm.tm_mday	= 1;
	tm.tm_year--;	 
#ifdef SVR4
	tm.tm_isdst = -1;
	return(mktime(&tm));
#else
	return(timelocal(&tm));
#endif "SVR4"
}

extern Tick
lowerbound(t)
	Tick t;
{
	struct tm tm;
	tm		=  *localtime(&t);
	tm.tm_sec	=  0;
	tm.tm_min	=  0;
	tm.tm_hour	=  0;
#ifdef SVR4
	return(mktime(&tm)-1);
#else
	return(timelocal(&tm)-1);
#endif "SVR4"
}
extern Tick
lower_bound(i, t)
        int i; Tick t;
{
        struct tm tm;
        tm              =  *localtime (&t);
        tm.tm_sec       =  0;
        tm.tm_min       =  0;
        tm.tm_hour      =  i;
#ifdef SVR4
	return(mktime(&tm)-1);
#else
        return (timelocal(&tm)-1);
#endif "SVR4"
}
extern Tick
upperbound(t)
        Tick t;
{
        struct tm tm;
        tm              =  *localtime(&t);
        tm.tm_sec       =  0;
        tm.tm_min       =  0;
        tm.tm_hour      =  24;
#ifdef SVR4
	return(mktime(&tm)-1);
#else
        return(timelocal(&tm)-1);
#endif "SVR4"
}

static int
leapsB4(y)
	int y;
{
	return((y-1)/4 -(y-1)/100 +(y-1)/400);
}

extern Tick
xytoclock(x, y, t)
	int x, y; Tick t;
{
	int dd, mn, yr, ly, leaps;
	char buf[10];
	struct tm tm;

	tm	= *localtime(&t);
	mn	= tm.tm_mon + 1;
	yr	= tm.tm_year + 1900;
	leaps	= leapsB4(yr);
	ly	= leapyr(yr);

	dd = 7*(y-1) + x - 
	 (yr+leaps+3055L*(mn+2)/100-84-(mn>2)*(2-ly))%7;
	(void) sprintf(buf, "%2d/%2d/%2d", mn, dd, tm.tm_year);
	return(cm_getdate(buf, NULL));
}

extern Tick
now()
{
	return(time(0));
}

int
next_tick(tick, interval)
        Tick tick; Interval interval;
{
        Tick next;

        switch(interval) {
                case weekly:
                        next = nextweek(tick);
                        break;
                case biweekly:
                        next = next2weeks(tick);
                        break;
                case daily:
                        next = nextday(tick);
                        break;
                case monthly:
                        next = nextmonth_exactday(tick);
                        break;
                case yearly:
                        next = nextyear(tick);
                        break;
                default:
                        break;
        }
        if(next != tick && timeok(next)) return(next);
        else return(EOT);
}

extern char *
get_tzpath()
{
	return(TZDIR);
}

extern void
set_timezone(tzname)
	char *tzname;
{
	static char tzenv[MAXPATHLEN];

#ifdef SVR4
        /* I don't like using 'system', but this does the right
	 * thing according to tha man pages
	 */
	if (tzname==NULL) system("unset TZ\n");
#else
	if (tzname==NULL) tzsetwall();
#endif "SVR4"

	else {
		sprintf(tzenv, "TZ=%s", tzname);
		putenv(tzenv);
		tzset();
	}
}

extern long
gmt_off()
{
	struct tm tm;
	Tick t;
	static Tick gmt;

#ifdef SVR4
	gmt             = timezone;
#else
	t	= now();
	tm	= *localtime(&t);
	gmt = tm.tm_gmtoff;
#endif "SVR4"
	return(gmt);
}

extern void
init_time()
{
	struct tm tm, gm;
	Tick t, g, gmt;
	t		= now(); 
	tm 		= *localtime(&t);
#ifdef SVR4
	g               = now();
	gm              = *gmtime(&g);
	gmt             = mktime(&gm) - mktime(&tm);
#else
	gmt             = tm.tm_gmtoff;
#endif "SVR4"
	bot		= (Tick) (-gmt);
	tm.tm_sec	=0;
	tm.tm_min	=0;
	tm.tm_hour	=0;
	tm.tm_mday	=1;
	tm.tm_mon	=0;
	tm.tm_year	=100;			/* Jan. 1, 2001 */
	tm.tm_wday	=0;
	tm.tm_yday	=0;
#ifdef SVR4
	tm.tm_isdst = -1;
	eot             =mktime(&tm);
#else
	eot		=timelocal(&tm);
#endif "SVR4"
}

extern int
seconds_to_hours(n)
        int n;
{
        return(n/(int)hrsec);
}

extern int
hours_to_seconds(n)
        int n;
{
        return(n *(int)hrsec);
}

extern int
seconds_to_minutes(n)
        int n;
{
        return(n/60);
}

extern int
minutes_to_seconds(n)
        int n;
{
        return(n *(int)minsec);
}


extern int
days_to_seconds(n)
        int n;
{
        return(n *(int)daysec);
}

seconds_to_days(n)
        int n;
{
        return(n/(int)daysec);
}

/*
extern int
weeks_to_seconds(n)
        int n;
{
        return(n *(int)wksec);
}

extern int
seconds_to_weeks(n)
        int;
{
        return(n/(int)wksec);
}
*/

