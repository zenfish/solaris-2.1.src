/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 * Copyright (c) 1991, by Sun Microsystems, Inc.
 */

#ident	"@(#)watoll.c	1.1	91/08/19 SMI"

/*LINTLIBRARY*/

#ifdef __STDC__
#pragma weak watoll = _watoll
#endif

#include "synonyms.h"
#include <ctype.h>
#include <stdlib.h>

#define	WATOLL

#if defined WATOI
typedef int TYPE;
#define	NAME	watoi
#elif defined WATOL
typedef long TYPE;
#define	NAME	watol
#else
typedef long long TYPE;
#define	NAME	watoll
#endif

TYPE
NAME(p)
#ifdef __STDC__
register const wchar_t *p;
#else
register  wchar_t *p;
#endif /* __STDC__ */
{
	register TYPE n;
	register int c, neg = 0;

	if (!isdigit(c = *p)) {
		while (isspace(c))
			c = *++p;
		switch (c) {
		case '-':
			neg++;
			/* FALLTHROUGH */
		case '+':
			c = *++p;
		}
		if (!isdigit(c))
			return (0);
	}
	for (n = '0' - c; isdigit(c = *++p); ) {
		n *= 10; /* two steps to avoid unnecessary overflow */
		n += '0' - c; /* accum neg to avoid surprises at MAX */
	}
	return (neg ? n : -n);
}
