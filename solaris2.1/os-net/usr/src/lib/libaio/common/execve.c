/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)execve.c	1.4	92/07/14 SMI"

#ifdef __STDC__
	#pragma weak execve = aio_execve
#endif

#include <unistd.h>
#include <sys/types.h>

extern int aio_inuse;

int
aio_execve()
{
	if (aio_inuse)
		aiocancel_all(-1);
	return (_execve());
}
