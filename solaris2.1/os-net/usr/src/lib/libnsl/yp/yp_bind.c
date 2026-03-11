/*
 * Copyright (c) 1986-1992 by Sun Microsystems Inc.
 */

#include <stdio.h>
#include <sys/types.h>
#include <rpc/trace.h> 
#include <errno.h>
#include <unistd.h>
#include <rpc/rpc.h>
#include <netconfig.h>
#include <netdir.h>
#include <sys/syslog.h>
#include "yp_b.h"
#include <rpcsvc/yp_prot.h>
#include <rpcsvc/ypclnt.h>
#include <sys/tiuser.h>

CLIENT *__clnt_create_loopback();
static CLIENT *getclnt();

#define BFSIZE (YPMAXDOMAIN + 32) /* size of binding file */

/* This should match the one in ypbind.c */

#define CACHE_DIR "/var/yp/binding"	
extern int errno;
extern void free();
extern pid_t getpid();
extern char *malloc();
extern unsigned sleep();
extern char *strcpy();
extern int strcmp();
extern size_t strlen();
extern int syslog();
extern int getdomainname();

static bool check_binding();
static void newborn();
static struct dom_binding *load_dom_binding();

static char nullstring[] = "\000";
/*
 * Time parameters when talking to the ypbind and pmap processes
 */

#define YPSLEEPTIME 5			/* Time to sleep between tries */
unsigned int _ypsleeptime = YPSLEEPTIME;

/*
 * Time parameters when talking to the ypserv process
 */

#ifdef  DEBUG
#define YPTIMEOUT 120			/* Total seconds for timeout */
#define YPINTER_TRY 60			/* Seconds between tries */
#else
#define YPTIMEOUT 20			/* Total seconds for timeout */
#define YPINTER_TRY 5			/* Seconds between tries */
#endif

#define MAX_TRIES_FOR_NEW_YP 1		/* Number of times we'll try to get
					 *   a new YP server before we'll
					 *   settle for an old one. */
struct timeval _ypserv_timeout = {
	YPTIMEOUT,			/* Seconds */
	0				/* Microseconds */
	};


static struct dom_binding *bound_domains; /* List of bound domains */
static char *default_domain;

/*
 * Attempts to locate a yellow pages server that serves a passed domain.  If
 * one is found, an entry is created on the static list of domain-server pairs
 * pointed to by cell bound_domains, a udp path to the server is created and
 * the function returns 0.  Otherwise, the function returns a defined errorcode
 * YPERR_xxxx.
 */
int
__yp_dobind(domain, binding)
char *domain;
struct dom_binding **binding;	/* if result == 0, ptr to dom_binding */
{
	struct dom_binding *pdomb;	/* Ptr to new domain binding */
	struct ypbind_resp *ypbind_resp; /* Response from local ypbinder */
	struct ypbind_domain ypbd; 
	int status, tries, err;
	CLIENT *tb;

	trace1(TR___yp_dobind, 0);
	if ( (domain == NULL) ||((int) strlen(domain) == 0) ) {
		trace1(TR___yp_dobind, 1);
		return (YPERR_BADARGS);
	}

	newborn();

	if (check_binding(domain, binding) ) {
		trace1(TR___yp_dobind, 1);
		return (0);		/* We are bound */
	}

	err = 0;
	tb = __clnt_create_loopback(YPBINDPROG, YPBINDVERS, &err);
	if (tb==NULL) {
		trace1(TR___yp_dobind, 1);
		return (err);
	}

	for(tries = 0; tries < 4; tries++) {
		ypbd.ypbind_domainname = domain;
		ypbd.ypbind_vers = YPVERS;
		ypbind_resp = ypbindproc_domain_3(&ypbd, tb);
		/*
		 * Although we talk to ypbind on loopback,
		 * it gives us a udp address for the ypserv.
		 */
		if (ypbind_resp == NULL){
			/*lost ypbind?*/
			clnt_perror(tb, "ypbindproc_domain_3: can't contact ypbind");
			break;
		}
		if (ypbind_resp->ypbind_status == YPBIND_SUCC_VAL){
		/*
		 * Local ypbind has let us in on the ypserv's address,
		 * go get in touch with it !
		 */
			if ((pdomb = load_dom_binding(ypbind_resp, domain, &status)) ==
			    (struct dom_binding *) NULL) {
					clnt_destroy(tb);
					trace1(TR___yp_dobind, 1);
					return (status);
				}
				clnt_destroy(tb);
				*binding = pdomb;		/* Return ptr to the binding entry */
				trace1(TR___yp_dobind,1);
				return (0);			/* This is the go path */

			}
			if (ypbind_resp->ypbind_resp_u.ypbind_error != YPBIND_ERR_NOSERV) {
				clnt_destroy(tb);
				trace1(TR___yp_dobind, 1);
				return (YPERR_YPBIND);
			}
			(void) sleep(_ypsleeptime*tries);
	}
	clnt_destroy(tb);
	trace1(TR___yp_dobind, 1);
	return (YPERR_DOMAIN);
}

