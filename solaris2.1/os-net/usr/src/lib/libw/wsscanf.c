/*	Copyright (c) 1986 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)wsscanf.c	1.3	92/07/14 SMI"

/*LINTLIBRARY*/
#include <stdio.h>
#include <varargs.h>
#include <stdlib.h>
#include <widec.h>

/*
 * 	wsscanf -- this function will read wchar_t characters from
 *		    wchar_t string according to the conversion format.
 *		    Note that the maximum length of the input
 *		    string is 1024 bytes.
 */


/*VARARGS2*/
int
wsscanf(va_alist)
va_dcl
{
	va_list		args;
	wchar_t		*string;
	const char	*format;
	unsigned char	tempstring[1024];
	int		retval;

	va_start(args);
	string = va_arg(args, wchar_t *);
	format = va_arg(args, char *);
	wcstombs((char *)tempstring, string, wslen(string)+1);
	retval = _vsscanf(tempstring, format, args);
	va_end(args);

	return (retval);
}




extern int _doscan();

/*VARARGS2*/
int
_vsscanf(str, fmt, ap)
register char *str;
char *fmt;
va_list ap;
{
	FILE strbuf;

	strbuf._flag = _IOREAD|_IOWRT;
	strbuf._ptr = strbuf._base = (unsigned char*)str;
	strbuf._cnt = strlen(str);
	return (_doscan(&strbuf, fmt, ap));
}
