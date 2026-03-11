/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)tmpnam.c	1.8	92/07/14 SMI"	/* SVr4.0 1.11	*/

/*LINTLIBRARY*/
#include "synonyms.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>

extern char *mktemp(), *strcpy(), *strcat();
static char *str = 0;
static char seed[] = { 'a', 'a', 'a', '\0' };

char *
tmpnam(s)
char	*s;
{
	register char *p, *q;

	if (!s && !str && ((str = malloc(L_tmpnam)) == NULL)) {
		errno = ENOMEM;
		return(NULL);

	}
	p = (s == NULL)? str: s;
	(void) strcpy(p, P_tmpdir);
	(void) strcat(p, seed);
	(void) strcat(p, "XXXXXX");

	q = seed;
	while(*q == 'z')
		*q++ = 'a';
	if (*q != '\0')
		++*q;

	(void) mktemp(p);
	return(p);
}
