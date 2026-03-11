/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/* Copyright (c) 1991 Sun Microsystems, Inc. */

#ident	"@(#)getspent.c	1.13	92/07/14 SMI"	/* SVr4.0 1.4	*/

/*LINTLIBRARY*/
#ifdef __STDC__
	#pragma weak setspent = _setspent
	#pragma weak endspent = _endspent
	#pragma weak getspent = _getspent
	#pragma weak fgetspent = _fgetspent
	#pragma weak getspnam = _getspnam
	#pragma weak putspent = _putspent
#endif
#include "synonyms.h"
#include "_libc_gettext.h"
#include <sys/param.h>
#include <stdio.h>
#include <shadow.h>
#include <string.h>
#include <sys/types.h>
#include <errno.h>
#include <sys/syslog.h>
#include <stdlib.h>

#include <sys/file.h>
#include <dlfcn.h>
#include <limits.h>
#include <nsswitch.h>
#include <syslog.h>

typedef struct translator {
	struct spwd *(*spnam)();
	struct spwd *(*spgetent)();
	void *(*spsetent)();
	void *(*spendent)();
	char	module_name[_POSIX_PATH_MAX];
	void	*module_handle;
	struct translator *next;
} translator_t;

/* default policy is the same as in SunOS 4.1 except the + crock */
#define DEF_ACTION {1, 0, 0, 0}
static struct __nsw_lookup lkp2 = { "nis", DEF_ACTION, NULL, NULL};
static struct __nsw_lookup lkp1 = { "files", DEF_ACTION, NULL, &lkp2};
static struct __nsw_switchconfig spwd_default = { 0, "spwd", 2, &lkp1 };

static translator_t *xlate_list = NULL;
static struct __nsw_switchconfig *conf = NULL;
static int set_flag = 0;

/* the following two are directly set/used only by the *ent() routines */
static struct __nsw_lookup *cur_ns = NULL;
static translator_t *cur_xlate;

static char *spskip();
static struct spwd *callit();
static translator_t *load_xlate();

static FILE *spf = NULL ;
static char *line = 0;
static struct spwd spwd ;

struct spwd *
fgetspent(f)
FILE *f ;
{
	register char *p ;
	char *end ;
	long	x, strtol() ;

	if (!line && ((line  = malloc(BUFSIZ+1)) == NULL)) {
		errno = ENOMEM;
		return(NULL);
	}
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
		errno = EINVAL;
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
		errno = EINVAL;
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
		errno = EINVAL;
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
		errno = EINVAL;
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
		errno = EINVAL;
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
		errno = EINVAL;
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
		errno = EINVAL;
		return (NULL) ;
	}	
	if (end == p)	
		spwd.sp_flag = 0 ;
	else		
		spwd.sp_flag = x ;

	return(&spwd) ;
}

void
setspent()
{
	enum __nsw_parse_err pserr;
	int	nserr = __NSW_SUCCESS;
	translator_t *xlate;

	if (!conf &&
		(conf = __nsw_getconfig(__NSW_PASSWD_DB, &pserr)) == NULL)
		conf = &spwd_default;	
	/*
	 * if getspent was the previous call and it was in the
	 * naming service other than the "first" one, "endspent" it
	 * and reset the current naming service to the first one.
	 */
	if (cur_ns && (cur_ns != conf->lookups)) {
		xlate = load_xlate(&nserr, cur_ns->service_name);
		if (xlate && xlate->spendent)
			(*(xlate->spendent))(&nserr);
	}
	/*
	 * set the first naming service as the current one, and
	 * load its op vector.
	 */
	cur_ns = conf->lookups;
	if (cur_ns) {
		cur_xlate = load_xlate(&nserr, cur_ns->service_name);
		if (cur_xlate && cur_xlate->spsetent)
			(*(cur_xlate->spsetent))(&nserr);
	} else
		cur_xlate = NULL;
	set_flag = 1;
}

struct spwd *
getspent()
{
	struct spwd *sp = NULL;
	translator_t *xlate;
	int nserr;
	enum __nsw_parse_err  pserr;

	if (!set_flag)
		setspent();	
repeat:
	nserr = __NSW_SUCCESS;
	if (!cur_xlate && cur_ns)
		cur_xlate = load_xlate(&nserr, cur_ns->service_name);
	/*
	 * success status returned by load_xlate is not the same as the
	 * success specified by the switch, hence take action only on
	 * non-success error codes from load_xlate.
	 */
	if (!cur_xlate
		&& ((__NSW_ACTION(cur_ns, nserr) == __NSW_RETURN)
			|| (cur_ns->next == NULL)))
		return(NULL);
	if (!cur_xlate
		|| (!cur_xlate->spgetent
			&& __NSW_ACTION(cur_ns, __NSW_UNAVAIL) == __NSW_CONTINUE)) {
		cur_ns = cur_ns->next;
		nserr = __NSW_SUCCESS;
		cur_xlate = load_xlate(&nserr, cur_ns->service_name);
		goto repeat;
	}
	nserr = __NSW_SUCCESS;
	if (cur_xlate->spgetent)
		sp = (*(cur_xlate->spgetent))(&nserr);
	else
		nserr = __NSW_UNAVAIL;
	if (__NSW_ACTION(cur_ns, nserr) == __NSW_RETURN)
		return(sp);
	/*
	 * The getent failed and the action points to the next naming service,
	 * or the policy setter is a weirdo and asked to continue on
	 * success. Again go to the next naming service.
	 */
	if (cur_xlate->spendent)
		(*(cur_xlate->spendent))(&nserr);
	if (cur_ns->next == NULL)
		return(NULL);
	cur_ns = cur_ns->next;
	cur_xlate = load_xlate(&nserr, cur_ns->service_name);
	if (cur_xlate && cur_xlate->spsetent)
		(*(cur_xlate->spsetent))(&nserr);
	goto repeat;
}

