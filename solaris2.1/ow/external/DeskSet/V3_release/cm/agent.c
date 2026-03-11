#ifndef lint
static  char sccsid[] = "@(#)agent.c 1.11 91/07/20 Copyr 1991 Sun Microsystems, Inc.";
#endif

/*
 *  Copyright (c) 1987-1990 Sun Microsystems, Inc.
 *  All Rights Reserved.
 *
 *  Sun considers its source code as an unpublished, proprietary
 *  trade secret, and it is available only under strict license
 *  provisions.  This copyright notice is placed here only to protect
 *  Sun in the event the source is deemed a published work.  Dissassembly,
 *  decompilation, or other means of reducing the object code to human
 *  readable form is prohibited by the license agreement under which
 *  this code is provided to the user or company in possession of this
 *  copy.
 *
 *  RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
 *  Government is subject to restrictions as set forth in subparagraph
 *  (c)(1)(ii) of the Rights in Technical Data and Computer Software
 *  clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 *  NASA FAR Supplement.
 */ 

#include <stdio.h>
#include <signal.h>
#include <sys/errno.h>
#include <rpc/rpc.h>
#include "util.h"
#include "rtable2.h"
#include "rtable3.h"
#include "convert3-2.h"
#include "convert2-3.h"
#include "table.h"
#include "agent.h"

#define AGENT_TIMEOUT	20

extern	int	debug;
u_long		transient=0;

extern Register_Status
request_deregistration(target)
	char *target;
{
	char *targethost = str_to_host(target);
	Client_Info *ci = table_create_client(targethost, AGENT_TIMEOUT);
	free(targethost);
	if (ci==NULL) {
		if (debug) {
			clnt_pcreateerror(targethost);
		}
		return (register_failed);
	}

	switch(ci->vers_out) {
		Registration_2 r2;
		Registration r3;
		Registration_Status_2 *stat2;
		Registration_Status *stat3;
	case TABLEVERS_2:
		r2.target = target;
        	r2.prognum = transient;
        	r2.versnum = AGENTVERS;
        	r2.procnum = update_callback;
		r2.next = NULL;
		stat2 = deregister_callback_2(&r2, (CLIENT *)(ci->cl));
		if (stat2==NULL || *stat2!=deregistered_2)
			return(register_failed);
		break;
	case TABLEVERS:
		r3.target = target;
        	r3.prognum = transient;
        	r3.versnum = AGENTVERS;
        	r3.procnum = update_callback;
		r3.next = NULL;
		r3.pid = getpid();
		stat3 = deregister_callback_3(&r3, (CLIENT *)(ci->cl));
		if (stat3==NULL || *stat3!=deregistered)
			return(register_failed);
		break;
	default:
		return(register_failed);
	}
	return(de_registered);
}

extern Register_Status
request_registration(target)
char	*target;
{
	char *targethost = str_to_host(target);
	Client_Info *ci = table_create_client(targethost, AGENT_TIMEOUT);
	free(targethost);
	if (ci==NULL) {
		if (debug) {
			clnt_pcreateerror(targethost);
		}
		return (register_failed);
	}

	switch(ci->vers_out) {
		Registration_2 r2;
		Registration r3;
		Registration_Status_2 *stat2;
		Registration_Status *stat3;
	case TABLEVERS_2:
		r2.target = target;
        	r2.prognum = transient;
        	r2.versnum = AGENTVERS;
        	r2.procnum = update_callback;
		r2.next = NULL;
		stat2 = register_callback_2(&r2, (CLIENT *)(ci->cl));
		if (stat2==NULL || *stat2!=registered_2)
			return(register_failed);
		break;
	case TABLEVERS:
		r3.target = target;
        	r3.prognum = transient;
        	r3.versnum = AGENTVERS;
        	r3.procnum = update_callback;
		r3.next = NULL;
		r3.pid = getpid();
		stat3 = register_callback_3(&r3, (CLIENT *)(ci->cl));
		if (stat3==NULL || *stat3!=registered)
			return(register_failed);
		break;
	default:
		return(register_failed);
	}
	return (register_succeeded);
}

extern void
init_agent()
{
	int s=RPC_ANYSOCK;
#ifdef SVR4
        (void)rpcb_unset(transient, AGENTVERS, NULL);
        transient = gettransient((u_long)1);
#else
        (void)pmap_unset(transient, AGENTVERS);
        transient = gettransient(IPPROTO_UDP,(u_long)1, &s);
#endif "SVR4"
}

extern void
destroy_agent()
{
#ifdef SVR4
	(void) rpcb_unset(transient, AGENTVERS, NULL);
#else
	(void) pmap_unset(transient, AGENTVERS);
#endif "SVR4"
}
