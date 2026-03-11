
/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
 */

/*
 *	File:		name_service.c
 *
 *	Description:	This file contains the routines needed to prompt
 *			the user naming service information.
 */

#pragma	ident	"@(#)name_service.c	1.16	92/03/18 SMI"

#include <menu.h>
#include <form.h>
#include <string.h>
#include <ctype.h>
#include <netdb.h>
#include <netdir.h>
#include <malloc.h>
#include <stdio.h>
#include <sys/types.h>
#include <arpa/nameser.h>
#include <netinet/in.h>
#include <rpc/rpc.h>
#include <arpa/inet.h>
#include "sysidtool.h"

extern bool_t xdr_ypdomain_wrap_string();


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
		if (!isspace( (int) *(char *)(cp - 1))) {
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
		if (!isspace( (int) *(char *)(cp - 1))) {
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


/*
 * valid_domainname:
 *
 *	ETI validation routine for checking the validity of a domainname.
 *	We only check for a non-null domainname.
 */

static
int 
#ifdef __STDC__

valid_domainname(FIELD *f, char *arg)

#else

valid_domainname(f, arg)
	FIELD *f;
	char *arg;

#endif
{
	char *domain;
	char *dom_buf;
	char error[512];
	char *cp;
	int l;

	/*
	 * Get the field value and remove leading and trailing spaces.
	 */

	dom_buf = strdup(field_buffer(f, 0));
	for (domain = dom_buf; *domain != NULL; domain++) {
		if (!isspace( (int) *domain )) {
			break;
		}
	}
	for (cp = (char *) (domain + strlen(domain) ); cp > domain; cp--) {
		if (!isspace( (int) *(char *)(cp - 1) )) {
			break;
		}
	}
	*cp = NULL;

	/*
	 * Validate the domainname.
	 */

	l = strlen(domain);
	if ((l < 1) || (l >= MAXDNAME)) {
		sprintf(error, MSG(DOMAIN_LENGTH), 1, MAXDNAME - 1);
		DISPLAY_ERR(error);
		free(dom_buf);
		return(FALSE);
	}

	free(dom_buf);
	return (TRUE);
}


/*
 * prompt_name_service:
 *
 *	This routine is the client interface routine used for
 *	retrieving the desired naming service to be used.
 *	menu of possible naming services is presented.
 *
 *	Input:  pointer to character buffer in which to place
 *		the internal token indicating the selected
 *		naming service.
 *
 *		pointer to an integer holding the default menu
 *		item number.  This integer is updated to the
 *		user's actual selection.
 */

void
#ifdef __STDC__

prompt_name_service(
	char	*name_service,
	int	*ns_itemp)

#else

prompt_name_service(name_service, ns_itemp)
	char	*name_service;
	int	*ns_itemp;

#endif

{
	Menu_desc	name_services[3];

	name_services[0].msgid = TAG(NIS_VERSION_3);
	name_services[0].token = MSG(NIS_VERSION_3);
	name_services[1].msgid = TAG(NIS_VERSION_2);
	name_services[1].token = MSG(NIS_VERSION_2);
	name_services[2].msgid = TAG(NO_NAMING_SERVICE);
	name_services[2].token = MSG(NIS_NONE);

	*ns_itemp = do_menu(TAG(PLEASE_ENTER_NAMING_SERVICE), name_services,
		sizeof (name_services) / sizeof (Menu_desc), *ns_itemp);

	strcpy(name_service, name_services[*ns_itemp].token);

}

/*
 * prompt_nis_service:
 *
 *	This routine is the client interface routine used for
 *	retrieving the desired naming service to be used.
 *	Same as above routine, except "none" is not an option.
 *
 *	Input:  pointer to character buffer in which to place
 *		the internal token indicating the selected
 *		naming service.
 */

void
#ifdef __STDC__

prompt_nis_service(
	char	*name_service)

#else

prompt_name_service(name_service)
	char	*name_service;

#endif

{
	int		n;
	Menu_desc	nis_services[2];

	nis_services[0].msgid = TAG(NIS_VERSION_3);
	nis_services[0].token = MSG(NIS_VERSION_3);
	nis_services[1].msgid = TAG(NIS_VERSION_2);
	nis_services[1].token = MSG(NIS_VERSION_2);

	n= do_menu(TAG(PLEASE_ENTER_NAMING_SERVICE), nis_services,
		sizeof (nis_services) / sizeof (Menu_desc), 0);

	strcpy(name_service, nis_services[n].token);

}


/*
 * prompt_domain:
 *
 *	This routine is the client interface routine used for
 *	retrieving the name of the domain the installing system
 *	join.  The user is prompted to enter the name of the domain.
 *
 *	Input:  pointer to character buffer in which to place
 *		the entered domain name.
 */

static	Field_desc	domains[] = {
	{TAG(DOMAIN_NAME),  NULL, 32, MAX_DOMAINNAME, -1, -1, O_STATIC | O_AUTOSKIP | O_NULLOK | O_PASSOK, valid_domainname},
};

void
#ifdef __STDC__
prompt_domain(
	char	*domain)

#else

prompt_domain(domain)
	char	*domain;

#endif
{
	domains[0].value = domain;

	(void) do_form(TAG(PLEASE_ENTER_DOMAIN_NAME), domains,
		sizeof (domains) / sizeof (Field_desc), 0, NULL);
}


/*
 * prompt_broadcast:
 *
 *	This routine is the client interface routine used
 *	to determine if the naming server should be located
 *	using a broadcast, or should be explicitly named by
 *	the client.
 *
 *	Input:  pointer to character buffer in which to place
 *		the internal token indicating the selection.
 *
 *		pointer to an integer holding the default menu
 *		item number.  This integer is updated to the
 *		user's actual selection.
 */

void
#ifdef __STDC__

prompt_broadcast(
	char	*bcast,
	int	*bc_itemp)

#else

prompt_broadcast(bcast, bc_itemp)
	char	*bcast;
	int	*bc_itemp;

#endif

{
	Menu_desc	location[2];

	location[0].msgid = TAG(BROADCAST);
	location[0].token = MSG(BROADCAST);
	location[1].msgid = TAG(SPECNAME);
	location[1].token = MSG(SPECNAME);

	*bc_itemp = do_menu(TAG(PLEASE_ENTER_LOCATION_PREFERENCE), location,
		sizeof (location) / sizeof (Menu_desc), *bc_itemp);

	strcpy(bcast, location[*bc_itemp].token);

}

/*
 * prompt_save_NIS:
 *
 *	This routine is the client interface routine used for
 *	asking the user whether or not the system parameters
 *	should be saved under NIS.
 *
 *	Input:  Address of an integer holding the default menu
 *		item number.  This integer will be updated to the
 *		user's actual selection.
 *
 *	Returns: 1 if it should be saved, otherwise 0.
 */

static	Menu_desc	save_params[] = {
	{TAG(NO_DONT_SAVE_PARAMS_TO_NIS),	NULL},
	{TAG(YES_SAVE_PARAMS_TO_NIS),		NULL},
};

int
#ifdef __STDC__

prompt_save_NIS(int *save_itemp)

#else

prompt_save_NIS(save_itemp)
	int *save_itemp;

#endif
{
	*save_itemp = do_menu(TAG(SAVE_PARAMS_TO_NIS), save_params,
		sizeof (save_params) / sizeof (Menu_desc), *save_itemp);

	switch (save_params[*save_itemp].msgid) {

	case TAG(YES_SAVE_PARAMS_TO_NIS):
		return (1);

	case TAG(NO_DONT_SAVE_PARAMS_TO_NIS):
	default :
		return (0);
	}

}



/*
 * prompt_nisservers:
 *
 *	This routine is the client interface routine
 *	used for retrieving the hostnames and IP addresses of the NIS servers.
 *
 *	Input:	pointers to character buffers in which to place the
 *		values for the servername and server address
 */

static Field_desc	serverinfo[] = {
	{TAG(SERVERNAME),  NULL, 32, MAX_HOSTNAME, -1, -1, O_STATIC | O_AUTOSKIP | O_NULLOK | O_PASSOK, valid_hostname},
	{TAG(SERVER_ADDR), NULL, 16, MAX_IPADDR,   -1, -1, O_STATIC | O_AUTOSKIP | O_NULLOK | O_PASSOK, valid_host_ip_addr},
};

void
#ifdef __STDC__

prompt_nisservers(
	char	*servername,
	char	*server_addr)

#else

prompt_nisservers (servername, server_addr)
	char	*servername;
	char	*server_addr;

#endif

{
	Field_desc	*d = &serverinfo[0];

	serverinfo[0].value = servername;
	serverinfo[1].value = server_addr;

	(void) do_form(TAG(PLEASE_ENTER_NIS_SERVERS), d,
		sizeof (serverinfo) / sizeof (Field_desc), 0, NULL);
}

/*
 * prompt_bad_nis:
 *
 */

#ifdef __STDC__

prompt_bad_nis(
	char	*prompt)

#else

prompt_bad_nis(prompt)
	char	*prompt;

#endif

{
	int pick=0;
	Menu_desc	location[2];

	location[0].msgid = TAG(CONTINUE);
	location[0].token = MSG(CONTINUE);
	location[1].msgid = TAG(REPROMPT);
	location[1].token = MSG(REPROMPT);

	pick = do_menu2(prompt, location,
		sizeof (location) / sizeof (Menu_desc), 0);

	return(pick);
}


/* 
 * bcast_proc:
 *
 *	Collects replies from name service location broadcasts.
 *	Sets ns_located to B_TRUE when a reply is received from
 *	a server that will service the domain.
 */

static boolean_t ns_located;	/* Name server located? */

char name_server_name[128];

static
bool_t
bcast_proc(res, who, nc)
	caddr_t *res;		/* result (ignored)	*/
	struct netbuf *who;	/* address of sender	*/
	struct netconfig *nc;	/* transport of sender	*/
{
	char *uaddr;
	int x;
	struct nd_hostservlist *hs;

	ns_located = B_TRUE;
	if ((x = netdir_getbyaddr(nc, &hs, who)) == ND_OK)
		strcpy(name_server_name, hs->h_hostservs->h_host);
	else {
		uaddr = (char *)taddr2uaddr(nc, who);
		if (uaddr) strcpy(name_server_name, uaddr);
		else name_server_name[0] = '\0';
	}
#ifdef DEBUG
	printf("NS responded: %s\n", name_server_name);
#endif
	return(1);
}


/*
 * autobind:
 *
 *	Determine the name service in use on the network by
 *	broadcasting to locate a server.  Selected name
 *	services in order of preference:
 *
 *		NIS Version 3  (i.e. NIS+)
 *		NIS Version 2
 *		NIS Version 1 
 *
 *	If successful, this routine returns B_TRUE and
 *	sets nstype to the name service selected.  If no
 *	name service is found, this routine returns B_FALSE.
 */


/* NIS protocols to try - in order of preference */
static struct {
	u_long	  prog;
	u_long	  vers;
	u_long    proc;
	int	  msgid;
	boolean_t specify_domain;
} ns_protos[] = {
	{ 100300, 3, 0, TAG(NIS_VERSION_3), B_FALSE },
	{ 100004, 2, 2, TAG(NIS_VERSION_2), B_TRUE },
	{ 100004, 1, 2, TAG(NIS_VERSION_2), B_TRUE },
	{ 0, 0}
};

static int proto_index;	/* Protocol currently being tried */

int
#ifdef __STDC__

autobind(char *domain, char *nstype)

#else

autobind(domain, nstype)
	char *domain;
	char *nstype;

#endif
{
	enum clnt_stat rpc_stat;
	
	ns_located = B_FALSE;
	for (proto_index = 0; ns_protos[proto_index].prog; proto_index++) {
		rpc_stat = rpc_broadcast(ns_protos[proto_index].prog,
				ns_protos[proto_index].vers,
				ns_protos[proto_index].proc, 
				(ns_protos[proto_index].specify_domain ?
					xdr_ypdomain_wrap_string : xdr_void),
				(ns_protos[proto_index].specify_domain ?
					(caddr_t) &domain : NULL),
				xdr_void, (char *)NULL, 
				(resultproc_t) bcast_proc, "udp");
		if ((rpc_stat != RPC_SUCCESS) && (rpc_stat != RPC_TIMEDOUT)) {
			break;
		}
		if (ns_located) {
			break;
		}
	}
	if (ns_located) {
		strcpy(nstype, SYSID_MSGS(ns_protos[proto_index].msgid));
		return(B_TRUE);
	} else {
		return(B_FALSE);
	}
}

