/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 * +++++++++++++++++++++++++++++++++++++++++++++++++++++++++
 * 		PROPRIETARY NOTICE (Combined)
 * 
 * This source code is unpublished proprietary information
 * constituting, or derived under license from AT&T's UNIX(r) System V.
 * In addition, portions of such source code were derived from Berkeley
 * 4.3 BSD under license from the Regents of the University of
 * California.
 * 
 * 
 * 
 * 		Copyright Notice 
 * 
 * Notice of copyright on this source code product does not indicate 
 * publication.
 * 
 * 	(c) 1986-1991  Sun Microsystems, Inc
 * 	(c) 1983,1984,1985,1986,1987,1988,1989  AT&T.
 * 	          All rights reserved.
 *  
 */


#include <sys/types.h>
#include <sys/stat.h>
#include <sys/param.h>
#include <netdb.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/file.h>
#include <dlfcn.h>
#include <limits.h>
#include <nsswitch.h>
#include <syslog.h>

static struct translator {
	struct protoent *(*prname)();
	struct protoent *(*prnumber)();
	struct protoent *(*prgetent)();
	void *(*prsetent)();
	void *(*prendent)();
	char	module_name[_POSIX_PATH_MAX];
	void	*module_handle;
	struct translator	*next;
};

#define NAME 1
#define ADDR 2

static struct namaddr {
	int u_type;
	union {
		char *nam;
		int number;
	} u;
};

/* default policy is the same as in SunOS 4.1 */
static struct __nsw_lookup lkp2 = { "files", {1, 1, 1, 1}, NULL, NULL};
static struct __nsw_lookup lkp1 = { "nis", {1, 1, 0, 0}, NULL, &lkp2};
static struct __nsw_switchconfig proto_default = { 0, "protocols", 2, &lkp1 };

static struct translator *xlate_list = NULL;
static struct __nsw_switchconfig *conf = NULL;
static int set_flag = 0;
static int stayopen;

/* the following two are directly set/used only by the *ent() routines */
static struct __nsw_lookup *cur_ns = NULL;
static struct translator *cur_xlate;

static struct protoent *getprotobynamadr();
static struct protoent *callit();
static struct translator *load_xlate();

/*
 * This routine now acts as the user interface that goes through
 * the modules which implement the back-ends for each naming system in
 * the order specified by the configuration, until the name is
 * resolved, a hard error encountered or it runs out of all modules.
 */

struct protoent *
getprotobyname(name)
	char *name;
{
	struct namaddr namaddr;

	namaddr.u_type = NAME;
	namaddr.u.nam = name;
	return(getprotobynamadr(namaddr));
}

struct protoent *
getprotobynumber(number)
	int number;
{
	struct namaddr namaddr;

	namaddr.u_type = ADDR;
	namaddr.u.number = number;
	return(getprotobynamadr(namaddr));
}

static struct protoent *
getprotobynamadr(namaddr)
	struct namaddr namaddr;
{
	struct	translator   *xlate; /* pointer to translator list */
	char	*cur_module;
	struct	__nsw_lookup *lkp;
	struct	protoent *protoent = NULL;
	enum	__nsw_parse_err pserr;
	int	nserr;

	setprotoent(0);
	for (lkp = conf->lookups; lkp; lkp = lkp->next) {
		cur_module = lkp->service_name;
		nserr = __NSW_SUCCESS;
		xlate = load_xlate(&nserr, cur_module);
		if (!xlate && __NSW_ACTION(lkp, nserr) == __NSW_RETURN)
			break;
		if (!xlate)
			continue;
		nserr = __NSW_SUCCESS;
		protoent = callit(xlate, namaddr, &nserr);
		if (__NSW_ACTION(lkp, nserr) == __NSW_RETURN)
			break;
	}
cleanup:
	/* __nsw_freeconfig(conf); free mem */
	endprotoent();
	return(protoent); 
}

setprotoent(stay)
	int stay;
{
	enum __nsw_parse_err pserr;
	int	nserr = __NSW_SUCCESS;
	struct translator *xlate;

	stayopen |= stay;
	if (!conf &&
		(conf = __nsw_getconfig(__NSW_PROTOCOLS_DB, &pserr)) == NULL)
		conf = &proto_default;	
	/*
	 * if getprotoent was the previous call and it was in the
	 * naming service other than the "first" one, "endprotoent" it
	 * and reset the current naming service to the first one.
	 */
	if (cur_ns && (cur_ns != conf->lookups)) {
		xlate = load_xlate(&nserr, cur_ns->service_name);
		if (xlate && xlate->prendent)
			(*(xlate->prendent))(&nserr);
	}
	/*
	 * set the first naming service as the current one, and
	 * load its op vector.
	 */
	cur_ns = conf->lookups;
	if (cur_ns) {
		cur_xlate = load_xlate(&nserr, cur_ns->service_name);
		if (cur_xlate && cur_xlate->prsetent)
			(*(cur_xlate->prsetent))(&nserr, stayopen);
	} else
		cur_xlate = NULL;
	set_flag = 1;
}

