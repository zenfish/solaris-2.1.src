#ident "@(#)config_system.c 1.35 92/09/07 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 * config_system
 *
 * Administrative method to add configuration information for a new system
 * to administrative databases on the local system or on the network.
 */

#include <stdio.h>
#include <sys/param.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include <rpcsvc/nis.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "cl_database_parms.h"
#include "cl_database_errs.h"
#include "system_impl.h"


#define EXECUTABLE_NAME SYS_CONFIG_SYSTEM_MTHD
#define METHOD_NAME method_id

/*
 * Utility macros 
 *
 * To make the code seem shorter -- typically only one line per parameter.
 * Perhaps could eventually be system-wide via /usr/include/admin/xxx.h.
 * Experimental version in use locally in this module at this time.  
 *
 * This version assumes that:
 *  1) We always want parameters from the most recent call, which are always
 *      accessible via the handle 'outargs'.
 *  2) A variable 'argp' is available to point at the arg structure.
 *  3) The argument is of type string.  
 */

#define get_retparm(name,value,default)						\
	if (adm_args_geta(outargs, name, ADM_STRING, &argp) == ADM_SUCCESS) {	\
		if (argp->valuep && *(argp->valuep))				\
			value = argp->valuep;					\
		else								\
			value = default;					\
	} else {								\
		value = "";							\
	}
/*
 * Data shared by all the routines in this module
 */
static char thishost[SYS_NMLN];	/* for error messages */
static char method_id[2*SYS_NMLN] = EXECUTABLE_NAME;	/* for error messages */
/* above could be pointer rather than array if we get hostname another way */

/* next is nameservice "context" for all routines in this module */
static char *namingserv;
static int namingserv_flag;
static char *domainname;

/* next are some shared variables */
static char *existing_ipcomment = "";
static char *existing_ipaliases = "";

/*
 * Error message generating routines
 * 
 * Call these if pre-existing information was found and it's
 * deemed to be a problem.  These will figure out the best
 * error message and call adm_err_setf() before returning.
 * Their caller can then exit(ADM_FAILURE).  
 * (If pre-existing information was found but was not deemed
 * to be a problem, don't call these routines.)
 */
