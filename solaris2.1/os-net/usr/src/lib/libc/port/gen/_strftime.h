/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/
/* (The above copyright notice came from strftime.c) */
/*
 * Copyright (c) 1991, Sun Microsystems, Inc.
 */
#pragma ident	"@(#)_strftime.h	1.1	91/12/04 SMI"

/*
 * _strftime.h ... semi-private definition of the stuff used by
 * strftime.c, to be shared with nl_langinfo.c.
 */
extern void  _settime();
enum {
	aJan, aFeb, aMar, aApr, aMay, aJun, aJul, aAug, aSep, aOct, aNov, aDec,
	Jan, Feb, Mar, Apr, May, Jun, Jul, Aug, Sep, Oct, Nov, Dec,
	aSun, aMon, aTue, aWed, aThu, aFri, aSat,
	Sun, Mon, Tue, Wed, Thu, Fri, Sat,
	Local_time, Local_date, DFL_FMT,
	AM, PM, DATE_FMT,
	LAST
};
#ifdef __STDC__
extern const char * __time[];
#else
extern char * __time[];
#endif
