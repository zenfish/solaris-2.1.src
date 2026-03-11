#ifndef	_NEWS_TIME_H
#define _NEWS_TIME_H


#ident "@(#)time.h	1.4 91/06/20 NEWS SMI"

#define TIME_RANGECHECK		!NULL

#define EARLIER		-1
#define SAMETIME	 0
#define LATER		 1

/*
 * Getting current time implies an update of the server's view of time.
 */
#define UpdateCurrentTime()	(void) GetCurrentTime()

#define TSTOMILLI(t) \
	(unsigned long) (((unsigned long)(t).wsec * 1000) \
			+ ((unsigned long)(t).fsec) / 1000)

#define FSEC_PER_WSEC	1000000	    /* This many fractional secs per second */

/*
 * Use this structure to get time via the SunOS gettimeofday system call,
 * Add notion of fuzzy time which means that when times are compared and 
 * either/both times have ia fuzzy bit set, assume a loss of precision
 * when doing the compare. This is from lost OS precision 
 * when time is sent from an X client back to the server.
 */
typedef struct _TimeStamp {
    unsigned long wsec;		/* Whole seconds */
    unsigned int fuzzycmp: 1;	/* If !0, then do fuzzy compares */
    unsigned int fsec:    31;	/* Fraction of a sec there are FSEC_PER_SEC */
} TimeStamp;


/*
 * Often used time "constants". 
 * REMIND: Should be "consts" when ANSI compiler is used.
 */
extern TimeStamp time_1msec;
extern TimeStamp time_halfsec;
extern TimeStamp time_0;
extern TimeStamp time_longTimeOut;	/* For select, OS dependent */
extern TimeStamp time_10secs;		/* Blockinputqueue */


extern TimeStamp lastEventTime;

/* Server's view of time between calls to gettimeofday is current time */
extern TimeStamp currentTime;	

extern int CompareTimeStamps(/* TimeStamp *t1, *t2 */);


#ifdef __STDC__
    enum error_type ValidateTimeObj(struct object *time, int RangeCheckTime);
    enum error_type TimeStampToTimeObj(struct object *to, TimeStamp *from);
    int CompareTimeStamps  (TimeStamp *t1, TimeStamp *t2);   
    TimeStamp AddTimeStamps(TimeStamp *t1, TimeStamp *t2);
    TimeStamp SubTimeStamps(TimeStamp *t1, TimeStamp *t2);
    TimeStamp TimeObjToTimeStamp(struct object *time);
    TimeStamp NormalizeTimeStamp(int s, int u);
    TimeStamp ClientTimeToServerTime(unsigned long c);
    TimeStamp GetCurrentTime(void);
#else
    enum error_type  ValidateTimeObj ();
    extern enum error_type TimeStampToTimeObj();
    extern TimeStamp AddTimeStamps();
    extern TimeStamp SubTimeStamps();
    extern TimeStamp TimeObjToTimeStamp();
    extern TimeStamp GetCurrentTime();
    extern TimeStamp NormalizeTimeStamp();
    extern TimeStamp ClientTimeToServerTime();
#endif /* __STDC__ */

#endif /* _NEWS_TIME_H */
