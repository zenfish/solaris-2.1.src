/*	Copyright (c) 1992 Sun Microsystems, Inc.	*/

/*
 * getnetgrent.c
 *
 *	- name-service switch frontend routines for the netgroup API.
 *
 * Policy decision:
 *	If netgroup A refers to netgroup B, both must occur in the same
 *	source (any other choice gives very confusing semantics).  This
 *	assumption is deeply embedded in the code below and in the backends.
 *
 * innetgr() is implemented on top of something called __multi_innetgr(),
 * which replaces each (char *) argument of innetgr() with a counted vector
 * of (char *).  The semantics are the same as an OR of the results of
 * innetgr() operations on each possible 4-tuple picked from the arguments,
 * but it's possible to implement some cases more efficiently.  This is
 * important for mountd, which used to read YP netgroup.byhost directly in
 * order to determine efficiently whether a given host belonged to any one
 * of a long list of netgroups.  Wildcarded arguments are indicated by a
 * count of zero.
 */

/*LINTLIBRARY*/
#if	0
/*
 * ==== The pre-switch versions of innetgr.c and getnetgrent.c didn't have
 *   this, and the functions aren't mentioned in libc/inc/synonyms.h;
 *   what's the deal?
 */
#ifdef	__STDC__
	#pragma weak innetgr = _innetgr
	#pragma weak setnetgrent = _setnetgrent
	#pragma weak getnetgrent = _getnetgrent
	#pragma weak endnetgrent = _endnetgrent
#endif	__STDC__
#endif	0

#include "synonyms.h"
#include "shlib.h"
#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>
#include <limits.h>
#include <nsswitch.h>
#include <syslog.h>
#include "innetgr_args.h"

#ifdef	__STDC__
#define	Const	const
#else
#define	Const
#endif

typedef struct translator {
	int	(*multi_innetgr)();
	void	(*setnetgrent)();
	int	(*getnetgrent)();
	void	(*endnetgrent)();
	char	module_name[_POSIX_PATH_MAX];
		/* ^^^ silly;  should strdup to (char *) instead of array */
	void	*module_handle;
	struct translator	*next;
} translator_t;

/* default policy is the same as in SunOS 4.1:  just YP */
#define DEF_ACTION {1, 0, 0, 0}
static struct __nsw_lookup lkp1 = { "nis", DEF_ACTION, NULL, NULL};
static struct __nsw_switchconfig netgr_default = { 0, "netgroup", 1, &lkp1 };

static translator_t *xlate_list = NULL;
static struct __nsw_switchconfig *conf = NULL;

/*
 * The netgroup routines aren't quite like the majority of the switch clients.
 *   innetgr() more-or-less fits the getXXXbyYYY mould, but for the others:
 *	- setnetgrent("netgroup") is really a getXXXbyYYY routine, i.e. it
 *	  searches the sources until it finds an entry with the given name.
 *	  Rather than returning the (potentially large) entry, it simply
 *	  initializes a cursor, and then...
 *      - getnetgrent(...) is repeatedly invoked by the user to extract the
 *	  contents of the entry found by setnetgrent().
 *	- endnetgrent() is almost like a real endXXXent routine.
 * If we were certain that all the backends could provide netgroup information
 * in a common form, we could make the setnetgrent() backend return the entire
 * entry to the frontend, then implement getnetgrent() and endnetgrent()
 * strictly in the frontend (aka here).  But we're not certain, so we won't.
 *
 * NOTE:
 *	In the SunOS 4.x (YP) version of this code, innetgr() did not
 *	affect the state of {set,get,end}netgrent().  Somewhere out
 *	there probably lurks a program that depends on this behaviour,
 *	so this version (both frontend and backends) had better
 *	behave the same way.
 */

static translator_t *cur_xlate;		/* State for {set,get,end}netgrent */

static translator_t *load_xlate();

