/*	Copyright (c) 1986 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*	This module is created for NLS on Sep.03.86		*/

#ident	"@(#)wsrchr.c	1.4	92/07/14 SMI"	/* from JAE2.0 1.0 */

/*
 * Return the ptr in sp at which the character c last appears;
 * Null if not found.
 */

#include <stdlib.h>
#include <widec.h>
#define  WNULL	(wchar_t *)0

wchar_t *
wsrchr(const wchar_t *sp, wchar_t c)
{
	const wchar_t *r = WNULL;

	do {
		if (*sp == c)
			r = sp; /* found c in sp */
	} while (*sp++);
	return ((wchar_t *)r);
}
