#ident "@(#)dbstr.c 1.3 92/08/27 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*** temporary internal override ***/
#ifndef TRANSITION
#define TRANSITION	1
#endif
/*** end temporary internal override ***/

#include <stdio.h>
#include <string.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "system_impl.h"
#include "cl_database_parms.h"

void 
get_db_strings(char *method_name, char **namingserv,
    int *namingserv_inx, char **domainname, char **db_hostname)
{
	char *local_namingserv;
	int local_namingserv_inx;
	char *local_domainname;
	char *local_db_hostname;
	Adm_arg *argp;
#if (TRANSITION)
	char workbuffer[SYS_NMLN];
#endif

	/* Get the type of naming service being used */

	if ((adm_args_geti(DB_NAMESERVICE_PAR, ADM_STRING, &argp) ==
	    ADM_SUCCESS) && (argp->valuep) && (*(argp->valuep))) {
		local_namingserv = argp->valuep;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    method_name,
		    DB_NAMESERVICE_PAR);
		exit(ADM_FAILURE);
	}
	if (strcmp(local_namingserv, DB_VAL_NS_UFS) == 0) {
		local_namingserv_inx = SYS_NS_UFS_BIT;
	} else if (strcmp(local_namingserv, DB_VAL_NS_NIS) == 0) {
		local_namingserv_inx = SYS_NS_NIS_BIT;
	} else if (strcmp(local_namingserv, DB_VAL_NS_NIS_PLUS) == 0) {
		local_namingserv_inx = SYS_NS_NIS_PLUS_BIT;
	} else if (strcmp(local_namingserv, DB_VAL_NS_ALL) == 0) {
		local_namingserv_inx = SYS_NS_ALL_BITS;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    method_name,
		    local_namingserv, DB_NAMESERVICE_PAR);
		exit(ADM_FAILURE);
	}

	/* Get the name of the domain, if applicable */

	if (local_namingserv_inx & SYS_NS_HASDOMAIN) {
		if ((adm_args_geti(DB_DOMAIN_PAR, ADM_STRING, &argp) ==
		    ADM_SUCCESS) && (argp->valuep) && (*(argp->valuep))) {
			local_domainname = argp->valuep;
		} else {
#if (TRANSITION)
			if (sysinfo(SI_SRPC_DOMAIN, workbuffer,
			    sizeof(workbuffer)) > 0) {
				local_domainname=workbuffer;
			} else {
#endif
				adm_err_setf(ADM_NOCATS,
				    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
				    method_name,
				    DB_DOMAIN_PAR);
				exit(ADM_FAILURE);
#if (TRANSITION)
			}
#endif
		}
	} else {
		/*
		 * some kind of naming service (probably local files)
		 * that has no domain name associated with it
		 */
		local_domainname = "";
	}

	/* Get the name of the database host, if applicable */

	if (local_namingserv_inx & SYS_NS_HASHOST) {
		if ((adm_args_geti(SYS_DB_HOSTNAME_PAR, ADM_STRING, &argp) ==
		    ADM_SUCCESS) && (argp->valuep) && (*(argp->valuep))) {
			local_db_hostname = argp->valuep;
		} else {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
			    method_name,
			    SYS_DB_HOSTNAME_PAR);
			exit(ADM_FAILURE);
		}
	} else {
		/*
		 * some kind of naming service (probably NIS or NIS+)
		 * that has no host name associated with it
		 */
		local_db_hostname = "";
	}

	/*
	 * pass back to our caller whatever values were requested
	 * (e.g. we got non-null pointers)
	 */
	if (namingserv)
		*namingserv = strdup(local_namingserv);
	if (namingserv_inx)
		*namingserv_inx = local_namingserv_inx;
	if (domainname)
		*domainname = strdup(local_domainname);
	if (db_hostname)
		*db_hostname = strdup(local_db_hostname);

	return;
}
