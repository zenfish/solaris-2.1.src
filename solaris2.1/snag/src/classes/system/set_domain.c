/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)set_domain.c	1.5	92/05/27 SMI"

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

#define METHOD_NAME	SET_DOMAIN_MTHD

#define UFS_DB	"/etc/defaultdomain"

int set_domain(char *, int, char *);

main()
{
	Adm_arg *argp;
	char *domain;
	char *takeeffect;
	int te_mask;
	int status;
	char failbuf[256];

	adm_init();	/* give framework a hook */

	/*
	 * Get the nodename and when to take effect from the input arguments
	 */
	if (adm_args_geti(DOMAIN_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, DOMAIN_PAR);
                adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
                exit(ADM_FAILURE);
	} else {
		domain = argp->valuep;
		if (!strlen(domain)) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_BAD_DOMAIN),
			    METHOD_NAME, domain);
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

	if ((status = set_domain(domain, te_mask, failbuf)) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, failbuf, strerror(errno));
		adm_err_cleanup(ADM_NOCATS, status);
		exit(ADM_FAILURE);
	} else
		exit(ADM_SUCCESS);
}

int
set_domain(
	char *domain,
	int te_mask,
	char *failbuf)
{

	if ((te_mask & TE_NOW_BIT)) {	
		if (sysinfo(SI_SET_SRPC_DOMAIN, domain, strlen(domain)) 
		    == -1) {
			strcpy(failbuf, "sysinfo");
			return (ADM_FAILCLEAN);
		}
	}

	if ((te_mask & TE_BOOT_BIT)) {
		if ((errno = replace_db(UFS_DB, domain)) != 0) {
			strcpy(failbuf, "replace_db");
			if ((te_mask & TE_NOW_BIT))
				return (ADM_FAILCLEAN);
			else
				return (ADM_FAILDIRTY);
		}
	}

	return (ADM_SUCCESS);
}
