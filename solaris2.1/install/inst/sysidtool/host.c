
/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
 */

/*
 *	Name:		get_host.c
 *
 *	Description:	This file contains the routines needed to get the
 *			host name and host IP address.
 */

#pragma	ident	"@(#)host.c	1.9	92/02/27 SMI"

#include <stdio.h>
#include <string.h>
#include <form.h>
#include <ctype.h>
#include <netdb.h>
#include <malloc.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "sysidtool.h"


/*
 * valid_host_ip_addr:
 *
 *	ETI validation routine for checking the validity of a host
 *	IP address.  This routine is based on the one found in the
 *	libadmutil library of the administrative class hierarchy.
 */

#define valid_ip_fmt(ia, a, ap) (sscanf(ia, "%d.%d.%d.%d%n", &a[0], &a[1], &a[2], &a[3], ap) == 4)

static
int 
#ifdef __STDC__

valid_host_ip_addr(FIELD *f, char *arg)

#else

valid_host_ip_addr(f, arg)
	FIELD *f;
	char *arg;

#endif
{
	char *ip_addr;
	char *ip_buf;
	int aa[4];
	struct in_addr ia;
	int net, local;
	int nbytes;
	char *cp;
	int i;

	/*
	 * Get the field value and remove leading and trailing spaces.
	 */

	ip_buf = strdup(field_buffer(f, 0));
	for (ip_addr = ip_buf; *ip_addr != NULL; ip_addr++) {
		if (!isspace( (int) *ip_addr )) {
			break;
		}
	}
	for (cp = (char *) (ip_addr + strlen(ip_addr) ); cp > ip_addr; cp--) {
		if (!isspace( (int) *(char *)(cp - 1) )) {
			break;
		}
	}
	*cp = NULL;

	/*
	 * Validate the IP address.
	 */

	if ((valid_ip_fmt(ip_addr, aa, &nbytes)) && (nbytes == strlen(ip_addr))) {
		for (i = 0; i < 4; i++)
			if (aa[i] >= 255) {
				DISPLAY_ERR(MSG(MAX_IP_PART));
				free(ip_buf);
				return (FALSE);
			}
		ia.s_addr = inet_addr(ip_addr);
		net = inet_netof(ia);
		local = inet_lnaof(ia);
		if ((net > INADDR_ANY) && (net < INADDR_BROADCAST) &&
		    (local > INADDR_ANY) && (local < INADDR_BROADCAST)) {
			free(ip_buf);
			return (TRUE);
		}
		DISPLAY_ERR(MSG(IP_NOT_IN_RANGE));
	} else {
		DISPLAY_ERR(MSG(FOUR_PART_IP_ADDR));
	}

	free(ip_buf);
	return (FALSE);
}


/*
 * valid_hostname:
 *
 *	ETI validation routine for checking the validity of a hostname.
 *	Ensure that a hostname is compliant with RFC 952+1123.  Summary:
 *      Hostname must be less than MAXHOSTNAMELEN and greater than 1 char
 *	in length.  Must contain only alphanumerics plus '-', and may not
 *	begin or end with '-'.
 *	
 *	This routine is based on the one found in the libadmutil library
 *	of the administrative class hierarchy.
 */

static
int 
#ifdef __STDC__

valid_hostname(FIELD *f, char *arg)

#else

valid_hostname(f, arg)
	FIELD *f;
	char *arg;

#endif
{	
	char *hostname;
	char *host_buf;
	char str[MAXHOSTNAMELEN];
	char error[512];
	char *cp;
	int l;

	/*
	 * Get the field value and remove leading and trailing spaces.
	 */

	host_buf = strdup(field_buffer(f, 0));
	for (hostname = host_buf; *hostname != NULL; hostname++) {
		if (!isspace( (int) *hostname )) {
			break;
		}
	}
	for (cp = (char *) (hostname + strlen(hostname) ); cp > hostname; cp--) {
		if (!isspace( (int) *(char *)(cp - 1) )) {
			break;
		}
	}
	*cp = NULL;

	/*
	 * Validate the hostname.
	 */

	if (((l = strlen(hostname)) >= sizeof(str)) || (l < 2)) {
		sprintf(error, MSG(HOST_LENGTH), 2, sizeof(str) - 1);
		DISPLAY_ERR(error);
		free(host_buf);
		return(FALSE);
	}
	if ((sscanf(hostname, "%[0-9a-zA-Z-.]", str) != 1) ||
	    (strcmp(str, hostname) != 0)) {
		DISPLAY_ERR(MSG(HOST_CHARS));
		free(host_buf);
		return(FALSE);
	}
	if ((*hostname == '-') || (hostname[l-1] == '-')) {
		DISPLAY_ERR(MSG(HOST_MINUS));
		free(host_buf);
		return(FALSE);
	}

	free(host_buf);
	return (TRUE);
}

static	Field_desc	host_info[] = {
	{TAG(IP_ADDRESS), NULL,  15,  MAX_IPADDR,    -1,  -1,  O_AUTOSKIP | O_NULLOK | O_PASSOK, valid_host_ip_addr},
	{TAG(HOST_NAME),  NULL,  32,  MAX_HOSTNAME,  -1,  -1,  O_STATIC | O_AUTOSKIP | O_NULLOK | O_PASSOK, valid_hostname},
};


/*
 * prompt_hostIP:
 *
 * 	This routine is the client interface routine used for
 *	retrieving the host IP address from the user.
 *
 *	Input:  pointer to character buffer in which to place
 *		the IP address.
 */

void
#ifdef __STDC__

prompt_hostIP(
	char	*ip_address)

#else

prompt_hostIP(ip_address)
	char	*ip_address;

#endif

{
	host_info[0].value = ip_address;

	(void) do_form(TAG(PLEASE_ENTER_IP_ADDRESS), &host_info[0], 1, 0, NULL);
}





/*
 * prompt_hostname:
 *
 * 	This routine is the client interface routine used for
 *	retrieving the host name from the user.
 *
 *	Input:  pointers to character buffer in which to place
 *		the host name.
 */

void
#ifdef __STDC__

prompt_hostname(
	char	*hostname)

#else

prompt_hostname(hostname)
	char	*hostname;
#endif

{
	host_info[1].value = hostname;

	(void) do_form(TAG(PLEASE_ENTER_HOSTNAME), &host_info[1], 1, 0, NULL);
}
