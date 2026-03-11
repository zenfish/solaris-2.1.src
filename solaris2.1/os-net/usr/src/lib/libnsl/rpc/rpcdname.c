
#ident	"@(#)rpcdname.c	1.9	92/07/14 SMI"

/*
 * Copyright (c) 1986-1991 by Sun Microsystems Inc.
 */

#if !defined(lint) && defined(SCCSIDS)
static char sccsid[] = "@(#)rpcdname.c 1.2 89/03/10 Copyr 1989 Sun Micro";
#endif

/*
 * rpcdname.c
 * Gets the default domain name
 */
#include <sys/types.h>
#include <rpc/trace.h>

extern char *strdup();
static char *default_domain = 0;

static char *
get_default_domain()
{
	char temp[256];

	trace1(TR_get_default_domain, 0);
	if (default_domain) {
		trace1(TR_get_default_domain, 1);
		return (default_domain);
	}
	if (getdomainname(temp, sizeof (temp)) < 0) {
		trace1(TR_get_default_domain, 1);
		return (0);
	}
	if ((int) strlen(temp) > 0) {
		default_domain = strdup(temp);
	}
	trace1(TR_get_default_domain, 1);
	return (default_domain);
}

/*
 * This is a wrapper for the system call getdomainname which returns a
 * ypclnt.h error code in the failure case.  It also checks to see that
 * the domain name is non-null, knowing that the null string is going to
 * get rejected elsewhere in the yp client package.
 */
int
__rpc_get_default_domain(domain)
	char **domain;
{
	trace1(TR___rpc_get_default_domain, 0);
	if ((*domain = get_default_domain()) != 0) {
		trace1(TR___rpc_get_default_domain, 1);
		return (0);
	}
	trace1(TR___rpc_get_default_domain, 1);
	return (-1);
}
