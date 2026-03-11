#ifndef lint
static  char sccsid[] = "@(#)set_net_if_ip_addr.c 1.7 92/05/27 SMI";
#endif

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/socket.h>
#include <sys/sockio.h>
#include <net/if.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <errno.h>
#include <memory.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "system_impl.h"

#define METHOD_NAME	SET_NET_IF_IP_ADDR_MTHD

#define UFS_DB	"/etc/hostname.%s"

int set_if_addr(const char *, const struct sockaddr *);

main()
{
	Adm_arg *argp;
	char *if_name;
	char *ipaddr;
	char *hostname;
	char *takeeffect;
	int te_mask;
	struct sockaddr_in sin;
	char param_list[(2 * ADM_MAX_NAMESIZE)];
	char ufs_db[MAXPATHLEN];
	struct hostent *hent;
	int status;

	adm_init();	/* give framework a hook */

	sin.sin_family = AF_INET;	/* Address will be an Internet address */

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

	if (adm_args_geti(TE_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, TE_PAR);
                adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
                exit(ADM_FAILURE);
	} else {
		takeeffect = argp->valuep;
		if (strlen(takeeffect) == 0) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
			    METHOD_NAME, takeeffect,
			    TE_PAR);
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		} else if (strcmp(takeeffect, TE_NOWANDBOOT) == 0)
			te_mask = TE_NOWANDBOOT_BITS;
		else if (strcmp(takeeffect, TE_NOW) == 0)
			te_mask = TE_NOW_BIT;
		else if (strcmp(takeeffect, TE_BOOT) == 0)
			te_mask = TE_BOOT_BIT;
		else {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
			    METHOD_NAME, takeeffect,
			    TE_PAR);
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}
	}

	if (adm_args_geti(HOSTNAME_PAR, ADM_STRING, &argp) != ADM_SUCCESS)
		hostname = "";
	else
		hostname = argp->valuep;

	if (adm_args_geti(IPADDR_PAR, ADM_STRING, &argp) != ADM_SUCCESS) 
		ipaddr = "";
	else {
		ipaddr = argp->valuep;
		sin.sin_addr.s_addr = inet_addr(ipaddr);
	}

	if ((strlen(hostname) == 0) && (strlen(ipaddr) == 0)) {
		sprintf(param_list, "%s, %s", IPADDR_PAR, HOSTNAME_PAR);
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_OPT_PAR),
		    METHOD_NAME, param_list);
                adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
                exit(ADM_FAILURE);
	} else if ((strlen(hostname) == 0) && (te_mask & TE_BOOT_BIT)) {
		if ((hent = gethostbyaddr((char *)&sin.sin_addr.s_addr,
		    sizeof(sin.sin_addr.s_addr), AF_INET)) == NULL) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_NO_ADDR),
			    METHOD_NAME, ipaddr);
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		} else
			hostname = hent->h_name;
		
	} else if ((strlen(ipaddr) == 0) && (te_mask & TE_NOW_BIT)) {
		if ((hent = gethostbyname(hostname)) == NULL) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_NO_HOST),
			    METHOD_NAME, hostname);
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		} else
			sin.sin_addr.s_addr = 
			    *(unsigned long *)hent->h_addr_list[0];
	}

	if ((te_mask & TE_NOW_BIT) && 
	    (set_if_addr(if_name, (struct sockaddr *)&sin) != 0)) {	
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME,
		    "set_if_addr", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	if ((te_mask & TE_BOOT_BIT)  && (strlen(hostname) != 0)) {
		sprintf(ufs_db, UFS_DB, if_name);
		if ((status = replace_db(ufs_db, hostname)) != 0) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
			    METHOD_NAME,
			    "replace_db", strerror(status));
			if ((te_mask & TE_NOW_BIT))
				adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			else
				adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
			exit(ADM_FAILURE);
		}
	}

	exit(ADM_SUCCESS);
}

int
set_if_addr(
	const char *if_name,
	const struct sockaddr *sap)
{
	struct ifreq ifr;	/* interface request block */
        int sd;			/* socket descriptor */
	int status;
	int serrno;

	if ((sd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
		return (-1);
	memcpy(&ifr.ifr_addr, sap, sizeof(ifr.ifr_addr));
	strcpy(ifr.ifr_name, if_name);
	status = ioctl(sd, SIOCSIFADDR, (char *) &ifr);
	serrno = errno;
	(void) close(sd);
	errno = serrno;
	return (status);
}