struct protoent *
getprotoent()
{
	struct protoent *pr = NULL;
	struct translator *xlate;
	int nserr;
	enum __nsw_parse_err  pserr;

	if (!set_flag)
		setprotoent(0);	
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
		|| (!cur_xlate->prgetent
			&& __NSW_ACTION(cur_ns, __NSW_UNAVAIL) == __NSW_CONTINUE)) {
		cur_ns = cur_ns->next;
		nserr = __NSW_SUCCESS;
		cur_xlate = load_xlate(&nserr, cur_ns->service_name);
		goto repeat;
	}
	nserr = __NSW_SUCCESS;
	if (cur_xlate->prgetent)
		pr = (*(cur_xlate->prgetent))(&nserr);
	else
		nserr = __NSW_UNAVAIL;
	if (__NSW_ACTION(cur_ns, nserr) == __NSW_RETURN)
		return(pr);
	/*
	 * The getent failed and the action points to the next naming service,
	 * or the policy setter is a weirdo and asked to continue on
	 * success. Again go to the next naming service.
	 */
	if (cur_xlate->prendent)
		(*(cur_xlate->prendent))(&nserr);
	if (cur_ns->next == NULL)
		return(NULL);
	cur_ns = cur_ns->next;
	cur_xlate = load_xlate(&nserr, cur_ns->service_name);
	if (cur_xlate && cur_xlate->prsetent)
		(*(cur_xlate->prsetent))(&nserr, stayopen);
	goto repeat;
}

endprotoent()
{
	int nserr;

	if (cur_xlate && cur_xlate->prendent)
		(*(cur_xlate->prendent))(&nserr);
	cur_ns = NULL;
	cur_xlate = NULL;
	set_flag = 0;
	stayopen = 0;
}

static struct translator *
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
	xlate = (struct translator *)malloc(sizeof(struct translator));
	if (xlate == NULL) {
		*nserr = __NSW_UNAVAIL; /* XXX: really means something else ! */
		return(NULL);
	}
	xlate->next = xlate_list;
	xlate_list = xlate;
	xlate->module_handle = mod_handle;
	strcpy(xlate->module_name, module_name);
	xlate->prname = (struct protoent *(*)())dlsym(mod_handle, "_getprotobyname");
	xlate->prnumber = (struct protoent *(*)())dlsym(mod_handle, "_getprotobynumber");
	xlate->prgetent = (struct protoent *(*)())dlsym(mod_handle, "_getprotoent");
	xlate->prsetent = (void *(*)())dlsym(mod_handle, "_setprotoent");
	xlate->prendent = (void *(*)())dlsym(mod_handle, "_endprotoent");
	*nserr = __NSW_SUCCESS;
	return(xlate);
}

/*
 * Do the actual work of calling the appropriate routine by
 * switching on namaddr, return the protoent if successful;
 * otherwise NULL and error.
 */

static struct protoent *
callit(xlate, namaddr, errp)
struct translator *xlate;
struct namaddr namaddr;
int *errp;
{
	struct protoent *pr = NULL;
#ifdef DEBUG
	char *dl;
#endif

	*errp = __NSW_SUCCESS;
	switch (namaddr.u_type) {
	case NAME:
#ifdef DEBUG
		syslog(LOG_DEBUG, "getprotobyname: in %s for %s\t", xlate->module_name, namaddr.u.nam);
#endif
		if (!(xlate->prname))
			*errp = __NSW_UNAVAIL;
		else
			pr = (*(xlate->prname))(errp, namaddr.u.nam);
#ifdef DEBUG
		if (pr)
			syslog(LOG_DEBUG, "succeeds\n");
		else
			syslog(LOG_DEBUG, "fails !\n");
#endif
		break;
	case ADDR:
#ifdef DEBUG
		syslog(LOG_DEBUG, "getprotobynumber: in %s for %d\t", xlate->module_name, namaddr.u.number);
#endif
		if (!(xlate->prnumber))
			*errp = __NSW_UNAVAIL;
		else
			pr = (*(xlate->prnumber))(errp, namaddr.u.number);
#ifdef DEBUG
		if (pr)
			syslog(LOG_DEBUG, "succeeds\n");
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
		syslog(LOG_ALERT, "gethost: backend %s\n", dl);
#endif
	return(pr);
}
