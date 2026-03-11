/*
 *	bootparams_getbyname.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)bootparams_getbyname.c	1.3	92/07/14 SMI"

#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <rpcsvc/ypclnt.h>
#include <nsswitch.h>


#ifndef PIC
#define _bootparams_getbyname nis_bootparams_getbyname
#endif


int
_bootparams_getbyname(errp, host, linebuf, maxline)
	int *errp;
	char *host;
	char *linebuf;
	int maxline;
{
	char *domain;
	int reason;
	char *map = "bootparams";
	char *client_entry;
	int client_entry_len;

	/* 
	 * We assume that the front end library has checked the arguments
	 * for validity.
	 */

	yp_get_default_domain(&domain);
	
	reason = yp_match(domain, map, host, strlen(host), &client_entry,
			  &client_entry_len);
	if (reason != 0) {
		*errp = switch_err (reason);
		return (*errp);
	} else {
		strncpy (linebuf, client_entry, maxline);
		free(client_entry);
		*errp = __NSW_SUCCESS;
		return(*errp);
	}
}
