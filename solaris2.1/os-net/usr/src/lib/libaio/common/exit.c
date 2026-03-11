/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)exit.c	1.7	92/07/14 SMI"

#ifdef __STDC__
#pragma fini (aio_exit)
#endif

#include <unistd.h>
#include <sys/types.h>

extern int aio_inuse;

void
aio_exit(status)
	int status;
{
	if (aio_inuse) {
		aiocancel_all(-1);
		exit_auxlwps();
	}
}
