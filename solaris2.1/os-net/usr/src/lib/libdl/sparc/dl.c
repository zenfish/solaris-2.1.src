/*
 * Copyright (c) 1989 Sun Microsystems, Inc.
 */

#ident	"@(#)dl.c	1.3	92/07/14 SMI"	/* SunOS-4.1 1.1	*/

/*
 * Stub library for programmer's interface to the dynamic linker.  Used
 * to satisfy ld processing, and serves as a precedence place-holder at
 * execution-time.  If these routines are actually called, it is considered
 * a program-terminating error -- the dynamic linker has gotten very confused.
 */

#include <stdio.h>

static const char * error = "%s: stub interception failed\n";

#pragma	weak	dlopen = _dlopen
/*ARGSUSED*/
void *
_dlopen(file, mode)
	char *file;			/* file to be added */
	int mode;			/* mode of addition */
{

	fprintf(stderr, error, (const char *)"dlopen");
	abort();
	/*NOTREACHED*/
}

#pragma	weak	dlsym = _dlsym
/*ARGSUSED*/
void *
_dlsym(dl, cp)
	void *dl;			/* object to be searched */
	char *cp;			/* symbol to be retrieved */
{

	fprintf(stderr, error, (const char *)"dlsym");
	abort();
	/*NOTREACHED*/
}

#pragma	weak	dlclose = _dlclose
/*ARGSUSED*/
int
_dlclose(dl)
	void *dl;			/* object to be removed */
{

	fprintf(stderr, error, (const char *)"dlclose");
	abort();
	/*NOTREACHED*/
}

#pragma	weak	dlerror = _dlerror
char *
_dlerror()
{

	fprintf(stderr, error, (const char *)"dlerror");
	abort();
	/*NOTREACHED*/
}
