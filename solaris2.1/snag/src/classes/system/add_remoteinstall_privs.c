/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)add_remoteinstall_privs.c	1.9	92/10/06 SMI"

#ifndef TIMESTAMP
#define	TIMESTAMP	1	/* turn on performance monitoring for now */
#endif


/*
 * add_remoteinstall_privs
 *
 * Administrative method to add remote install privileges
 * to an existing system. That system is already known
 * in the hosts database of the name service.
 */

#include <stdio.h>
#include <sys/param.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include <rpcsvc/nis.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "cl_database_parms.h"
#include "cl_database_errs.h"
#include "system_impl.h"


#define	METHOD_NAME	SYS_ADD_REMOTEINSTALL_PRIVS_MTHD

/*
 * Counter for possible number of systems whose databases we have to update.
 * When we get to the point of supporting updates to multiple /etc servers,
 * this would become a value passed into this module.
 */
#define MAX_UPDATES     2

/*
 * Data shared by all the routines in this module
 */
static char thishost[SYS_NMLN];	/* for error messages */
/* next is nameservice "context" for all routines in this module */
static char *namingserv;
static int namingserv_inx;
static char *domainname;
static char *db_hostname;
/*
 * Utility macros
 *
 * These versions assume that:
 *  1) We always want parameters from the most recent call, which are always
 *      accessible via the handle 'outargs'.
 *  2) A global variable 'argp' is available to point at the arg structure.
 */
/*
 * Get returned parameter, store it into local variable, 
 * write it over top of any existing value in 'clientargs', and
 * pass a copy of the new value back up to our invoker
 */
#define	copyparmback(parmname,localvar)					\
	if ((adm_args_geta(outargs, parmname, ADM_STRING, &argp)	\
	    == ADM_SUCCESS) &&						\
	    (argp->valuep) && (*(argp->valuep)) &&			\
	    (strcmp(localvar, argp->valuep) != 0)) {			\
		localvar = strdup(argp->valuep);			\
		adm_args_puta(clientargs, parmname, ADM_STRING,		\
		    strlen(localvar), localvar);			\
		adm_args_set(parmname, ADM_STRING, 			\
		    strlen(localvar), localvar);			\
	}
/*
 * Get returned value and store it into local variable.
 * If no returned value is found set the local variable to a default.
 */
#define get_retparm(name,value,default)						\
	{									\
	if ((adm_args_geta(outargs, name, ADM_STRING, &argp) == ADM_SUCCESS) &&	\
	    (argp->valuep) && (*(argp->valuep)))				\
		value = argp->valuep;						\
	else									\
		value = default;						\
	}
/*
 * currently warning messages are returned as an argument rather than
 * through the normal framework mechanism because our TCL-based 
 * interpreter does not examine or save the error structure it gets 
 * from the framework if the return code is ADM_SUCCESS 
 */
#define returnwarning(errbuf,submethod)					\
	if ((errbuf != NULL) && (errbuf->message != NULL)		\
	    && (*errbuf->message != '\0')) {				\
		/* we got back a warning message */			\
		if (warningcnt++ == 0) {				\
			/* it's the first one we've gotten */		\
			adm_args_set(SYS_MESSAGE_PAR, ADM_STRING,	\
			    strlen(errbuf->message), errbuf->message);	\
			adm_err_setf(ADM_NOCATS,			\
			    SYS_ERR_IN_MTHD_ON_HOST,			\
			    SYSTEM_MSGS(SYS_ERR_IN_MTHD),		\
			    METHOD_NAME, submethod,			\
			    errbuf->message);				\
		}							\
	}
	


