/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)remove_lb_ntoa_entry.c	1.4	92/05/27 SMI"

#include <netconfig.h>
#include <stdio.h>
#include <sys/param.h>
#include <errno.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "db_entry.h"
#include "system_impl.h"
#include "valid.h"


#define METHOD_NAME	SYS_REMOVE_LB_NTOA_MTHD

#define	UFS_DB	"/etc/net/%s/hosts"

#define	COLUMN_SEP	UFS_DEFAULT_COLUMN_SEP

main()
{
	Adm_arg *argp;
	char *hostname;
	int status;
	Col_list *clp = NULL;
	int count = 0;
	void *handlep;
	struct netconfig *nconf;
	char db_name[MAXPATHLEN];

	adm_init();	/* give framework a hook */

	if (adm_args_geti(SYS_HOSTNAME_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_HOSTNAME_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	} else
		hostname = argp->valuep;

	if ((handlep = setnetconfig()) == (void *) NULL) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "setnetconfig", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	if (new_col_list(&clp, COLUMN_SEP, NULL, NULL) != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_NO_MEMORY),
		    METHOD_NAME);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	if (new_column(clp, UFS_LB_NTOA_NAME_COL, UFS_LB_NTOA_NAME_COL, 
	    UFS_LB_NTOA_NAME_COL, hostname, NULL, DBE_CASE_INSENSITIVE) != 0) {
		free_col_list(&clp);
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_NO_MEMORY),
		    METHOD_NAME);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	if (new_column(clp, UFS_LB_NTOA_ADDR_COL, UFS_LB_NTOA_ADDR_COL,
	    UFS_LB_NTOA_ADDR_COL, hostname, NULL, DBE_CASE_INSENSITIVE) != 0) {
		free_col_list(&clp);
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_NO_MEMORY),
		    METHOD_NAME);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	while ((nconf = getnetconfig(handlep)) != (struct netconfig *)NULL) {
		if ((nconf->nc_flag & NC_VISIBLE) && 
		    (strcmp(nconf->nc_protofmly, NC_LOOPBACK) == 0)) {
			sprintf(db_name, UFS_DB, nconf->nc_netid);
			if ((status = remove_db_entry(db_name, clp))
			    != 0) {
				endnetconfig(handlep);
				free_col_list(&clp);
				if (status == -ETXTBSY)
					adm_err_setf(ADM_NOCATS,
					    SYS_CODE_AND_MSG(SYS_ERR_DB_BUSY),
					    METHOD_NAME, db_name);
				else if (status == -ENOENT)
					adm_err_setf(ADM_NOCATS,
					    SYS_CODE_AND_MSG(SYS_ERR_NO_ENTRY),
					    METHOD_NAME,
					    hostname, db_name);
				else
					adm_err_setf(ADM_NOCATS,
					    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
					    METHOD_NAME,
					    "remove_db_entry", 
					    strerror(status));
				if (count)
					adm_err_cleanup(ADM_NOCATS,
					    ADM_FAILDIRTY);
				else
					adm_err_cleanup(ADM_NOCATS, 
					    ADM_FAILCLEAN);
				exit(ADM_FAILURE);
			} else
				++count;
		}
	}

	endnetconfig(handlep);
	free_col_list(&clp);
	exit(ADM_SUCCESS);
}

