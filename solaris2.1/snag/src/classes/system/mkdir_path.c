#ident "@(#)mkdir_path.c 1.7 92/05/27 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 *	Name:		mkdir_path.c
 *
 *	Description:	Make a directory path.
 *			Including any missing path elements.
 *			Equivalent to the "mkdir -p" command.
 */

#ifdef DEBUG
#include <stdio.h>
#endif
#include <errno.h>
#include <string.h>
#include "system_impl.h"

/*
 *	Local constants:
 */
#define	MODE		02755

/*
 *	Local routines:
 */
static	void fatal(char *name, int code);

#ifdef DEBUG
static int serrno;
#endif

int
mkdir_path(char *name)
{
	char *slash_p;		/* ptr to slash */


	/*
	 * First, just try to make the directory
	 */
	if (mkdir(name, MODE) == 0) {
		(void) chmod(name, MODE);
		return (0);
	}

	/*
	 * Directory already exists.
	 */
	if (errno == EEXIST) {
#ifdef DEBUG
		serrno = errno;
		printf("directory %s already exists, errno = %d\n",
		    name, serrno);
		fflush(stdout);
		errno = serrno;
#endif
		return (SYS_RET_DIRECTORY_EXISTS);
	}

	/*
	 * Some failure other than "no such entry"
	 */
	if (errno != ENOENT) {
#ifdef DEBUG
		serrno = errno;
		printf("directory %s other than no such entry, errno = %d\n",
		    name, serrno);
		fflush(stdout);
		errno = serrno;
#endif
		return (errno);
	}

	/*
	 * Strip off the last path element and try again recusively.
	 */
	slash_p = strrchr(name, '/');
	if (slash_p == 0)
		return (-1);

	*slash_p = '\0';
#ifdef DEBUG
	printf("will try to create higher level directory %s first by recursing\n",
	    name);
	fflush(stdout);
#endif
	mkdir_path(name);
	*slash_p = '/';

	/*
	 * Back from recursion so this should work
	 */
	if (mkdir(name, MODE) == 0)  {
		(void) chmod(name, MODE);
		return (0);
	} else {
#ifdef DEBUG
		serrno = errno;
		printf("after recursion directory %s failed, errno = %d\n",
		    name, serrno);
		fflush(stdout);
		errno = serrno;
#endif
		return (errno);
	}
} /* end mkdir_path() */
