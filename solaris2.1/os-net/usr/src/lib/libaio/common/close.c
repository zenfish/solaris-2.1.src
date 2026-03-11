/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)close.c	1.5	92/07/14 SMI"

#ifdef __STDC__
	#pragma weak close = aio_close
#endif

#include <unistd.h>
#include <sys/types.h>

extern int aio_inuse;

aio_close(fd)
	int fd;
{
	if (aio_inuse)
		aiocancel_all(fd);
	return (_close(fd));
}