void
endspent()
{
	int nserr;

	if (cur_xlate && cur_xlate->spendent)
		(*(cur_xlate->spendent))(&nserr);
	cur_ns = NULL;
	cur_xlate = NULL;
	set_flag = 0;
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

int
putspent(p, f)
#ifdef __STDC__
register const struct spwd *p ;
#else
register struct spwd *p ;
#endif
register FILE *f ;
{
	(void) fprintf ( f, "%s:%s:", p->sp_namp, p->sp_pwdp ) ;
	if ( p->sp_lstchg >= 0 )
	   (void) fprintf ( f, "%d:", p->sp_lstchg ) ;
	else
	   (void) fprintf ( f, ":" ) ;
	if ( p->sp_min >= 0 )
	   (void) fprintf ( f, "%d:", p->sp_min ) ;
	else
	   (void) fprintf ( f, ":" ) ;
	if ( p->sp_max >= 0 )
	   (void) fprintf ( f, "%d:", p->sp_max ) ;
	else
	   (void) fprintf ( f, ":" ) ;
	if ( p->sp_warn > 0 )
	   (void) fprintf ( f, "%d:", p->sp_warn ) ;
	else
	   (void) fprintf ( f, ":" ) ;
	if ( p->sp_inact > 0 )
	   (void) fprintf ( f, "%d:", p->sp_inact ) ;
	else
	   (void) fprintf ( f, ":" ) ;
	if ( p->sp_expire > 0 )
	   (void) fprintf ( f, "%d:", p->sp_expire ) ;
	else
	   (void) fprintf ( f, ":" ) ;
	if ( p->sp_flag != 0 )
	   (void) fprintf ( f, "%d\n", p->sp_flag ) ;
	else
	   (void) fprintf ( f, "\n" ) ;

	fflush(f);
	return(ferror(f)) ;
}

/*
 * This routine now acts as the user interface that goes through
 * the modules which implement the back-ends for each naming system in
 * the order specified by the configuration, until the name is
 * resolved, a hard error encountered or it runs out of all modules.
 */

struct spwd *
getspnam(name)
#ifdef __STDC__
register const char *name;
#else
register char *name;
#endif
{
	struct	translator   *xlate; /* pointer to translator list */
	char	*cur_module;
	struct	__nsw_lookup *lkp;
	struct	spwd *spwd = NULL;
	enum	__nsw_parse_err pserr;
	int	nserr;

	setspent();
	for (lkp = conf->lookups; lkp; lkp = lkp->next) {
		cur_module = lkp->service_name;
		nserr = __NSW_SUCCESS;
		xlate = load_xlate(&nserr, cur_module);
		if (!xlate && __NSW_ACTION(lkp, nserr) == __NSW_RETURN)
			break;
		if (!xlate)
			continue;
		nserr = __NSW_SUCCESS;
		spwd = callit(xlate, name, &nserr);
		if (__NSW_ACTION(lkp, nserr) == __NSW_RETURN)
			break;
	}
cleanup:
	/* __nsw_freeconfig(conf); free mem */
	endspent();
	return(spwd); 
}

/*
 * Do the actual work of calling backend routines. 
 * return the spwd if successful;
 * otherwise NULL and error.
 */

static struct spwd *
callit(xlate, name, errp)
translator_t *xlate;
char *name;
int *errp;
{
	struct spwd *sp = NULL;
#ifdef DEBUG
	char *dl;
#endif

	*errp = __NSW_SUCCESS;
	if (!(xlate->spnam))
		*errp = __NSW_UNAVAIL;
	else
		sp = (*(xlate->spnam))(errp, name);
#ifdef DEBUG
	dl = dlerror();
	if (dl)
		syslog(LOG_ALERT, "getspnam: backend %s\n", dl);
#endif
	return(sp);
}

static translator_t *
load_xlate(nserr, module_name)
	int *nserr;
	char *module_name;
{
	struct  translator   *xlate;
	char    full_mod_name[_POSIX_PATH_MAX];
	char    *mp = full_mod_name;
	void    *mod_handle;

	for (xlate = xlate_list; xlate; xlate = xlate->next)
		if (strcmp(module_name, xlate->module_name) == 0)
			return(xlate);
	memset(mp, 0, _POSIX_PATH_MAX);
	sprintf(mp, "%s%s%s", __NSW_LIB, module_name, ".so");
	mod_handle = dlopen(mp, RTLD_LAZY);
	if (mod_handle == NULL) {
		*nserr = __NSW_UNAVAIL;
#ifdef DEBUG
		syslog(LOG_ALERT, "%s\n", dlerror());
#endif	
		return(NULL);
	}
	xlate = (translator_t *)malloc(sizeof(translator_t));
	if (xlate == NULL) {
		*nserr = __NSW_UNAVAIL; /* XXX: really means something else ! */
		return(NULL);
	}
	xlate->next = xlate_list;
	xlate_list = xlate;
	xlate->module_handle = mod_handle;
	strcpy(xlate->module_name, module_name);
	xlate->spnam = (struct spwd *(*)())dlsym(mod_handle, "_getspnam");
	xlate->spgetent = (struct spwd *(*)())dlsym(mod_handle, "_getspent");
	xlate->spsetent = (void *(*)())dlsym(mod_handle, "_setspent");
	xlate->spendent = (void *(*)())dlsym(mod_handle, "_endspent");
	*nserr = __NSW_SUCCESS;
	return(xlate);
}
