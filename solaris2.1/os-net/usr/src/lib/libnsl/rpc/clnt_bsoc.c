/*
 * Copyright (c) 1986-1991 by Sun Microsystems Inc.
 */

#ident	"@(#)clnt_bsoc.c	1.7	92/07/14 SMI"


/* TEMPORARILY STUBBED OUT UNTIL BROADCAST ROUTINES ARRIVE */
/* OLD ROUTINES HAD INTERNET DEPENDANCIES	*/

/*
 * clnt_bsoc.c
 * Help interface to broadcast service.
 *
 * the whole stuff should go away with dynamic transport specific libraries
 */

#include <rpc/rpc.h>
#include <rpc/trace.h>
#include <netconfig.h>

/*
 * Finds a list of broadcast addresses for the given transport tokenid
 * returns the number of such addresses found. Uses rpcbind and the
 * netdir daemon
 *
 * Returns the number of broadcast addresses found
 */
int
getbroadcastnets(fd, addrs, nconf)
	int fd;		/* Not being used currently */
	struct netbuf* addrs;
	struct netconfig *nconf;
{
	trace1(TR_getbroadcastnets, 0);
	trace1(TR_getbroadcastnets, 1);
	return (1);
}

/*
 * Do all the options managements stuff here. This is very protocol specific
 * and should be provided by the vendor. The following case is just for
 * socket/IP.
 * Returns 0 if succeeds else returns 1.
 */
int
negotiate_broadcast(fd, nconf)
	int fd;
	struct netconfig *nconf;
{
	trace1(TR_negotiate_broadcast, 0);
	trace1(TR_negotiate_broadcast, 1);
	return (0);
}
