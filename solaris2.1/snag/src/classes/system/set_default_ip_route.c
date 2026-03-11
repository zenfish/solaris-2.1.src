#ifndef lint
static  char sccsid[] = "@(#)set_default_ip_route.c 1.4 92/05/27 SMI";
#endif

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <errno.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"

#define METHOD_NAME	SET_DEFAULT_IP_ROUTE_MTHD

#define UFS_DB	"/etc/defaultrouter"

main()
{
	Adm_arg *argp;
	char *route;
	char *hostname;
	char param_list[(2 * ADM_MAX_NAMESIZE)];
	struct hostent *hent;
	int status;
	unsigned long ina;

	adm_init();	/* give framework a hook */

	if (adm_args_geti(ROUTE_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, ROUTE_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	} else
		route = argp->valuep;

	if ((ina = inet_addr(route)) == -1) {
		if ((hent = gethostbyname(route)) == NULL) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_NO_HOST),
			    METHOD_NAME, route);
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		} else {
			hostname = hent->h_name;
			ina = *(unsigned long *)hent->h_addr_list[0];
		}
		
	} else {
		if ((hent = gethostbyaddr((char *)&ina, sizeof(ina), AF_INET)) 
		    == NULL) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_NO_ADDR),
			    METHOD_NAME, route);
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		} else
			hostname = hent->h_name;
		
	}

	if ((status = replace_db(UFS_DB, hostname)) != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME,
		    "replace_db", strerror(status));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	} else
		exit(ADM_SUCCESS);
}
