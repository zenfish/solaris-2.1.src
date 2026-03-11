/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*	Copyright (c) 1991 Sun Microsystems, Inc.	*/

#ident	"@(#)getpwnam.c	1.15	92/07/14 SMI"        /* SVr4.0 1.19  */

/*LINTLIBRARY*/
#ifdef __STDC__
	#pragma weak getpwnam = _getpwnam
	#pragma weak getpwuid = _getpwuid
	#pragma weak endpwent = _endpwent
	#pragma weak fgetpwent = _fgetpwent
	#pragma weak getpwent = _getpwent
	#pragma weak setpwent = _setpwent
#endif
#include "synonyms.h"
#include "shlib.h"
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/param.h>
#include <pwd.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#include <sys/file.h>
#include <dlfcn.h>
#include <limits.h>
#include <nsswitch.h>
#include <syslog.h>

typedef struct translator {
	struct passwd *(*pwnam)();
	struct passwd *(*pwuid)();
	struct passwd *(*pwgetent)();
	void *(*pwsetent)();
	void *(*pwendent)();
	char	module_name[_POSIX_PATH_MAX];
	void	*module_handle;
	struct translator	*next;
} translator_t;

static struct namuid {
	int	u_type;
	union {
		char *nam;
		uid_t uid;
	} u;
};

static struct passwd save_passwd;

#define INT 1
#define STRING 2

/* default policy is the same as in SunOS 4.1 except the + crock */
#define DEF_ACTION {1, 0, 0, 0}
static struct __nsw_lookup lkp2 = { "nis", DEF_ACTION, NULL, NULL};
static struct __nsw_lookup lkp1 = { "files", DEF_ACTION, NULL, &lkp2};
static struct __nsw_switchconfig passwd_default = { 0, "passwd", 2, &lkp1 };

static translator_t *xlate_list = NULL;
static struct __nsw_switchconfig *conf = NULL;
static int set_flag = 0;
static char *line = 0;

/* the following two are directly set/used only by the *ent() routines */
static struct __nsw_lookup *cur_ns = NULL;
static translator_t *cur_xlate;

static char *pwskip();
static struct passwd *getpwnamuid();
static struct passwd *callit();
static translator_t *load_xlate();

/*
 * This routine now acts as the user interface that goes through
 * the modules which implement the back-ends for each naming system in
 * the order specified by the configuration, until the name is
 * resolved, a hard error encountered or it runs out of all modules.
 */

struct passwd *
getpwuid(uid)
register uid_t uid;
{
	register struct namuid namuid;

	namuid.u_type = INT;
	namuid.u.uid = uid;
	return(getpwnamuid(namuid));
}

struct passwd *
getpwnam(name)
#ifdef __STDC__
	const char *name;
#else
	char *name;
#endif
{
	register struct namuid namuid;

	namuid.u_type = STRING;
	namuid.u.nam = (char *)name;
	return(getpwnamuid(namuid));
}

static struct passwd *
getpwnamuid(namuid)
register struct namuid namuid;
{
	struct	translator   *xlate; /* pointer to translator list */
	char	*cur_module;
	struct	__nsw_lookup *lkp;
	struct	passwd *passwd = NULL;
	enum	__nsw_parse_err pserr;
	int	nserr;

	setpwent();
	for (lkp = conf->lookups; lkp; lkp = lkp->next) {
		cur_module = lkp->service_name;
		nserr = __NSW_SUCCESS;
		xlate = load_xlate(&nserr, cur_module);
		if (!xlate && __NSW_ACTION(lkp, nserr) == __NSW_RETURN)
			break;
		if (!xlate)
			continue;
		nserr = __NSW_SUCCESS;
		passwd = callit(xlate, namuid, &nserr);
		if (__NSW_ACTION(lkp, nserr) == __NSW_RETURN)
			break;
	}
cleanup:
	/* __nsw_freeconfig(conf); free mem */
	endpwent();
	return(passwd); 
}

void
setpwent()
{
	enum __nsw_parse_err pserr;
	int	nserr = __NSW_SUCCESS;
	translator_t *xlate;

	if (!conf &&
		(conf = __nsw_getconfig(__NSW_PASSWD_DB, &pserr)) == NULL)
		conf = &passwd_default;	
	/*
	 * if getpwent was the previous call and it was in the
	 * naming service other than the "first" one, "endpwent" it
	 * and reset the current naming service to the first one.
	 */
	if (cur_ns && (cur_ns != conf->lookups)) {
		xlate = load_xlate(&nserr, cur_ns->service_name);
		if (xlate && xlate->pwendent)
			(*(xlate->pwendent))(&nserr);
	}
	/*
	 * set the first naming service as the current one, and
	 * load its op vector.
	 */
	cur_ns = conf->lookups;
	if (cur_ns) {
		cur_xlate = load_xlate(&nserr, cur_ns->service_name);
		if (cur_xlate && cur_xlate->pwsetent)
			(*(cur_xlate->pwsetent))(&nserr);
	} else
		cur_xlate = NULL;
	set_flag = 1;
}

