/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)set_net_if_status.c	1.3	92/05/27 SMI"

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

#define METHOD_NAME	SYS_SET_NET_IF_STATUS_MTHD

main()
{
        int sd;			/* socket descriptor */
	struct ifreq ifr;	/* interface request block */
	Adm_arg *argp;
	char *if_name;
	char *status;
	char *trailers;
	char *arp;
	char *private;
	int gotanarg = 0;
        char param_list[(4 * ADM_MAX_NAMESIZE)];

	adm_init();	/* give framework a hook */

	/*
	 * Get the interface name from the input arguments
	 */
	if (adm_args_geti(SYS_NETIF_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_NETIF_PAR);
                adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
                exit(ADM_FAILURE);
	} else
		if_name = argp->valuep;

	if (adm_args_geti(SYS_STATUS_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		status = "";
	} else {
		gotanarg = 1;
		status = argp->valuep;
		if ((strlen(status) == 0) || 
		    (strcmp(status, SYS_VAL_STATUS_UP) &&
		      strcmp(status, SYS_VAL_STATUS_DOWN))) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
			    METHOD_NAME, status,
			    SYS_STATUS_PAR);
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}
	}

	if (adm_args_geti(SYS_TRAILERS_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		trailers = "";
	} else {
		gotanarg = 1;
		trailers = argp->valuep;
		if ((strlen(trailers) == 0) || 
		    (strcmp(trailers, SYS_VAL_YES) &&
		      strcmp(trailers, SYS_VAL_NO))) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
			    METHOD_NAME, status,
			    SYS_TRAILERS_PAR);
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}
	}


	if (adm_args_geti(SYS_PRIVATE_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		private = "";
	} else {
		gotanarg = 1;
		private = argp->valuep;
		if ((strlen(private) == 0) || 
		    (strcmp(private, SYS_VAL_YES) &&
		      strcmp(private, SYS_VAL_NO))) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
			    METHOD_NAME, status,
			    SYS_PRIVATE_PAR);
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}
	}
	if (adm_args_geti(SYS_ARP_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		arp = "";
	} else {
		gotanarg = 1;
		arp = argp->valuep;
		if ((strlen(arp) == 0) || 
		    (strcmp(arp, SYS_VAL_YES) &&
		      strcmp(arp, SYS_VAL_NO))) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
			    METHOD_NAME, status,
			    SYS_ARP_PAR);
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}
	}

	if (!gotanarg) {
                sprintf(param_list, "%s, %s, %s, %s", SYS_STATUS_PAR,
		    SYS_TRAILERS_PAR, SYS_ARP_PAR, SYS_PRIVATE_PAR);
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_OPT_PAR),
		    METHOD_NAME, param_list);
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

	/*
	 * Get current flags from interface, then modify them appropriately
	 */
	strcpy(ifr.ifr_name, if_name);
	if (ioctl(sd, SIOCGIFFLAGS, (char *) &ifr) < 0) { 
		(void) close(sd);
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME,
		    "ioctl", strerror(errno));
                adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
                exit(ADM_FAILURE);
	}

	if (strlen(status))
		if (!strcmp(status, SYS_VAL_STATUS_UP))
			ifr.ifr_flags |= IFF_UP;
		else
			ifr.ifr_flags &= ~IFF_UP;

	if (strlen(trailers))
		if (!strcmp(trailers, SYS_VAL_YES))
			ifr.ifr_flags &= ~IFF_NOTRAILERS;
		else
			ifr.ifr_flags |= IFF_NOTRAILERS;

	if (strlen(arp))
		if (!strcmp(arp, SYS_VAL_YES))
			ifr.ifr_flags &= ~IFF_NOARP;
		else
			ifr.ifr_flags |= IFF_NOARP;

	if (strlen(private))
		if (!strcmp(private, SYS_VAL_YES))
			ifr.ifr_flags |= IFF_PRIVATE;
		else
			ifr.ifr_flags &= IFF_PRIVATE;

	if (ioctl(sd, SIOCSIFFLAGS, (char *) &ifr) < 0) { 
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