static void
err_hostsmap(char *hostname, char *ipaddr, char *method_host)
{
	Adm_data *inargs_names, *inargs_addrs, *outargs;
	Adm_data *tofree1 = NULL, *tofree2 = NULL, *tofree3 = NULL;
	Adm_data *tofree4 = NULL, *tofree5 = NULL, *tofree6 = NULL;
	int err;
	Adm_error *errbuf;
	Adm_arg *argp;
	char *cur_ipaddr = "";
	char *cur_ipname = "";
	char *cur_ipaliases = "";
	char *cur_ipcomment = "";
	char *cur_eaddr = "";
	char *cur_ename = "";
	char *cur_ecomment = "";
	char *cur_tzone = "";

	/* set up argument structures for use in future calls */
	inargs_addrs = adm_args_newh();
	if (strlen(namingserv))
		adm_args_puta(inargs_addrs, DB_NAMESERVICE_PAR, ADM_STRING,
		    strlen(namingserv), namingserv);
	if (strlen(domainname))
		adm_args_puta(inargs_addrs, DB_DOMAIN_PAR, ADM_STRING,
		    strlen(domainname), domainname);
	if (strlen(ipaddr))
		adm_args_puta(inargs_addrs, DB_IPADDR_PAR, ADM_STRING,
		    strlen(ipaddr), ipaddr);

	inargs_names = adm_args_newh();
	if (strlen(namingserv))
		adm_args_puta(inargs_names, DB_NAMESERVICE_PAR, ADM_STRING,
		    strlen(namingserv), namingserv);
	if (strlen(domainname))
		adm_args_puta(inargs_names, DB_DOMAIN_PAR, ADM_STRING,
		    strlen(domainname), domainname);
	if (strlen(hostname))
		adm_args_puta(inargs_names, DB_HOSTNAME_PAR, ADM_STRING,
		    strlen(hostname), hostname);

	/* see if this info already exists in the hosts<->ipaddr table */
	adm_perf_method(DB_GET_HOSTS_MTHD, inargs_names,
	    &outargs, &errbuf,
	    ADM_CLASS, DB_CLASS,
	    ADM_HOST, method_host,
	    ADM_ENDOPTS);
	get_retparm(DB_HOSTNAME_PAR, cur_ipname, "");
	get_retparm(DB_IPADDR_PAR, cur_ipaddr, "");
	get_retparm(DB_ALIASES_PAR, cur_ipaliases, "");
	get_retparm(DB_COMMENT_PAR, cur_ipcomment, "");
	tofree1 = outargs;
	adm_err_freeh(errbuf);
	if (*cur_ipname && (strcmp(cur_ipname, hostname) == 0)) {
		/*
		 * we found the name in use as a primary hostname
		 * get the corresponding ethers info
		 */
		adm_perf_method(DB_GET_ETHERS_MTHD, inargs_names, &outargs, &errbuf, 
		    ADM_CLASS, DB_CLASS,
		    ADM_HOST, method_host,
		    ADM_ENDOPTS);
		get_retparm(DB_ETHERADDR_PAR, cur_eaddr, "");
		get_retparm(DB_COMMENT_PAR, cur_ecomment, "");
		tofree2 = outargs;
		adm_err_freeh(errbuf);
		if (*cur_ipaddr && (strcmp(cur_ipaddr, ipaddr) == 0)) {
			/*
			 * hostname in use as a primary hostname
			 * with the IP address we were going to use
			 * in other words the host already exists
			 */
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_HOST_ALREADY_EXISTS),
			    METHOD_NAME, hostname,
			    cur_eaddr, cur_ipaddr, 
			    cur_ipname, cur_ipaliases,
			    *cur_ipcomment ? cur_ipcomment : cur_ecomment);
		} else {
			/*
			 * hostname in use as a primary hostname
			 * but not by the ip address we want 
			 */
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_HOSTNAME_INUSE),
			    METHOD_NAME, hostname,
			    cur_eaddr, cur_ipaddr, 
			    cur_ipname, cur_ipaliases,
			    *cur_ipcomment ? cur_ipcomment : cur_ecomment);
		}
	} else if (*cur_ipname) {
		/*
		 * we found the hostname but not as a primary hostname
		 * so it must be an alias name
		 * get the matching ether info for it
		 */
		adm_args_puta(inargs_names, DB_HOSTNAME_PAR, ADM_STRING,
		    strlen(cur_ipname), cur_ipname);
		adm_perf_method(DB_GET_ETHERS_MTHD, inargs_names, &outargs, &errbuf, 
		    ADM_CLASS, DB_CLASS,
		    ADM_HOST, method_host,
		    ADM_ENDOPTS);
		get_retparm(DB_ETHERADDR_PAR, cur_eaddr, "");
		get_retparm(DB_COMMENT_PAR, cur_ecomment, "");
		tofree3 = outargs;
		adm_err_freeh(errbuf);
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_HOSTNAME_INUSE),
		    METHOD_NAME, hostname,
		    cur_eaddr, cur_ipaddr, 
		    cur_ipname, cur_ipaliases,
		    *cur_ipcomment ? cur_ipcomment : cur_ecomment);
	} else {
		/*
		 * we didn't find the hostname at all, either as
		 * a primary name or as an alias
		 * maybe the ipaddress is duplicate
		 */
		adm_perf_method(DB_GET_HOSTS_MTHD, inargs_addrs,
		    &outargs, &errbuf,
		    ADM_CLASS, DB_CLASS,
		    ADM_HOST, method_host,
		    ADM_ENDOPTS);
		get_retparm(DB_HOSTNAME_PAR, cur_ipname, "");
		get_retparm(DB_IPADDR_PAR, cur_ipaddr, "");
		get_retparm(DB_ALIASES_PAR, cur_ipaliases, "");
		get_retparm(DB_COMMENT_PAR, cur_ipcomment, "");
		tofree4 = outargs;
		adm_err_freeh(errbuf);
		/* and get corresponding ethers info if we can */
		if (*cur_ipname && (strcmp(cur_ipname, "") != 0)) {
			adm_args_puta(inargs_names, DB_HOSTNAME_PAR, ADM_STRING,
			    strlen(cur_ipname), cur_ipname);
			adm_perf_method(DB_GET_ETHERS_MTHD, inargs_names, &outargs, &errbuf, 
			    ADM_CLASS, DB_CLASS,
			    ADM_HOST, method_host,
			    ADM_ENDOPTS);
			get_retparm(DB_ETHERADDR_PAR, cur_eaddr, "");
			tofree5 = outargs;
			adm_err_freeh(errbuf);
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_IPADDR_INUSE),
			    METHOD_NAME, ipaddr,
			    cur_eaddr, cur_ipaddr, 
			    cur_ipname, cur_ipaliases,
			    *cur_ipcomment ? cur_ipcomment : cur_ecomment);
		}
	}

	adm_args_freeh(inargs_addrs);
	adm_args_freeh(inargs_names);

	if (tofree1) adm_args_freeh(tofree1);
	if (tofree2) adm_args_freeh(tofree2);
	if (tofree3) adm_args_freeh(tofree3);
	if (tofree4) adm_args_freeh(tofree4);
	if (tofree5) adm_args_freeh(tofree5);
	if (tofree6) adm_args_freeh(tofree6);

	return;
}

