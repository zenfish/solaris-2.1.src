#ifndef _TIMER_H
#define  _TIMER_H

#ident "@(#)timer.h	1.2 90/08/17 Copyright 1990 Sun Microsystems, Inc."

#include <doc/common.h>
#include <sys/time.h>
#include <sys/timeb.h>
#include <sys/resource.h>

class TIMER {
	struct	timeb 	start_time, stop_time;
	struct  rusage	Start_time, Stop_time;

	struct	timeval	elapsed, system, user;
public :
	TIMER()					{ } ;
	~TIMER()				{ } ;

	void		Start();
	void		Stop();

	operator 	char*();		// "1.234 elapsed (0.567 usr, 1.789 sys)"
	friend          ostream & operator <<  (ostream &, TIMER &) ;	

};
#endif