static int
check_hostsmap(char *hostname, char *ipaddr, char *method_host)
{
	Adm_data *inargs, *outargs;
	int err;
	Adm_error *errbuf;
	Adm_arg *argp;
	char *cur_ipaddr = "";
	char *cur_ipname = "";

	/* set up argument structures for use in future calls */
	inargs = adm_args_newh();
	if (strlen(namingserv))
		adm_args_puta(inargs, DB_NAMESERVICE_PAR, ADM_STRING,
		    strlen(namingserv), namingserv);
	if (strlen(domainname))
		adm_args_puta(inargs, DB_DOMAIN_PAR, ADM_STRING,
		    strlen(domainname), domainname);
	if (strlen(hostname))
		adm_args_puta(inargs, DB_HOSTNAME_PAR, ADM_STRING,
		    strlen(hostname), hostname);
	if (strlen(ipaddr))
		adm_args_puta(inargs, DB_IPADDR_PAR, ADM_STRING,
		    strlen(ipaddr), ipaddr);

	/* see if this info already exists in the hosts<->ipaddr table */
	if ((err = adm_perf_method(DB_GET_HOSTS_MTHD, inargs,
	    &outargs, &errbuf,
	    ADM_CLASS, DB_CLASS,
	    ADM_HOST, method_host,
	    ADM_ENDOPTS)) !=
	    ADM_SUCCESS) {
		adm_args_freeh(inargs);
		adm_args_freeh(outargs);
		adm_err_freeh(errbuf);
		return(ADM_FAILURE);
	} else {
		get_retparm(DB_HOSTNAME_PAR, cur_ipname, "");
		get_retparm(DB_IPADDR_PAR, cur_ipaddr, "");
	}
	if ((*cur_ipname && (strcmp(cur_ipname, hostname) == 0)) &&
	    (*cur_ipaddr && (strcmp(cur_ipaddr, ipaddr) == 0))) {
		adm_args_freeh(inargs);
		adm_args_freeh(outargs);
		adm_err_freeh(errbuf);
 		return(ADM_SUCCESS);
	} else {
		adm_args_freeh(inargs);
		adm_args_freeh(outargs);
		adm_err_freeh(errbuf);
		return(ADM_FAILURE);
	}
}

/*
 * return ADM_SUCCESS if the existing record is compatible (i.e. "matches")
 * the supplied etheraddr and hostname, otherwise return ADM_FAILURE
 */
static int
check_ethersmap(char *etheraddr, char *hostname, char *method_host)
{
	Adm_data *inargs, *outargs;
	int err;
	Adm_error *errbuf;
	Adm_arg *argp;
	char *cur_eaddr = "";
	char *cur_ename = "";

	/* set up argument structures for use in future calls */
	inargs = adm_args_newh();
	if (strlen(namingserv))
		adm_args_puta(inargs, DB_NAMESERVICE_PAR, ADM_STRING,
		    strlen(namingserv), namingserv);
	if (strlen(domainname))
		adm_args_puta(inargs, DB_DOMAIN_PAR, ADM_STRING,
		    strlen(domainname), domainname);
	if (strlen(hostname))
		adm_args_puta(inargs, DB_HOSTNAME_PAR, ADM_STRING,
		    strlen(hostname), hostname);
	if (strlen(etheraddr))
		adm_args_puta(inargs, DB_ETHERADDR_PAR, ADM_STRING,
		    strlen(etheraddr), etheraddr);

	/* see if this info already exists in the hosts<->eaddr table */
	if ((err = adm_perf_method(DB_GET_ETHERS_MTHD, inargs,
	    &outargs, &errbuf,
	    ADM_CLASS, DB_CLASS,
	    ADM_HOST, method_host,
	    ADM_ENDOPTS)) !=
	    ADM_SUCCESS) {
		adm_args_freeh(inargs);
		adm_args_freeh(outargs);
		adm_err_freeh(errbuf);
		return(ADM_FAILURE);
	} else {
		get_retparm(DB_HOSTNAME_PAR, cur_ename, "");
		get_retparm(DB_ETHERADDR_PAR, cur_eaddr, "");
	}
	if ((*cur_ename && (strcmp(cur_ename, hostname) == 0)) &&
	    (*cur_eaddr && (strcmp(cur_eaddr, etheraddr) == 0))) {
		adm_args_freeh(inargs);
		adm_args_freeh(outargs);
		adm_err_freeh(errbuf);
 		return(ADM_SUCCESS);
	} else {
		adm_args_freeh(inargs);
		adm_args_freeh(outargs);
		adm_err_freeh(errbuf);
		return(ADM_FAILURE);
	}
}