static void
err_ethersmap(char *etheraddr, char *hostname, char *method_host)
{
	Adm_data *inargs_names, *inargs_addrs, *outargs;
	Adm_data *tofree1 = NULL, *tofree2 = NULL, *tofree3 = NULL;
	Adm_data *tofree4 = NULL, *tofree5 = NULL, *tofree6 = NULL;
	int err;
	Adm_error *errbuf;
	Adm_arg *argp;
	char *cur_ipaddr = "";
	char *cur_ipname = "";
	char *cur_ipaliases = "";
	char *cur_ipcomment = "";
	char *cur_eaddr = "";
	char *cur_ename = "";
	char *cur_ecomment = "";
	char *cur_tzone = "";

	/* set up argument structures for use in future calls */
	inargs_addrs = adm_args_newh();
	if (strlen(namingserv))
		adm_args_puta(inargs_addrs, DB_NAMESERVICE_PAR, ADM_STRING,
		    strlen(namingserv), namingserv);
	if (strlen(domainname))
		adm_args_puta(inargs_addrs, DB_DOMAIN_PAR, ADM_STRING,
		    strlen(domainname), domainname);
	if (strlen(etheraddr))
		adm_args_puta(inargs_addrs, DB_ETHERADDR_PAR, ADM_STRING,
		    strlen(etheraddr), etheraddr);

	inargs_names = adm_args_newh();
	if (strlen(namingserv))
		adm_args_puta(inargs_names, DB_NAMESERVICE_PAR, ADM_STRING,
		    strlen(namingserv), namingserv);
	if (strlen(domainname))
		adm_args_puta(inargs_names, DB_DOMAIN_PAR, ADM_STRING,
		    strlen(domainname), domainname);
	if (strlen(hostname))
		adm_args_puta(inargs_names, DB_HOSTNAME_PAR, ADM_STRING,
		    strlen(hostname), hostname);

	/* check specified hostname */
	adm_perf_method(DB_GET_ETHERS_MTHD, inargs_names,
	    &outargs, &errbuf,
	    ADM_CLASS, DB_CLASS,
	    ADM_HOST, method_host,
	    ADM_ENDOPTS);
	get_retparm(DB_HOSTNAME_PAR, cur_ename, "");
	get_retparm(DB_ETHERADDR_PAR, cur_eaddr, "");
	tofree1 = outargs;
	adm_err_freeh(errbuf);
	if (*cur_ename && (strcmp(cur_ename, hostname) == 0)) {
		/*
		 * we found the name in use as an ethers hostname
		 * get the rest of the info from the ip file
		 */
		adm_perf_method(DB_GET_HOSTS_MTHD, inargs_names,
		    &outargs, &errbuf,
		    ADM_CLASS, DB_CLASS,
		    ADM_HOST, method_host,
		    ADM_ENDOPTS);
		get_retparm(DB_HOSTNAME_PAR, cur_ipname, "");
		get_retparm(DB_IPADDR_PAR, cur_ipaddr, "");
		get_retparm(DB_ALIASES_PAR, cur_ipaliases, "");
		get_retparm(DB_COMMENT_PAR, cur_ipcomment, "");
		tofree2 = outargs;
		adm_err_freeh(errbuf);
		if (*cur_eaddr && (strcmp(cur_eaddr, etheraddr) == 0)) {
			/*
			 * hostname in use as a primary hostname
			 * with the ether address we were going to use
			 */
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_HOSTNAME_INUSE),
			    METHOD_NAME, hostname,
			    cur_eaddr, cur_ipaddr, 
			    cur_ipname, cur_ipaliases,
			    *cur_ipcomment ? cur_ipcomment : cur_ecomment);
		} else {
			/*
			 * hostname in use as a primary hostname
			 * but not by the ether address we want 
			 */
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_HOSTNAME_INUSE),
			    METHOD_NAME, hostname,
			    cur_eaddr, cur_ipaddr, 
			    cur_ipname, cur_ipaliases,
			    *cur_ipcomment ? cur_ipcomment : cur_ecomment);
		}
	} else {
		/*
		 * we didn't find the hostname,
		 * so maybe the etheraddress is duplicate
		 */
		adm_perf_method(DB_GET_ETHERS_MTHD, inargs_addrs,
		    &outargs, &errbuf,
		    ADM_CLASS, DB_CLASS,
		    ADM_HOST, method_host,
		    ADM_ENDOPTS);
		get_retparm(DB_HOSTNAME_PAR, cur_ename, "");
		get_retparm(DB_ETHERADDR_PAR, cur_eaddr, "");
		tofree3 = outargs;
		adm_err_freeh(errbuf);
		/* and get corresponding ip info if we can */
		if (*cur_ename && (strcmp(cur_ename, "") != 0)) {
			/* modify names args to use actual current hostname */
			adm_args_puta(inargs_names, DB_HOSTNAME_PAR, ADM_STRING,
			    strlen(cur_ename), cur_ename);
			adm_perf_method(DB_GET_HOSTS_MTHD, inargs_names,
			    &outargs, &errbuf,
			    ADM_CLASS, DB_CLASS,
			    ADM_HOST, method_host,
			    ADM_ENDOPTS);
			get_retparm(DB_HOSTNAME_PAR, cur_ipname, "");
			get_retparm(DB_IPADDR_PAR, cur_ipaddr, "");
			get_retparm(DB_ALIASES_PAR, cur_ipaliases, "");
			get_retparm(DB_COMMENT_PAR, cur_ipcomment, "");
			tofree4 = outargs;
			adm_err_freeh(errbuf);
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_ETHERADDR_INUSE),
			    METHOD_NAME, etheraddr,
			    cur_eaddr, cur_ipaddr, 
			    cur_ipname, cur_ipaliases,
			    *cur_ipcomment ? cur_ipcomment : cur_ecomment);
		}
	}

	adm_args_freeh(inargs_addrs);
	adm_args_freeh(inargs_names);

	if (tofree1) adm_args_freeh(tofree1);
	if (tofree2) adm_args_freeh(tofree2);
	if (tofree3) adm_args_freeh(tofree3);
	if (tofree4) adm_args_freeh(tofree4);
	if (tofree5) adm_args_freeh(tofree5);
	if (tofree6) adm_args_freeh(tofree6);

	return;
}

