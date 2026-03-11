#ifndef lint
static  char sccsid[] = "@(#)cal_svc_main.c 2.2 91/02/25 Copyr 1991 Sun Microsystems, Inc.";
#endif

/* 	cal_svc_main.c */


#include <stdio.h>
#include <rpc/rpc.h>
#include <sys/signal.h>
#include "cal_rpc.h"

extern int pnum;
extern char *hostname;
int docallback();


int
docallback()
{
       int ans;

	if (pnum==0) {
		fprintf(stderr, "no callback registered\n");
		alarm(5);
		return;
	}
	ans = callrpc(hostname, pnum, 1, 1, xdr_void, 0,
               xdr_void, 0);
	if (ans != 0) {
               fprintf(stderr, "server: ");
               clnt_perrno(ans);
               fprintf(stderr, "\n");
       }
}

server_main()
{
        SVCXPRT *transp;

        (void)pmap_unset(TESTPROG, TESTVERS);

        transp = svcudp_create(RPC_ANYSOCK);
        if (transp == NULL) {
                (void)fprintf(stderr, "cannot create udp service.\n");
                exit(1);
        }
        if (!svc_register(transp, TESTPROG, TESTVERS, testprog_svc_1, IPPROTO_UDP)) {
                (void)fprintf(stderr, "unable to register (TESTPROG, TESTVERS, udp).\n");
                exit(1);
        }
 
        transp = svctcp_create(RPC_ANYSOCK, 0, 0);
        if (transp == NULL) {
                (void)fprintf(stderr, "cannot create tcp service.\n");
                exit(1);
        }
        if (!svc_register(transp, TESTPROG, TESTVERS, testprog_svc_1, IPPROTO_TCP)) {
                (void)fprintf(stderr, "unable to register (TESTPROG, TESTVERS, tcp).\n");
                exit(1);
        }
	signal(SIGALRM, docallback);
	alarm(10);
        svc_run();
        (void)fprintf(stderr, "svc_run returned\n");
        exit(1);
}

