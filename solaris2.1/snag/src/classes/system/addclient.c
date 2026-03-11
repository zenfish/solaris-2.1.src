#ident "@(#)addclient.c 1.39 92/10/06 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 * addclient
 *
 * Administrative method to add a new diskless client to this
 * server. Includes functionality of adding new system
 * to naming databases.
 *
 * In fact it works for _any_ client, even a dataless or a
 * standalone client.  (However the operation isn't neseccarily
 * as efficient as it could be.)
 */

#include <stdio.h>
#include <sys/param.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "cl_database_parms.h"
#include "system_impl.h"


#define	METHOD_NAME	SYS_ADDCLIENT_MTHD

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
	

/*
 * variables shared between main line code
 * and back out logic
 *
 * this one is the structure describing the new client, which is used
 * by both main line code and back out logic
 */
static Adm_data *clientargs;
/*
 * these five are "flags"
 *
 * initially NULL ==> no backout needed
 * main line sets them non-NULL to indicate backout is needed
 * by convention the string is set not to just "any" non-NULL value
 * but to the name of the host the backout is to be performed on
 *
 * The strings these variables point at should be malloc()ed
 * [e.g. strdup()ed], as free() will be called on them.
 */
static char *rm_server_info_host = NULL;
static char *rm_client_env_host = NULL;
static char *unconfig_host_three = NULL;
static char *unconfig_host_two = NULL;
static char *unconfig_host_one = NULL;

static void
backout(void)
{
	Adm_data *outargs;
	int err;
	Adm_error *errbuf;

	if (rm_server_info_host) {
		err = adm_perf_method(SYS_RM_SERVER_INFO_MTHD, clientargs,
		    &outargs, &errbuf,
		    ADM_CLASS, SYS_CLASS,
		    ADM_HOST, rm_server_info_host,
		    ADM_ENDOPTS);
		if (err != ADM_SUCCESS)
			adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		free(rm_server_info_host);
		rm_server_info_host = NULL;
		adm_args_freeh(outargs);
		adm_err_freeh(errbuf);
	}

	if (rm_client_env_host) {
		err = adm_perf_method(SYS_RM_CLIENT_ENV_MTHD, clientargs,
		    &outargs, &errbuf,
		    ADM_CLASS, SYS_CLASS,
		    ADM_HOST, rm_client_env_host,
		    ADM_ENDOPTS);
		if (err != ADM_SUCCESS)
			adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		free(rm_client_env_host);
		rm_client_env_host = NULL;
		adm_args_freeh(outargs);
		adm_err_freeh(errbuf);
	}

	if (unconfig_host_three) {
		adm_args_puta(clientargs, SYS_DB_HOSTNAME_PAR, ADM_STRING,
		    strlen(unconfig_host_three), unconfig_host_three);
		err = adm_perf_method(SYS_UNCONFIG_SYSTEM_MTHD, clientargs,
		    &outargs, &errbuf,
		    ADM_CLASS, SYS_CLASS,
		    ADM_HOST, ADM_LOCALHOST,
		    ADM_ENDOPTS);
		if (err != ADM_SUCCESS)
			adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		free(unconfig_host_three);
		unconfig_host_three = NULL;
		adm_args_freeh(outargs);
		adm_err_freeh(errbuf);
	}

	if (unconfig_host_two) {
		adm_args_puta(clientargs, SYS_DB_HOSTNAME_PAR, ADM_STRING,
		    strlen(unconfig_host_two), unconfig_host_two);
		err = adm_perf_method(SYS_UNCONFIG_SYSTEM_MTHD, clientargs,
		    &outargs, &errbuf,
		    ADM_CLASS, SYS_CLASS,
		    ADM_HOST, ADM_LOCALHOST,
		    ADM_ENDOPTS);
		if (err != ADM_SUCCESS)
			adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		free(unconfig_host_two);
		unconfig_host_two = NULL;
		adm_args_freeh(outargs);
		adm_err_freeh(errbuf);
	}

	if (unconfig_host_one) {
		adm_args_puta(clientargs, SYS_DB_HOSTNAME_PAR, ADM_STRING,
		    strlen(unconfig_host_one), unconfig_host_one);
		err = adm_perf_method(SYS_UNCONFIG_SYSTEM_MTHD, clientargs,
		    &outargs, &errbuf,
		    ADM_CLASS, SYS_CLASS,
		    ADM_HOST, ADM_LOCALHOST,
		    ADM_ENDOPTS);
		if (err != ADM_SUCCESS)
			adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		free(unconfig_host_one);
		unconfig_host_one = NULL;
		adm_args_freeh(outargs);
		adm_err_freeh(errbuf);
	}

	return;
}

