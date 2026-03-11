#ifndef lint
static  char sccsid[] = "@(#)get_net_if_ip_netmask.c 1.4 92/05/27 SMI";
#endif

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#include <sys/types.h>
#include <sys/socket.h>
#include <sys/sockio.h>
#include <net/if.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"

#define METHOD_NAME	GET_NET_IF_IP_NETMASK_MTHD

main()
{
        int sd;			/* socket descriptor */
	struct ifreq ifr;	/* interface request block */
	Adm_arg *argp;
	char *ipaddr;
	struct sockaddr_in *sinp;

	adm_init();	/* give framework a hook */

	/*
	 * Get the interface name from the input arguments
	 */
	if (adm_args_geti(NETIF_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, NETIF_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

       	sd = socket(AF_INET, SOCK_DGRAM, 0);
       	if (sd < 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME,
		    "socket", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	strcpy(ifr.ifr_name, argp->valuep);
       	if (ioctl(sd, SIOCGIFNETMASK, (char *) &ifr) < 0) { 
		(void) close(sd);
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME,
		    "ioctl", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	(void) close(sd);

	sinp = (struct sockaddr_in *)&ifr.ifr_addr;
	ipaddr = inet_ntoa(sinp->sin_addr);

	adm_args_set(NETIF_PAR, ADM_STRING, 
	    strlen(ifr.ifr_name), ifr.ifr_name);
	adm_args_set(NETMASK_PAR, ADM_STRING,
	    strlen(ipaddr), ipaddr);
	exit(ADM_SUCCESS);
}
