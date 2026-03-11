/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)fork.c	1.5	92/07/14 SMI"

#ifdef __STDC__
	#pragma weak fork = aio_fork
#endif

#include <unistd.h>
#include <sys/types.h>

extern int aio_inuse;

aio_fork()
{
	if (aio_inuse) {
		aiocancel_all(-1);
		exit_auxlwps();
	}	
	return (_fork());
}
