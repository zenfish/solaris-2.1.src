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
#include <netdir.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/tiuser.h>
#include <sys/fcntl.h>

static struct translator {
	struct servent *(*srgetent)();
	void *(*srsetent)();
	void *(*srendent)();
	char	module_name[_POSIX_PATH_MAX];
	void	*module_handle;
	struct translator	*next;
};

/* default policy is the same as in SunOS 4.1 */
static struct __nsw_lookup lkp2 = { "files", {1, 1, 1, 1}, NULL, NULL};
static struct __nsw_lookup lkp1 = { "nis", {1, 1, 0, 0}, NULL, &lkp2};
static struct __nsw_switchconfig serv_default = { 0, "services", 2, &lkp1 };

static struct translator *xlate_list = NULL;
static struct __nsw_switchconfig *conf = NULL;
static int set_flag = 0;
static int stayopen;

/* the following two are directly set/used only by the *ent() routines */
static struct __nsw_lookup *cur_ns = NULL;
static struct translator *cur_xlate;

static struct translator *load_xlate();

setservent(stay)
	int stay;
{
	enum __nsw_parse_err pserr;
	int	nserr = __NSW_SUCCESS;
	struct translator *xlate;

	stayopen |= stay;
	if (!conf &&
		(conf = __nsw_getconfig(__NSW_SERVICES_DB, &pserr)) == NULL)
		conf = &serv_default;	
	/*
	 * if getservent was the previous call and it was in the
	 * naming service other than the "first" one, "endservent" it
	 * and reset the current naming service to the first one.
	 */
	if (cur_ns && (cur_ns != conf->lookups)) {
		xlate = load_xlate(&nserr, cur_ns->service_name);
		if (xlate && xlate->srendent)
			(*(xlate->srendent))(&nserr);
	}
	/*
	 * set the first naming service as the current one, and
	 * load its op vector.
	 */
	cur_ns = conf->lookups;
	if (cur_ns) {
		cur_xlate = load_xlate(&nserr, cur_ns->service_name);
		if (cur_xlate && cur_xlate->srsetent)
			(*(cur_xlate->srsetent))(&nserr, stayopen);
	} else
		cur_xlate = NULL;
	set_flag = 1;
}

struct servent *
getservent()
{
	struct servent *sr = NULL;
	struct translator *xlate;
	int nserr;
	enum __nsw_parse_err  pserr;

	if (!set_flag)
		setservent(0);	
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
		|| (!cur_xlate->srgetent
			&& __NSW_ACTION(cur_ns, __NSW_UNAVAIL) == __NSW_CONTINUE)) {
		cur_ns = cur_ns->next;
		nserr = __NSW_SUCCESS;
		cur_xlate = load_xlate(&nserr, cur_ns->service_name);
		goto repeat;
	}
	nserr = __NSW_SUCCESS;
	if (cur_xlate->srgetent)
		sr = (*(cur_xlate->srgetent))(&nserr);
	else
		nserr = __NSW_UNAVAIL;
	if (__NSW_ACTION(cur_ns, nserr) == __NSW_RETURN)
		return(sr);
	/*
	 * The getent failed and the action points to the next naming service,
	 * or the policy setter is a weirdo and asked to continue on
	 * success. Again go to the next naming service.
	 */
	if (cur_xlate->srendent)
		(*(cur_xlate->srendent))(&nserr);
	if (cur_ns->next == NULL)
		return(NULL);
	cur_ns = cur_ns->next;
	cur_xlate = load_xlate(&nserr, cur_ns->service_name);
	if (cur_xlate && cur_xlate->srsetent)
		(*(cur_xlate->srsetent))(&nserr, stayopen);
	goto repeat;
}

endservent()
{
	int nserr;

	if (cur_xlate && cur_xlate->srendent)
		(*(cur_xlate->srendent))(&nserr);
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
	xlate->srgetent = (struct servent *(*)())dlsym(mod_handle, "_getservent");
	xlate->srsetent = (void *(*)())dlsym(mod_handle, "_setservent");
	xlate->srendent = (void *(*)())dlsym(mod_handle, "_endservent");
	*nserr = __NSW_SUCCESS;
	return(xlate);
}

static struct servdata {
#define MAXSERVNAMELEN 64
#define MAXPROTONAMELEN 64
	char	*aliases_list[MAXALIASES + 1];
	char	servaliases[MAXALIASES][MAXSERVNAMELEN];
	struct	servent serv;
	char	servname[MAXSERVNAMELEN];
	char	protoname[MAXPROTONAMELEN];
	struct	sockaddr_in nbuf;
} *servdata, *_servdata();


extern struct netconfig *__rpc_getconfip();

/*
 * Internal routine to allocate servdata on heap, instead of
 * putting lots of stuff into the data segment.
 */
static struct servdata *
_servdata()
{
	register struct servdata *d = servdata;

	if (d == 0) {
		d = (struct servdata *)calloc(1, sizeof (struct servdata));
		servdata = d;
	}
	return(d);
}
	
/*
 * getservby*() routines have been written in terms of netdir_getby*() to
 * have a uniform policy for services. Now, this creates a weird
 * situation, that set/getservent() routines directly follow the switch
 * configuration policy for services. The netdir_getby*() routines follow
 * the switch policy for services, if /usr/lib/switch.so exists as a nametoaddr
 * library in the /etc/netconfig file.
 */

