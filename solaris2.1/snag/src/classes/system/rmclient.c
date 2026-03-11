#ident "@(#)rmclient.c 1.25 92/05/27 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 * rmclient
 *
 * Administrative method to remove a diskless client.  
 * Includes optional functionality of removing system
 * from naming databases.
 */

#include <stdio.h>
#include <sys/param.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "system_impl.h"
#include "cl_database_parms.h"
#include "cl_database_errs.h"
#include "string_op.h"

#define METHOD_NAME SYS_RMCLIENT_MTHD

/*
 * Counter for possible number of systems whose databases we have to update.
 * When we get to the point of supporting updates to multiple /etc servers,
 * this would become a value passed into this module.
 */
#define MAX_UPDATES	2
/*
 * Data shared by all the routines in this module
 */
static char thishost[SYS_NMLN];	/* for error messages */

int
main(int argc, char *argv[])
{
	Adm_data *inargs, *outargs;
	int err, i;
	Adm_error *errbuf;
	Adm_arg *argp;
	char *clientname;	/* client's hostname */
	char *clientprimaryname;
	char *uniqueservername = "";
	char *clientipaddr = "";
	char *clientroot = "";
	char *clientswap = "";
	char *clientdump = "";
	char *namingserv;
	int namingserv_inx;
	char *domain;
	char *db_hostname;
	char *method_host;
	char *bootparams_files;
	int successes = 0, failures = 0;
	int len;

	adm_init();	/* give framework a hook */
	/* get name of host we're running on for error messages */
	if (sysinfo(SI_HOSTNAME, thishost, sizeof(thishost)) <= 0)
		strcpy(thishost, "");
	/* all exits during parameter parsing are clean */
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);

	/* Parse params from command line */

	/* Get the client's hostname - no default */

	if (adm_args_geti(SYS_HOSTNAME_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_HOSTNAME_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep)) {
		clientname = argp->valuep;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, "\"\"", SYS_HOSTNAME_PAR);
		exit(ADM_FAILURE);
	}

	/*
	 * get strings that describe which database we should use
	 *
	 * if any of these are not valid the subroutine will issue
	 * an error message and exit(ADM_FAILURE) directly without
	 * ever returning here
	 */
	get_db_strings(METHOD_NAME, &namingserv, &namingserv_inx,
	    &domain, &db_hostname);

	if (namingserv_inx & SYS_NS_UFS_BIT)
                method_host = db_hostname;
        else
                method_host = thishost;
	
	/* finished getting parameters from invoker */

	/* now get some additional info from available databases */

	/* all exits during getting additional info are clean */
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);

	/*
	 * Get client's IP address and primary name
	 */
	inargs = adm_args_newh();
	if (strlen(clientname))
		adm_args_puta(inargs, DB_HOSTNAME_PAR, ADM_STRING,
		    strlen(clientname), clientname);
	if (strlen(namingserv))
		adm_args_puta(inargs, DB_NAMESERVICE_PAR, ADM_STRING,
		    strlen(namingserv), namingserv);
	if (strlen(domain))
		adm_args_puta(inargs, DB_DOMAIN_PAR, ADM_STRING,
		    strlen(domain), domain);

	err = adm_perf_method(DB_GET_HOSTS_MTHD, inargs,
	    &outargs, &errbuf,
	    ADM_CLASS, DB_CLASS,
	    ADM_HOST, method_host,
	    ADM_ENDOPTS);
	if (err != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_ERR_IN_MTHD_ON_HOST,
		    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
		    METHOD_NAME, DB_GET_HOSTS_MTHD,
		    method_host, errbuf->message);
		exit(ADM_FAILURE);
	}
	if (adm_args_geta(outargs, DB_IPADDR_PAR, ADM_STRING, &argp)
	    != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_NO_HOST),
		    METHOD_NAME, clientname);
		exit(ADM_FAILURE);
	}
	clientipaddr = strdup(argp->valuep);
	adm_args_freeh(outargs);
	adm_err_freeh(errbuf);

	/*
	 * Get client's bootparams entry
	 */
	err = adm_perf_method(DB_GET_BOOTPARAMS_MTHD, inargs,
	    &outargs, &errbuf,
	    ADM_CLASS, DB_CLASS,
	    ADM_HOST, method_host,
	    ADM_ENDOPTS);
	if (err != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_ERR_IN_MTHD_ON_HOST,
		    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
		    METHOD_NAME, DB_GET_BOOTPARAMS_MTHD,
		    method_host, errbuf->message);
	} else if ((adm_args_geta(outargs, DB_SRCH_RES_PAR, ADM_STRING, &argp)
	    != ADM_SUCCESS) ||
	    (strcmp(argp->valuep, DB_VAL_SRCH_FOUND) != 0)) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_NO_HOST),
		    METHOD_NAME, clientname);
	} else if ((adm_args_geta(outargs, DB_FS_PAR, ADM_STRING, &argp)
	    == ADM_SUCCESS) &&
	    (argp->valuep) && (strlen(argp->valuep) != 0)) {
		bootparams_files = strdup(argp->valuep);
		/*
		 * Parse the retrieved information into smaller pieces that
		 * we can use, unless an override was specified in which case
		 * use it instead.
		 */

		err = parse_bootparams_entry(bootparams_files,
		    &uniqueservername,
		    NULL, &clientroot,  &clientswap, &clientdump,
		    NULL, NULL);

		if (err != 0) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_NO_SERVER),
			    METHOD_NAME, clientname);
		}
	}
	adm_args_freeh(inargs);
	adm_args_freeh(outargs);
	adm_err_freeh(errbuf);

	/* done obtaining and parsing additional info */

	/* begin execution phase */

	/*
	 * Build an arglist describing the client's resources
	 * that are to be removed.  Use it for several
	 * subsequent calls.
	 */

	inargs = adm_args_newh();
	adm_args_puta(inargs, DB_NAMESERVICE_PAR, ADM_STRING,
			strlen(namingserv), namingserv);
	adm_args_puta(inargs, DB_DOMAIN_PAR, ADM_STRING,
			strlen(domain), domain);
	adm_args_puta(inargs, SYS_DB_HOSTNAME_PAR, ADM_STRING,
			strlen(db_hostname), db_hostname);
	adm_args_puta(inargs, SYS_HOSTNAME_PAR, ADM_STRING,
			strlen(clientname), clientname);
	adm_args_puta(inargs, SYS_IPADDR_PAR, ADM_STRING,
			strlen(clientipaddr), clientipaddr);
	adm_args_puta(inargs, SYS_ROOTPATH_PAR, ADM_STRING,
			strlen(clientroot), clientroot);
	adm_args_puta(inargs, SYS_SWAPPATH_PAR, ADM_STRING,
			strlen(clientswap), clientswap);
	adm_args_puta(inargs, SYS_DUMPPATH_PAR, ADM_STRING,
			strlen(clientdump), clientdump);

	if (strlen(uniqueservername) != 0) {
		/*
		 * Do some server cleanup
		 * Specifically, cause the client's files to be unshared
		 * from the server system
		 */
		err = adm_perf_method(SYS_RM_SERVER_INFO_MTHD, inargs,
				&outargs, &errbuf,
				ADM_CLASS, SYS_CLASS,
				ADM_HOST, uniqueservername,
				ADM_ENDOPTS);
		adm_args_freeh(outargs);

		if (err != ADM_SUCCESS) {
			adm_err_setf(ADM_NOCATS,
			    SYS_ERR_IN_MTHD_ON_HOST,
			    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
			    METHOD_NAME,
			    SYS_RM_SERVER_INFO_MTHD, uniqueservername, 
			    errbuf->message);
			if (errbuf->type == ADM_ERR_SYSTEM) {
				adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
				exit(ADM_FAILURE);
			} else /* errbuf->type == ADM_ERR_CLASS */ {
				if (errbuf->cleanup == ADM_FAILDIRTY)
					adm_err_cleanup(ADM_NOCATS,
					    ADM_FAILDIRTY);
				++failures;
			}
		} else {
			++successes;
		}
		adm_err_freeh(errbuf);		/* free errbuf handle */

		/*
		 * Next, remove this client's file systems from this server.
		 */
		err = adm_perf_method(SYS_RM_CLIENT_ENV_MTHD, inargs,
				&outargs, &errbuf,
				ADM_CLASS, SYS_CLASS,
				ADM_HOST, uniqueservername,
				ADM_ENDOPTS);
		adm_args_freeh(outargs);

		if (err != ADM_SUCCESS) {
			adm_err_setf(ADM_NOCATS,
			    SYS_ERR_IN_MTHD_ON_HOST,
			    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
			    METHOD_NAME,
			    SYS_RM_CLIENT_ENV_MTHD, uniqueservername, 
			    errbuf->message);
			if (errbuf->type == ADM_ERR_SYSTEM) {
				adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
				exit(ADM_FAILURE);
			} else /* errbuf->type == ADM_ERR_CLASS */ {
				if (errbuf->cleanup == ADM_FAILDIRTY)
					adm_err_cleanup(ADM_NOCATS,
					    ADM_FAILDIRTY);
				++failures;
			}
		} else {
			++successes;
		}
		adm_err_freeh(errbuf);		/* free errbuf handle */
	}

	/*
	 * Unconfigure this client from the network databases
	 * Do the same thing here that we do for config_system in adding;
	 * i.e. if the name service is /etc remove the host information
	 * from both the /etc server and the file server (either media
	 * or diskless boot)
	 */
	for (i = 0; i < MAX_UPDATES; i++) {
		adm_args_puta(inargs, SYS_DB_HOSTNAME_PAR, ADM_STRING,
                        strlen(method_host), method_host);
		err = adm_perf_method(SYS_UNCONFIG_SYSTEM_MTHD, inargs,
		    &outargs, &errbuf,
		    ADM_CLASS, SYS_CLASS,
		    ADM_HOST, ADM_LOCALHOST,
		    ADM_ENDOPTS);
		adm_args_freeh(outargs);

		if (err != ADM_SUCCESS) {
			adm_err_setf(ADM_NOCATS,
			    SYS_ERR_IN_MTHD_ON_HOST,
			    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
			    METHOD_NAME, SYS_UNCONFIG_SYSTEM_MTHD,
			    thishost, errbuf->message);
			if (errbuf->type == ADM_ERR_SYSTEM) {
				adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
				exit(ADM_FAILURE);
			} else {
				if (errbuf->cleanup == ADM_FAILDIRTY)
					adm_err_cleanup(ADM_NOCATS,
					    ADM_FAILDIRTY);
				++failures;
			}
		} else {
			++successes;
		}
		adm_err_freeh(errbuf);		/* free errbuf handle */

		if ((namingserv_inx & SYS_NS_UFS_BIT) &&
		    (strlen(uniqueservername) != 0) &&
		    (strcmp(uniqueservername, method_host) != 0)) {
			/*
			 * We have to do updates on the server as well.
			 */
			method_host = uniqueservername;
		} else 
			/*
			 * Done updating.
			 */
			break;
	}

	/*
	 * we finished successfully
	 *
	 * figure out whether we're "clean" or "dirty"
	 * either way we exit(ADM_SUCCESS) since we got all the way here
	 *
	 * if a submethod returned "dirty" then we also return "dirty"
	 * no matter how we return "dirty", err->message will have been set
	 */
	if ((failures > 0) && (successes > 0))
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
	exit(ADM_SUCCESS);
}
