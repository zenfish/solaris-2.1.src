#ifndef lint
static  char sccsid[] = "@(#)get_domain.c 1.5 92/08/05 SMI";
#endif

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include <errno.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "db_entry.h"

#define METHOD_NAME	GET_DOMAIN_MTHD

#define UFS_DB	"/etc/defaultdomain"

main()
{
	char curr_domain[SYS_NMLN];
	char perm_domain[SYS_NMLN];
	int status;

	adm_init();	/* give framework a hook */

	curr_domain[0] = perm_domain[0] = '\0';
	
	if (sysinfo(SI_SRPC_DOMAIN, curr_domain, sizeof(curr_domain)) == -1) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "sysinfo", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	if (((status = read_db(UFS_DB, perm_domain, sizeof(perm_domain))) 
	    != 0) && (status != ENOENT)) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "read_db", strerror(status));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	adm_args_set(CURR_DOMAIN_PAR, ADM_STRING, strlen(curr_domain), 
	    curr_domain);
	adm_args_set(PERM_DOMAIN_PAR, ADM_STRING, strlen(perm_domain), 
	    perm_domain);
	exit(ADM_SUCCESS);
}
