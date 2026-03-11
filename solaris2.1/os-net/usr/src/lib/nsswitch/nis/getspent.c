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
#pragma weak _getspnam = nis_getspnam
#pragma weak _getspent = nis_getspent
#pragma weak _setspent = nis_setspent
#pragma weak _endspent = nis_endspent
#endif

/*
 * All internal bindings must be to within this file.
 */
#define _getspnam nis_getspnam
#define _getspent nis_getspent
#define _setspent nis_setspent
#define _endspent nis_endspent

#include <sys/param.h>
#include <stdio.h>
#include <shadow.h>
#include <string.h>
#include <sys/types.h>
#include <errno.h>
#include <stdlib.h>
#include <nsswitch.h>

static struct _spjunk {
	struct spwd _intershadow;
	char _interpline[BUFSIZ+1];
	char *_domain;
} *__spjunk;

#define intershadow (_sp->_intershadow)
#define interpline (_sp->_interpline)
#define domain (_sp->_domain)

static char *spskip();
struct spwd *_getspnam(), *_getspent();

static struct _spjunk *
_spjunk()
{
	register struct _spjunk *_sp = __spjunk;

	if (_sp == 0) {
		_sp = (struct _spjunk *)calloc(1, sizeof (*__spjunk));
		if (_sp == 0)
			return (0);
		__spjunk = _sp;
	}
	return (__spjunk);
}

_setspent(errp)
	int *errp;
{
	register struct _spjunk *_sp = _spjunk();

	if (_sp == 0) {
		*errp = __NSW_UNAVAIL;
		return;
	}
	if (domain == NULL)
		(void) yp_get_default_domain(&domain);
}

struct spwd *
_getspnam(errp, name)
	int *errp;
	register char *name;
{
	register struct _spjunk *_sp = _spjunk();
	char *p;
	int reason;
	char *val;
	int vallen;

	if (_sp == 0) {
		*errp = __NSW_UNAVAIL;
		return (0);
	}
	_setspent(errp);
	if (*errp == __NSW_UNAVAIL)
		return(NULL);

	/*
	 * pwdp is the only field that would
	 * later be filled from the NIS entry
	 * obtained by matchname. rest of the
	 * the fields are cooked up here.
	 */	
	intershadow.sp_lstchg = -1;
	intershadow.sp_min = -1;
	intershadow.sp_max = -1;
	intershadow.sp_warn = -1;
	intershadow.sp_inact = -1;
	intershadow.sp_expire = -1;
	intershadow.sp_flag = 0;
	
	reason = yp_match(domain, "passwd.byname", name, strlen(name)
		, &val, &vallen);
	if (reason) {
#ifdef DEBUG
fprintf(stderr, "reason yp_match failed is %d\n", reason);
#endif
		*errp = switch_err(reason);
		_endspent(errp);
		return NULL;
	} else {
		(void) strncpy(interpline, val, vallen);
		p = interpline;
		intershadow.sp_namp = p;
		p = spskip(p);
		intershadow.sp_pwdp = p;
		p = spskip(p);
		free(val);
		_endspent(errp);
		return (&intershadow);
	}
}

_endspent(errp)
	int *errp;
{
	register struct _spjunk *_sp = _spjunk();

	if (_sp == 0)
		return;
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

/*
 * XXXX
 * does not have NIS support yet.
 */
struct spwd *
_getspent(errp)
	int *errp;
{
	return(NULL);
}
