/*	Copyright (c) 1986 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/* Copyright (c) 1991, Sun Microsystems, Inc. */

#pragma ident	"@(#)fputwc.c	1.3	91/12/04 SMI"
/*
 * Fputwc transforms the wide character c into the EUC,
 * and writes it onto the output stream "iop".
 */
#include <stdlib.h>
#include <stdio.h>
#include <errno.h>
#include <widec.h>
#include <limits.h>

#pragma weak fputwc = _fputwc

wint_t
_fputwc(wint_t wc, FILE *iop)
{
	char mbs[MB_LEN_MAX];
	register unsigned char *p;
	register int n;

	if (wc==WEOF) return (WEOF);
	n=_wctomb(mbs, (wchar_t)wc);
	if (n<=0) return (WEOF);
	p=(unsigned char *)mbs;
	while (n--){
		if (putc((*p++), iop) == EOF) return (WEOF);
	}
	return (wc);
}