__multi_innetgr(ngroup,	pgroup,
		nhost,	phost,
		nuser,	puser,
		ndomain,pdomain)
	__innetgr_argc		ngroup, nhost, nuser, ndomain;
	__innetgr_argv		pgroup, phost, puser, pdomain;
{
	enum __nsw_parse_err	pserr;
	struct __nsw_lookup	*lkp;
	struct translator	*xlate; /* pointer to translator list */
	int			nserr;
	int			result = 0;
	__innetgr_args		ia;

	if (ngroup == 0) {
		return (0);	/* One thing fewer to worry backends */
	}

	ia.groups.argc	= ngroup;
	ia.groups.argv	= pgroup;
	ia.hosts.argc	= nhost;
	ia.hosts.argv	= phost;
	ia.users.argc	= nuser;
	ia.users.argv	= puser;
	ia.domains.argc	= ndomain;
	ia.domains.argv	= pdomain;
	ia.safety	= __INNETGR_SAFETY;

	/* Do NOT do endnetgrent();  see comments above */
	if (!conf &&
		(conf = __nsw_getconfig(__NSW_NETGROUP_DB, &pserr)) == NULL)
		conf = &netgr_default;	

	for (lkp = conf->lookups; lkp; lkp = lkp->next) {
		nserr = __NSW_SUCCESS;
		xlate = load_xlate(&nserr, lkp->service_name);
		if (!xlate && __NSW_ACTION(lkp, nserr) == __NSW_RETURN)
			break;
		if (!xlate)
			continue;
		if (xlate->multi_innetgr == 0) {
			nserr = __NSW_UNAVAIL;
		} else {
			nserr = __NSW_SUCCESS;
			result = (*(xlate->multi_innetgr))(&nserr, &ia);
		}
		if (__NSW_ACTION(lkp, nserr) == __NSW_RETURN)
			break;
	}
	/* __nsw_freeconfig(conf); free mem */
	return (result); 
}

innetgr(group, host, user, domain)
	Const char *group, *host, *user, *domain;
{
#define	IA(charp)	((charp) != 0), (&(charp))

	return (__multi_innetgr(IA(group), IA(host), IA(user), IA(domain)));
}
		
void
endnetgrent()
{
	if (cur_xlate == 0) {
		return;
	}
	if (cur_xlate->endnetgrent != 0) {
		int	dummy;
		(*cur_xlate->endnetgrent)(&dummy);
	}
	cur_xlate = 0;
}

void
setnetgrent(netgr_nam)
	Const char	*netgr_nam;
{
	enum __nsw_parse_err	pserr;
	struct __nsw_lookup	*lkp;
	struct translator	*xlate; /* pointer to translator list */
	int			nserr = __NSW_NOTFOUND;

	if (conf == 0) {
		conf = __nsw_getconfig(__NSW_NETGROUP_DB, &pserr);
		if (conf == 0) {
			conf = &netgr_default;
		}
	} else {
		/* Clean up after previous setnetgrent/getnetgrent ops */
		endnetgrent();
	}

	for (lkp = conf->lookups; lkp; lkp = lkp->next) {
		nserr = __NSW_SUCCESS;
		xlate = load_xlate(&nserr, lkp->service_name);
		if (!xlate && __NSW_ACTION(lkp, nserr) == __NSW_RETURN)
			break;
		if (!xlate)
			continue;
		if (xlate->setnetgrent == 0) {
			nserr = __NSW_UNAVAIL;
		} else {
			nserr = __NSW_SUCCESS;
			(*(xlate->setnetgrent)) (&nserr, netgr_nam);
		}
		if (__NSW_ACTION(lkp, nserr) == __NSW_RETURN)
			break;
	}
	/* Set cur_xlate for getnetgrent() and endnetgrent() */
	if (nserr == __NSW_SUCCESS) {
		cur_xlate = xlate;
	} else {
		/* Unnecessary but gives peace of mind */
		cur_xlate = 0;
	}
}

int
getnetgrent(machinep, namep, domainp)
	char **machinep, **namep, **domainp;
{
	int	dummy;

	if (cur_xlate == 0) {
		return (0);
	} else {
		return ((*cur_xlate->getnetgrent)
			(&dummy, machinep, namep, domainp));
		/* Do NOT advance to the next source at end of enumeration */
	}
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
	xlate->multi_innetgr  = (int (*)())dlsym(mod_handle, "_multi_innetgr");
	xlate->setnetgrent	= (void(*)())dlsym(mod_handle, "_setnetgrent");
	xlate->getnetgrent	= (int (*)())dlsym(mod_handle, "_getnetgrent");
	xlate->endnetgrent	= (void(*)())dlsym(mod_handle, "_endnetgrent");
	*nserr = __NSW_SUCCESS;
	return(xlate);
}