/*
 * call after an inconsistency was detected between the ethers map
 * and the data we wanted to add
 *
 * if possible, construct a more specific error message and set
 * it up, possibly overwriting what was already there, for return 
 * to our invoker's invoker
 * otherwise do nothing, relying on the the error message that's
 * already there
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
		 * so it must be the ipaddress that's duplicate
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
		if (*cur_ipname) {
			adm_args_puta(inargs_names, DB_HOSTNAME_PAR, ADM_STRING,
			    strlen(cur_ipname), cur_ipname);
			adm_perf_method(DB_GET_ETHERS_MTHD, inargs_names, &outargs, &errbuf, 
			    ADM_CLASS, DB_CLASS,
			    ADM_HOST, method_host,
			    ADM_ENDOPTS);
			get_retparm(DB_ETHERADDR_PAR, cur_eaddr, "");
			tofree5 = outargs;
			adm_err_freeh(errbuf);
		}
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IPADDR_INUSE),
		    METHOD_NAME, ipaddr,
		    cur_eaddr, cur_ipaddr, 
		    cur_ipname, cur_ipaliases,
		    *cur_ipcomment ? cur_ipcomment : cur_ecomment);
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
		 * so it must be the etheraddress that's duplicate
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
		if (*cur_ename) {
			/* modify names args to use actual current hostname */
			adm_args_puta(inargs_names, DB_HOSTNAME_PAR, ADM_STRING,
			    strlen(cur_ename), cur_ename);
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

