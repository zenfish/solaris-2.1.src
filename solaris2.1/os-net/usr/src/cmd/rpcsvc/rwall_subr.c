#pragma ident	"@(#)rwall_subr.c	1.5	92/07/17 SMI" 

/*
 * rwall_subr.c
 *	The server procedure for rwalld
 * 
 * Copyright (c) 1984 by Sun Microsystems, Inc.
 */

#include <rpc/rpc.h>
#include <stdio.h>
#include <rpcsvc/rwall.h>

static char *oldmsg;
extern char *strdup();

void *
wallproc_wall_1(argp, clnt)
	wrapstring *argp;
	CLIENT *clnt;
{
	static char res;
	char *msg;
	FILE *fp;

	msg = *argp;
	if ((oldmsg == (char *) 0) || (strcmp (msg, oldmsg))) {
		fp = popen("/usr/sbin/wall", "w");
		fprintf(fp, "%s", msg);
		(void) pclose(fp);
		if (oldmsg)
			free(oldmsg);
		oldmsg = strdup(msg);
	}
	return ((void *)&res);
}
