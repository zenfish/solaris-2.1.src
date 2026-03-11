/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)set_net_if_ip_netmask.c	1.6	92/05/27 SMI"

#include <sys/types.h>
#include <sys/param.h>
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
#include "valid.h"

#define METHOD_NAME	SET_NET_IF_IP_NETMASK_MTHD

main()
{
        int sd;			/* socket descriptor */
	struct ifreq ifr, ifr2;	/* interface request block */
	Adm_arg *argp;
	char *if_name;
	char *netmask;
	struct sockaddr_in *sinp = (struct sockaddr_in *)&ifr.ifr_addr;
	struct sockaddr_in *sinp2 = (struct sockaddr_in *)&ifr2.ifr_broadaddr;
	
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
	} else
		if_name = argp->valuep;

	if (adm_args_geti(NETMASK_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, NETMASK_PAR);
                adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
                exit(ADM_FAILURE);
	} else {
		netmask = argp->valuep;
		if ((strlen(netmask) == 0) || !valid_ip_netmask(netmask)) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_BAD_IP_NETMASK),
			    METHOD_NAME, netmask);
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}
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

	/*
	 * The sequence below borrows from the logic used in ifconfig(1).  The
	 * act of resetting the IP address of the interface after setting the
	 * netmask has a side-effect of resetting the broadcast address.  So,
	 * we read the address from the interface, set the mask, then set the
	 * address.
	 */
	strcpy(ifr2.ifr_name, if_name);
       	if (ioctl(sd, SIOCGIFADDR, (char *) &ifr2) < 0) { 
		(void) close(sd);
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME,
		    "ioctl", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	strcpy(ifr.ifr_name, if_name);
	sinp->sin_family = AF_INET;	/* Address will be an Internet address */
	sinp->sin_addr.s_addr = inet_addr(netmask);
	if (ioctl(sd, SIOCSIFNETMASK, (char *) &ifr) < 0) { 
		(void) close(sd);
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME,
		    "ioctl", strerror(errno));
                adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
                exit(ADM_FAILURE);
	}
	
	if (ioctl(sd, SIOCSIFADDR, (char *) &ifr2) < 0) { 
		(void) close(sd);
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME,
		    "ioctl", strerror(errno));
                adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
                exit(ADM_FAILURE);
	}

	(void) close(sd);

	exit(ADM_SUCCESS);
}
