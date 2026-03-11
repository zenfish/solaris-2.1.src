#ident "@(#)show_client_props.c 1.26 92/05/27 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#include <stdio.h>
#include <string.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include <regexpr.h>
extern char *loc1, *loc2, *locs;
extern int nbra, regerrno, reglength;
extern char *braslist[], *braelist[];
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "system_impl.h"
#include "cl_database_parms.h"
#include "cl_database_errs.h"
#include "string_op.h"


#define	METHOD_NAME	SYS_SHOW_CLIENT_PROPS_MTHD

/*
 * Data shared by all the routines in this module
 */
static char thishost[SYS_NMLN];	/* for error messages */

main()
{
	/* working storage */
	Adm_data *inargs, *outargs;
	int err;
	Adm_error *errbuf;
	Adm_arg *argp;
	int len;
	char *matchstring;
	int client_unknown = 0;
	char *bootparams_files = "";
	char *bootparams_uniqueservername = "";
	char *bootparams_rootpath = "";
	char *bootparams_swappath = "";
	char *bootparams_dumppath = "";

	/* input parameters */
	char *hostname;		/* Name of host */
	char *namingserv;	/* Nameservice flag */
	int namingserv_flag;	/* Bitmask of nameservices */
	char *domain;		/* NIS domain to search in */
	char *db_hostname;	/* hostname for ufs database */
	char *database_host;		/* local version for adm_perf_mthd() */
	char *printable_database_host;	/* local version for adm_err_setf() */

	/* output parameters */
	char *primaryhostname = "";
	char *ipaddr = "";
	char *ipcomment = "";
	char *etheraddr = "";
	char *timezone = "";
	char *instruction_set = "";
	char *implementation_arch = "";
	char *os_name = "";
	char *os_version = "";
	char *run_hostname = "";
	char *install_hostname = "";
	char *run_hierarchy = "";
	char *install_hierarchy = "";
	char *clienttype = "";
	char *rootpath = "";
	char *swappath = "";
	char *swapsize = "";
	char *dumppath = "";
	char *dumpsize = "";

	timestamp("entering method show_client_props", "", TS_NOELAPSED);

	adm_init();	/* give framework a hook */
	timestamp("just returned from call to adm_init()", "", TS_NOELAPSED);
	/* get name of host we're running on for error messages */
	if (sysinfo(SI_HOSTNAME, thishost, sizeof(thishost)) <= 0)
		strcpy(thishost, "");
	/* this routine only does lookups, so all exits are always clean */
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
	timestamp("just returned from call to "
	    "adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN)",
	    "", TS_NOELAPSED);

	/* Parse required argument params from command line */

	/*
	 * get strings that describe which database we should use
	 *
	 * if any of these are not valid the subroutine will issue
	 * an error message and exit(ADM_FAILURE) directly without
	 * ever returning here
	 */
	get_db_strings(METHOD_NAME, &namingserv, &namingserv_flag,
	    &domain, &db_hostname);

	if (adm_args_geti(SYS_HOSTNAME_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_HOSTNAME_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep)) {
		hostname = argp->valuep;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, "\"\"", SYS_HOSTNAME_PAR);
		exit(ADM_FAILURE);
	}

	timestamp("fetched nameservice, domain, hostname, db_hostname, "
	    "and remoteflag args from invoker", "", TS_NOELAPSED);

	/* finished getting parameters from invoker */

	/* set local versions */
	if (db_hostname && *db_hostname &&
	    strcmp(db_hostname, thishost) != 0) {
		database_host = db_hostname;
		printable_database_host = db_hostname;
	} else {
		database_host = ADM_LOCALHOST;
		printable_database_host = thishost;
	}

	/* now get some additional info from available databases */

	/* all exits during getting additional info are clean */
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
	timestamp("returned from another call to "
	    "adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN)",
	    "", TS_NOELAPSED);

	/*
	 * This same input arg struct will be used
	 * for several submethod calls
	 */
	inargs = adm_args_newh();
	if (strlen(hostname))
		adm_args_puta(inargs, DB_HOSTNAME_PAR, ADM_STRING,
		    strlen(hostname), hostname);
	if (strlen(namingserv))
		adm_args_puta(inargs, DB_NAMESERVICE_PAR, ADM_STRING,
		    strlen(namingserv), namingserv);
	if (strlen(domain))
		adm_args_puta(inargs, DB_DOMAIN_PAR, ADM_STRING,
		    strlen(domain), domain);
	if (strlen(db_hostname))
		adm_args_puta(inargs, SYS_DB_HOSTNAME_PAR, ADM_STRING,
		    strlen(db_hostname), db_hostname);
	timestamp("set up nameservice, domain, hostname, "
	    "and db_hostname in arglist",
	    "", TS_NOELAPSED);

	/*
	 * Get client's IP address, primary name, and comment
	 * (Currently we don't do anything with the client's aliases if any)
	 */
	err = adm_perf_method(DB_GET_HOSTS_MTHD, inargs,
	    &outargs, &errbuf,
	    ADM_CLASS, DB_CLASS,
	    ADM_HOST, database_host,
	    ADM_ENDOPTS);
	timestamp("returned from invocation of sub-method "
	    "get_hosts on",
	    printable_database_host, TS_NOELAPSED);
	if (err != ADM_SUCCESS) {
		if (errbuf->type == ADM_ERR_CLASS)
			adm_err_setf(ADM_NOCATS,
			    SYS_ERR_IN_MTHD_ON_HOST,
			    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
			    METHOD_NAME,
			    DB_GET_HOSTS_MTHD, 
			    printable_database_host, errbuf->message);
		else /* (errbuf->type == ADM_SYSTEM) */
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_IN_FMWK),
			    METHOD_NAME,
			    errbuf->message);
	} else {
		if (adm_args_geta(outargs, DB_IPADDR_PAR, ADM_STRING, &argp)
		    != ADM_SUCCESS) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_NO_HOST),
			    METHOD_NAME, hostname);
			++client_unknown;	/* remember we had a problem */
			/*
			 * For better performance and because the user may reasonably
			 * expect it, we'll "give up" right away and let the GUI tell
			 * the user this host doesn't exist.
			 *
			 * If we kept going (which is what an earlier version of
			 * this code did), we might generate more "Unknown"s or might
			 * come up with some useful information.  But it could be
			 * difficult to present it to the user meaningfully.
			 */
			exit(ADM_FAILURE);
		} else {
			ipaddr = strdup(argp->valuep);
		}
		if ((adm_args_geta(outargs, DB_COMMENT_PAR, ADM_STRING, &argp) == 
		    ADM_SUCCESS) && (argp->valuep) && *(argp->valuep))
			ipcomment = strdup(argp->valuep);
		else
			ipcomment = NONE;

		if (adm_args_geta(outargs, DB_HOSTNAME_PAR, ADM_STRING, &argp)
		    != ADM_SUCCESS) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_NO_HOST),
			    METHOD_NAME, hostname);
		} else {
			primaryhostname = strdup(argp->valuep);
			/*
			 * For all following calls use primary hostname
			 * which may be different from hostname specified
			 * on input -- overwrite parameter in arglist
			 */
			adm_args_puta(inargs, DB_HOSTNAME_PAR, ADM_STRING,
			    strlen(primaryhostname), primaryhostname);
		}
	}
	adm_args_freeh(outargs);
	adm_err_freeh(errbuf);
	timestamp("finished all postprocessing of invocation of "
	    "sub-method get_hosts",
	    "", TS_NOELAPSED);

	/*
	 * Get client's Ethernet address
	 */
	err = adm_perf_method(DB_GET_ETHERS_MTHD, inargs,
	    &outargs, &errbuf,
	    ADM_CLASS, DB_CLASS,
	    ADM_HOST, database_host,
	    ADM_ENDOPTS);
	timestamp("returned from invocation of sub-method "
	    "get_ethers on",
	    printable_database_host, TS_NOELAPSED);
	if (err != ADM_SUCCESS) {
		if (errbuf->type == ADM_ERR_CLASS)
			adm_err_setf(ADM_NOCATS,
			    SYS_ERR_IN_MTHD_ON_HOST,
			    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
			    METHOD_NAME,
			    DB_GET_ETHERS_MTHD,
			    printable_database_host, errbuf->message);
		else /* (errbuf->type == ADM_SYSTEM) */
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_IN_FMWK),
			    METHOD_NAME,
			    errbuf->message);
		++client_unknown;	/* remember we had a problem */
	} else if (adm_args_geta(outargs, DB_ETHERADDR_PAR, ADM_STRING, &argp)
	    != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_NO_HOST),
		    METHOD_NAME, hostname);
		++client_unknown;	/* remember we had a problem */
	} else {
		etheraddr = strdup(argp->valuep);
	}
	adm_args_freeh(outargs);
	adm_err_freeh(errbuf);
	timestamp("finished all postprocessing of invocation of "
	    "sub-method get_ethers",
	    "", TS_NOELAPSED);

	/*
	 * Get client's Timezone entry
	 */
	err = adm_perf_method(DB_GET_TIMEZONE_MTHD, inargs,
	    &outargs, &errbuf,
	    ADM_CLASS, DB_CLASS,
	    ADM_HOST, database_host,
	    ADM_ENDOPTS);
	timestamp("returned from invocation of sub-method "
	    "get_timezone on",
	    printable_database_host, TS_NOELAPSED);
	if (err != ADM_SUCCESS) {
		if (errbuf->type == ADM_ERR_CLASS)
			adm_err_setf(ADM_NOCATS,
			    SYS_ERR_IN_MTHD_ON_HOST,
			    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
			    METHOD_NAME,
			    DB_GET_TIMEZONE_MTHD, 
			    printable_database_host, errbuf->message);
		else /* (errbuf->type == ADM_SYSTEM) */
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_IN_FMWK),
			    METHOD_NAME,
			    errbuf->message);
	} else if (adm_args_geta(outargs, DB_TIMEZONE_PAR, ADM_STRING, &argp)
	    == ADM_SUCCESS) {
		/*
		 * Not getting this is not necessarily an error
		 *
		 * no per-host entry in timezone map means
		 * host should use "same" timezone as domain
		 *
		 */
		timezone = strdup(argp->valuep);
	}
	adm_args_freeh(outargs);
	adm_err_freeh(errbuf);
	timestamp("finished all postprocessing of invocation of "
	    "sub-method get_timezone",
	    "", TS_NOELAPSED);

	/*
	 * Get client's bootparams entry
	 */
	err = adm_perf_method(DB_GET_BOOTPARAMS_MTHD, inargs,
	    &outargs, &errbuf,
	    ADM_CLASS, DB_CLASS,
	    ADM_HOST, database_host,
	    ADM_ENDOPTS);
	timestamp("returned from invocation of sub-method "
	    "get_bootparams on",
	    printable_database_host, TS_NOELAPSED);
	if (err != ADM_SUCCESS) {
		if (errbuf->type == ADM_CLASS)
			adm_err_setf(ADM_NOCATS,
			    SYS_ERR_IN_MTHD_ON_HOST,
			    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
			    METHOD_NAME,
			    DB_GET_BOOTPARAMS_MTHD, 
			    printable_database_host, errbuf->message);
		else /* (errbuf->type == ADM_SYSTEM) */
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_IN_FMWK),
			    METHOD_NAME,
			    errbuf->message);
	} else if ((adm_args_geta(outargs, DB_FS_PAR, ADM_STRING, &argp)
	    == ADM_SUCCESS) &&
	    (argp->valuep) &&
	    (strlen(argp->valuep) != 0)) {
		bootparams_files = strdup(argp->valuep);
		/*
		 * Parse the retrieved information into smaller pieces that
		 * we can use.
		 */
		err = parse_bootparams_entry(bootparams_files,
		    &bootparams_uniqueservername,
		    NULL,
		    &bootparams_rootpath,
		    &bootparams_swappath, &bootparams_dumppath,
		    NULL, NULL);

		if (err != 0) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_NO_SERVER),
			    METHOD_NAME, hostname);
		}
	}
	adm_args_freeh(inargs);
	adm_args_freeh(outargs);
	adm_err_freeh(errbuf);
	timestamp("finished all postprocessing of invocation of "
	    "sub-method get_bootparams",
	    "", TS_NOELAPSED);


	/* done obtaining and parsing additional info from databases */

	/* now process it into something meaningful */

	matchstring = compile("../export/exec/kvm/..", NULL, NULL);
	if (step(bootparams_rootpath, matchstring)) {
		/* judging from the pathname, this is an "install" client */
		install_hostname = bootparams_uniqueservername;
	}
	if (matchstring)
		free(matchstring);

	if ((strcmp(install_hostname, NONE) == 0) &&
	    ((strcmp(bootparams_rootpath, NONE) != 0) &&
	    (strcmp(bootparams_rootpath, UNKNOWN) != 0))) {
		run_hostname = bootparams_uniqueservername;
		clienttype = SYS_VAL_CLIENTTYPE_DISKLESS;
		rootpath = bootparams_rootpath;
		swappath = bootparams_swappath;
		dumppath = bootparams_dumppath;
	} else
		clienttype = SYS_VAL_CLIENTTYPE_DISKFULL;

	/* done munging information */

	/* finally pass all this info back to our invoker */

	adm_args_set(SYS_HOSTNAME_PAR, ADM_STRING,
	    strlen(primaryhostname), primaryhostname);
	adm_args_set(SYS_IPADDR_PAR, ADM_STRING,
	    strlen(ipaddr), ipaddr);
	adm_args_set(SYS_COMMENT_PAR, ADM_STRING,
	    strlen(ipcomment), ipcomment);
	adm_args_set(SYS_ETHERADDR_PAR, ADM_STRING,
	    strlen(etheraddr), etheraddr);
	adm_args_set(SYS_TIMEZONE_PAR, ADM_STRING,
	    strlen(timezone), timezone);
	adm_args_set(SYS_INSTRUCTION_SET_PAR, ADM_STRING,
	    strlen(instruction_set), instruction_set);
	adm_args_set(SYS_IMPLEMENTATION_ARCH_PAR, ADM_STRING,
	    strlen(implementation_arch), implementation_arch);
	adm_args_set(SYS_OS_NAME_PAR, ADM_STRING,
	    strlen(os_name), os_name);
	adm_args_set(SYS_OS_VERSION_PAR, ADM_STRING,
	    strlen(os_version), os_version);
	adm_args_set(SYS_RUN_HOSTNAME_PAR, ADM_STRING,
	    strlen(run_hostname), run_hostname);
	adm_args_set(SYS_RUN_HIERARCHY_PAR, ADM_STRING,
	    strlen(run_hierarchy), run_hierarchy);
	adm_args_set(SYS_INSTALL_HOSTNAME_PAR, ADM_STRING,
	    strlen(install_hostname), install_hostname);
	adm_args_set(SYS_INSTALL_HIERARCHY_PAR, ADM_STRING,
	    strlen(install_hierarchy), install_hierarchy);
	adm_args_set(SYS_CLIENTTYPE_PAR, ADM_STRING,
	    strlen(clienttype), clienttype);
	adm_args_set(SYS_ROOTPATH_PAR, ADM_STRING,
	    strlen(rootpath), rootpath);
	adm_args_set(SYS_SWAPPATH_PAR, ADM_STRING,
	    strlen(swappath), swappath);
	adm_args_set(SYS_SWAPSIZE_PAR, ADM_STRING,
	    strlen(swapsize), swapsize);
	adm_args_set(SYS_DUMPPATH_PAR, ADM_STRING,
	    strlen(dumppath), dumppath);
	adm_args_set(SYS_DUMPSIZE_PAR, ADM_STRING,
	    strlen(dumpsize), dumpsize);
	timestamp("finished setting return arg values back to invoker",
	    "", TS_NOELAPSED);

	timestamp("method show_client_props calling final exit",
	    "", TS_ELAPSED);

	exit (ADM_SUCCESS);
}
