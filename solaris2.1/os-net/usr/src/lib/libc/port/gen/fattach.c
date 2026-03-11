/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)fattach.c	1.9	92/07/14 SMI"	/* SVr4.0 1.4	*/

/*
 * Attach a STREAMS-based file descriptor to an object in the file 
 * system name space.
 */
#ifdef __STDC__
	#pragma weak fattach = _fattach
#endif
#include "synonyms.h"
#include <sys/types.h>
#include <sys/errno.h>
#include <stdio.h>
#include <sys/vnode.h>
#include <sys/fs/namenode.h>
#include <sys/mount.h>

int
fattach(fildes, path)
	int fildes;
#ifdef __STDC__
	const char *path;
#else
	char *path;
#endif	/* __STDC__ */
{
	struct namefd  namefdp;
	extern int errno;

	switch ( isastream( fildes ) ) {
	case 0:
		errno = EINVAL;
		return( -1 );
	case 1:
		namefdp.fd = fildes;
		return (mount((char *)NULL, path, MS_DATA,
		    (const char *)"namefs", (char *)&namefdp,
		    sizeof(struct namefd)));
	default:
		return( -1 );
	}
}
