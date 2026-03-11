/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*LINTLIBRARY*/
#ident	"@(#)lockinst.c	1.5	92/07/14 SMI"	/* SVr4.0 1.2	*/

/*  5-20-92	added newroot functions */

#include <stdio.h>
#include <limits.h>
#include <unistd.h>
#include <pkglocs.h>
#include <locale.h>

extern int	creat(),
		lockf();
extern void	progerr(),
		logerr(),
		quit();

extern char 	*get_PKGADM();

#define WAITMSG	"Waiting for exclusive access to installation service ..."

void
lockinst()
{
	char	path[PATH_MAX];
	int	fd;

	(void) sprintf(path, "%s/.lockfile", get_PKGADM());
	fd = creat(path, 0444);
	if(fd < 0) {
		progerr(gettext("unable to create lockfile <%s>"), path);
		quit(99);
	}

	if(lockf(fd, F_TLOCK, 0)) {
		logerr(WAITMSG);
		if(lockf(fd, F_LOCK, 0)) {
			progerr(gettext("unable to gain exclusive lock on <%s>"), path);
			quit(99);
		}
	}
}