/*
 * This is a "wrapper" function for __yp_dobind for vanilla user-level
 * functions which neither know nor care about struct dom_bindings.
 */
int
yp_bind(domain)
char *domain;
{

	struct dom_binding *binding;
	int    dummy;

	trace1(TR_yp_bind, 0);
	dummy = __yp_dobind(domain, &binding);
	trace1(TR_yp_bind, 1);

	return (dummy);
}

/*
 * Attempts to find a dom_binding in the list at bound_domains having the
 * domain name field equal to the passed domain name, and removes it if found.
 * The domain-server binding will not exist after the call to this function.
 * All resources associated with the binding will be freed.
 */
void
yp_unbind (domain)
char *domain;
{
	struct dom_binding *pdomb;
	struct dom_binding *ptrail = 0;

	trace1(TR_yp_unbind, 0);
	if ( (domain == NULL) ||((int) strlen(domain) == 0) ) {
		trace1(TR_yp_unbind, 1);
		return;
	}

	for (pdomb = bound_domains; pdomb != NULL;
	    ptrail = pdomb, pdomb = pdomb->dom_pnext) {

		if (strcmp(domain, pdomb->dom_domain) == 0) {
			/*
						 * The act of destroying the rpc client closes
						 * the associated socket.  However, the fd
						 * representing what we believe to be our socket may
						 * really belong to someone else due to closes
						 * followed by new opens.   So let us be very careful!
						 */

			clnt_destroy(pdomb->dom_client);

			if (pdomb == bound_domains) {
				bound_domains = pdomb->dom_pnext;
			} else {
				ptrail->dom_pnext = pdomb->dom_pnext;
			}

			free((char *) pdomb);
			break;
		}

	}
	trace1(TR_yp_unbind, 1);
}

static char *
__default_domain()
{
	char temp[256];

	trace1(TR___default_domain, 0);
	if (default_domain) {
		trace1(TR___default_domain, 1);
		return (default_domain);
	}
	if (getdomainname(temp, sizeof(temp)) < 0) {
		trace1(TR___default_domain, 1);
		return (0);
	}
	if ((int) strlen(temp) > 0) {
		default_domain = (char *)malloc((strlen(temp)+(unsigned)1));
		if (default_domain == 0) {
			trace1(TR___default_domain, 1);
			return (0);
		}
		(void) strcpy(default_domain, temp);
		trace1(TR___default_domain, 1);
		return (default_domain);
	}
	trace1(TR___default_domain, 1);
	return (0);
}

/*
 * This is a wrapper for the system call getdomainname which returns a
 * ypclnt.h error code in the failure case.  It also checks to see that
 * the domain name is non-null, knowing that the null string is going to
 * get rejected elsewhere in the yp client package.
 */
int
yp_get_default_domain(domain)
char **domain;
{
	trace1(TR_yp_get_default_domain, 0);

	if ((*domain = __default_domain()) != 0) {
		trace1(TR_yp_get_default_domain, 1);
		return (0);
	}
	trace1(TR_yp_get_default_domain, 1);
	return (YPERR_YPERR);
}

/*
 * This checks to see if this is a new process incarnation which has
 * inherited bindings from a parent, and unbinds the world if so.
 */
static void
newborn()
{
	static pid_t mypid;	/* Cached to detect forks */
	pid_t testpid;

	trace1(TR_newborn, 0);
	if ((testpid = getpid() ) != mypid) {
		mypid = testpid;

		while (bound_domains) {
			yp_unbind(bound_domains->dom_domain);
		}
	}
	trace1(TR_newborn, 1);
}

/*
 * This checks that the socket for a domain which has already been bound
 * hasn't been closed or changed under us.  If it has, unbind the domain
 * without closing the socket, which may be in use by some higher level
 * code.  This returns TRUE and points the binding parameter at the found
 * dom_binding if the binding is found and the socket looks OK, and FALSE
 * otherwise.  
 */
static bool
check_binding(domain, binding)
char *domain;
struct dom_binding **binding;
{
	struct dom_binding *pdomb;

	trace1(TR_check_binding, 0);
 	for (pdomb = bound_domains; pdomb != NULL; pdomb = pdomb->dom_pnext) {

		if (strcmp(domain, pdomb->dom_domain) == 0) {
		/*
		 * XXX How do we really make sure the udp connection hasn't
		 * changes under us ? If it happens and we can't detect it,
		 * the appliction is doomed !
		 * POLICY: Let nobody do a yp_bind or __yp_dobind explicitly
		 * and forget to to yp_unbind it. All apps should go
		 * through the standard yp_match/first etc. functions.
		 */

			*binding = pdomb;
			trace1(TR_check_binding, 1);
 			return (TRUE);
		}
	}
	trace1(TR_check_binding, 1);
	return (FALSE);
}

