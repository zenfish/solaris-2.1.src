#ifndef lint
static  char sccsid[] = "@(#)get_nodename.c 1.4 92/05/27 SMI";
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

#define METHOD_NAME	GET_NODENAME_MTHD

#define UFS_DB	"/etc/nodename"

main()
{
	char curr_nodename[SYS_NMLN];
	char perm_nodename[SYS_NMLN];
	int status;

	adm_init();	/* give framework a hook */

	if (sysinfo(SI_HOSTNAME, curr_nodename, sizeof(curr_nodename)) == -1) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "sysinfo", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	if ((status = read_db(UFS_DB, perm_nodename, sizeof(perm_nodename))) 
	    != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "read_db", strerror(status));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	adm_args_set(CURR_NODENAME_PAR, ADM_STRING, strlen(curr_nodename), 
	    curr_nodename);
	adm_args_set(PERM_NODENAME_PAR, ADM_STRING, strlen(perm_nodename), 
	    perm_nodename);
	exit(ADM_SUCCESS);
}
