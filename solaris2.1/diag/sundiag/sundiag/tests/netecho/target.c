/*
 * @(#)target.c	1.6 9/17/92 Sun Microsystems, Inc.
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 * Deyoung Hong
 *
 *	Find test target routines.
 */


#include <stdio.h>
#include <fcntl.h>
#include <netdb.h>

#include <sys/types.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <sys/socket.h>
#include <sys/sockio.h>
#include <sys/stropts.h>

#include <net/if.h>

#include <netinet/in.h>
#include <netinet/if_ether.h>
#include <netinet/in_systm.h>
#include <netinet/ip.h>
#include <netinet/ip_icmp.h>

#include <arpa/inet.h>

#include <rpc/rpc.h>
#include <rpc/pmap_prot.h>

#include "net.h"


/* Static variables */
static struct in_addr targetlist[MAXTARGET];
static int noresp = 0;


/* Extern variables */
extern host_info_t *myhost;
extern host_info_t *target;
extern int notargets;
extern host_info_t *source;
extern int nosources;
extern host_info_t *broad;
extern int nobroads;
extern int timeout;
extern int retry;
extern int errno;


/* Forward declarations */
char *hostaddr();
bool_t check_any_reply();
/* bool_t check_etherswitch_reply(); */
void map_target_info();
void open_icmp_echo();
void close_icmp_echo();
void send_icmp_echo();
void check_target();
void pick_target();
void print_warning();
int recv_icmp_echo();
enum clnt_stat clnt_broadcast();


/*
 * Routine to find any test target.
 */
void
find_any_target()
{
	struct in_addr from;
	u_char data[2];
	register int retry, len;
	register enum clnt_stat stat;

	func_name = "find_any_target";
	TRACE_IN
	open_icmp_echo();
	len = sizeof (data);
	for (retry = 0; retry < 3; retry++) {
		/* Try to find target using ICMP echo broadcast */
		send_message(0, VERBOSE, "Send ICMP broadcast to find target");
		send_icmp_echo(&broad->inaddr, data, len);
		while (recv_icmp_echo(&from, data, len, 5) >= 0)
			check_target(&from);
		pick_target();
		if (notargets != 0) {
		    close_icmp_echo();
		    TRACE_OUT
		    return;
		}
	}
	print_warning(er_icmptarget);

	/* Try to find target using RPC broadcast if ICMP failed */
	send_message(0, VERBOSE, "Send RPC broadcast to find target");
	stat = clnt_broadcast(PMAPPROG, PMAPVERS, PMAPPROC_NULL,
					xdr_void, NULLP, xdr_void, NULLP,
					check_any_reply);
	if (stat != RPC_TIMEDOUT)
		send_message(ER_TEST, ERROR, er_rpcbc, errmsg(errno));
	pick_target();
	if (notargets == 0) {
		send_message(ER_TEST, ERROR, er_target);
		close_icmp_echo();
	}
	TRACE_OUT
}


/*
 * Check for each RPC reply to broadcast to find any target.
 */
/*ARGSUSED0*/
static bool_t 
check_any_reply(resultp, who)
void *resultp;
register struct sockaddr_in *who;
{
	func_name = "check_any_reply";
	TRACE_IN
	send_message(0, DEBUG, "Recv RPC reply from %s",
						hostaddr(&who->sin_addr));
	check_target(&who->sin_addr);
	TRACE_OUT
	return 0;
}


/*
 * Routine to find test targets for an ethernet switch.
 * At least one target per ethernet switch port is expected.
 */
void
find_etherswitch_target()
{
	func_name = "find_etherswitch_target";
	TRACE_IN
	send_message(ER_TEST, ERROR, er_targets);
	/* TBD */
	TRACE_OUT
}


/*
 * Check for each RPC reply to broadcast to find any target.
 */
/*
static bool_t 
check_etherswitch_reply(resultp, who)
void *resultp;
register struct sockaddr_in *who;
{
	func_name = "check_etherswitch_reply";
	TRACE_IN
	TRACE_OUT
	return 0;
}
*/


/*
 * Routine check an address and determine if it's ok to use as a test target.
 * If target is ok to use then add it to the targetlist and increment noresp.
 */
static void
check_target(addr)
register struct in_addr *addr;
{
	register int k;

	func_name = "check_target";
	TRACE_IN
	/*
	 * check that target is not a broadcast address,
	 * and that the target is on the same subnet as the source.
	 */
	if (((addr->s_addr & 255) == 0) || ((addr->s_addr & 255) == 255) ||
		(addr->s_addr == broad->inaddr.s_addr) ||
		((addr->s_addr & ~255) != (myhost->inaddr.s_addr & ~255))) {
		TRACE_OUT
		return;
	}

	/* check that target address is not the same as local source address */
	for (k = 0; k < nosources; k++) {
		if (source[k].inaddr.s_addr == addr->s_addr) {	
			TRACE_OUT
			return;
		}
	}
	if (noresp < MAXTARGET)
		targetlist[noresp++].s_addr = addr->s_addr;
	TRACE_OUT
}


/*
 * Routine to pick a target out of the responses.
 * Instead of picking the first target response, we'll do this to
 * allow multiple concurrent tests to pick different target.
 */
static void
pick_target()
{
	register int which;

	func_name = "pick_target";
	TRACE_IN
	which = (int) getpid() % MAXTARGET;
	while (which >= noresp) which--;
	if (which >= 0) {
		target[notargets].inaddr.s_addr = targetlist[which].s_addr;
		map_target_info(&target[notargets]);
		notargets++;
	}
	TRACE_OUT
}