int
main(int argc, char *argv[])
{
	Adm_data *inargs, *outargs;
	int err, i;
	Adm_error *errbuf;
	Adm_arg *argp;
	/* server that provides run (diskless/dataless) services */
	char *runhostname_initial = "";	/* initial (canonical?) hostname */
	char *runhostname_interface = "";	/* most relevant interface */
	char *run_netifname = "";
        char *run_hierarchy = "";
	char *run_ipaddr = "";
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
	char *clienttimezone = "";
	char *instruction_set = "";
	char *implementation_arch = "";
	char *os_name = "";
	char *os_version = "";
	char *clienttype = "";
	int clienttype_inx;
	char *clientroot = "";
	char *clientswap = "";
	char *swapsize = "";
	char *clientdump = "";
	char *dumpsize = "";
	char *termtype = "";		/* Multi os */
        char *clientexec = "";
        char *clientkvm = "";
        char *clientshare = "";
        char *addflag = SYS_DEF_ADDFLAG;
	char *namingserv = "";
	int namingserv_inx;
	char *domainname = "";
	char *db_hostname = "";
	int need_run_service, need_install_service;
	char *method_for_customize;		/* Multi-os */
	char *method_host;
	int warningcnt = 0;



	timestamp("entering method add_client", "", TS_NOELAPSED);
	adm_init();	/* give framework a hook */
	/* get name of host we're running on for error messages */
	if (sysinfo(SI_HOSTNAME, thishost, sizeof(thishost)) <= 0)
		strcpy(thishost, "");
	/* all failures during parameter parsing are clean */
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
	timestamp("initialization complete, running on host", thishost, TS_NOELAPSED);

	/* Parse params from command line */
	/* first get the params that tell what type of request this is */

	/*
	 * Get the install server's host name - defaults to none
	 * also set our own flag depending on its presence/absence
	 */
	if (adm_args_geti(SYS_INSTALL_HOSTNAME_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_INSTALL_HOSTNAME_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep))
		installhostname_initial = argp->valuep;

	/*
	 * Get the flag saying what kind of client this is
	 * The default for this parameter is true diskless client
	 */
	if (adm_args_geti(SYS_CLIENTTYPE_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_CLIENTTYPE_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep))
		clienttype = argp->valuep;
	else
		clienttype = SYS_VAL_CLIENTTYPE_DISKLESS;

	if ((strcmp(clienttype, SYS_VAL_CLIENTTYPE_DISKLESS)) == 0) {
		clienttype_inx = SYS_INX_CLIENTTYPE_DISKLESS;
	} else if ((strcmp(clienttype, SYS_VAL_CLIENTTYPE_DATALESS)) == 0) {
		clienttype_inx = SYS_INX_CLIENTTYPE_DATALESS;
	} else if ((strcmp(clienttype, SYS_VAL_CLIENTTYPE_DISKFULL)) == 0) {
		clienttype_inx = SYS_INX_CLIENTTYPE_DISKFULL;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, clienttype, SYS_CLIENTTYPE_PAR);
		exit(ADM_FAILURE);
	}

	/*
	 * set internal flags based on the above values,
	 * do a consistency check,
	 * then get the rest of the parameters
	 */
	if (strlen(installhostname_initial) != 0)
		need_install_service = 1;
	else
		need_install_service = 0;

	if ((clienttype_inx == SYS_INX_CLIENTTYPE_DISKLESS) ||
	    (clienttype_inx == SYS_INX_CLIENTTYPE_DATALESS))
		need_run_service = 1;
	else
		need_run_service = 0;

	if ((strcmp(clienttype, SYS_VAL_CLIENTTYPE_DISKLESS) == 0) &&
	    (strlen(installhostname_initial) != 0)) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_INCOMPATIBLE_PARS),
		    METHOD_NAME,
		    SYS_CLIENTTYPE_PAR, clienttype,
		    SYS_INSTALL_HOSTNAME_PAR, installhostname_initial);
		exit(ADM_FAILURE);
	}

	/*
	 * Get the run server's host name - no default
	 */

	if (adm_args_geti(SYS_RUN_HOSTNAME_PAR, ADM_STRING, &argp) !=
	    ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_RUN_HOSTNAME_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep))
		runhostname_initial = argp->valuep;

	if (need_run_service && (strlen(runhostname_initial) == 0)) {
		/* run server name must not be empty */
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_RUN_HOSTNAME_PAR);
		exit(ADM_FAILURE);
	}

	/* Get the new client's hostname - no default */
	if (adm_args_geti(SYS_HOSTNAME_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_HOSTNAME_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep)) {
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

	/* Get the new client's Network Address (ip)- no default */
	if (adm_args_geti(IPADDR_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, IPADDR_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep)) {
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

	/* Get the new client's ethernet address - no default */
	if (adm_args_geti(ETHERADDR_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, ETHERADDR_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep)) {
		clientether = argp->valuep;
		if (!valid_host_ether_addr(clientether)) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
			    METHOD_NAME,
			    clientether, SYS_ETHERADDR_PAR);
			exit(ADM_FAILURE);
		}
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, "\"\"", SYS_ETHERADDR_PAR);
		exit(ADM_FAILURE);
	}

	/*
	 * Get optional comment string describing the new system
	 */
	if (adm_args_geti(SYS_COMMENT_PAR, ADM_STRING, &argp) == ADM_SUCCESS &&
	     argp->valuep && *(argp->valuep))
		clientcomment = argp->valuep;

	/* Get the new client's architecture strings - no default */
	if ((err = get_arch_strings(&instruction_set, &implementation_arch,
				&os_name, &os_version)) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, arch_xlate(err));
		exit(ADM_FAILURE);
	}

	/*
	 * Get the new client's timezone:
	 * default is let submethod default to do nothing
	 */

	if (adm_args_geti(TIMEZONE_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, TIMEZONE_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep))
		clienttimezone = argp->valuep;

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

        if (need_install_service) {
                if (adm_args_geti(SYS_INSTALL_HIERARCHY_PAR, ADM_STRING,
                    &argp) != ADM_SUCCESS) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
			    METHOD_NAME, SYS_INSTALL_HIERARCHY_PAR);
                        exit(ADM_FAILURE);
                }
                if (argp->valuep && *(argp->valuep))
                        install_hierarchy = argp->valuep;
                else
                        install_hierarchy = "";
        }

	/*
	 * Get the parameters that are specific to diskless
	 */
	if (clienttype_inx == SYS_INX_CLIENTTYPE_DISKLESS)  {

		/*
	 	 * Get the pathname for the client's root filesystem
	 	 * default is let submethod default to /export/root/<clientname>
	 	 */
		if (adm_args_geti(SYS_ROOTPATH_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
			    METHOD_NAME, SYS_ROOTPATH_PAR);
			exit(ADM_FAILURE);
		}
		if (argp->valuep && *(argp->valuep))
			clientroot = argp->valuep;

		/*
		 * Get the pathname for the client's swap file and swapsize
		 * default is let submethod default to /export/swap/<clientname>
		 */
		if (adm_args_geti(SYS_SWAPPATH_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
			    METHOD_NAME, SYS_SWAPPATH_PAR);
			exit(ADM_FAILURE);
		}
		if (argp->valuep && *(argp->valuep))
			clientswap = argp->valuep;

		if (adm_args_geti(SYS_SWAPSIZE_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
			    METHOD_NAME, SYS_SWAPSIZE_PAR);
			exit(ADM_FAILURE);
		}
		if (argp->valuep && *(argp->valuep))
			swapsize = argp->valuep;
		else
			swapsize = SYS_VAL_SWAPSIZE_DEF;
		/*
		 * Get the pathname for the client's dump file
		 * default is let submethod default to reusing client's swap
		 *
		 * If caller explicitly specified client dump same as client swap,
		 * override the explicitly specified value with "", which means
		 * 'same as swap', then proceed as though the user had specified
		 * 'same as swap' to start with.
		 */
		if (adm_args_geti(SYS_DUMPPATH_PAR, ADM_STRING, &argp) !=
		    ADM_SUCCESS) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
			    METHOD_NAME, SYS_DUMPPATH_PAR);
			exit(ADM_FAILURE);
		}
		if (argp->valuep && *(argp->valuep)) {
			clientdump = argp->valuep;
			if (strcmp(clientswap, clientdump) == 0) {
				clientdump = "";
				dumpsize = "";
			} else {
				if (adm_args_geti(SYS_DUMPSIZE_PAR,
				    ADM_STRING, &argp) != ADM_SUCCESS) {
					adm_err_setf(ADM_NOCATS,
					    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
					    METHOD_NAME,
					    SYS_DUMPSIZE_PAR);
					exit(ADM_FAILURE);
				}
				if (argp->valuep && *(argp->valuep))
					dumpsize = argp->valuep;
				else
					dumpsize = SYS_VAL_DUMPSIZE_DEF;
			}
		} else {
			clientdump = "";
			dumpsize = "";
		}
		/*
		 * Get the terminal type for the client's console
		 *
		 * the terminal type is only needed if the client is going to
		 * be a 4.x client. This parameter is not required and should
		 * not have a value when the new client is 5.0 (or greater).
		 */
		if (adm_args_geti(SYS_TERM_PAR, ADM_STRING, &argp) == ADM_SUCCESS) {
			if (argp->valuep && *(argp->valuep)) {
				termtype = argp->valuep;
			} else {
				termtype = "";
			}
		}

	}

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
	adm_args_puta(inargs, DB_NAMESERVICE_PAR, ADM_STRING,
	    strlen(namingserv), namingserv);
	adm_args_puta(inargs, DB_DOMAIN_PAR, ADM_STRING,
	    strlen(domainname), domainname);
	adm_args_puta(inargs, SYS_DB_HOSTNAME_PAR, ADM_STRING,
	    strlen(db_hostname), db_hostname);
	adm_args_puta(inargs, SYS_IPADDR_PAR, ADM_STRING,
	    strlen(clientipaddr), clientipaddr);
	adm_args_puta(inargs, SYS_HOSTNAME_PAR, ADM_STRING,
	    strlen(clientname), clientname);

	if (need_run_service) {
		err = adm_perf_method(SYS_GET_BEST_NET_IF_MTHD, inargs,
		    &outargs, &errbuf,
		    ADM_CLASS, SYS_CLASS,
		    ADM_HOST, runhostname_initial,
		    ADM_ENDOPTS);
		timestamp("back from (need_run_service)", SYS_GET_BEST_NET_IF_MTHD, TS_NOELAPSED);

		if (err != ADM_SUCCESS) {
			adm_err_setf(ADM_NOCATS,
			    SYS_ERR_IN_MTHD_ON_HOST,
			    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
			    METHOD_NAME,
			    SYS_GET_BEST_NET_IF_MTHD, runhostname_initial,
			    errbuf->message);
			exit(ADM_FAILURE);
		}
		adm_args_geta(outargs, SYS_HOSTNAME_PAR, ADM_STRING, &argp);
		runhostname_interface = strdup(argp->valuep);
		adm_args_geta(outargs, SYS_NETIF_PAR, ADM_STRING, &argp);
		run_netifname = strdup(argp->valuep);
		adm_args_geta(outargs, SYS_IPADDR_PAR, ADM_STRING, &argp);
		run_ipaddr = strdup(argp->valuep);
		returnwarning(errbuf, SYS_GET_BEST_NET_IF_MTHD);

		if (strcmp(runhostname_initial, runhostname_interface) != 0) {
			/* parrot changed value back to caller */
			adm_args_set(SYS_RUN_HOSTNAME_PAR, ADM_STRING,
			    strlen(runhostname_interface),
			    runhostname_interface);
		}

		adm_args_freeh(outargs);
		adm_err_freeh(errbuf);

	} 

	if (need_install_service) {
		err = adm_perf_method(SYS_GET_BEST_NET_IF_MTHD, inargs,
		    &outargs, &errbuf,
		    ADM_CLASS, SYS_CLASS,
		    ADM_HOST, installhostname_initial,
		    ADM_ENDOPTS);
		timestamp("back from (need_install_service)", SYS_GET_BEST_NET_IF_MTHD, TS_NOELAPSED);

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
	}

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
	adm_args_puta(clientargs, SYS_TIMEZONE_PAR, ADM_STRING,
	    strlen(clienttimezone), clienttimezone);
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
	adm_args_puta(clientargs, SYS_RUN_HOSTNAME_PAR, ADM_STRING,
	    strlen(runhostname_interface), runhostname_interface);
	adm_args_puta(clientargs, SYS_RUN_IPADDR_PAR, ADM_STRING,
	    strlen(run_ipaddr), run_ipaddr);
	adm_args_puta(clientargs, SYS_RUN_NETIF_PAR, ADM_STRING,
	    strlen(run_netifname), run_netifname);
	adm_args_puta(clientargs, SYS_INSTALL_HOSTNAME_PAR, ADM_STRING,
	    strlen(installhostname_interface), installhostname_interface);
	adm_args_puta(clientargs, SYS_INSTALL_IPADDR_PAR, ADM_STRING,
	    strlen(install_ipaddr), install_ipaddr);
	adm_args_puta(clientargs, SYS_INSTALL_NETIF_PAR, ADM_STRING,
	    strlen(install_netifname), install_netifname);
	adm_args_puta(clientargs, SYS_ROOTPATH_PAR, ADM_STRING,
	    strlen(clientroot), clientroot);
	adm_args_puta(clientargs, SYS_SWAPPATH_PAR, ADM_STRING,
	    strlen(clientswap), clientswap);
	adm_args_puta(clientargs, SYS_SWAPSIZE_PAR, ADM_STRING,
	    strlen(swapsize), swapsize);
	adm_args_puta(clientargs, SYS_DUMPPATH_PAR, ADM_STRING,
	    strlen(clientdump), clientdump);
	adm_args_puta(clientargs, SYS_DUMPSIZE_PAR, ADM_STRING,
	    strlen(dumpsize), dumpsize);
	adm_args_puta(clientargs, SYS_TERM_PAR,		/* Multi-os */
	    ADM_STRING, strlen(termtype),		/* Multi-os */
	    termtype);					/* Multi-os */
	adm_args_puta(clientargs, SYS_INSTALL_HIERARCHY_PAR, ADM_STRING,
	    strlen(install_hierarchy), install_hierarchy);
	adm_args_puta(clientargs, SYS_RUN_HIERARCHY_PAR, ADM_STRING,
	    strlen(run_hierarchy), run_hierarchy);
	adm_args_puta(clientargs, SYS_CD_DEVICE_PAR, ADM_STRING,
	    strlen(cd_device), cd_device);
	adm_args_puta(clientargs, SYS_EXECPATH_PAR, ADM_STRING,
	    strlen(clientexec), clientexec);
	adm_args_puta(clientargs, SYS_KVMPATH_PAR, ADM_STRING,
	    strlen(clientkvm), clientkvm);
	adm_args_puta(clientargs, SYS_SHAREPATH_PAR,
	    ADM_STRING, strlen(clientshare),
	    clientshare);
	adm_args_puta(clientargs, SYS_ADDFLAG_PAR, ADM_STRING,
	    strlen(addflag), addflag);
	timestamp("done setting up clientarg structure", "", TS_NOELAPSED);

	/*
	 * Second, call method for figuring out if the server is a good
	 * candidate for supporting this new client
	 */
	if (clienttype_inx == SYS_INX_CLIENTTYPE_DISKLESS)  {
		adm_args_puta(clientargs, SYS_SERVICETYPE_PAR, ADM_STRING,
		    strlen(SYS_VAL_SERVICETYPE_RUN),
		    SYS_VAL_SERVICETYPE_RUN);
		err = adm_perf_method(SYS_CHECK_SERVER_STATUS_MTHD, clientargs,
		    &outargs, &errbuf,
		    ADM_CLASS, SYS_CLASS,
		    ADM_HOST, runhostname_initial,
		    ADM_ENDOPTS);
		timestamp("back from (need_run_service)", SYS_CHECK_SERVER_STATUS_MTHD, TS_NOELAPSED);

		if (err != ADM_SUCCESS) {
			adm_err_setf(ADM_NOCATS,
			    SYS_ERR_IN_MTHD_ON_HOST,
			    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
			    METHOD_NAME,
			    SYS_CHECK_SERVER_STATUS_MTHD, runhostname_initial,
			    errbuf->message);
			exit(ADM_FAILURE);
		}
		returnwarning(errbuf, SYS_CHECK_SERVER_STATUS_MTHD);
		adm_args_freeh(outargs);
		adm_err_freeh(errbuf);		/* free errbuf handle */


	} 

	if (need_install_service) {
		adm_args_puta(clientargs, SYS_SERVICETYPE_PAR, ADM_STRING,
		    strlen(SYS_VAL_SERVICETYPE_INSTALL),
		    SYS_VAL_SERVICETYPE_INSTALL);
		err = adm_perf_method(SYS_CHECK_SERVER_STATUS_MTHD, clientargs,
		    &outargs, &errbuf,
		    ADM_CLASS, SYS_CLASS,
		    ADM_HOST, installhostname_initial,
		    ADM_ENDOPTS);
		timestamp("back from (need_install_service)", SYS_CHECK_SERVER_STATUS_MTHD, TS_NOELAPSED);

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
	}

	/*
	 * Third, configure this new client on the network
	 * as in, add system configuration information to the proper
	 * naming service. We always call this method locally,
	 * if the selected naming service is /etc,
	 * then it calls its sub-methods on the /etc server, else it calls
	 * them locally.
	 */
	if (namingserv_inx & SYS_NS_UFS_BIT)
                method_host = db_hostname;
        else
                method_host = thishost;

	for(i = 0; i < MAX_UPDATES; i++) {
		adm_args_puta(clientargs, SYS_DB_HOSTNAME_PAR, ADM_STRING,
		    	strlen(method_host), method_host);
		err = adm_perf_method(SYS_CONFIG_SYSTEM_MTHD, clientargs,
	    	    &outargs, &errbuf,
	    	    ADM_CLASS, SYS_CLASS,
	    	    ADM_HOST, ADM_LOCALHOST,
	    	    ADM_ENDOPTS);
		timestamp("back from", SYS_CONFIG_SYSTEM_MTHD, TS_NOELAPSED);

		if (err != ADM_SUCCESS) {
			backout();
			adm_err_setf(ADM_NOCATS,
			    SYS_ERR_IN_MTHD_ON_HOST,
			    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
			    METHOD_NAME,
		    		SYS_CONFIG_SYSTEM_MTHD, thishost,
			    errbuf->message);
			exit(ADM_FAILURE);
		} else {
			/*
			 * we made a mod - if we fail later we must back it out
			 */
			if (unconfig_host_one == NULL)
				unconfig_host_one = strdup(method_host);
		}

		returnwarning(errbuf, SYS_CONFIG_SYSTEM_MTHD);
		adm_args_freeh(outargs);
		adm_err_freeh(errbuf);		/* free errbuf handle */
	
		if (namingserv_inx & SYS_NS_UFS_BIT) {
			/*
			 * May need updates to (file or media) server-specific 
			 * database(s) as well as specified /etc server 
			 * database(s).
			 * Check both that we need to update a file server
			 * and that we haven't already updated the file server
			 * because it is the same system as the /etc server
			 */
			if ((clienttype_inx == SYS_INX_CLIENTTYPE_DISKLESS) &&
		    	    (strcmp(runhostname_initial, method_host) != 0) &&
		    	    (strcmp(runhostname_interface, method_host) != 0)) {

				method_host = runhostname_initial;
				unconfig_host_two = strdup(runhostname_initial);
			}
			/*
			 * Check both that we need to update a media server
			 * and that we haven't already updated the media server
			 * because it is the same system as the /etc server
			 */
			else if (need_install_service &&
		    	    (strcmp(installhostname_initial, method_host) != 0) &&
		    	    (strcmp(installhostname_interface, method_host) != 0) &&
		    	    (strcmp(installhostname_initial, runhostname_initial) != 0) &&
		    	    (strcmp(installhostname_interface, runhostname_initial) != 0)) {
				method_host = installhostname_initial;
				unconfig_host_three = strdup(installhostname_initial);
			} else
				break;
		} else
			break;
	}
	/*
	 * Restore the SYS_DB_HOSTNAME parm to its original value
	 */
	adm_args_puta(clientargs, SYS_DB_HOSTNAME_PAR, ADM_STRING,
	    	strlen(db_hostname), db_hostname);

	/*
	 * Fourth, set up this server for network booting of this new client;
	 * may include creating root file system, swap file, and dump file.
	 *
	 * If this client is diskless, create it's root.
	 *
	 * Also, do the final file server setup, e.g. sharing files.
	 */

	if (need_run_service) {
		adm_args_puta(clientargs, SYS_SERVICETYPE_PAR, ADM_STRING,
		    strlen(SYS_VAL_SERVICETYPE_RUN),
		    SYS_VAL_SERVICETYPE_RUN);
		err = adm_perf_method(SYS_CREATE_CLIENT_ENV_MTHD,
		    clientargs, &outargs, &errbuf,
		    ADM_CLASS, SYS_CLASS,
		    ADM_HOST, runhostname_initial,
		    ADM_ENDOPTS);
		timestamp("back from (need_run_service)", SYS_CREATE_CLIENT_ENV_MTHD, TS_NOELAPSED);

		if (err != ADM_SUCCESS) {
			backout();
			adm_err_setf(ADM_NOCATS,
			    SYS_ERR_IN_MTHD_ON_HOST,
			    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
			    METHOD_NAME,
			    SYS_CREATE_CLIENT_ENV_MTHD, runhostname_initial, 
			    errbuf->message); 
			if (errbuf->cleanup != ADM_FAILCLEAN)
				adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
			exit(ADM_FAILURE);
		} else {
			/*
			 * we made a mod - 
			 * if we fail later we must back it out
			 */
			rm_client_env_host = strdup(runhostname_initial);
		}

		copyparmback(SYS_EXECPATH_PAR, clientexec);
		copyparmback(SYS_KVMPATH_PAR, clientkvm);
		copyparmback(SYS_SHAREPATH_PAR, clientshare);	/* Multi-os */
		returnwarning(errbuf, SYS_CREATE_CLIENT_ENV_MTHD);
		adm_err_freeh(errbuf);
		adm_args_freeh(outargs);

		/*
		 * For diskless systems, go into this new client's new root and
		 * do some tailoring of files/directories in there.
		 * For install service, set up the /tftpboot/config.* file
	         * that allows the client to find its /usr (really the whole
	  	 * CD install partition) early during bootup
		 */

		if ( clienttype_inx == SYS_INX_CLIENTTYPE_DISKLESS) {
			adm_args_puta(clientargs, SYS_SERVICETYPE_PAR, 
			    ADM_STRING, strlen(SYS_VAL_SERVICETYPE_RUN),
		    	    SYS_VAL_SERVICETYPE_RUN);
			/*
			 * If the client is a 4.x client (pre-5.0) we
			 * need to call a different method for customizing
			 * this client's root filesystem
			 */
			if ((strncmp(os_version, "4.", 2) == 0)&&
		    	    ((strncmp(instruction_set, "sun3", 4) == 0) ||
		    	    (strncmp(instruction_set, "sun4", 4) == 0))) {
				method_for_customize = SYS_CUSTOMIZE_4XCLIENT_ENV_MTHD;
			} else {
				method_for_customize = SYS_CUSTOMIZE_CLIENT_ENV_MTHD;
			}
			err = adm_perf_method(method_for_customize,
			    clientargs, &outargs, &errbuf,
			    ADM_CLASS, SYS_CLASS,
			    ADM_HOST, runhostname_initial,
			    ADM_ENDOPTS);
			timestamp("back from (need_run_service)", method_for_customize, TS_NOELAPSED);

			if (err != ADM_SUCCESS) {
				backout();
				adm_err_setf(ADM_NOCATS,
				    SYS_ERR_IN_MTHD_ON_HOST,
				    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
				    METHOD_NAME,
		 		    method_for_customize,
				    runhostname_initial,
				    errbuf->message);
				if (errbuf->cleanup != ADM_FAILCLEAN)
					adm_err_cleanup(ADM_NOCATS, 
					    ADM_FAILDIRTY);
				exit(ADM_FAILURE);
			}
			/*
			 * this sub-method makes no mods that we would
			 * need to back out if there was a later failure
			 */

			returnwarning(errbuf, method_for_customize);
			adm_err_freeh(errbuf);		/* free errbuf handle */
			adm_args_freeh(outargs);
		}

		/*
		 * Do the additional server setup - e.g. sharing files, etc
		 */
		adm_args_puta(clientargs, SYS_SERVICETYPE_PAR, ADM_STRING,
		    strlen(SYS_VAL_SERVICETYPE_RUN),
		    SYS_VAL_SERVICETYPE_RUN);
		if ( clienttype_inx != SYS_INX_CLIENTTYPE_DISKLESS) {
			/*
			 * If not a true diskless system, the "rootpath"
			 * is just a pointer into /export/install, which
			 * has already been shared at a higher level in
			 * the directory tree.  So null out the rootpath
			 * parameter before invoking the sub-method to 
			 * avoid trying to re-share a child directory.  
			 * Restore the value to our clientargs after 
			 * control returns from the sub-method.
			 *
			 * Failing to do this can result in an extraneous
			 * "share" which may partially fail and could
			 * could confuse or upset the user.  
			 */
			adm_args_puta(clientargs, SYS_ROOTPATH_PAR, ADM_STRING,
			    strlen(""), "");
		}
		err = adm_perf_method(SYS_SETUP_SERVER_INFO_MTHD,
		    clientargs, &outargs, &errbuf,
		    ADM_CLASS, SYS_CLASS,
		    ADM_HOST, runhostname_initial,
		    ADM_ENDOPTS);
		timestamp("back from (need_run_service)", 
		    SYS_SETUP_SERVER_INFO_MTHD, TS_NOELAPSED);
		adm_args_puta(clientargs, SYS_ROOTPATH_PAR, ADM_STRING,
		    strlen(clientroot), clientroot);

		if (err != ADM_SUCCESS) {
			backout();
			adm_err_setf(ADM_NOCATS,
			    SYS_ERR_IN_MTHD_ON_HOST,
			    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
			    METHOD_NAME,
			    SYS_SETUP_SERVER_INFO_MTHD,
			    runhostname_initial,
			    errbuf->message);
			if (errbuf->cleanup != ADM_FAILCLEAN)
				adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
			exit(ADM_FAILURE);
		} else {
			/*
			 * we made a mod - 
			 * if we fail later we must back it out
			 */
			rm_server_info_host = strdup(runhostname_initial);
		}

		/*
		 * For Mars, do not propagate up warnings from this
		 * sub-method.  This sub-method produces many many 
		 * warning messages, the great majority of which do
		 * not require any user action or even indicate a
		 * problem.  
		 *
		 * Sometime in the future, investigate why this 
		 * sub-method returns so many warnings.  If there's
		 * an internal problem, fix it.  Othewise figure
		 * out how to filter out or suppress unimportant
		 * warnings.  
		 *
		returnwarning(errbuf, SYS_SETUP_SERVER_INFO_MTHD);
		 *
		 * == end of suppressed code ==
		 */
		adm_err_freeh(errbuf);		/* free errbuf handle */
		adm_args_freeh(outargs);
	}

	if (need_install_service) {
		adm_args_puta(clientargs, SYS_SERVICETYPE_PAR, ADM_STRING,
		    strlen(SYS_VAL_SERVICETYPE_INSTALL),
		    SYS_VAL_SERVICETYPE_INSTALL);
		err = adm_perf_method(SYS_CREATE_INSTALL_CLIENT_ENV_MTHD,
		    clientargs, &outargs, &errbuf,
		    ADM_CLASS, SYS_CLASS,
		    ADM_HOST, installhostname_initial,
		    ADM_ENDOPTS);
		timestamp("back from (need_install_service)", SYS_CREATE_INSTALL_CLIENT_ENV_MTHD, TS_NOELAPSED);

		if (err != ADM_SUCCESS) {
			backout();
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
		/*
		 * this sub-method makes no mods that we would
		 * need to back out if there was a later failure
		 */

		copyparmback(SYS_ROOTPATH_PAR, clientroot);
		returnwarning(errbuf, SYS_CREATE_INSTALL_CLIENT_ENV_MTHD);
		adm_err_freeh(errbuf);
		adm_args_freeh(outargs);
	}

	/*
	 * Now make the appropriate bootparams entry for the host
	 * Do the same things as we did above for config_system; i.e.
	 * if the name service is /etc, call the sub-methods on the
	 * /etc server, else call them on the localhost.
	 *
	 * Note that if these subroutines get errors, they will 
	 * exit directly and not return here.
	 * [If the subroutines are changed to return the error back
	 * to this module, then consider adding a call to backout() 
	 * as part of the error handling.   It shouldn't be necessary
	 * to back out the specific operation these subroutines are
	 * performing, since UNCONFIG_SYSTEM will completely delete
	 * the 'bootparams' record anyway.]
	 */
	if (namingserv_inx & SYS_NS_UFS_BIT)
		method_host = db_hostname;
	else
		method_host = thishost;

	for(i = 0; i < MAX_UPDATES; i++) {
		if ( clienttype_inx == SYS_INX_CLIENTTYPE_DISKLESS) {
			diskless_bootparams(METHOD_NAME,
		    	clientname, namingserv, domainname,
		    	method_host, runhostname_initial, runhostname_interface,
			clientroot, clientswap, clientdump);
		} else if ( need_install_service ) {
			install_bootparams(METHOD_NAME,
		    	clientname, namingserv, domainname,
		    	method_host, installhostname_initial, installhostname_interface,
			os_name, os_version, instruction_set, implementation_arch,
		    	install_hierarchy);
		} else {
			update_bootparams(METHOD_NAME,
		    	clientname, namingserv, domainname,
		    	method_host, NULL, NULL);
		}

		/*
		 * If name service is /etc, see if we have to update a
		 * file server's /etc/bootparams as well as the /etc server
		 */
		if (namingserv_inx & SYS_NS_UFS_BIT) {
			if ( (clienttype_inx == SYS_INX_CLIENTTYPE_DISKLESS) &&
		    	    (strcmp(runhostname_initial, db_hostname) != 0) &&
		    	    (strcmp(runhostname_interface, db_hostname) != 0))
				method_host = runhostname_initial;
			else if (need_install_service &&
		    	    (strcmp(installhostname_initial, db_hostname) != 0) &&
		    	    (strcmp(installhostname_interface, db_hostname) != 0) &&
		    	    (strcmp(installhostname_initial, runhostname_initial) != 0) &&
		    	    (strcmp(installhostname_interface, runhostname_initial) != 0))
				method_host = installhostname_initial;
			else 
				/*
				 * No file server updates needed
				 */
				break;
		} else {
			/*
			 * No file server updates needed
			 */
			break;
		}
	}

	/*
	 * we made it all the way to the end okay, so
	 * our (successful) exit is clean
	 */
	timestamp("all done with addclient", "", TS_ELAPSED);
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
	exit(ADM_SUCCESS);
}
