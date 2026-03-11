/*	Copyright (c) 1986 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/
#ident	"@(#)wsprintf.c	1.3	92/07/14 SMI"

/*LINTLIBRARY*/
#include <stdio.h>
#include <varargs.h>
#include <stdlib.h>
#include <widec.h>

/*
 * 	wsprintf -- this function will output a wchar_t string 
 *		    according to the conversion format. 
 *		    Note that the maximum length of the output
 *		    string is 1024 bytes.
 */

/*VARARGS2*/

wsprintf(va_alist)
va_dcl
{
	va_list		args;
	wchar_t		*string;
	char		*format;
	unsigned char	tempstring[1024];

	va_start(args);
	string = va_arg(args, wchar_t *);
	format = va_arg(args, char *);
	vsprintf((char *)tempstring, (const char *)format, args);
	va_end(args);
	mbstowcs(string,(const char *)tempstring,strlen(tempstring)+1);

	return(wslen(string));
}

