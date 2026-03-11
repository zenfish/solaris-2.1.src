/*	Copyright (c) 1986 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*	This module is created for NLS on Sep.03.86		*/

#ident	"@(#)wstok.c	1.4	92/07/14 SMI"	/* from JAE2.0 1.0 */

/*
 * uses wspbrk and wsspn to break string into tokens on
 * sequentially subsequent calls. returns NULL when no
 * non-separator characters remain.
 * 'subsequent' calls are calls with first argument NULL.
 */

#define  WNULL 	(wchar_t *)0
#include <stdlib.h>
#include <widec.h>

wchar_t *
wstok(wchar_t *string, const wchar_t *sepset)
{
	register wchar_t *p, *q, *r;
	static wchar_t *savept = 0;

	/* first or subsequent call */
	p = ((string == WNULL) ? savept: string);

	/* return if no tokens remaining */
	if (p == WNULL)
		return(WNULL);

	/* skip leading separators */
	q = p + wsspn(p, sepset);

	/* return if no tokens remaining */
	if (*q == 0)
		return(WNULL);

	/* move past token */
	if ((r = wspbrk(q, sepset)) == WNULL)
		savept = WNULL; /* indicate this is last token */
	else {
		*r = 0;
		savept = ++r;
	}

	return(q);
}
