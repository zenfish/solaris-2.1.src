
/*
 * Copyright (c) 1986-1991 by Sun Microsystems Inc.
 */

#pragma ident	"@(#)rpc_td.c	1.4	90/02/13 SMI"

#if !defined(lint) && defined(SCCSIDS)
static char sccsid[] = "@(#)rpc_td.c 1.32 89/03/16 Copyr 1988 Sun Micro";
#endif

#include <stdio.h>
#include <rpc/rpc.h>
#include <rpc/trace.h>
#include <sys/errno.h>
#include <sys/tiuser.h>
#include <string.h>
#include <stropts.h>
#include <netinet/tcp.h>

#define	MAXOPTSIZE 64

__td_setnodelay(fd)
	int fd;
{
	static struct t_optmgmt t_optreq, t_optret;

	if (t_optreq.flags != T_NEGOTIATE) {
		int i = 1;
	struct opthdr *opt;

		t_optreq.flags = T_NEGOTIATE;
		t_optreq.opt.maxlen = MAXOPTSIZE;
		t_optreq.opt.buf = (char *) malloc(MAXOPTSIZE);
		opt = (struct opthdr *)(t_optreq.opt.buf);
		opt->name = TCP_NODELAY;
		opt->len = 4;
		opt->level = IPPROTO_TCP;
		(void) memcpy((caddr_t) (t_optreq.opt.buf +
				sizeof (struct opthdr)), &i, sizeof (int));
		t_optreq.opt.len = sizeof (struct opthdr) + sizeof (int);

		t_optret.opt.maxlen = MAXOPTSIZE;
		t_optret.opt.len = 0;
		t_optret.opt.buf = (char *) malloc(MAXOPTSIZE);
	}

	return (t_optmgmt(fd, &t_optreq, &t_optret));

}