/* variables shared between main() and backout() */
static Adm_data *inargs_all;
static int need_hosts_reversed = 0, need_ethers_reversed = 0;
static int need_timezone_reversed = 0;
static int dirty_returns = 0;
/*
 * Above counter is number of times a
 * sub-method was unable to completely back out after a failure. 
 * We can back out our own changes
 * but we can't compensate for backout failure in a sub-method.
 * So if this counter is non-zero we must return FAILDIRTY even if 
 * we're successful in backing out all our own changes.
 */

void
backout(char *method_host)
/* always call before exit(ADM_FAILURE) */
{
	Adm_data *outargs;
	int err;
	Adm_error *errbuf;
	int could_not_back_out = 0;

	if (need_hosts_reversed) {
		err = adm_perf_method(DB_REMOVE_HOSTS_MTHD, inargs_all,
		    &outargs, &errbuf,
		    ADM_CLASS, DB_CLASS,
		    ADM_HOST, method_host,
		    ADM_ENDOPTS);
#ifdef DEBUG
printf("tried to back out hosts, err = %d\n", err);
#endif DEBUG
		if (err != ADM_SUCCESS)
			++could_not_back_out;
		need_hosts_reversed = 0;	/* remember we tried backout */
		adm_args_freeh(outargs);
		adm_err_freeh(errbuf);
	}

	if (need_ethers_reversed) {
		err = adm_perf_method(DB_REMOVE_ETHERS_MTHD, inargs_all,
		    &outargs, &errbuf,
		    ADM_CLASS, DB_CLASS,
		    ADM_HOST, method_host,
		    ADM_ENDOPTS);
#ifdef DEBUG
printf("tried to back out ethers, err = %d\n", err);
#endif DEBUG
		if (err != ADM_SUCCESS)
			++could_not_back_out;
		need_ethers_reversed = 0;	/* remember we tried backout */
		adm_args_freeh(outargs);
		adm_err_freeh(errbuf);
	}

	if (need_timezone_reversed) {
		err = adm_perf_method(DB_REMOVE_TIMEZONE_MTHD, inargs_all,
		    &outargs, &errbuf,
		    ADM_CLASS, DB_CLASS,
		    ADM_HOST, method_host,
		    ADM_ENDOPTS);
#ifdef DEBUG
printf("tried to back out timezone, err = %d\n", err);
#endif DEBUG
		if (err != ADM_SUCCESS)
			++could_not_back_out;
		need_timezone_reversed = 0;	/* remember we tried backout */
		adm_args_freeh(outargs);
		adm_err_freeh(errbuf);
	}

	if ((could_not_back_out == 0) && (dirty_returns == 0)) {
#ifdef DEBUG
printf("setting FAILCLEAN at end of backout()\n");
#endif DEBUG
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
	}

	return;
}

