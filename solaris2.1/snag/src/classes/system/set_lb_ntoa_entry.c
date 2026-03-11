/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)set_lb_ntoa_entry.c	1.8	92/05/27 SMI"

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


#define METHOD_NAME	SET_LB_NTOA_MTHD

#define	UFS_DB	"/etc/net/%s/hosts"

#define	COLUMN_SEP	UFS_DEFAULT_COLUMN_SEP

main()
{
	Adm_arg *argp;
	char *hostname;
	int status;

	adm_init();	/* give framework a hook */

	if (adm_args_geti(HOSTNAME_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, HOSTNAME_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	} else {
		hostname = argp->valuep;
		if (!valid_hostname(hostname)) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_BAD_HOSTNAME),
			    METHOD_NAME, hostname);
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}
	}

	if ((status = set_lb_ntoa_entry(hostname)) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "set_lb_ntoa_entry", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, status);
		exit(ADM_FAILURE);
	} else
		exit(ADM_SUCCESS);
}

int
set_lb_ntoa_entry(char *hostname)
{
	Col_list *clp = NULL;
	int count = 0;
	void *handlep;
	struct netconfig *nconf;
	char db_name[MAXPATHLEN];

	if ((handlep = setnetconfig()) == (void *) NULL)
		return (ADM_FAILCLEAN);

	if (new_col_list(&clp, COLUMN_SEP, NULL, NULL) != 0)
		return (ADM_FAILCLEAN);

	if (new_column(clp, UFS_LB_NTOA_NAME_COL, UFS_LB_NTOA_NAME_COL, 
	    UFS_LB_NTOA_NAME_COL, hostname, hostname, DBE_CASE_INSENSITIVE) != 0) {
		free_col_list(&clp);
		return (ADM_FAILCLEAN);
	}

	if (new_column(clp, UFS_LB_NTOA_ADDR_COL, UFS_LB_NTOA_ADDR_COL,
	    UFS_LB_NTOA_ADDR_COL, NULL, hostname, DBE_CASE_INSENSITIVE) != 0) {
		free_col_list(&clp);
		return (ADM_FAILCLEAN);
	}

	while ((nconf = getnetconfig(handlep)) != (struct netconfig *)NULL) {
		if ((nconf->nc_flag & NC_VISIBLE) && 
		    (strcmp(nconf->nc_protofmly, NC_LOOPBACK) == 0)) {
			sprintf(db_name, UFS_DB, nconf->nc_netid);
			locking_disabled = TRUE;
			if (replace_db_entry(db_name, clp, DBE_ADD_OVERWRITE)
			    != 0) {
				endnetconfig(handlep);
				free_col_list(&clp);
				if (count > 0)
					return (ADM_FAILDIRTY);
				else
					return (ADM_FAILCLEAN);
			} else
				++count;
		}
	}

	endnetconfig(handlep);
	free_col_list(&clp);
	return (ADM_SUCCESS);
}
