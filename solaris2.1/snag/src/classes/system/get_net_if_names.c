/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)get_net_if_names.c	1.5	92/05/27 SMI"

#include <sys/types.h>
#include <sys/socket.h>
#include <sys/sockio.h>
#include <net/if.h>
#include <errno.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"

#define METHOD_NAME	GET_NET_IF_NAMES_MTHD

main()
{
	char buf[1024];		/* buffer for socket info */
        int sd;			/* socket descriptor */
        struct ifconf ifc;	/* interface config buffer */
	struct ifreq *ifr;	/* ptr to interface request */
	int i;
	
	adm_init();	/* give framework a hook */

       	sd = socket(AF_INET, SOCK_DGRAM, 0);
       	if (sd < 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME,
		    "socket", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

       	ifc.ifc_len = sizeof(buf);
       	ifc.ifc_buf = (caddr_t) buf;
       	if (ioctl(sd, SIOCGIFCONF, (char *) &ifc) < 0) { 
		(void) close(sd);
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME,
		    "ioctl", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	(void) close(sd);

       	for (ifr = ifc.ifc_req, i = (ifc.ifc_len / sizeof (struct ifreq));
       	    i > 0; --i, ++ifr) {
		adm_args_set(NETIF_PAR, ADM_STRING, 
		    strlen(ifr->ifr_name), ifr->ifr_name);
		adm_args_markr();
	}

	exit(ADM_SUCCESS);
}