int
main(int argc, char *argv[])
{
	Adm_data *clientargs, *inargs, *outargs;
	int err, i;
	Adm_error *errbuf;
	Adm_arg *argp;
	/* server that provides remote install services */
	char *installhostname_initial = "";	/* initial (canonical?) hostname */
	char *installhostname_interface = "";	/* most relevant interface */
	char *install_netifname = "";
	char *install_hierarchy = "";
	char *install_ipaddr = "";
	char *cd_device = "";
	char *clientname = "";		/* client's hostname */
	char *clientcomment = "";
	char *clientipaddr = "";
	char *clientether = "";
	char *instruction_set = "";
	char *implementation_arch = "";
	char *os_name = "";
	char *os_version = "";
	char *clienttype = "";
	char *clientroot = "";
	char *method_host = "";
	int warningcnt = 0;

	timestamp("entering method add_remoteinstall_privs", "", TS_NOELAPSED);
	adm_init();	/* give framework a hook */
	/* get name of host we're running on for error messages */
	if (sysinfo(SI_HOSTNAME, thishost, sizeof(thishost)) <= 0)
		strcpy(thishost, "");
	/* all failures during parameter parsing are clean */
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
	timestamp("initialization complete, running on host", thishost, TS_NOELAPSED);

	/* Parse params from command line */

	/*
	 * Get the install server's host name - no default
	 */

	if (adm_args_geti(SYS_INSTALL_HOSTNAME_PAR, ADM_STRING, &argp) !=
	    ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_INSTALL_HOSTNAME_PAR);
		exit(ADM_FAILURE);
	}
	if ((argp->valuep) && (*(argp->valuep))) {
		installhostname_initial = argp->valuep;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, "\"\"", SYS_INSTALL_HOSTNAME_PAR);
		exit(ADM_FAILURE);
	}

	/*
	 * Within this method all requests are treated
	 * as though they were for "DISKFULL" clients
	 */

	clienttype = SYS_VAL_CLIENTTYPE_DISKFULL;

	/* Get the client's hostname - no default */

	if (adm_args_geti(SYS_HOSTNAME_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_HOSTNAME_PAR);
		exit(ADM_FAILURE);
	}
	if ((argp->valuep) && (*(argp->valuep))) {
		clientname = argp->valuep;
		if (!valid_hostname(clientname)) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
			    METHOD_NAME,
			    clientname, SYS_HOSTNAME_PAR);
			exit(ADM_FAILURE);
		}
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, "\"\"", SYS_HOSTNAME_PAR);
		exit(ADM_FAILURE);
	}

	/* Get the client's Network Address (ip)- no default */

	if (adm_args_geti(IPADDR_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, IPADDR_PAR);
		exit(ADM_FAILURE);
	}
	if ((argp->valuep) && (*(argp->valuep))) {
		clientipaddr = argp->valuep;
		if (!valid_host_ip_addr(clientipaddr)) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
			    METHOD_NAME,
			    clientipaddr, SYS_IPADDR_PAR);
			exit(ADM_FAILURE);
		}
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, "\"\"", SYS_IPADDR_PAR);
		exit(ADM_FAILURE);
	}

	/*
	 * Get the client's ethernet address
	 * Blank means it's already available and we need not update it
	 */
	
	if (adm_args_geti(ETHERADDR_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, ETHERADDR_PAR);
		exit(ADM_FAILURE);
	}
	clientether = argp->valuep;
	if (clientether && *clientether &&
	    !valid_host_ether_addr(clientether)) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME,
		    clientether, SYS_ETHERADDR_PAR);
		exit(ADM_FAILURE);
	}

	/*
	 * Get optional comment string describing the system
	 */
	if (adm_args_geti(SYS_COMMENT_PAR, ADM_STRING, &argp) == ADM_SUCCESS &&
	     (argp->valuep) && (*(argp->valuep)))
		clientcomment = argp->valuep;

	/* 
	 * Get the client's architecture strings - no default 
	 *
	 */
	if ((err = get_arch_strings(&instruction_set, &implementation_arch,
				&os_name, &os_version)) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, arch_xlate(err));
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
	    &domainname, &db_hostname);

	timestamp("database parameters input ", namingserv, TS_NOELAPSED);

	/*
	 * Get pathname of install hierarchy
	 * (usually the mount point for the install CD)
	 */
	if ((adm_args_geti(SYS_INSTALL_HIERARCHY_PAR, ADM_STRING, &argp) ==
	    ADM_SUCCESS)  && (argp->valuep) && (*(argp->valuep)))
		install_hierarchy = argp->valuep;
	else
		install_hierarchy = "";

	timestamp("finished parsing input parameters", "", TS_NOELAPSED);
	/* end of parameter parsing */

	/* find out some additional data */
	/* failures are still clean, nothing modified yet */
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);

	/*
	 * First, figure out if we are going to be using
	 * the best possible choice of network interface
	 * for serving this client.
	 */

	inargs = adm_args_newh();
	adm_args_puta(inargs, SYS_IPADDR_PAR, ADM_STRING,
	    strlen(clientipaddr), clientipaddr);
	adm_args_puta(inargs, SYS_HOSTNAME_PAR, ADM_STRING,
	    strlen(clientname), clientname);

	err = adm_perf_method(SYS_GET_BEST_NET_IF_MTHD, inargs,
	    &outargs, &errbuf,
	    ADM_CLASS, SYS_CLASS,
	    ADM_HOST, installhostname_initial,
	    ADM_ENDOPTS);
	timestamp("back from ", SYS_GET_BEST_NET_IF_MTHD, TS_NOELAPSED);

	if (err != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_ERR_IN_MTHD_ON_HOST,
		    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
		    METHOD_NAME,
		    SYS_GET_BEST_NET_IF_MTHD, installhostname_initial,
		    errbuf->message);
		exit(ADM_FAILURE);
	}
	adm_args_geta(outargs, SYS_HOSTNAME_PAR, ADM_STRING, &argp);
	installhostname_interface = strdup(argp->valuep);
	adm_args_geta(outargs, SYS_NETIF_PAR, ADM_STRING, &argp);
	install_netifname = strdup(argp->valuep);
	adm_args_geta(outargs, SYS_IPADDR_PAR, ADM_STRING, &argp);
	install_ipaddr = strdup(argp->valuep);
	returnwarning(errbuf, SYS_GET_BEST_NET_IF_MTHD);

	if (strcmp(installhostname_initial, installhostname_interface) != 0) {
		/* parrot changed value back to caller */
		adm_args_set(SYS_INSTALL_HOSTNAME_PAR, ADM_STRING,
		    strlen(installhostname_interface),
		    installhostname_interface);
	}

	adm_args_freeh(outargs);
	adm_err_freeh(errbuf);

	adm_args_freeh(inargs);

	/*
	 * Build up an argument structure
	 * for invocation of sub-methods
	 */

	clientargs = adm_args_newh();
	adm_args_puta(clientargs, DB_NAMESERVICE_PAR, ADM_STRING,
	    strlen(namingserv), namingserv);
	adm_args_puta(clientargs, DB_DOMAIN_PAR, ADM_STRING,
	    strlen(domainname), domainname);
	adm_args_puta(clientargs, SYS_DB_HOSTNAME_PAR, ADM_STRING,
	    strlen(db_hostname), db_hostname);
	adm_args_puta(clientargs, SYS_HOSTNAME_PAR, ADM_STRING,
	    strlen(clientname), clientname);
	adm_args_puta(clientargs, SYS_IPADDR_PAR, ADM_STRING,
	    strlen(clientipaddr), clientipaddr);
	adm_args_puta(clientargs, SYS_ETHERADDR_PAR, ADM_STRING,
	    strlen(clientether), clientether);
	adm_args_puta(clientargs, SYS_COMMENT_PAR, ADM_STRING,
	    strlen(clientcomment), clientcomment);
	adm_args_puta(clientargs, SYS_INSTRUCTION_SET_PAR, ADM_STRING,
	    strlen(instruction_set), instruction_set);
	adm_args_puta(clientargs, SYS_IMPLEMENTATION_ARCH_PAR, ADM_STRING,
	    strlen(implementation_arch), implementation_arch);
	adm_args_puta(clientargs, SYS_OS_NAME_PAR, ADM_STRING,
	    strlen(os_name), os_name);
	adm_args_puta(clientargs, SYS_OS_VERSION_PAR, ADM_STRING,
	    strlen(os_version), os_version);
	adm_args_puta(clientargs, SYS_CLIENTTYPE_PAR, ADM_STRING,
	    strlen(clienttype), clienttype);
	adm_args_puta(clientargs, SYS_INSTALL_HOSTNAME_PAR, ADM_STRING,
	    strlen(installhostname_interface), installhostname_interface);
	adm_args_puta(clientargs, SYS_INSTALL_IPADDR_PAR, ADM_STRING,
	    strlen(install_ipaddr), install_ipaddr);
	adm_args_puta(clientargs, SYS_INSTALL_NETIF_PAR, ADM_STRING,
	    strlen(install_netifname), install_netifname);
	adm_args_puta(clientargs, SYS_INSTALL_HIERARCHY_PAR, ADM_STRING,
	    strlen(install_hierarchy), install_hierarchy);
	adm_args_puta(clientargs, SYS_CD_DEVICE_PAR, ADM_STRING,
	    strlen(cd_device), cd_device);
	adm_args_puta(clientargs, SYS_ADDFLAG_PAR, ADM_STRING,
	    strlen(SYS_DEF_ADDFLAG), SYS_DEF_ADDFLAG);
	/* all invocations within this method are for "install" service */
	adm_args_puta(clientargs, SYS_SERVICETYPE_PAR, ADM_STRING,
	    strlen(SYS_VAL_SERVICETYPE_INSTALL),
	    SYS_VAL_SERVICETYPE_INSTALL);
	timestamp("done setting up clientarg structure", "", TS_NOELAPSED);

	/*
	 * Second, call method for figuring out if the media server is a good
	 * candidate for supporting this new client
	 */
	err = adm_perf_method(SYS_CHECK_SERVER_STATUS_MTHD, clientargs,
	    &outargs, &errbuf,
	    ADM_CLASS, SYS_CLASS,
	    ADM_HOST, installhostname_initial,
	    ADM_ENDOPTS);
	timestamp("back from ", SYS_CHECK_SERVER_STATUS_MTHD, TS_NOELAPSED);

	if (err != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_ERR_IN_MTHD_ON_HOST,
		    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
		    METHOD_NAME,
		    SYS_CHECK_SERVER_STATUS_MTHD, installhostname_initial,
		    errbuf->message);
		exit(ADM_FAILURE);
	}

	returnwarning(errbuf, SYS_CHECK_SERVER_STATUS_MTHD);
	adm_args_freeh(outargs);
	adm_err_freeh(errbuf);		/* free errbuf handle */

	/*
	 * Third, if the name service is /etc, then make 
	 * a hosts entry for the client on the media server.
	 * This may be necessary because the caller checks if the
	 * client is known on the /etc server, but not necessarily the
	 * media server.
	 */
	if (namingserv_inx & SYS_NS_UFS_BIT) {
		err = adm_perf_method(DB_SET_HOSTS_MTHD, clientargs,
		    &outargs, &errbuf,
		    ADM_CLASS, DB_CLASS,
		    ADM_HOST, installhostname_initial,
		    ADM_ENDOPTS);

		/* initial test of result of sub-method */
		if (err != ADM_SUCCESS) {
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
			    thishost, errbuf->message);
			/*
			 * we failed to add new info
			 *
			 * if our invoker specified it, try to reuse
			 * existing info
			 */
			if ( errbuf->code == DB_ERR_ENTRY_EXISTS)
				err = check_hostsmap(clientname, clientipaddr,
					installhostname_initial);
		} else {
			/*
			 * we made a significant change,
			 * any future failure will be dirty
			 * unless we can undo it
			 */
			adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		}

		/* 
		 * final operation result, possibly modified 
		 * by reuse of existing values 
		 */
		if (err != ADM_SUCCESS) {
			if (errbuf->code == DB_ERR_ENTRY_EXISTS) {
				/*
				 * some kind of conflict with existing data
				 *
				 * give subroutine a chance to overwrite our
				 * the error message we got back from the 
				 * sub-method with a more specific one
				 */
				err_hostsmap(clientname, clientipaddr, 
					installhostname_initial);
			}
			exit(ADM_FAILURE);
		}
	}

	/*
	 * Third, if necessary (e.g. if specified etheraddr isn't blank)
	 * make an ethers entry for the client.
	 *
	 * We assume client already has a name and an IP address, but
	 * may not have an ethernet address recorded.  A bootparams
	 * record will be added later.  We won't try to create
	 * a timezone record for this client.  
	 * 
	 * Note: in the case where /etc is the name service, and the
	 * media host is different from the /etc server, we also may
	 * need to update the ethers file on the media server.
	 */
	if (namingserv_inx & SYS_NS_UFS_BIT)
                method_host = db_hostname;
        else
                method_host = thishost;

	if (clientether && *clientether) {

		for(i = 0; i < MAX_UPDATES; i++) {
			err = adm_perf_method(DB_SET_ETHERS_MTHD, clientargs,
		    	    &outargs, &errbuf,
		    	    ADM_CLASS, DB_CLASS,
		    	    ADM_HOST, method_host,
		    	    ADM_ENDOPTS);

			/* initial test of result of sub-method */
			if (err != ADM_SUCCESS) {
				/*
			 	 * sub-method probably failed completely and 
				 * cleanly, but just in case it didn't, pass 
				 * the CLEAN/DIRTY flag back to our invoker
			 	 */
				if (errbuf->cleanup == ADM_FAILDIRTY) {
					adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
				}
				/*
			 	* prepare to pass back the error message we
			 	* got from the sub-method (we may overwrite 
				* this with a more specific message)
			 	*/
				adm_err_setf(ADM_NOCATS,
				    SYS_ERR_IN_MTHD_ON_HOST,
				    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
				    METHOD_NAME, DB_SET_ETHERS_MTHD,
				    method_host, errbuf->message);
				/*
			 	 * we failed to add new info
			 	 *
			 	 * try to reuse existing info
			 	 */
				if (errbuf->code == DB_ERR_ENTRY_EXISTS) {
					err = check_ethersmap(clientether, 
					    clientname, method_host);
				}
			} else {
				/*
			 	* we made a significant change,
			 	* any future failure will be dirty
			 	* unless we can undo it
			 	*/
				adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
			}

			/* 
			 * final operation result, possibly modified by 
			 * reuse of existing values 
			 */
			if (err != ADM_SUCCESS) {
				if (errbuf->code == DB_ERR_ENTRY_EXISTS) {
					/*
				 	 * some kind of conflict with existing 
					 * data; give subroutine a chance to 
					 * overwrite the error message we got 
					 * back from the sub-method
				 	 * with a more specific one
				 	 */
					err_ethersmap(clientether, clientname,
						method_host);
				}
				adm_args_freeh(outargs);
				adm_err_freeh(errbuf);
				exit(ADM_FAILURE);
			}
		
			adm_args_freeh(outargs);
			adm_err_freeh(errbuf);

			if ((namingserv_inx & SYS_NS_UFS_BIT) &&
		    	    (strcmp(installhostname_initial, method_host) != 0) &&
		    	    (strcmp(installhostname_interface, method_host) != 0))

				/*
			 	 * Now update ethers on the media server
			 	 */
			 	method_host = installhostname_initial;
			else 
				/*
			 	 * No media server updates needed
			 	 */
				break;
			
		}
	}

	/*
	 * Fourth, set up this server for network booting of this new client;
	 */
	err = adm_perf_method(SYS_CREATE_INSTALL_CLIENT_ENV_MTHD,
	    clientargs, &outargs, &errbuf,
	    ADM_CLASS, SYS_CLASS,
	    ADM_HOST, installhostname_initial,
	    ADM_ENDOPTS);
	timestamp("back from ", SYS_CREATE_INSTALL_CLIENT_ENV_MTHD, TS_NOELAPSED);

	if (err != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_ERR_IN_MTHD_ON_HOST,
		    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
		    METHOD_NAME,
		    SYS_CREATE_INSTALL_CLIENT_ENV_MTHD,
		    installhostname_initial,
		    errbuf->message);
		if (errbuf->cleanup != ADM_FAILCLEAN)
			adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		exit(ADM_FAILURE);
	}

	returnwarning(errbuf, SYS_CREATE_INSTALL_CLIENT_ENV_MTHD);
	adm_err_freeh(errbuf);
	adm_args_freeh(outargs);
	/*
	 * significant modifications made, any failure
	 * after this point will be dirty
	 */
	adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);

	/* 
	 * Finally update the bootparams database(s) for this install client
         * Do the same things as we did above for updating ethers;
         * if the name service is /etc, call the sub-methods on the
         * /etc server, else call them on the localhost. And if name
	 * service is /etc and /etc server is not the same as the
	 * media server, make the updates on the media server as well.
         *
         * Note that if this subroutine get errors, it will
         * exit directly and not return here.
         */
        if (namingserv_inx & SYS_NS_UFS_BIT)
                method_host = db_hostname;
        else
                method_host = thishost;

	for(err = 0; err < MAX_UPDATES; err++) {
		install_bootparams(METHOD_NAME,
	    	    clientname, namingserv, domainname,
	    	    method_host, installhostname_initial, installhostname_interface,
		    os_name, os_version, instruction_set, implementation_arch,
	    	    install_hierarchy);

		if ((namingserv_inx & SYS_NS_UFS_BIT) &&
		    (strcmp(installhostname_initial, method_host) != 0) &&
		    (strcmp(installhostname_interface, method_host) != 0))

			/*
			 * Now update bootparams on the media server
			 */
			 method_host = installhostname_initial;
		else 
			/*
			 * No media server updates needed
			 */
			break;
	}
 

	/*
	 * we made it all the way to the end okay, so
	 * our (successful) exit is clean
	 */
	timestamp("all done with add_remoteinstall_privs", "", TS_ELAPSED);
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
	exit(ADM_SUCCESS);
}
