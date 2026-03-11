#ifndef lint
static  char sccsid[] = "@(#)set_nodename.c 1.4 92/05/27 SMI";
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
#include "system_impl.h"
#include "valid.h"

#define METHOD_NAME	SET_NODENAME_MTHD

#define UFS_DB	"/etc/nodename"

main()
{
	Adm_arg *argp;
	char *nodename;
	char *takeeffect;
	int te_mask;
	int status;

	adm_init();	/* give framework a hook */

	/*
	 * Get the nodename and when to take effect from the input arguments
	 */
	if (adm_args_geti(NODENAME_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, NODENAME_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	} else {
		nodename = argp->valuep;
		if (!valid_hostname(nodename)) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_BAD_HOSTNAME),
			    METHOD_NAME, nodename);
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}
	}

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

	if ((te_mask & TE_NOW_BIT)) {	
		if (sysinfo(SI_SET_HOSTNAME, nodename, strlen(nodename)) 
		    == -1) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
			    METHOD_NAME,
			    "sysinfo", strerror(errno));
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}
	}

	if ((te_mask & TE_BOOT_BIT)) {
		if ((status = replace_db(UFS_DB, nodename)) != 0) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
			    METHOD_NAME,
			    "replace_db", strerror(status));
			if (strcmp(takeeffect, TE_BOOT) == 0)
				adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			else
				adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
			exit(ADM_FAILURE);
		}
	}

	exit(ADM_SUCCESS);
}
