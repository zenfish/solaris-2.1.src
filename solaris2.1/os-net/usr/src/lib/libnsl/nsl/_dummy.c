/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)_dummy.c	1.7	92/07/14 SMI"	/* SVr4.0 1.2	*/

#include <sys/errno.h>
#include <sys/tiuser.h>
#include <sys/types.h>
#include <rpc/trace.h>
#include "_import.h"

extern int t_errno;
extern int errno;

_dummy()
{
	trace1(TR__dummy, 0);
	t_errno = TSYSERR;
	trace1(TR__dummy, 1);
	errno = ENXIO;
	return (-1);
}