main(int argc, char *argv[])
{
	Adm_data *outargs;
	int err;
	Adm_error *errbuf;
	Adm_arg *argp;
	char *hostname;
	char *ipaddr;
	char *etheraddr;
	char *comment;
	char *timezone;
	char *method_host; 
	char *db_hostname = "";
	int cannot_update_failures = 0;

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
#ifdef DEBUG
printf("setting FAILCLEAN at beginning of parameter parsing\n");
#endif DEBUG
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);

	/* Parse params from command line */

	/* Get the new system's hostname - no default */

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

	/*
	 * Get the new system's ip address - no default
	 */

	if (adm_args_geti(SYS_IPADDR_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_IPADDR_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep)) {
		ipaddr = argp->valuep;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, "\"\"", SYS_IPADDR_PAR);
		exit(ADM_FAILURE);
	}

	/*
	 * Get the new system's ethernet address - no default
	 */

	if (adm_args_geti(SYS_ETHERADDR_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_ETHERADDR_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep)) {
		etheraddr = argp->valuep;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, "\"\"", SYS_ETHERADDR_PAR);
		exit(ADM_FAILURE);
	}

	/*
	 * Get the naming service and domainname, if applicable.
	 *
	 * If the selected naming service is /etc, then the sub-methods
	 * are called on the /etc server, else they are called locally.
	 */
	get_db_strings(METHOD_NAME, &namingserv, &namingserv_flag,
	    &domainname, &db_hostname);
	if (namingserv_flag & SYS_NS_UFS_BIT)
                method_host = db_hostname;
        else
                method_host = thishost;

	/*
	 * Get optional comment string describing the new system
	 */
	if (adm_args_geti(SYS_COMMENT_PAR, ADM_STRING, &argp) == ADM_SUCCESS &&
	     argp->valuep && *(argp->valuep))
		comment = argp->valuep;
	else
		comment = "";

	/*
	 * Get the new system's timezone, if applicable
	 */

	if (adm_args_geti(SYS_TIMEZONE_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_TIMEZONE_PAR);
		exit(ADM_FAILURE);
	}
	timezone = argp->valuep;

	/* finished fetching input parameters */

	/*
	 * Now perform the request  
	 *
	 * Zeroth, set up an argument structure we can use
	 */

	inargs_all = adm_args_newh();
	adm_args_puta(inargs_all, DB_NAMESERVICE_PAR, ADM_STRING,
	    strlen(namingserv), namingserv);
	if (strlen(domainname))
		adm_args_puta(inargs_all, DB_DOMAIN_PAR, ADM_STRING,
		    strlen(domainname), domainname);
	if (strlen(etheraddr))
		adm_args_puta(inargs_all, DB_ETHERADDR_PAR, ADM_STRING,
		    strlen(etheraddr), etheraddr);
	if (strlen(ipaddr))
		adm_args_puta(inargs_all, DB_IPADDR_PAR, ADM_STRING,
		    strlen(ipaddr), ipaddr);
	if (strlen(hostname))
		adm_args_puta(inargs_all, DB_HOSTNAME_PAR, ADM_STRING,
		    strlen(hostname), hostname);
	if (strlen(timezone))
		adm_args_puta(inargs_all, DB_TIMEZONE_PAR, ADM_STRING,
		    strlen(timezone), timezone);
	if (strlen(comment))
		adm_args_puta(inargs_all, DB_COMMENT_PAR, ADM_STRING,
		    strlen(comment), comment);
	adm_args_puta(inargs_all, DB_ADDFLAG_PAR, ADM_STRING,
		strlen(DB_VAL_ADDONLY), DB_VAL_ADDONLY);

	/*
	 * First, set up the system's host database
	 */

	err = adm_perf_method(DB_SET_HOSTS_MTHD, inargs_all,
	    &outargs, &errbuf,
	    ADM_CLASS, DB_CLASS,
	    ADM_HOST, method_host,
	    ADM_ENDOPTS);

	if (err != ADM_SUCCESS) {
		/*
		 * sub-method probably failed completely and cleanly,
		 * but just in case it didn't, pass the CLEAN/DIRTY
		 * flag back to our invoker
		 */
		if (errbuf->cleanup == ADM_FAILDIRTY) {
			adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		}
		/*
		 * prepare to pass back the error message we
		 * got from the sub-method
		 * (we may overwrite this with a more specific message)
		 */
		adm_err_setf(ADM_NOCATS,
		    SYS_ERR_IN_MTHD_ON_HOST,
		    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
		    METHOD_NAME, DB_SET_HOSTS_MTHD,
		    method_host, errbuf->message);
		err_hostsmap(hostname, ipaddr, method_host);
		exit(ADM_FAILURE);
	} else {
		/*
		 * we made a significant change,
		 * any future failure will be dirty
		 * unless we can undo it
		 */
		++need_hosts_reversed;
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
	}

	adm_args_freeh(outargs);	/* free output args */
	adm_err_freeh(errbuf);		/* free errbuf handle */

	/*
	 * Second, set up the system's ethernet database
	 */

	err = adm_perf_method(DB_SET_ETHERS_MTHD, inargs_all,
	    &outargs, &errbuf,
	    ADM_CLASS, DB_CLASS,
	    ADM_HOST, method_host,
	    ADM_ENDOPTS);

	if (err != ADM_SUCCESS) {
		/*
		 * sub-method probably failed completely and cleanly,
		 * but just in case it didn't, pass the CLEAN/DIRTY
		 * flag back to our invoker
		 */
		if (errbuf->cleanup == ADM_FAILDIRTY) {
			adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
			++dirty_returns;
		}
		/*
		 * prepare to pass back the error message we
		 * got from the sub-method
		 * (we may overwrite this with a more specific message)
		 */
		adm_err_setf(ADM_NOCATS,
		    SYS_ERR_IN_MTHD_ON_HOST,
		    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
		    METHOD_NAME, DB_SET_ETHERS_MTHD,
		    method_host, errbuf->message);
		/*
		 * we failed to add new info
		 *
		 */
		backout(method_host);
		err_ethersmap(etheraddr, hostname, method_host);
		exit(ADM_FAILURE);
	} else {
		/*
		 * we made a significant change,
		 * any future failure will be dirty
		 * unless we can undo it
		 */
		++need_ethers_reversed;
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
	}

	adm_args_freeh(outargs);	/* free output args */
	adm_err_freeh(errbuf);		/* free errbuf handle */

	/*
	 * Fourth, set up the system's timezone, if provided
	 * If not provided, we are done, so quit
	 *
	 * Timezone not provided means "same as domain".
	 * In this case we should check that an entry with
	 * the domain name as key exists.  
	 */

	if (timezone && *timezone) {
		err = adm_perf_method(DB_SET_TIMEZONE_MTHD, inargs_all,
		    &outargs, &errbuf,
		    ADM_CLASS, DB_CLASS,
		    ADM_HOST, method_host,
		    ADM_ENDOPTS);

		/* initial test of result of sub-method */
		if (err != ADM_SUCCESS) {
			/*
			 * sub-method probably failed completely and cleanly,
			 * but just in case it didn't, pass the CLEAN/DIRTY
			 * flag back to our invoker
			 */
			if (errbuf->cleanup == ADM_FAILDIRTY) {
				adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
				++dirty_returns;
			}
			/*
			 * prepare to pass back the error message we
			 * got from the sub-method
			 * (we may overwrite this with a more specific message)
			 */
			adm_err_setf(ADM_NOCATS,
			    SYS_ERR_IN_MTHD_ON_HOST,
			    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
			    METHOD_NAME, DB_SET_TIMEZONE_MTHD,
			    method_host, errbuf->message);
			/*
			 * we failed to add new info
			 *
			 */
			backout(method_host);
			exit(ADM_FAILURE);
		} else {
			/*
			 * we made a significant change,
			 * any future failure will be dirty
			 * unless we can undo it
			 */
			++need_timezone_reversed;
			adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		}

		adm_args_freeh(outargs);	/* free output args */
		adm_err_freeh(errbuf);		/* free errbuf handle */
	}

	if (cannot_update_failures == 0) {
		/*
		 * we made it all the way to the end,
		 * so our (successful) exit is probably clean
		 */
		if (dirty_returns == 0) {
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		}
		exit(ADM_SUCCESS);
	} else {
		backout(method_host);
		exit(ADM_FAILURE);
	}
}
