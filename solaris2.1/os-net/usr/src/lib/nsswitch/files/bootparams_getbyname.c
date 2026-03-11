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
#include <nsswitch.h>

static char *bootparams = "/etc/bootparams";

#ifndef PIC
#define _bootparams_getbyname files_bootparams_getbyname
#endif


int
_bootparams_getbyname(errp, host, linebuf, maxline)
	int *errp;
	char *host;
	char *linebuf;
	int maxline;
{
	char buf[512];
	FILE *f;
	char *cp;
	int n;
	
	/* test host and linebuf for null string?  Test maxline for > 0? */

	if ((f = fopen(bootparams, "r")) == NULL) {
		*errp = __NSW_UNAVAIL;
		return (*errp);
	}

	while (fgets(buf, sizeof(buf), f) != (char *) 0) {
		/* read continuation lines */
		while (((n = strlen(buf)) >= 2) &&
		       (n < sizeof(buf)) &&
		       (buf[n - 1] == '\n') &&
		       (buf[n - 2] == '\\')) {
			cp = fgets(&buf[n - 2], sizeof(buf) - n + 2, f);
			if (cp == (char *) 0) {
				buf[n - 2] = '\0';
				break;
			}
		}
			
		/* shave off the newline */
		if ((cp = strchr(buf, (int) '\n')) != (char *) 0)
			*cp = '\0';

		/* ignore everything after the comment character */
		if ((cp = strchr(buf, (int) '#')) != (char *) 0)
			*cp = '\0';

		if (strncasecmp(buf, host, strlen(host)) == 0) {
			/* match - find the start of the data */
			if ((n = strcspn(buf, "\n\t ")) > 0) {
				cp = &buf[n];
				if ((n = strspn(cp, "\n\t ")) > 0) {
					cp += n;
					strncpy(linebuf, cp, maxline);
				} else
					*linebuf = '\0';
			} else
				*linebuf = '\0';
			fclose(f);
			*errp = __NSW_SUCCESS;
			return(*errp);
		}
	}

	/* didn't find a match */
	fclose(f);
	*errp = __NSW_NOTFOUND;
	return (*errp);
}
