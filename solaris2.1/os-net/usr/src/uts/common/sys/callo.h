/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ifndef _SYS_CALLO_H
#define	_SYS_CALLO_H

#pragma ident	"@(#)callo.h	1.15	92/07/14 SMI"	/* SVr4.0 11.3	*/

#include <sys/t_lock.h>

#ifdef	__cplusplus
extern "C" {
#endif


/*
 *	The callout structure is for a routine arranging
 *	to be called by the clock interrupt
 *	(clock.c) with a specified argument,
 *	in a specified amount of time.
 *	Used, for example, to time tab delays on typewriters.
 */

struct	callo
{
	int	c_time;		/* incremental time */
	int	c_id;		/* timeout id */
	caddr_t	c_arg;		/* argument to routine */
	void	(*c_func)();	/* routine */
	kmutex_t *c_mutex;	/* mutex that must be held when c_func called */
	kthread_id_t c_executor;
};

#ifdef	_KERNEL
extern	struct	callo	*callout;
extern	struct	callo	*rt_callout;
extern  kmutex_t calloutlock;
extern  kmutex_t rt_calloutlock;
extern	kmutex_t unsafe_driver;
#endif

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_CALLO_H */