struct passwd *
getpwent()
{
	struct passwd *pw = NULL;
	translator_t *xlate;
	int nserr;
	enum __nsw_parse_err  pserr;

	if (!set_flag)
		setpwent();	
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
		|| (!cur_xlate->pwgetent
			&& __NSW_ACTION(cur_ns, __NSW_UNAVAIL) == __NSW_CONTINUE)) {
		cur_ns = cur_ns->next;
		nserr = __NSW_SUCCESS;
		cur_xlate = load_xlate(&nserr, cur_ns->service_name);
		goto repeat;
	}
	nserr = __NSW_SUCCESS;
	if (cur_xlate->pwgetent)
		pw = (*(cur_xlate->pwgetent))(&nserr);
	else
		nserr = __NSW_UNAVAIL;
	if (__NSW_ACTION(cur_ns, nserr) == __NSW_RETURN)
		return(pw);
	/*
	 * The getent failed and the action points to the next naming service,
	 * or the policy setter is a weirdo and asked to continue on
	 * success. Again go to the next naming service.
	 */
	if (cur_xlate->pwendent)
		(*(cur_xlate->pwendent))(&nserr);
	if (cur_ns->next == NULL)
		return(NULL);
	cur_ns = cur_ns->next;
	cur_xlate = load_xlate(&nserr, cur_ns->service_name);
	if (cur_xlate && cur_xlate->pwsetent)
		(*(cur_xlate->pwsetent))(&nserr);
	goto repeat;
}

void
endpwent()
{
	int nserr;

	if (cur_xlate && cur_xlate->pwendent)
		(*(cur_xlate->pwendent))(&nserr);
	cur_ns = NULL;
	cur_xlate = NULL;
	set_flag = 0;
}

struct passwd *
fgetpwent(f)
FILE *f;
{
	register struct passwd *passwd;
	register char *p;
	register int ypentry = 0;
	char *end;
	long	x;

	passwd = &save_passwd;

	if (!line && ((line  = malloc(BUFSIZ)) == NULL)) {
		errno = ENOMEM;
		return(NULL);
	}

	p = fgets(line, BUFSIZ, f);
	if(p == NULL)
		return(NULL);
	/*
 	 * Set "ypentry" if this entry references the NIS;
	 * if so, null UIDs and GIDs are allowed (because they will be
	 * filled in from the matching NIS entry).
	 */
	ypentry = (*p == '+');

	passwd->pw_name = p;
	p = pwskip(p);
	passwd->pw_passwd = p;
	p = pwskip(p);
	if ((p == NULL || *p == ':') && !ypentry) {
		/* check for non-null uid */
		errno = EINVAL;
		return (NULL);
	}
	x = strtol(p, &end, 10);	
	if (end != memchr(p, ':', strlen(p)) && !ypentry) {
		/* check for numeric value */
		errno = EINVAL;
		return (NULL);
	}
	p = pwskip(p);
	passwd->pw_uid = x;
	if ((p == NULL || *p == ':') && !ypentry) {
		/* check for non-null uid */
		errno = EINVAL;
		return (NULL);
	}
	x = strtol(p, &end, 10);	
	if (end != memchr(p, ':', strlen(p)) && !ypentry) {
		/* check for numeric value */
		errno = EINVAL;
		return (NULL);
	}
	p = pwskip(p);
	passwd->pw_gid = (x < 0 || x > MAXUID)? (UID_NOBODY): x;
	passwd->pw_comment = p;
	passwd->pw_gecos = p;
	p = pwskip(p);
	passwd->pw_dir = p;
	p = pwskip(p);
	passwd->pw_shell = p;
	(void) pwskip(p);

	p = passwd->pw_passwd;
	while(*p && *p != ',')
		p++;
	if(*p)
		*p++ = '\0';
	passwd->pw_age = p;
	return(passwd);
}

static char *
pwskip(p)
register char *p;
{
	while(*p && *p != ':' && *p != '\n')
		++p;
	if(*p == '\n')
		*p = '\0';
	else if(*p)
		*p++ = '\0';
	return(p);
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
	xlate->pwnam = (struct passwd *(*)())dlsym(mod_handle, "_getpwnam");
	xlate->pwuid = (struct passwd *(*)())dlsym(mod_handle, "_getpwuid");
	xlate->pwgetent = (struct passwd *(*)())dlsym(mod_handle, "_getpwent");
	xlate->pwsetent = (void *(*)())dlsym(mod_handle, "_setpwent");
	xlate->pwendent = (void *(*)())dlsym(mod_handle, "_endpwent");
	*nserr = __NSW_SUCCESS;
	return(xlate);
}

/*
 * Do the actual work of calling the appropriate routine by
 * switching on namuid, return the passwd if successful;
 * otherwise NULL and error.
 */

static struct passwd *
callit(xlate, namuid, errp)
translator_t *xlate;
struct namuid namuid;
int *errp;
{
	struct passwd *pw = NULL;
#ifdef DEBUG
	char *dl;
#endif

	*errp = __NSW_SUCCESS;
	switch (namuid.u_type) {
	case INT:
#ifdef DEBUG
		syslog(LOG_DEBUG, "getpwuid: in %s for %d\t", xlate->module_name, namuid.u.uid);
#endif
		if (!(xlate->pwuid))
			*errp = __NSW_UNAVAIL;
		else
			pw = (*(xlate->pwuid))(errp, namuid.u.uid);
#ifdef DEBUG
		if (pw)
			syslog(LOG_DEBUG, "succeeds with %s\n", pw->pw_name);
		else
			syslog(LOG_DEBUG, "fails !\n");
#endif
		break;
	case STRING:
#ifdef DEBUG
		syslog(LOG_DEBUG, "getpwnam: in %s for %s\t", xlate->module_name, namuid.u.nam);
#endif
		if (!(xlate->pwnam))
			*errp = __NSW_UNAVAIL;
		else
			pw = (*(xlate->pwnam))(errp, namuid.u.nam);
#ifdef DEBUG
		if (pw)
			syslog(LOG_DEBUG, "succeeds with %d\n", pw->pw_uid);
		else
			syslog(LOG_DEBUG, "fails !\n");
#endif
		break;
	default:
		break;
	}
#ifdef DEBUG
	dl = dlerror();
	if (dl)
		syslog(LOG_ALERT, "getpwnam: backend %s\n", dl);
#endif
	return(pw);
}
