/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)ftw.c	1.9	92/07/14 SMI"	/* SVr4.0 1.6.1.11	*/

/*LINTLIBRARY*/

#ifdef __STDC__
	#pragma weak ftw = _ftw
#endif

#include "synonyms.h"
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include <errno.h>
#include <ftw.h>
#include <string.h>
#include <stdlib.h>

int
_ftw(path, fn, depth)
#ifdef __STDC__
	const char *path;
#else
	char	*path;
#endif
	int	(*fn)();
	int	depth;
{
	return _xftw(XFTWVER, path, fn, depth);
}
