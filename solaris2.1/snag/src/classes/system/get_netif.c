#ident "@(#)get_netif.c 1.10 92/05/27 SMI"

/*************************************

 OBSOLETE - functionality promoted
 from a subroutine to a method

 name changed slightly in the process,
 see get_best_net_if.c

 this module should disappear from
 the tree entirely soon

*************************************/

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */


/*
 * get_best_server_netif
 *
 * Procedure to find the best possible network interface
 * to serve the new diskless clients.
 *
 * There are three scenarios:
 *
 * 1) an IP address is provided as input. Use this one
 *    and do no further checking.
 *
 * 2) No IP address was provided as input, and there is
 *    only one network interface. Use it.
 *
 * 3) No IP address was provided as input, and there are
 *    more than one network interfaces to chose from.
 *    Figure out the best one to use based on the
 *    client's and server's IP addresses. If we can't
 *    figure out a best fit, return nothing.
 */

#include <stdio.h>
#include <sys/param.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include "cl_system_parms.h"
#include "system_impl.h"
#include "cl_database_parms.h"


static int check_server(char *servername, char *netifname,
    char *namingserv, char *domainname);
static int check_client(char **servername, char *netifname,
    char *clientipaddr, char *namingserv, char *domainname);

char *
get_best_server_netif(char **servername, char *clientipaddr,
    char *namingserv, char *domainname)
{
	Adm_data *inargs, *outargs;
	int err, rc;
	Adm_error *errbuf;
	Adm_arg *argp;
	int i = 0;
	char *netif;
	int netflag;

	/*
	 * This whole problem stems from the field's report
	 * that if the server has more than one network
	 * interface, and the diskless client is actually
	 * on the subnet connected to the 2nd network
	 * interface, there is a 70% performance hit
	 * due to the server's internal routing of all
	 * packets. (4.x add_client automatically
	 * specified the 0th hostname in the client's
	 * bootparam entry.)
	 *
	 * It was thought that only the 0th network
	 * interface could be used for diskless
	 * clients because the SYS_RARP daemon was
	 * only running on the 0th network interface.
	 *
	 * We take care of this problem as well by
	 * making sure the SYS_RARP daemon is running on
	 * the proper network interface. (This check
	 * is done by the check_server_status submethod.)
	 */

#ifdef DEBUG
fflush(stdout);
printf("entering get_best_server_netif(&\"%s\", \"%s\", \"%s\", \"%s\"\n",
    *servername ? *servername : "(null)",
    clientipaddr, namingserv, domainname);
fflush(stdout);
#endif

	if ((servername == NULL) || (*servername == NULL)
	    || (strlen(*servername) == 0)) 
		return(NULL);

	inargs = adm_args_newh();

	rc = adm_perf_method(SYS_GET_NET_IF_NAMES_MTHD, inargs,
			&outargs, &errbuf,
			ADM_CLASS, SYS_CLASS,
			ADM_HOST, *servername,
			ADM_ENDOPTS);

	if (rc != ADM_SUCCESS) {
#ifdef DEBUG
fflush(stdout);
printf("get_net_if_names returned perf=%d, code=%d, msg=\"%s\"\n",
    rc, errbuf->code, errbuf->message);
fflush(stdout);
#endif
		adm_err_freeh(errbuf);
		return ((char *) NULL);
	}
	adm_err_freeh(errbuf);		/* free errbuf handle */
	adm_args_freeh(inargs);

	/*
	 * first, make sure we did get some values back from method.
	 * If no values returned, system has no network interfaces ?!?
	 */
	if ((adm_args_htype(outargs) & ADM_FORMATTED) == 0) {
		adm_args_freeh(outargs);
		return ((char *) NULL);
	}
	adm_args_reset(outargs);	/* reset output handle */

	while (1) {
		adm_args_geta(outargs, SYS_NETIF_PAR, ADM_STRING, &argp);

		if (strcmp(argp->valuep, SYS_VAL_NETIF_LOOPBACK) != 0) {
			i++;	/* keep count of # of network interfaces */

			if ((*servername != (char *)NULL) && **servername) {
				netflag = check_server(*servername, argp->valuep,
				    namingserv, domainname);
				if (netflag == SYS_RET_SERVERNAME_FOUND) {
					break;
				}
			} else {
				netflag = check_client(servername, argp->valuep,
				    clientipaddr, namingserv, domainname);
				if (netflag == SYS_RET_CLIENT_MATCH) {
					break;
				}
			}
		}

		if ((err = adm_args_nextr(outargs)) == ADM_ERR_ENDOFTABLE) {
			if (i <= 1) {	/* only one interface, use it */
				netif = strdup(argp->valuep);
				adm_args_freeh(outargs);
				return (netif);
			} else {
				adm_args_freeh(outargs);
				return ((char *) NULL);
			}
		}
	}
	netif = strdup(argp->valuep);
	adm_args_freeh(outargs);

	return (netif);
}