/*
 * This allocates some memory for a domain binding, initialize it, and
 * returns a pointer to it.  Based on the program version we ended up
 * talking to ypbind with, fill out an opvector of appropriate protocol
 * modules.  
 */
static struct dom_binding *
load_dom_binding(ypbind_res, domain, err)
struct ypbind_resp *ypbind_res;
char *domain;
int *err;
{
	struct dom_binding *pdomb;

	trace1(TR_load_dom_binding, 0);
	pdomb = (struct dom_binding *) NULL;

	if ((pdomb = (struct dom_binding *) malloc(sizeof(struct dom_binding)))
	    == NULL) {
		(void) syslog(LOG_ERR, "load_dom_binding:  malloc failure.");
		*err = YPERR_RESRC;
		trace1(TR_load_dom_binding, 1);
		return (struct dom_binding *) (NULL);
	}

	pdomb->dom_binding = ypbind_res->ypbind_resp_u.ypbind_bindinfo;
	/*
	 * Open up a path to the server, which will remain active globally.
	 */
	if ((pdomb->dom_client = clnt_tli_create(
	    RPC_ANYFD, pdomb->dom_binding->ypbind_nconf,
	    pdomb->dom_binding->ypbind_svcaddr, (u_long) YPPROG, YPVERS, 0, 0))
	    == NULL) {
		clnt_pcreateerror("yp_bind: clnt_tli_create");
		free((char *) pdomb);
		*err = YPERR_RPC;
		trace1(TR_load_dom_binding, 1);
		return (struct dom_binding *) (NULL);
	}
#ifdef DEBUG
printf("yp_bind: clnt_tli_create suceeded\n");
#endif

	pdomb->dom_pnext = bound_domains;	/* Link this to the list as */
	pdomb->dom_domain=malloc(strlen(domain)+(unsigned)1);
	if (pdomb->dom_domain == NULL){
		free((char *) pdomb);
		*err = YPERR_RESRC;
		trace1(TR_load_dom_binding, 1);
		return (struct dom_binding *) (NULL);
	}

	(void) strcpy(pdomb->dom_domain, domain);/* Remember the domain name */
	bound_domains = pdomb;			/* ... the head entry */
	trace1(TR_load_dom_binding, 1);
	return (pdomb); 
}

int
usingypmap(ddn, map)
char **ddn;  /* the default domainname set by this routine */
char *map;  /* the map we are interested in. */
{
	char in, *outval = NULL;
	int outvallen, stat;

	trace1(TR_usingypmap, 0);
	if (__default_domain() == 0) {
		trace1(TR_usingypmap, 1);
		return (FALSE);
	}
	/* does the map exist ? */
	in = 0xff;
	stat = yp_match(*ddn=default_domain, map, &in, 1, &outval, &outvallen);
	if (outval != NULL)
		free(outval);
	switch (stat) {

	case 0:  /* it actually succeeded! */
	case YPERR_KEY:  /* no such key in map */
	case YPERR_NOMORE:
	case YPERR_BUSY:
		trace1(TR_usingypmap, 1);
		return (TRUE);
	}
	trace1(TR_usingypmap, 1);
	return (FALSE);
}

/*
 * Creates a quick connection on a connection oriented loopback
 * transport. Fails quickly without timeout. Only naming service
 * it goes to is straddr.so.
 */
CLIENT *
__clnt_create_loopback(prog, vers, err)
	u_long prog;	/* program number */
	u_long vers;	/* version number */
	int *err;		/* return the YP sepcific error code */
{
	struct netconfig *nconf;
	CLIENT *clnt = NULL;
	void *nc_handle;	/* Net config handle */

	trace3(TR___clnt_create_loopback, 0, prog, vers);
	nc_handle = setnetconfig();
	if (nc_handle == (void *) NULL) {
		/* fails to open netconfig file */
		rpc_createerr.cf_stat = RPC_FAILED;
		trace1(TR___clnt_create_loopback, 1);
		return ((CLIENT *) NULL);
	}
	while (nconf = getnetconfig(nc_handle))
		/* Try only one connection oriented loopback transport */
		if ((strcmp(nconf->nc_protofmly, NC_LOOPBACK) == 0)
			&& ((nconf->nc_semantics == NC_TPI_COTS)
				|| (nconf->nc_semantics == NC_TPI_COTS_ORD))) {
			clnt = getclnt(prog, vers, nconf, err);
			break;
		}
	endnetconfig(nc_handle);

	if (clnt == (CLIENT *) NULL)	/* no loopback transport available */
		rpc_createerr.cf_stat = RPC_UNKNOWNPROTO;
	trace1(TR___clnt_create_loopback, 1);
	return (clnt);
}

