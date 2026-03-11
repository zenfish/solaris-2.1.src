/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 * Copyright (c) 1982, 1986 Regents of the University of California.
 * All rights reserved.  The Berkeley software License Agreement
 * specifies the terms and conditions for redistribution.
 */

#ifndef _SYS_TIME_H
#define	_SYS_TIME_H

#pragma ident	"@(#)time.h	2.26	92/07/28 SMI"	/* SVr4.0 1.16	*/

/*
 * Structure returned by gettimeofday(2) system call,
 * and used in other calls.
 */

#ifdef	__cplusplus
extern "C" {
#endif

#if !defined(_POSIX_SOURCE)

struct timeval {
	long	tv_sec;		/* seconds */
	long	tv_usec;	/* and microseconds */
};

struct timezone {
	int	tz_minuteswest;	/* minutes west of Greenwich */
	int	tz_dsttime;	/* type of dst correction */
};

#endif	/* !defined(_POSIX_SOURCE) */

#ifdef	__cplusplus
}
#endif

/*
 * <sys/types.h> includes <sys/socket.h> which needs the definition of
 * struct timeval. Hence this include is after those structure definitions.
 */
#include <sys/types.h>

#ifdef	__cplusplus
extern "C" {
#endif

#if !defined(_POSIX_SOURCE)

#define	DST_NONE	0	/* not on dst */
#define	DST_USA		1	/* USA style dst */
#define	DST_AUST	2	/* Australian style dst */
#define	DST_WET		3	/* Western European dst */
#define	DST_MET		4	/* Middle European dst */
#define	DST_EET		5	/* Eastern European dst */
#define	DST_CAN		6	/* Canada */
#define	DST_GB		7	/* Great Britain and Eire */
#define	DST_RUM		8	/* Rumania */
#define	DST_TUR		9	/* Turkey */
#define	DST_AUSTALT	10	/* Australian style with shift in 1986 */

/*
 * Operations on timevals.
 *
 * NB: timercmp does not work for >= or <=.
 */
#define	timerisset(tvp)		((tvp)->tv_sec || (tvp)->tv_usec)
#define	timercmp(tvp, uvp, cmp)	\
	((tvp)->tv_sec cmp (uvp)->tv_sec || \
	    (tvp)->tv_sec == (uvp)->tv_sec && (tvp)->tv_usec cmp (uvp)->tv_usec)
#define	timerclear(tvp)		(tvp)->tv_sec = (tvp)->tv_usec = 0

/*
 * Names of the interval timers, and structure
 * defining a timer setting.
 */
#define	ITIMER_REAL	0
#define	ITIMER_VIRTUAL	1
#define	ITIMER_PROF	2
#define	ITIMER_REALPROF	3

struct	itimerval {
	struct	timeval it_interval;	/* timer interval */
	struct	timeval it_value;	/* current value */
};

/*
 *	Definitions for commonly used resolutions.
 */

#define	SEC		1
#define	MILLISEC	1000
#define	MICROSEC	1000000
#define	NANOSEC		1000000000

#endif /* !defined(_POSIX_SOURCE) */

/*
 * Time expressed in seconds and nanoseconds
 */
typedef struct	timestruc {
	time_t 		tv_sec;		/* seconds */
	long		tv_nsec;	/* and nanoseconds */
} timestruc_t;

/*
 * Time expressed as a 64-bit nanosecond counter.
 */
typedef	longlong_t	hrtime_t;

#ifdef _KERNEL

extern int	usec_per_tick;		/* microseconds per clock tick */
extern int	nsec_per_tick;		/* nanoseconds per clock tick */

/*
 * Bump a timestruc by a small number of nsec
 */

#define	BUMPTIME(t, nsec, flag) { \
	register timestruc_t	*tp = (t); \
\
	if ((tp->tv_nsec += (nsec)) >= NANOSEC) { \
		tp->tv_nsec -= NANOSEC; \
		tp->tv_sec++; \
		flag = 1; \
	} \
}

#define	BUMPTIMEDOWN(t, nsec) { \
	register timestruc_t	*tp = (t); \
\
	if ((tp->tv_nsec += (nsec)) < 0) { \
		tp->tv_nsec += NANOSEC; \
		tp->tv_sec--; \
	} \
}

/*
 * result = a - b;
 */
#define	SUBTIME(result, a, b) { \
\
	(result).tv_sec = (a).tv_sec - (b).tv_sec; \
	if (((result).tv_nsec = (a).tv_nsec - (b).tv_nsec) < 0) { \
		(result).tv_sec--; \
		(result).tv_nsec += NANOSEC; \
	} \
}

/*
 * result = a + b;
 */
#define	ADDTIME(result, a, b) { \
\
	(result).tv_sec = (a).tv_sec + (b).tv_sec; \
	if (((result).tv_nsec = (a).tv_nsec + (b).tv_nsec) >= NANOSEC) { \
		(result).tv_sec++; \
		(result).tv_nsec -= NANOSEC; \
	} \
}

/*
 * result += a;
 */
#define	ADD_TO_TIME(result, a) { \
\
	(result).tv_sec += (a).tv_sec; \
	if (((result).tv_nsec += (a).tv_nsec) >= NANOSEC) { \
		(result).tv_sec++; \
		(result).tv_nsec -= NANOSEC; \
	} \
}

extern	timestruc_t	hrestime;

#ifdef __STDC__
extern	hrtime_t 	gethrtime(void);
extern	void		hrt2ts(hrtime_t, timestruc_t *);
extern	hrtime_t	ts2hrt(timestruc_t *);
extern	void	hrtadd(hrtime_t *result, hrtime_t *a, hrtime_t *b);
extern	void	hrtsub(hrtime_t *result, hrtime_t *a, hrtime_t *b);
extern	int	hrtcmp(hrtime_t *a, hrtime_t *b);
extern	int	hrtiszero(hrtime_t *);
extern	void	hrtzero(hrtime_t *);
#else
extern	hrtime_t	gethrtime();
extern	void		hrt2ts();
extern	hrtime_t	ts2hrt();
extern	void	hrtadd();
extern	void	hrtsub();
extern	int	hrtcmp();
extern	int	hrtiszero();
extern	void	hrtzero();
#endif /* __STDC__ */

#endif /* _KERNEL */

#if !defined(_KERNEL) && !defined(_POSIX_SOURCE)
#if defined(__STDC__)
int adjtime(struct timeval *, struct timeval *);
int getitimer(int, struct itimerval *);
int setitimer(int, struct itimerval *, struct itimerval *);
#else
int adjtime();
int getitimer();
int setitimer();
#endif /* __STDC__ */
#if !defined(_XOPEN_SOURCE)
#include <time.h>
#endif
#endif /* !defined(_KERNEL) && !defined(_POSIX_SOURCE) */

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_TIME_H */