static int
check_server(char *servername, char *netifname,
    char *namingserv, char *domainname)
{
	Adm_data *inargs, *outargs;
	int err, rc;
	Adm_error *errbuf;
	Adm_arg *argp;
	char *ipaddr;

	inargs = adm_args_newh();
	adm_args_puta(inargs, SYS_NETIF_PAR, ADM_STRING,
			strlen(netifname), netifname);

	rc = adm_perf_method(SYS_GET_NET_IF_IP_ADDR_MTHD, inargs,
			&outargs, &errbuf,
			ADM_CLASS, SYS_CLASS,
			ADM_HOST, servername,
			ADM_ENDOPTS);

	adm_args_freeh(inargs);
	if (rc != ADM_SUCCESS) {
		adm_args_freeh(outargs);	
		adm_err_freeh(errbuf);
		return (SYS_RET_NO_SERVERNAME_FOUND);
	}
	adm_err_freeh(errbuf);

	if ((adm_args_htype(outargs) & ADM_FORMATTED) == 0) {
		adm_args_freeh(outargs);	
		return (SYS_RET_NO_SERVERNAME_FOUND);
	}
	adm_args_reset(outargs);
	err = adm_args_geta(outargs, SYS_IPADDR_PAR, ADM_STRING, &argp);
	ipaddr = strdup(argp->valuep);
	adm_args_freeh(outargs);

	inargs = adm_args_newh();
	adm_args_puta(inargs, DB_NAMESERVICE_PAR, ADM_STRING,
			strlen(namingserv), namingserv);
	adm_args_puta(inargs, DB_DOMAIN_PAR, ADM_STRING,
			strlen(domainname), domainname);
	adm_args_puta(inargs, DB_IPADDR_PAR, ADM_STRING,
			strlen(ipaddr), ipaddr);

	rc = adm_perf_method(DB_GET_HOSTS_MTHD, inargs,
			&outargs, &errbuf,
			ADM_CLASS, DB_CLASS,
			ADM_HOST, servername,
			ADM_ENDOPTS);

	adm_args_freeh(inargs);
	if (rc != ADM_SUCCESS) {
		adm_args_freeh(outargs);	
		adm_err_freeh(errbuf);
		return (SYS_RET_NO_SERVERNAME_FOUND);
	}
	adm_err_freeh(errbuf);

	if (((adm_args_htype(outargs) & ADM_FORMATTED) == 0)
	    || ((adm_args_geta(outargs, DB_SRCH_RES_PAR, ADM_STRING, &argp) == ADM_SUCCESS) 
	      && (strcmp(argp->valuep, DB_VAL_SRCH_NOTFOUND) == 0))) {
		adm_args_freeh(outargs);
		return (SYS_RET_NO_SERVERNAME_FOUND);
	}

	adm_args_reset(outargs);
	err = adm_args_geta(outargs, DB_HOSTNAME_PAR, ADM_STRING, &argp);
	adm_args_freeh(outargs);

	if (strcmp(servername, argp->valuep) == 0) {
		return (SYS_RET_SERVERNAME_FOUND);
	} else {
		return (SYS_RET_NO_SERVERNAME_FOUND);
	}
}


