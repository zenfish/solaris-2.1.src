/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#pragma ident	"@(#)strcpy.c	1.7	92/07/14 SMI"

/* from S5R4 1.10 subr.c */

#include <sys/types.h>
#include <sys/sunddi.h>

/*
 * Copy s2 to s1. s1 must be large enough.
 */
char *
strcpy(s1, s2)
	register char *s1, *s2;
{
	extern char *knstrcpy(char *, char *, size_t *);
	size_t len;

	return (knstrcpy(s1, s2, &len));
}
