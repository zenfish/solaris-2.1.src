#ifndef lint
static  char sccsid[] = "@(#)usleep.c 1.2 92/04/20 Copyr 1990 Sun Micro";
#endif

/*
 * Copyright (c) 1985 Regents of the University of California.
 * All rights reserved.  The Berkeley software License Agreement
 * specifies the terms and conditions for redistribution.
 */

#include <sys/time.h>
#include <signal.h>

#define USPS	1000000		/* number of microseconds in a second */
#define TICK	10000		/* system clock resolution in microseconds */

setvec(vec, a) 
struct sigaction vec;
void (*a)();
{
	vec.sa_handler = a; 
/*
	vec.sa_mask[0] = 0;
	vec.sa_mask[1] = 0;
	vec.sa_mask[2] = 0;
	vec.sa_mask[3] = 0;
*/
	vec.sa_flags = 0; vec.sa_resv[0]=vec.sa_resv[1]=0;
}
static int ringring;

usleep(n)
	unsigned n;
{
	static void sleepx();
	int omask;
	struct itimerval itv, oitv;
	register struct itimerval *itp = &itv;
	struct sigaction vec, ovec;

	if (n == 0)
		return;
	timerclear(&itp->it_interval);
	timerclear(&itp->it_value);
	if (setitimer(ITIMER_REAL, itp, &oitv) < 0)
		return;
	itp->it_value.tv_sec = n / USPS;
	itp->it_value.tv_usec = n % USPS;
	if (timerisset(&oitv.it_value)) {
		if (timercmp(&oitv.it_value, &itp->it_value, >)) {
			oitv.it_value.tv_sec -= itp->it_value.tv_sec;
			oitv.it_value.tv_usec -= itp->it_value.tv_usec;
			if (oitv.it_value.tv_usec < 0) {
				oitv.it_value.tv_usec += USPS;
				oitv.it_value.tv_sec--;
			}
		} else {
			itp->it_value = oitv.it_value;
			oitv.it_value.tv_sec = 0;
			oitv.it_value.tv_usec = 2 * TICK;
		}
	}
	setvec(vec, sleepx);
	(void) sigaction(SIGALRM, &vec, &ovec);

/*
	omask = sigprocmask(SIG_SETMASK, &vec, &ovec);
	omask = sigblock(sigmask(SIGALRM)); 
	ringring = 0;
	(void) setitimer(ITIMER_REAL, itp, (struct itimerval *)0);
	while (!ringring)
		sigpause(omask &~ sigmask(SIGALRM));
	(void) sigaction(SIGALRM, &ovec, (struct sigaction *)0);
	(void) sigsetmask(omask);
*/
	(void) setitimer(ITIMER_REAL, &oitv, (struct itimerval *)0);
}

static void
sleepx()
{

	ringring = 1;
}