struct servent *
getservbyname(name, proto)
	char *name;
	char *proto;
{
	register struct servdata *d = _servdata();
	struct nd_hostserv service;
	struct netconfig *nconf;
	struct nd_addrlist *addrs;
	struct sockaddr_in *sa;
	char *host_self = HOST_SELF;
	struct netbuf *na;
	int neterr;
	
	if (d == 0)
		return ((struct servent*)NULL);
	service.h_host = host_self;
	/* netdir_getbyname of tcpip/switch optimized for this case */
	service.h_serv = name;
	/* NOTE: we assume proto will be either "udp" or "tcp" or NULL */
	if (proto && (nconf = __rpc_getconfip(proto)) == NULL)
		return((struct servent *)NULL);
	if (proto == 0 && (nconf = __rpc_getconfip("udp")) == NULL
		&& (nconf = __rpc_getconfip("tcp")) == NULL)
		return((struct servent *)NULL);
	if ((neterr = netdir_getbyname(nconf, &service, &addrs)) != 0) {
#ifdef DEBUG
		fprintf(stderr, "getservbyname: %s\n", netdir_sperror());
#endif
		(void) freenetconfigent(nconf);
		return((struct servent *)NULL);
	}	
	(void) freenetconfigent(nconf);

	/*
	 * This is INTERNET SPECIFIC.
	 */

	if (proto)
		strcpy(d->protoname, proto);
	else
		strcpy(d->protoname, "");

	d->aliases_list[0] = d->servaliases[0];
	d->serv.s_aliases = d->aliases_list;
	d->serv.s_proto = d->protoname;
	strcpy(d->servname, name);
	d->serv.s_name = d->servname;
	na = addrs->n_addrs;
	sa = (struct sockaddr_in *)na->buf;
	d->serv.s_port = sa->sin_port;
	*(d->serv.s_aliases) = NULL; /* we can't figure out aliases here */
	netdir_free((char *)addrs, ND_ADDRLIST);
	return (&d->serv);
}

struct servent *
getservbyport(port, proto)
	int port;
	char *proto;
{
	register struct servdata *d = _servdata();
	struct netconfig *nconf;
	struct nd_hostservlist *addrs;
	struct nd_hostserv *hs;
	struct netbuf nbuf;
	struct sockaddr_in sa;
	struct t_info tinfo;
	int	fd, neterr, count, i;
	char	host_cname[MAXHOSTNAMELEN];
	
	if (d == 0)
		return((struct servent *)NULL);
	sa.sin_addr.s_addr = INADDR_ANY;
	/*
	 * netdir_getbyaddr of tcpip/switch should be optimized for this case.
	 * It also gives a special semantics twist to netdir_getbyaddr.
	 * Only for the INADDR_ANY case, it gives higher priority to
	 * service lookups (over host lookups). If service lookup fails,
	 * the backend returns ND_NOSERV to facilitate lookup in the
	 * "next" naming service. BugId: 1075403.
	 */
	sa.sin_family = AF_INET;
	sa.sin_port = port;
	sa.sin_zero[0] = '\0';
	nbuf.buf = (char *)&d->nbuf;
	memmove(nbuf.buf, (char *)&sa, sizeof(sa));
	/* NOTE: we assume proto will be either "udp" or "tcp" or NULL */
	if (proto && (nconf = __rpc_getconfip(proto)) == NULL)
		return((struct servent *)NULL);
	if (proto == 0 && (nconf = __rpc_getconfip("udp")) == NULL
		&& (nconf = __rpc_getconfip("tcp")) == NULL)
		return((struct servent *)NULL);
	if ((fd = t_open(nconf->nc_device, O_RDWR, &tinfo)) == -1) {
		(void) freenetconfigent(nconf);
		return((struct servent *)NULL);
	}
	(void) t_close(fd);
	nbuf.maxlen = tinfo.addr; 
	nbuf.len = nbuf.maxlen; /* ??? */
	if ((neterr = netdir_getbyaddr(nconf, &addrs, &nbuf)) != 0) {
#ifdef DEBUG
		fprintf(stderr, "getservbyaddr: %s\n", netdir_sperror());
#endif
		(void) freenetconfigent(nconf);
		return((struct servent *)NULL);
	}	
	(void) freenetconfigent(nconf);

	/*
	 * This is INTERNET SPECIFIC.
	 */

	if (proto)
		strcpy(d->protoname, proto);
	else
		strcpy(d->protoname, "");
	d->serv.s_proto = d->protoname;
	d->serv.s_port = port;

	hs = addrs->h_hostservs;
	(void) memcpy(host_cname, hs->h_host, MAXHOSTNAMELEN);
	d->serv.s_name = d->servname;
	(void) memcpy(d->servname, hs->h_serv, sizeof(d->servname));

	d->aliases_list[0] = d->servaliases[0];
	d->serv.s_aliases = d->aliases_list;
	/*
	 * servname alias extraction below relies on the backends
	 * doing a host aliases first/serv aliases next enumeration
	 * for creating the list of hostserv structures.
	 */
	for (count = addrs->h_cnt, i = 0;
			count && hs && hs->h_serv && (strcmp(hs->h_host, host_cname) == 0)
				&& i < MAXALIASES;
			count--, hs++) {
		d->aliases_list[i] = d->servaliases[i];
		memcpy(d->servaliases[i++], hs->h_serv, sizeof(hs->h_serv));
	}
	d->aliases_list[i] = NULL;
	/*
	 * can't figure out how many servname aliases, it's a
	 * complex operation of finding out distinct servnames
     * from a matrix of addrs->h_cnt (i.e. hosts*serves) pairs.
   	 */
	netdir_free((char *)addrs, ND_HOSTSERVLIST);
	return(&d->serv);
}