static CLIENT *
getclnt(prog, vers, nconf, err)
u_long prog;	/* program number */
u_long vers;	/* version number */
struct netconfig *nconf;
int *err;
{
	int fd;
	struct netbuf *svcaddr;			/* servers address */
	CLIENT *cl;
	struct nd_addrlist *nas;
	struct nd_hostserv rpcbind_hs;
	struct t_call sndcall;
	char uaddress[1024]; /* XXX maxlen ?? */
	RPCB parms;
	enum clnt_stat clnt_st;
	char *ua;	
	struct timeval tv = { 30, 0 };

	trace3(TR_getclnt, 0, prog, vers);
	if (nconf == (struct netconfig *)NULL) {
		rpc_createerr.cf_stat = RPC_TLIERROR;
		*err = YPERR_RPC;
		trace1(TR_getclnt, 1);
		return ((CLIENT *)NULL);
	}
	/*
	 * Check to see if local rpcbind is up or not. If it
	 * isn't, it is best that the application should realize
	 * yp is not up and take a remedial action. This is to
	 * avoid the minute long timeout incurred by rpcbind_getaddr.
	 * Looks like the only way to accomplish this it is to unfold
	 * rpcb_getaddr and make a few changes. Alas !
	 */ 
	rpcbind_hs.h_host = HOST_SELF_CONNECT;
	rpcbind_hs.h_serv = "rpcbind";
	if (netdir_getbyname(nconf, &rpcbind_hs, &nas) != ND_OK) {
		rpc_createerr.cf_stat = RPC_N2AXLATEFAILURE;
		*err = YPERR_RPC;
		trace1(TR_getclnt, 1);
		return ((CLIENT *)NULL);
	}
	if ((fd = t_open(nconf->nc_device, O_RDWR, NULL)) == -1) {
		rpc_createerr.cf_stat = RPC_TLIERROR;
		*err = YPERR_RPC;
		trace1(TR_getclnt, 1);
		return ((CLIENT *)NULL);
	}
	if (t_bind(fd, (struct t_bind *)NULL, (struct t_bind *)NULL) == -1) {
		rpc_createerr.cf_stat = RPC_TLIERROR;
		*err = YPERR_RPC;
		(void) t_close(fd);
		trace1(TR_getclnt, 1);
		return ((CLIENT *)NULL);
	}
	sndcall.addr = *(nas->n_addrs);
	sndcall.opt.len = 0;
	sndcall.udata.len = 0;
	if (t_connect(fd, &sndcall, NULL) == -1) {
		netdir_free((char *)nas, ND_ADDRLIST);
		rpc_createerr.cf_stat = RPC_TLIERROR;
		(void) t_close(fd);
		*err = YPERR_PMAP;
		trace1(TR_getclnt, 1);
		return ((CLIENT *)NULL);
	}

	/*
	 * Get the address of the server
	 */
	cl = clnt_tli_create(fd, nconf, nas->n_addrs,
		RPCBPROG, RPCBVERS, 0, 0);
	netdir_free((char *)nas, ND_ADDRLIST);
	if (cl == (CLIENT *)NULL) {
		(void) t_close(fd);
		*err = YPERR_PMAP;
		trace1(TR_getclnt, 1);
		return ((CLIENT *)NULL);
	}
	parms.r_prog = prog;
	parms.r_vers = vers;
	parms.r_netid = nconf->nc_netid;
	parms.r_addr = nullstring;
	parms.r_owner = nullstring;
	ua = uaddress;
	clnt_st = CLNT_CALL(cl, RPCBPROC_GETADDR, xdr_rpcb, (char *)&parms,
		xdr_wrapstring, (char *)&ua, tv);
	(void) t_close(fd);
	clnt_destroy(cl);
	if (clnt_st != RPC_SUCCESS) {
		*err = YPERR_YPBIND;
		trace1(TR_getclnt, 1);
		return ((CLIENT *)NULL);
	}
	svcaddr = uaddr2taddr(nconf, uaddress);
	cl = clnt_tli_create(RPC_ANYFD, nconf, svcaddr, prog, vers, 0, 0);
	netdir_free((char *)svcaddr, ND_ADDR);
	if (cl == (CLIENT *)NULL) {
		*err = YPERR_YPBIND;
		trace1(TR_getclnt, 1); 
		return ((CLIENT *)NULL);
	}
	/*
	 * The fd should be closed while destroying the handle.
	 */
	trace1(TR_getclnt, 1);
	return (cl);
}
