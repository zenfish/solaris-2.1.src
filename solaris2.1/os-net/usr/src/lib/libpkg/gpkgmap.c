/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*LINTLIBRARY*/
#pragma ident	"@(#)gpkgmap.c	1.6	92/07/21 SMI"
 	/* SVr4.0  1.5.1.1	*/ 

#include <stdio.h>
#include <limits.h>
#include <string.h>
#include <ctype.h>
#include <sys/types.h>
#include <pkgstrct.h>

extern char	*getenv();

char	*errstr = NULL;
int	attrpreset = 0;

static int	getstr(), getnum(), getend(), eatwhite();

static char	mypath[PATH_MAX];
static char	mylocal[PATH_MAX];

int
gpkgmap(ept, fp)
struct cfent *ept;
FILE *fp;
{
	int	c;

	errstr = NULL;
	ept->volno = 0;
	ept->ftype = BADFTYPE;
	(void) strcpy(ept->pkg_class, BADCLASS);
	ept->path = NULL;
	ept->ainfo.local = NULL;
	if(!attrpreset) {
		/* default attributes were supplied, so don't reset */
		ept->ainfo.mode = BADMODE;
		(void) strcpy(ept->ainfo.owner, BADOWNER);
		(void) strcpy(ept->ainfo.group, BADGROUP);
#ifdef SUNOS41
		ept->ainfo.xmajor = BADMAJOR;
		ept->ainfo.xminor = BADMINOR;
#else
		ept->ainfo.major = BADMAJOR;
		ept->ainfo.minor = BADMINOR;
#endif
	}
	ept->cinfo.cksum = ept->cinfo.modtime = ept->cinfo.size = (-1L);

	ept->npkgs = 0;

	if(!fp)
		return(-1);
readline:
	switch(c = eatwhite(fp)) {
	  case EOF:
		return(0);

	  case '0':
	  case '1':
	  case '2':
	  case '3':
	  case '4':
	  case '5':
	  case '6':
	  case '7':
	  case '8':
	  case '9':
		if(ept->volno) {
			errstr = "bad volume number";
			goto error;
		}
		do {
			ept->volno = (ept->volno*10)+c-'0';
			c = getc(fp);
		} while(isdigit(c));
		goto readline;

	  case ':':
	  case '#':
		(void) getend(fp);
		/* fall through */
	  case '\n':
		goto readline;

	  case 'i':
		ept->ftype = (char) c;
		c = eatwhite(fp);
		/* fall through */
	  case '.':
	  case '/':
		(void) ungetc(c, fp);

		if(getstr(fp, "=", PATH_MAX, mypath)) {
			errstr = "unable to read pathname field";
			goto error;
		}
		ept->path = mypath;
		c = getc(fp);
		if(c == '=') {
			if(getstr(fp, NULL, PATH_MAX, mylocal)) {
				errstr = "unable to read local pathname";
				goto error;
			}
			ept->ainfo.local = mylocal;
		} else
			(void) ungetc(c, fp);

		if(ept->ftype == 'i') {
			/* content info might exist */
			if(!getnum(fp, 10, (long *)&ept->cinfo.size, BADCONT) &&
			(getnum(fp, 10, (long *)&ept->cinfo.cksum, BADCONT) ||
			getnum(fp, 10, (long *)&ept->cinfo.modtime, BADCONT))) {
				errstr = "unable to read content info";
				goto error;
			}
		}

		if(getend(fp)) {
			errstr = "extra tokens on input line";
			return(-1);
		}
		return(1);

	  case '?':
	  case 'f':
	  case 'v':
	  case 'e':
	  case 'l':
	  case 's':
	  case 'p':
	  case 'c':
	  case 'b':
	  case 'd':
	  case 'x':
		ept->ftype = (char) c;
		if(getstr(fp, NULL, CLSSIZ, ept->pkg_class)) {
			errstr = "unable to read class token";
			goto error;
		}
		if(getstr(fp, "=", PATH_MAX, mypath)) {
			errstr = "unable to read pathname field";
			goto error;
		}
		ept->path = mypath;

		c = getc(fp);
		if(c == '=') {
			/* local path */
			if(getstr(fp, NULL, PATH_MAX, mylocal)) {
				errstr = (strchr("sl", ept->ftype) ?
					"unable to read link specification" :
					"unable to read local pathname");
				goto error;
			}
			ept->ainfo.local = mylocal;
		} else if(strchr("sl", ept->ftype)) {
			if((c != EOF) && (c != '\n'))
				(void) getend(fp);
			errstr = "missing or invalid link specification";
			return(-1);
		} else
			(void) ungetc(c, fp);
		break;

	  default:
		errstr = "unknown ftype";
error:
		(void) getend(fp);
		return(-1);
	}

	if(strchr("sl", ept->ftype) && (ept->ainfo.local == NULL)) {
		errstr = "no link source specified";
		goto error;
	}

	if(strchr("cb", ept->ftype)) {
#ifdef SUNOS41
		ept->ainfo.xmajor = BADMAJOR;
		ept->ainfo.xminor = BADMINOR;
		if(getnum(fp, 10, (long *)&ept->ainfo.xmajor, BADMAJOR) ||
		   getnum(fp, 10, (long *)&ept->ainfo.xminor, BADMINOR)) {
#else
		ept->ainfo.major = BADMAJOR;
		ept->ainfo.minor = BADMINOR;
		if(getnum(fp, 10, (long *)&ept->ainfo.major, BADMAJOR) ||
		   getnum(fp, 10, (long *)&ept->ainfo.minor, BADMINOR)) {
#endif
			errstr = "unable to read major/minor device numbers";
			goto error;
		}
	}

	if(strchr("cbdxpfve", ept->ftype)) {
		/* links and information files don't 
		 * have attributes associated with them */
		if(getnum(fp, 8, (long *)&ept->ainfo.mode, BADMODE))
			goto end;

		/* mode, owner, group should be here */
		if(getstr(fp, NULL, ATRSIZ, ept->ainfo.owner) ||
		   getstr(fp, NULL, ATRSIZ, ept->ainfo.group)) {
			errstr = "unable to read mode/owner/group";
			goto error;
		}
	}
			
	if(strchr("ifve", ept->ftype)) {
		/* look for content description */
		if(!getnum(fp, 10, (long *)&ept->cinfo.size, BADCONT) &&
		(getnum(fp, 10, (long *)&ept->cinfo.cksum, BADCONT) ||
		getnum(fp, 10, (long *)&ept->cinfo.modtime, BADCONT))) {
			errstr = "unable to read content info";
			goto error;
		}
	}

	if(ept->ftype == 'i')
		goto end;

end:
	if(getend(fp) && ept->pinfo) {
		errstr = "extra token on input line";
		return(-1);
	}

done:
	return(1);
}

static int
getnum(fp, base, d, bad)
FILE *fp;
int base;
long *d, bad;
{
	int c;

	/* leading white space ignored */
	c = eatwhite(fp);
	if(c == '?') {
		*d = bad;
		return(0);
	}

	if((c == EOF) || (c == '\n') || !isdigit(c)) {
		(void) ungetc(c, fp);
		return(1);
	}

	*d = 0;
	while(isdigit(c)) {
		*d = (*d * base) + (c & 017);
		c = getc(fp);
	}
	(void) ungetc(c, fp);
	return(0);
}

static int
getstr(fp, sep, n, str)
FILE *fp;
int n;
char *sep, *str;
{
	int c;
	/* leading white space ignored */
	c = eatwhite(fp);
	if((c == EOF) || (c == '\n')) {
		(void) ungetc(c, fp);
		return(1); /* nothing there */
	}

	/* fill up string until space, tab, or separator */
	while(!strchr(" \t", c) && (!sep || !strchr(sep, c))) {
		if(n-- < 1) {
			*str = '\0';
			return(-1); /* too long */
		}
		*str++ = (char) c;
		c = getc(fp);
		if((c == EOF) || (c == '\n'))
			break; /* no more on this line */
	}
	*str = '\0';
	(void) ungetc(c, fp);
	return(0);
}

static int
getend(fp)
FILE *fp;
{
	int c;
	int n;

	n = 0;
	do {
		if((c = getc(fp)) == EOF)
			return(n);
		if(!isspace(c))
			n++;
	} while(c != '\n');
	return(n);
}
	
static int
eatwhite(fp)
FILE *fp;
{
	int c;

	/* this test works around a side effect of getc() */
	if(feof(fp))
		return(EOF);
	do
		c = getc(fp);
	while((c == ' ') || (c == '\t'));
	return(c);
}





/*
 *********************************************************
 * THIS ROUTINE TAKEN FROM LIB/LIBC/PORT/GEN/CFTIME.C    *
 *********************************************************
 */

#ifdef SUNOS41
/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*LINTLIBRARY*/
/*
 * This routine converts time as follows.  The epoch is 0000  Jan  1
 * 1970  GMT.   The  argument  time  is  in seconds since then.  The
 * localtime(t) entry returns a pointer to an array containing:
 *
 *		  seconds (0-59)
 *		  minutes (0-59)
 *		  hours (0-23)
 *		  day of month (1-31)
 *		  month (0-11)
 *		  year
 *		  weekday (0-6, Sun is 0)
 *		  day of the year
 *		  daylight savings flag
 *
 * The routine corrects for daylight saving time and  will  work  in
 * any  time  zone provided "timezone" is adjusted to the difference
 * between Greenwich and local standard time (measured in seconds).
 *
 *	 ascftime(buf, format, t)	-> where t is produced by localtime
 *				           and returns a ptr to a character
 *				           string that has the ascii time in
 *				           the format specified by the format
 *				           argument (see date(1) for format
 *				           syntax).
 *
 *	 cftime(buf, format, t) 	-> just calls ascftime.
 *
 *
 *
 */

#ifdef __STDC__
	#pragma weak ascftime = _ascftime
	#pragma weak cftime = _cftime
#endif
#ifndef SUNOS41
#include	"synonyms.h"
#else
#define const
#endif
#include	<stddef.h>
#include	<time.h>
#include	<limits.h>
#include	<stdlib.h>

int
cftime(buf, format, t)
char	*buf;
char	*format;
const time_t	*t;
{
	return(ascftime(buf, format, localtime(t)));
}

int
ascftime(buf, format, tm)
char	*buf;
const char	*format;
const struct tm *tm;
{
	/* Set format string, if not already set */
	if (format == NULL || *format == '\0') 
		if (((format = getenv("CFTIME")) == 0) || *format == 0)
			format =  "%C";

	return(strftime(buf, LONG_MAX, format, tm));
}
#endif
