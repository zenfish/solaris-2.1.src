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
 * 	(c) 1991  Sun Microsystems, Inc
 * 	          All rights reserved.
 *  
 */

/*
 * This module implements the __switch_getservbyYY interface which
 * is implemented via the naming system back-ends in
 * the order specified by the switch configuration file, until the name is
 * resolved, a hard error encountered or it runs out of all modules.
 *
 * This interface is **internal** and used only by the switch.so
 * nametoaddr library in the /etc/netconfig file. There are no equivalent
 * __switch_getservent routines, because the real XXXservent routines
 * are directly implemented to follow the switch configuration policy;
 * [as opposed to the real getservbyYY routines that call netdir_getbyYY
 * interface, which in turn may call the __switch_getservbyYY interface].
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
	struct servent *(*srname)();
	struct servent *(*srport)();
	char	module_name[_POSIX_PATH_MAX];
	void	*module_handle;
	struct translator	*next;
};

#define NAME 1
#define PORT 2

static struct namport {
	int u_type;
	union {
		char *nam;
		int port;
	} u;
	char *proto;
};

/* default policy is the same as in SunOS 4.1 */
static struct __nsw_lookup lkp2 = { "files", {1, 1, 1, 1}, NULL, NULL};
static struct __nsw_lookup lkp1 = { "nis", {1, 1, 0, 0}, NULL, &lkp2};
static struct __nsw_switchconfig serv_default = { 0, "services", 2, &lkp1 };

static struct translator *xlate_list = NULL;
static struct __nsw_switchconfig *conf = NULL;

static struct servent *getservbynamport();
static struct servent *callit();
static struct translator *load_xlate();

struct servent *
__switch_getservbyname(name, proto)
	char *name;
	char *proto;
{
	struct namport namport;

	namport.u_type = NAME;
	namport.u.nam = name;
	namport.proto = proto;
	return(getservbynamport(namport));
}

struct servent *
__switch_getservbyport(port, proto)
	int port;
	char *proto;
{
	struct namport namport;

	namport.u_type = PORT;
	namport.u.port = port;
	namport.proto = proto;
	return(getservbynamport(namport));
}

static struct servent *
getservbynamport(namport)
	struct namport namport;
{
	struct	translator   *xlate; /* pointer to translator list */
	char	*cur_module;
	struct	__nsw_lookup *lkp;
	struct	servent *servent = NULL;
	enum	__nsw_parse_err pserr;
	int	nserr;

	if (!conf &&
		(conf = __nsw_getconfig(__NSW_SERVICES_DB, &pserr)) == NULL)
		conf = &serv_default;
	for (lkp = conf->lookups; lkp; lkp = lkp->next) {
		cur_module = lkp->service_name;
		nserr = __NSW_SUCCESS;
		xlate = load_xlate(&nserr, cur_module);
		if (!xlate && __NSW_ACTION(lkp, nserr) == __NSW_RETURN)
			break;
		if (!xlate)
			continue;
		nserr = __NSW_SUCCESS;
		servent = callit(xlate, namport, &nserr);
		if (__NSW_ACTION(lkp, nserr) == __NSW_RETURN)
			break;
	}
cleanup:
	/*
	 * POLICY: This implementation is different from that for
	 * other 7 databases, in that it does not try to reset
	 * the current pointer of the corresponding getXXXent
	 * routines via a endXXXent. In other words, getservent
	 * and getservbyYY calls do not interact at all.
	 */
	/* __nsw_freeconfig(conf); free mem */
	return(servent); 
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
	xlate->srname = (struct servent *(*)())dlsym(mod_handle, "_getservbyname");
	xlate->srport = (struct servent *(*)())dlsym(mod_handle, "_getservbyport");
	*nserr = __NSW_SUCCESS;
	return(xlate);
}

/*
 * Do the actual work of calling the appropriate routine by
 * switching on namport, return the servent if successful;
 * otherwise NULL and error.
 */

static struct servent *
callit(xlate, namport, errp)
struct translator *xlate;
struct namport namport;
int *errp;
{
	struct servent *sr = NULL;
#ifdef DEBUG
	char *dl;
#endif

	*errp = __NSW_SUCCESS;
	switch (namport.u_type) {
	case NAME:
#ifdef DEBUG
		syslog(LOG_DEBUG, "getservbyname: in %s for %s\t", xlate->module_name, namport.u.nam);
#endif
		if (!(xlate->srname))
			*errp = __NSW_UNAVAIL;
		else
			sr = (*(xlate->srname))(errp, namport.u.nam, namport.proto);
#ifdef DEBUG
		if (sr)
			syslog(LOG_DEBUG, "succeeds\n");
		else
			syslog(LOG_DEBUG, "fails !\n");
#endif
		break;
	case PORT:
#ifdef DEBUG
		syslog(LOG_DEBUG, "getservbyport: in %s for %d\t", xlate->module_name, namport.u.port);
#endif
		if (!(xlate->srport))
			*errp = __NSW_UNAVAIL;
		else
			sr = (*(xlate->srport))(errp, namport.u.port, namport.proto);
#ifdef DEBUG
		if (sr)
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
		syslog(LOG_ALERT, "getserv: backend %s\n", dl);
#endif
	return(sr);
}
