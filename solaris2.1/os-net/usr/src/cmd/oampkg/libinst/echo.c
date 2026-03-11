/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*LINTLIBRARY*/
#ident	"@(#)echo.c	1.4	92/07/14 SMI"	/* SVr4.0 1.2	*/
#include <stdio.h>
#include <varargs.h>
#include <locale.h>

extern int	nointeract;

/*VARARGS*/
void
echo(va_alist)
va_dcl
{
	va_list ap;
	char	*fmt;

	va_start(ap);
	fmt = va_arg(ap, char *);
	va_end(ap);
		
	if(nointeract)
		return;

	(void) vfprintf(stderr, gettext(fmt), ap);
	(void) putc('\n', stderr);
}