static int
check_client(
		char **servername,
		char *netifname,
		char *clientipaddr,
		char *namingserv,
		char *domainname)
{
	Adm_data *inargs, *outargs;
	int err, rc;
	Adm_error *errbuf;
	Adm_arg *argp;
	char *ipaddr;
	char *netmask;
	long server_inet;
	long client_inet;
	long netmask_inet;

	inargs = adm_args_newh();
	adm_args_puta(inargs, SYS_NETIF_PAR, ADM_STRING,
			strlen(netifname), netifname);

	rc = adm_perf_method(SYS_GET_NET_IF_IP_ADDR_MTHD, inargs,
			&outargs, &errbuf,
			ADM_CLASS, SYS_CLASS,
			ADM_HOST, *servername,
			ADM_ENDOPTS);

	adm_args_freeh(inargs);
	if (rc != ADM_SUCCESS) {
		adm_args_freeh(outargs);
		adm_err_freeh(errbuf);
		return (SYS_RET_NO_CLIENT_MATCH);
	}
	adm_err_freeh(errbuf);

	if ((adm_args_htype(outargs) & ADM_FORMATTED) == 0) {
		adm_args_freeh(outargs);
		return (SYS_RET_NO_CLIENT_MATCH);
	}
	adm_args_reset(outargs);
	err = adm_args_geta(outargs, SYS_IPADDR_PAR, ADM_STRING, &argp);
	ipaddr = strdup(argp->valuep);
	adm_args_freeh(outargs);

	inargs = adm_args_newh();
	adm_args_puta(inargs, SYS_NETIF_PAR, ADM_STRING,
			strlen(netifname), netifname);

	rc = adm_perf_method(SYS_GET_NET_IF_IP_NETMASK_MTHD, inargs,
			&outargs, &errbuf,
			ADM_CLASS, SYS_CLASS,
			ADM_HOST, *servername,
			ADM_ENDOPTS);

	adm_args_freeh(inargs);

	if (rc != ADM_SUCCESS) {
		adm_args_freeh(outargs);
		adm_err_freeh(errbuf);
		return (SYS_RET_NO_CLIENT_MATCH);
	}

	adm_err_freeh(errbuf);

	if ((adm_args_htype(outargs) & ADM_FORMATTED) == 0) {
		adm_args_freeh(outargs);
		return (SYS_RET_NO_CLIENT_MATCH);
	}

	adm_args_reset(outargs);
	err = adm_args_geta(outargs, SYS_NETMASK_PAR, ADM_STRING, &argp);
	netmask = strdup(argp->valuep);
	adm_args_freeh(outargs);

	server_inet = inet_addr(ipaddr);
	client_inet = inet_addr(clientipaddr);
	netmask_inet = inet_addr(netmask);

	if ((server_inet & netmask_inet) !=
			(client_inet & netmask_inet)) {
		return (SYS_RET_NO_CLIENT_MATCH);
	}

	inargs = adm_args_newh();
	adm_args_puta(inargs, DB_NAMESERVICE_PAR, ADM_STRING,
			strlen(namingserv), namingserv);
	adm_args_puta(inargs, DB_DOMAIN_PAR, ADM_STRING,
			strlen(domainname), domainname);
	adm_args_puta(inargs, DB_IPADDR_PAR, ADM_STRING,
			strlen(ipaddr), ipaddr);

	rc = adm_perf_method(DB_GET_HOSTS_MTHD, inargs,
			&outargs, &errbuf,
			ADM_CLASS, DB_CLASS,
			ADM_HOST, *servername,
			ADM_ENDOPTS);

	adm_args_freeh(inargs);

	if (rc != ADM_SUCCESS) {
		adm_args_freeh(outargs);
		adm_err_freeh(errbuf);
		return (SYS_RET_NO_CLIENT_MATCH);
	}
	adm_err_freeh(errbuf);

	if (((adm_args_htype(outargs) & ADM_FORMATTED) == 0)
	    || ((adm_args_geta(outargs, DB_SRCH_RES_PAR, ADM_STRING, &argp) == ADM_SUCCESS) 
	      && (strcmp(argp->valuep, DB_VAL_SRCH_NOTFOUND) == 0))) {
		adm_args_freeh(outargs);
		return (SYS_RET_NO_CLIENT_MATCH);
	}
	adm_args_reset(outargs);

	err = adm_args_geta(outargs, DB_HOSTNAME_PAR, ADM_STRING, &argp);
	*servername = strdup(argp->valuep);
	adm_args_freeh(outargs);
	return (SYS_RET_CLIENT_MATCH);
}
