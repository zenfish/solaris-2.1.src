/*	Copyright (c) 1986 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*	This module is created for NLS on Sep.03.86		*/

#ident	"@(#)wsncmp.c	1.4	92/07/14 SMI"  /* from JAE2.0 1.0 */

/*
 * Compare strings (at most n characters)
 * 	returns:  s1>s2: >0  s1==s2: 0  s1<s2: <0
 */

#include <stdlib.h>
#include <widec.h>

int
wsncmp(const wchar_t *s1, const wchar_t *s2, size_t n)
{
	if (s1 == s2)
		return(0);

	n++;
	while (--n > 0 && *s1 == *s2++)
		if (*s1++ == 0)
			return(0);
	return((n == 0) ? 0 : (*s1 - *--s2));
}
