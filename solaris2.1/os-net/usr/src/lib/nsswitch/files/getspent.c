/*
 *	getspent.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)getspent.c	1.4	92/07/14 SMI"

/*
 * External bindings. These bindings are only available to dynamically
 * linked applications (the normal way). To set these for statically
 * linked applications results in too many instances of the well defined
 * name.
 */
#ifdef	PIC
#pragma weak _getspnam = files_getspnam
#pragma weak _getspent = files_getspent
#pragma weak _setspent = files_setspent
#pragma weak _endspent = files_endspent
#endif

/*
 * All internal bindings must be to within this file.
 */
#define _getspnam files_getspnam
#define _getspent files_getspent
#define _setspent files_setspent
#define _endspent files_endspent

#include <sys/param.h>
#include <stdio.h>
#include <shadow.h>
#include <string.h>
#include <sys/types.h>
#include <sys/syslog.h>
#include <errno.h>
#include <stdlib.h>
#include <nsswitch.h>

static FILE *spf = NULL ;
static char line[BUFSIZ+1] ;
static struct spwd spwd ;

struct spwd *_getspent(), *_getspnam(), *files_fgetspent();

void
_setspent(errp)
	int *errp;
{
	if(spf == NULL) {
		spf = fopen(SHADOW, "r") ;
	}
	else
		rewind(spf) ;
	if (spf == NULL)
		*errp = __NSW_UNAVAIL;
}

void
_endspent(errp)
	int *errp;
{
	if(spf != NULL) {
		(void) fclose(spf) ;
		spf = NULL ;
	}
}

static char *
spskip(p)
register char *p ;
{
	while(*p && *p != ':' && *p != '\n')
		++p ;
	if(*p == '\n')
		*p = '\0' ;
	else if(*p)
		*p++ = '\0' ;
	return(p) ;
}

/* 	The getspent function will return a NULL for an end of 
	file indication or a bad entry
*/
struct spwd *
_getspent(errp)
	int *errp;
{
	struct spwd *sp;

	if(spf == NULL) {
		if((spf = fopen(SHADOW, "r")) == NULL){
			*errp = __NSW_UNAVAIL;
			return (NULL) ;
		}
	}
	sp = files_fgetspent(spf);
	if (sp == NULL)
		*errp = __NSW_NOTFOUND;
	return(sp);
}

struct spwd *
files_fgetspent(f)
FILE *f ;
{
	register char *p ;
	char *end ;
	long	x, strtol() ;

	p = fgets(line, BUFSIZ, f) ;
	if(p == NULL) {
		return (NULL) ;
	}
	spwd.sp_namp = p ;
	p = spskip(p) ;
	spwd.sp_pwdp = p ;
	p = spskip(p) ;

	x = strtol(p, &end, 10) ;
	if (end != memchr(p, ':', strlen(p))) {
		/* check for numeric value */
		return (NULL) ;
	}	
	if (end == p)	
		spwd.sp_lstchg = -1;
	else		
		spwd.sp_lstchg = x ;
	p = spskip(p) ;
	x = strtol(p, &end, 10) ;	
	if (end != memchr(p, ':', strlen(p))){
		/* check for numeric value */
		return (NULL) ;
	} 
	if (end == p)	
		spwd.sp_min = -1;
	else		
		spwd.sp_min = x ;
	p = spskip(p) ;
	x = strtol(p, &end, 10) ;	
	if ((end != memchr(p, ':', strlen(p))) &&
	    (end != memchr(p, '\n', strlen(p)))) {
		/* check for numeric value */
		return (NULL) ;
	}	
	if (end == p)	
		spwd.sp_max = -1;
	else		
		spwd.sp_max = x ;
	/* check for old shadow format file */
	if (end == memchr(p, '\n', strlen(p))) {
		spwd.sp_warn = -1;
		spwd.sp_inact = -1;
		spwd.sp_expire = -1;
		return(&spwd) ;
	}

	p = spskip(p) ;
	x = strtol(p, &end, 10) ;	
	if ((end != memchr(p, ':', strlen(p)))) {
		/* check for numeric value */
		return (NULL) ;
	}	
	if (end == p)	
		spwd.sp_warn = -1;
	else		
		spwd.sp_warn = x ;
	p = spskip(p) ;
	x = strtol(p, &end, 10) ;	
	if ((end != memchr(p, ':', strlen(p)))) {
		/* check for numeric value */
		return (NULL) ;
	}	
	if (end == p)	
		spwd.sp_inact = -1;
	else		
		spwd.sp_inact = x ;
	p = spskip(p) ;
	x = strtol(p, &end, 10) ;	
	if ((end != memchr(p, ':', strlen(p)))) { 
		/* check for numeric value */
		return (NULL) ;
	}	
	if (end == p)	
		spwd.sp_expire = -1;
	else		
		spwd.sp_expire = x ;
	p = spskip(p) ;
	x = strtol(p, &end, 10) ;	
	if ((end != memchr(p, ':', strlen(p))) &&
	   (end != memchr(p, '\n', strlen(p))) ) {
		/* check for numeric value */
		return (NULL) ;
	}	
	if (end == p)	
		spwd.sp_flag = 0 ;
	else		
		spwd.sp_flag = x ;

	return(&spwd) ;
}

struct spwd *
_getspnam(errp, name)
int *errp;
#ifdef __STDC__
const char	*name ;
#else
char	*name ;
#endif
{
	register struct spwd *p ;

	_setspent(errp) ;
	while ((p = _getspent(errp)) != NULL && strcmp(name, p->sp_namp))
		;
	_endspent(errp) ;
	return (p) ;
}
