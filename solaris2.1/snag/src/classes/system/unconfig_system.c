#ident "@(#)unconfig_system.c 1.22 92/05/27 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 * unconfig_system
 *
 * Administrative method to delete configuration information
 * from administrative databases on the local system or on the network.
 */

#include <stdio.h>
#include <sys/param.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include <rpcsvc/nis.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "system_impl.h"
#include "cl_database_parms.h"
#include "cl_database_errs.h"


#define	EXECUTABLE_NAME SYS_UNCONFIG_SYSTEM_MTHD
#define METHOD_NAME method_id

/*
 * Counter for possible number of systems whose databases we have to update.
 * When we get to the point of supporting updates to multiple /etc servers,
 * this would become a value passed into this module.
 */
#define MAX_UPDATES 2

/*
 * Data shared by all the routines in this module
 */
static char thishost[SYS_NMLN];	/* for error messages */
static char method_id[2*SYS_NMLN] = EXECUTABLE_NAME;	/* for error messages */

int
main(int argc, char *argv[])
{
	Adm_data *inargs, *outargs;
	int err;
	Adm_error *errbuf;
	Adm_arg *argp;
	char *hostname;
	char *namingserv;
	int namingserv_flag;
	char *domainname;
	char *db_hostname;
	char *method_host;
	int currentokay;
	char *nisplus_nosuchname = strdup(nis_sperrno(NIS_NOSUCHNAME));
	int dirty_returns = 0;

	adm_init();	/* give framework a hook */
	/* get name of host we're running on for error messages */
	if (sysinfo(SI_HOSTNAME, thishost, sizeof(thishost)) <= 0) {
		strcpy(thishost, "");
	} else {
		strcpy(method_id, thishost);
		strcat(method_id, ".");
		strcat(method_id, EXECUTABLE_NAME);
	}
	/* all failures during parameter parsing are clean */
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);

	/* Parse params from command line */

	/*
	 * Get the hostname of the system whose 
	 * network config is to be deleted
	 * - no default
	 */
	if (adm_args_geti(SYS_HOSTNAME_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_HOSTNAME_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	hostname = argp->valuep;

	/*
	 * Get the naming service and domainname, if applicable.
         *
         * All submethods are called on ADM_LOCALHOST. The naming service
         * and domainname values are passed to and used by the submethods.
	 *
	 * if any of these are not valid the subroutine will issue
	 * an error message and exit(ADM_FAILURE) directly without
	 * ever returning here
	 */
	get_db_strings(METHOD_NAME, &namingserv, &namingserv_flag,
	    &domainname, &db_hostname);

	if (namingserv_flag & SYS_NS_UFS_BIT)
                method_host = db_hostname;
        else
                method_host = thishost;


	/*
	 * Construct input arglist for use in subsequent calls
	 */
	inargs = adm_args_newh();
	if (strlen(hostname))
		adm_args_puta(inargs, DB_HOSTNAME_PAR, ADM_STRING,
		    strlen(hostname), hostname);
	if (strlen(namingserv))
		adm_args_puta(inargs, DB_NAMESERVICE_PAR, ADM_STRING,
		    strlen(namingserv), namingserv);
	if (strlen(domainname))
		adm_args_puta(inargs, DB_DOMAIN_PAR, ADM_STRING,
		    strlen(domainname), domainname);

	/*
	 * Remove the system's ethernet database entry
	 */
	err = adm_perf_method(DB_REMOVE_ETHERS_MTHD, inargs, &outargs, &errbuf,
			ADM_CLASS, DB_CLASS,
			ADM_HOST, method_host,
			ADM_ENDOPTS);

	adm_args_freeh(outargs);	/* free output args */

	if (err != ADM_SUCCESS) {
		/*
		 * We failed to delete the info
		 * In keeping with the spirit of remove, we ignore
		 * class errors, and exit if the error is
		 * a system (i.e. framework) error
		 */
		if (errbuf->type == ADM_ERR_SYSTEM) {
			adm_err_setf(ADM_NOCATS,
			    SYS_ERR_IN_MTHD_ON_HOST,
			    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
			    METHOD_NAME, DB_REMOVE_ETHERS_MTHD,
			    method_host, errbuf->message);
			adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
			exit(ADM_FAILURE);
		} else /* errbuf->type == ADM_ERR_CLASS */ {
			++dirty_returns;
		}
	}
	/*
	 * we made a significant change,
	 * any future failure will be dirty
	 */
	adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);

	adm_err_freeh(errbuf);		/* free errbuf handle */

	/*
	 * Remove the system's info from bootparam database
	 */
	err = adm_perf_method(DB_REMOVE_BOOTPARAMS_MTHD, inargs,
			&outargs, &errbuf,
			ADM_CLASS, DB_CLASS,
			ADM_HOST, method_host,
			ADM_ENDOPTS);

	adm_args_freeh(outargs);	/* free output args */

	if (err != ADM_SUCCESS) {
		/*
		 * We failed to delete the info
		 * In keeping with the spirit of remove, we ignore
		 * class errors, and exit if the error is
		 * a system (i.e. framework) error
		 */
		if (errbuf->type == ADM_ERR_SYSTEM) {
			adm_err_setf(ADM_NOCATS,
			    SYS_ERR_IN_MTHD_ON_HOST,
			    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
			    METHOD_NAME, DB_REMOVE_BOOTPARAMS_MTHD,
			    method_host, errbuf->message);
			adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
			exit(ADM_FAILURE);
		} else /* errbuf->type == ADM_ERR_CLASS */ {
			++dirty_returns;
		}
	}
	/*
	 * we made a significant change,
	 * any future failure will be dirty
	 */
	adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);

	adm_err_freeh(errbuf);		/* free errbuf handle */

	/*
	 * Remove the system's timezone entry.
	 */

	err = adm_perf_method(DB_REMOVE_TIMEZONE_MTHD, inargs, &outargs, &errbuf,
			ADM_CLASS, DB_CLASS,
			ADM_HOST, method_host,
			ADM_ENDOPTS);

	adm_args_freeh(outargs);	/* free output args */

	if (err != ADM_SUCCESS) {
		/*
		 * We failed to delete the info
		 * In keeping with the spirit of remove, we ignore
		 * class errors, and exit if the error is
		 * a system (i.e. framework) error
		 */
		if (errbuf->type == ADM_ERR_SYSTEM) {
			adm_err_setf(ADM_NOCATS,
			    SYS_ERR_IN_MTHD_ON_HOST,
			    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
			    METHOD_NAME, DB_REMOVE_ETHERS_MTHD,
			    method_host, errbuf->message);
			adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
			exit(ADM_FAILURE);
		} else /* errbuf->type == ADM_ERR_CLASS */ {
			++dirty_returns;
		}
	}
	/*
	 * we made a significant change,
	 * any future failure will be dirty
	 */
	adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);

	adm_err_freeh(errbuf);		/* free errbuf handle */

	/*
	 * Remove the system's host database entry
	 */

	err = adm_perf_method(DB_REMOVE_HOSTS_MTHD, inargs, &outargs, &errbuf,
			ADM_CLASS, DB_CLASS,
			ADM_HOST, method_host,
			ADM_ENDOPTS);

	adm_args_freeh(outargs);	/* free output args */

	if (err != ADM_SUCCESS) {
		/*
		 * We failed to delete the info
		 * In keeping with the spirit of remove, we ignore
		 * class errors, and exit if the error is
		 * a system (i.e. framework) error
		 */
		if (errbuf->type == ADM_ERR_SYSTEM) {
			adm_err_setf(ADM_NOCATS,
			    SYS_ERR_IN_MTHD_ON_HOST,
			    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
			    METHOD_NAME, DB_REMOVE_HOSTS_MTHD,
			    method_host, errbuf->message);
			adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
			exit(ADM_FAILURE);
		} else /* errbuf->type == ADM_ERR_CLASS */ {
			++dirty_returns;
		}
	}
	/*
	 * we made a significant change,
	 * any future failure will be dirty
	 */
	adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);

	adm_err_freeh(errbuf);		/* free errbuf handle */

	adm_args_freeh(inargs);		/* free input args */

	exit(ADM_SUCCESS);
}
