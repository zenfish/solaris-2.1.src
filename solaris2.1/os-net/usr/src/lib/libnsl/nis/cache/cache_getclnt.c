/*
 *	cache_getclnt.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)cache_getclnt.c	1.6	92/07/14 SMI"

/* This file contains functions that are only needed in case of TIRPC */

#ifndef TDRPC


#include <stdio.h>
#include <rpc/rpc.h>
#include <string.h>
#include <netconfig.h>
#include "tiuser.h"
#include <netdir.h>

#include <rpcsvc/nis.h>
#include <rpcsvc/nis_cache.h>

/*
 *  Forward declarations for static functions.
 */
CLIENT * __getclnt(char *, struct netconfig *);

/* create a CLIENT handle for the cachemgr given the uaddr and the
 * netconfig structure for the netid (loopback) that the cachemgr
 * is listening on.
 */

static CLIENT *
__getclnt(uaddr, nconf)
char* uaddr;
struct netconfig *nconf;
{
	int fd = RPC_ANYFD;
	struct netbuf *svcaddr;			/* servers address */
	CLIENT *cl;

	/* Get the address of the server */
	svcaddr = uaddr2taddr(nconf, uaddr);
	if (!svcaddr)
		return(NULL); /* should never happen */
	cl = clnt_tli_create(fd, nconf, svcaddr, CACHEPROG, CACHE_VER_1, 0, 0);
	if (!cl) {
		return (NULL);
	}
	netdir_free((char *)svcaddr, ND_ADDR);
	/* The fd should be closed while destroying the handle. */
	(void) CLNT_CONTROL(cl, CLSET_FD_CLOSE, (char *)NULL);
	return (cl);
}


/* return a CLIENT handle for the cachemgr listening on the loopback 
 * transport at address uaddr. The cacheclnt is the earlier cache'ed client
 * handle.
 */

CLIENT *
__get_ti_clnt(uaddr, cacheclnt)
char *uaddr;
CLIENT *cacheclnt;
{
	struct netconfig *nconf;
	void *nc_handle;	/* Net config handle */
	bool_t found_loopback = FALSE;
	static char* olduaddr = NULL;
	CLIENT* clnt = cacheclnt;
	
	if (!olduaddr) {
		olduaddr = strdup(uaddr);

	} else {
		if ( !strcmp(uaddr, olduaddr) && cacheclnt ) {
			/* the uaddrs match 
			 * verify that the server is running by doing a
			 * connect ??
			 * check_bound() from rpcbind:check_bound.c
			 * Not needed if we go with the idea of having
			 * the cachemgr start by inetd. inetd would
			 * always listen on that endpoint and restart the 
			 * cachemgr.
			 * I think we still need to do this atleast the first
			 * time as this file may be an earlier incarnation.
			 * think about it XXX!!
			 * Thought some more:
			 * make the zns_cachemgr a child of init by placing it
			 * in inittab and so it gets restarted each time it
			 * is killed.
			 * OR have it be restarted by inetd.
			 * 
			 */
			return (clnt);
		}
		if (cacheclnt)
			clnt_destroy(cacheclnt);
	}
	/* This should be done only the first time and cached XXX */
	nc_handle = setnetconfig();
	if (nc_handle == (void *) NULL) {
		return(NULL);
	}
	while (nconf = getnetconfig(nc_handle))
		if ( (strcmp(nconf->nc_protofmly, NC_LOOPBACK) == 0) &&
		    (nconf->nc_semantics == NC_TPI_CLTS) ) {
			clnt = __getclnt(uaddr, nconf);
			if (clnt) 
				break;
		}
	if(!clnt) { 
		endnetconfig(nc_handle); 
		return (NULL);
	}
	endnetconfig(nc_handle); 
	free(olduaddr);
	olduaddr = strdup(uaddr);
	return (clnt);
}



#endif /* TDRPC */
