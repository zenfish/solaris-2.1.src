
/*
 * Copyright (c) 1986-1991 by Sun Microsystems Inc.
 */
#pragma ident	"@(#)svc_run.c	1.9	92/07/20 SMI" 

/*
 * This is the rpc server side idle loop
 * Wait for input, call server program.
 */
#include <rpc/rpc.h>
#include <sys/errno.h>
#include <sys/poll.h>
#include <sys/types.h>
#include <rpc/trace.h>
#include <sys/syslog.h>

struct pollfd	svc_pollset[FD_SETSIZE];

void
svc_run()
{
	int nfds;
	int dtbsize = __rpc_dtbsize();
	int i;
	extern int errno;

	trace1(TR_svc_run, 0);
	for (;;) {
		/*
		 * Check whether there is any server fd on which we may
		 * to wait.
		 */
		nfds = __rpc_select_to_poll(dtbsize, &svc_fdset, svc_pollset);
		if (nfds == 0)
			break;	/* None waiting, hence quit */

		switch (i = poll(svc_pollset, nfds, -1)) {
		case -1:
			/*
			 * We ignore all errors, continuing with the assumption
			 * that it was set by the signal handlers (or any
			 * other outside event) and not caused by poll().
			 */
		case 0:
			continue;
		default:
			svc_getreq_poll(svc_pollset, i);
		}
	}
	trace1(TR_svc_run, 1);
}

/*
 *	This function causes svc_run() to exit by telling it that it has no
 *	more work to do.
 */
void
svc_exit()
{
	trace1(TR_svc_exit, 0);
	FD_ZERO(&svc_fdset);
	trace1(TR_svc_exit, 1);
}
