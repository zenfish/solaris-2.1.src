/*	Copyright (c) 1986 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/* Copyright (c) 1991, Sun Microsystems, Inc. */

#pragma ident	"@(#)fgetwc.c	1.3	91/12/04 SMI"
/*
 * Fgetwc transforms the next character in EUC from the named input
 * "iop" into the wide character, and returns it as wint_t.
 */

#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <limits.h>
#include <widec.h>


wint_t
fgetwc(FILE *iop)
{
	register c, length;
	register wint_t intcode, mask;

	if ((c = getc(iop)) == EOF)
		return (WEOF);

	if (isascii(c))	/* ASCII code */
		return ((wint_t)c);

	/* See note in mbtowc.c for description of wchar_t bit assignment. */

	intcode = 0;
	mask = 0;
	if (c == SS2) {
		if ((length = eucw2)==0)
			goto lab1;
		mask = WCHAR_CS2;
		goto lab2;
	} else if (c == SS3) {
		if ((length = eucw3)==0)
			goto lab1;
		mask = WCHAR_CS3;
		goto lab2;
	}

lab1:
	if ((c<=UCHAR_MAX)&&iscntrl(c)) {
		return ((wint_t)c);
	}
	length = eucw1 - 1;
	mask = WCHAR_CS1;
	intcode = c & WCHAR_S_MASK;
lab2:
	if (length < 0) /* codeset 1 is not defined? */
		return ((wint_t)c);
	while (length--) {
		c = getc(iop);
		if (c==EOF || isascii(c) ||
		    ((c<=UCHAR_MAX) && iscntrl(c))){
			ungetc(c, iop);
			errno = EILSEQ;
			return (WEOF); /* Illegal EUC sequence. */
		}
		intcode = (intcode << WCHAR_SHIFT) | (c & WCHAR_S_MASK);
	}
	return ((wint_t)(intcode|mask));
}
