/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)unconfig_files.c	1.12	92/08/05 SMI"

/* 
 * Method to revert system configuration to "pre-installed" state.  
 * This is essentially a reversal of the sysIDtool programs.
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/param.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include <errno.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include <cl_system_parms.h>
#include <cl_system_errs.h>
#include <cl_database_parms.h>
#include <cl_database_errs.h>

#define METHOD_NAME	SYS_UNCONFIG_FILES_MTHD

#define	NIS_COLD_START	"/var/nis/NIS_COLD_START"
#define NETMASKS_FILE	"/etc/inet/netmasks"
#define HOSTS_FILE	"/etc/inet/hosts"
#define HOSTS_FILE_OLD	"/etc/inet/hosts.saved"
#define FACTORY_TIMEZONE	"PST8PDT"
#define	YPSERV_FILE	"ypservers"
#define	YP_BINDING_DIR	"/var/yp/binding"
#define	NODENAME_FILE	"/etc/nodename"
#define	DEFAULTDOMAIN_FILE	"/etc/defaultdomain"
#define	IF_NAME_FMT	"/etc/hostname.%s"
#define	LOOPBACK_IP_ADDR	"127.0.0.1"
#define	LOOPBACK_HOSTNAME	"localhost"
#define	LOOPBACK_ALIASES	"loghost"
#define	LOOPBACK_IF_NAME	"lo0"
#define	ROOT_USERNAME	"root"
#define	UNCONFIGURED_FILE	"/etc/.UNCONFIGURED"
#define	RECONFIGURE_FILE	"/reconfigure"

main()
{

        char yp_serv_file[MAXPATHLEN];
	char t_hostname[MAXPATHLEN];
	char *curr_domain;
	char curr_nodename[SYS_NMLN];
	int fd;
	Adm_data *in_handle_p, *out_handle_p;
	Adm_error *errbuf;
	Adm_arg *arg_p;

	/* Initialize framework */
	adm_init();

	/*
	 * Start by resetting the timezone to the initial state.
	 */
	in_handle_p = adm_args_newh();
	adm_args_puta(in_handle_p, SYS_TIMEZONE_PAR, ADM_STRING,
	    strlen(FACTORY_TIMEZONE), FACTORY_TIMEZONE);
	
	if (adm_perf_method(SYS_SET_TIMEZONE_MTHD, in_handle_p, &out_handle_p, 
	    &errbuf, ADM_CLASS, SYS_CLASS, ADM_LOCAL_DISPATCH, B_TRUE, ADM_ENDOPTS) 
	    != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_ERR_IN_MTHD,
		    SYSTEM_MSGS(SYS_ERR_IN_MTHD),
		    METHOD_NAME, SYS_SET_TIMEZONE_MTHD,
		    errbuf->message);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit (ADM_FAILURE);
	}		
	adm_args_dela(in_handle_p, SYS_TIMEZONE_PAR);
	adm_args_freeh(out_handle_p);
	adm_err_freeh(errbuf);

	/*
	 * Now reset the root entry in the passwd/shadow table.  First do a 
	 * method call to retrieve the entry, then send back everything but the
	 * passwd field, resulting in clearing it.
	 */
	adm_args_puta(in_handle_p, DB_USERNAME_PAR, ADM_STRING,
	    strlen(ROOT_USERNAME), ROOT_USERNAME);
	adm_args_puta(in_handle_p, DB_NAMESERVICE_PAR, ADM_STRING,
	    strlen(DB_VAL_NS_UFS), DB_VAL_NS_UFS);
	if (adm_perf_method(DB_GET_PASSWD_MTHD, in_handle_p, &out_handle_p,
	    &errbuf, ADM_CLASS, DB_CLASS, ADM_LOCAL_DISPATCH, B_TRUE, ADM_ENDOPTS) 
	    != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_ERR_IN_MTHD,
		    SYSTEM_MSGS(SYS_ERR_IN_MTHD),
		    METHOD_NAME, DB_GET_PASSWD_MTHD,
		    errbuf->message);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		exit (ADM_FAILURE);
	}

	if (adm_args_geta(out_handle_p, DB_UID_PAR, ADM_STRING, &arg_p)
	    == ADM_SUCCESS)
		adm_args_puta(in_handle_p, DB_UID_PAR, ADM_STRING,
		    strlen(arg_p->valuep), arg_p->valuep);
	if (adm_args_geta(out_handle_p, DB_GID_PAR, ADM_STRING, &arg_p)
	    == ADM_SUCCESS)
		adm_args_puta(in_handle_p, DB_GID_PAR, ADM_STRING,
		    strlen(arg_p->valuep), arg_p->valuep);
	if (adm_args_geta(out_handle_p, DB_GCOS_PAR, ADM_STRING, &arg_p)
	    == ADM_SUCCESS)
		adm_args_puta(in_handle_p, DB_GCOS_PAR, ADM_STRING,
		    strlen(arg_p->valuep), arg_p->valuep);
	if (adm_args_geta(out_handle_p, DB_PATH_PAR, ADM_STRING, &arg_p)
	    == ADM_SUCCESS)
		adm_args_puta(in_handle_p, DB_PATH_PAR, ADM_STRING,
		    strlen(arg_p->valuep), arg_p->valuep);
	if (adm_args_geta(out_handle_p, DB_LASTCHANGED_PAR, ADM_STRING, &arg_p)
	    == ADM_SUCCESS)
		adm_args_puta(in_handle_p, DB_LASTCHANGED_PAR, ADM_STRING,
		    strlen(arg_p->valuep), arg_p->valuep);
	if (adm_args_geta(out_handle_p, DB_SHELL_PAR, ADM_STRING, &arg_p)
	    == ADM_SUCCESS)
		adm_args_puta(in_handle_p, DB_SHELL_PAR, ADM_STRING,
		    strlen(arg_p->valuep), arg_p->valuep);
	if (adm_args_geta(out_handle_p, DB_MINIMUM_PAR, ADM_STRING, &arg_p)
	    == ADM_SUCCESS)
		adm_args_puta(in_handle_p, DB_MINIMUM_PAR, ADM_STRING,
		    strlen(arg_p->valuep), arg_p->valuep);
	if (adm_args_geta(out_handle_p, DB_MAXIMUM_PAR, ADM_STRING, &arg_p)
	    == ADM_SUCCESS)
		adm_args_puta(in_handle_p, DB_MAXIMUM_PAR, ADM_STRING,
		    strlen(arg_p->valuep), arg_p->valuep);
	if (adm_args_geta(out_handle_p, DB_WARN_PAR, ADM_STRING, &arg_p)
	    == ADM_SUCCESS)
		adm_args_puta(in_handle_p, DB_WARN_PAR, ADM_STRING,
		    strlen(arg_p->valuep), arg_p->valuep);
	if (adm_args_geta(out_handle_p, DB_INACTIVE_PAR, ADM_STRING, &arg_p)
	    == ADM_SUCCESS)
		adm_args_puta(in_handle_p, DB_INACTIVE_PAR, ADM_STRING,
		    strlen(arg_p->valuep), arg_p->valuep);
	if (adm_args_geta(out_handle_p, DB_EXPIRE_PAR, ADM_STRING, &arg_p)
	    == ADM_SUCCESS)
		adm_args_puta(in_handle_p, DB_EXPIRE_PAR, ADM_STRING,
		    strlen(arg_p->valuep), arg_p->valuep);
	if (adm_args_geta(out_handle_p, DB_FLAG_PAR, ADM_STRING, &arg_p)
	    == ADM_SUCCESS)
		adm_args_puta(in_handle_p, DB_FLAG_PAR, ADM_STRING,
		    strlen(arg_p->valuep), arg_p->valuep);

	adm_args_freeh(out_handle_p);
	adm_err_freeh(errbuf);
	if (adm_perf_method(DB_SET_PASSWD_MTHD, in_handle_p, &out_handle_p,
	    &errbuf, ADM_CLASS, DB_CLASS, ADM_LOCAL_DISPATCH, B_TRUE, ADM_ENDOPTS) 
	    != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_ERR_IN_MTHD,
		    SYSTEM_MSGS(SYS_ERR_IN_MTHD),
		    METHOD_NAME, DB_SET_PASSWD_MTHD,
		    errbuf->message);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		exit (ADM_FAILURE);
	}
	adm_args_freeh(in_handle_p);
	adm_args_freeh(out_handle_p);
	adm_err_freeh(errbuf);
	
	/*
	 * Remove NIS+ cold start file, disabling NIS+ client side
	 */
	if (unlink(NIS_COLD_START) && (errno != ENOENT)) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB_2),
		    METHOD_NAME,
		    "unlink", NIS_COLD_START, strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		exit(ADM_FAILURE);
	}

	/*
	 * Retrieve the domain for the system.  Use the method because we want
	 * both the kernel's notion and the filesystem's notion so we will still
	 * work in single-user mode, when the kernel has no domain set.
	 */
	in_handle_p = adm_args_newh();
	if (adm_perf_method(SYS_GET_DOMAIN_MTHD, in_handle_p,
	    &out_handle_p, &errbuf, ADM_CLASS, SYS_CLASS, 
	    ADM_LOCAL_DISPATCH, B_TRUE, ADM_ENDOPTS) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_ERR_IN_MTHD,
		    SYSTEM_MSGS(SYS_ERR_IN_MTHD),
		    METHOD_NAME, SYS_GET_DOMAIN_MTHD, errbuf->message);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		exit (ADM_FAILURE);
	}
	adm_args_geta(out_handle_p, SYS_CURR_DOMAIN_PAR, ADM_STRING, &arg_p);
printf("Len %d Val:'%s'\n", strlen(arg_p->valuep), arg_p->valuep);
	if (strlen(arg_p->valuep))
		curr_domain = arg_p->valuep;
	else {
		adm_args_geta(out_handle_p, SYS_PERM_DOMAIN_PAR, ADM_STRING, &arg_p);
		curr_domain = arg_p->valuep;
	}
printf("Curr domain:'%s'\n", curr_domain);

	if (strlen(curr_domain)) {
		/*
		 * Now remove the YP servers file for the current domain, as well as the
		 * binding directory for the current domain, disabling NIS.
		 */
		sprintf(yp_serv_file, "%s/%s/%s", YP_BINDING_DIR, curr_domain, YPSERV_FILE);
		if (unlink(yp_serv_file) && (errno != ENOENT)) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB_2),
			    METHOD_NAME,
			    "unlink", yp_serv_file, strerror(errno));
			    adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
			    exit(ADM_FAILURE);
		}
		sprintf(yp_serv_file, "%s/%s", YP_BINDING_DIR, curr_domain);
		if (rmdir(yp_serv_file) && (errno != ENOENT)) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB_2),
			    METHOD_NAME,
			    "rmdir", yp_serv_file, strerror(errno));
			    adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
			    exit(ADM_FAILURE);
		}
	}
	adm_args_freeh(in_handle_p);
	adm_args_freeh(out_handle_p);
	adm_err_freeh(errbuf);
        
        /*
         * Restore the nameservice switch to its initial default
         */
	in_handle_p = adm_args_newh();
	adm_args_puta(in_handle_p, SYS_NAMESERVICE_PAR, ADM_STRING,
	    strlen(SYS_VAL_NS_NIS), SYS_VAL_NS_NIS);
	if (adm_perf_method(SYS_CONFIG_NSSWITCH_MTHD, in_handle_p,
	    &out_handle_p, &errbuf, ADM_CLASS, SYS_CLASS, 
	    ADM_LOCAL_DISPATCH, B_TRUE, ADM_ENDOPTS) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_ERR_IN_MTHD,
		    SYSTEM_MSGS(SYS_ERR_IN_MTHD),
		    METHOD_NAME, SYS_CONFIG_NSSWITCH_MTHD, errbuf->message);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		exit (ADM_FAILURE);
	}		
	adm_args_dela(in_handle_p, SYS_NAMESERVICE_PAR);
	adm_args_freeh(out_handle_p);
	adm_err_freeh(errbuf);

	/*
	 * Delete the defaultdomain file.
	 */
	if (unlink(DEFAULTDOMAIN_FILE) && (errno != ENOENT)) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB_2),
		    METHOD_NAME,
		    "unlink", DEFAULTDOMAIN_FILE, strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		exit(ADM_FAILURE);
	}

	/*
	 * Remove the subnet mask table.
	 */
	if (unlink(NETMASKS_FILE) && (errno != ENOENT)) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB_2),
		    METHOD_NAME,
		    "unlink", NETMASKS_FILE, strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		exit(ADM_FAILURE);
        }

	/*
	 * Remove the file containing our nodename.
	 */
	if (unlink(NODENAME_FILE) && (errno != ENOENT)) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB_2),
		    METHOD_NAME,
		    "unlink", NODENAME_FILE, strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		exit(ADM_FAILURE);
	}

	/*
	 * Now remove the entries for this host from the loopback transport
	 * name-to-address mapping files.
	 */
	if (sysinfo(SI_HOSTNAME, curr_nodename, sizeof(curr_nodename)) == -1) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB),
		    METHOD_NAME, "sysinfo", strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		exit(ADM_FAILURE);
	}
	adm_args_puta(in_handle_p, SYS_HOSTNAME_PAR, ADM_STRING,
	    strlen(curr_nodename), curr_nodename);
	if ((adm_perf_method(SYS_REMOVE_LB_NTOA_MTHD, 
	    in_handle_p, &out_handle_p, &errbuf,
	    ADM_CLASS, SYS_CLASS, ADM_LOCAL_DISPATCH, B_TRUE, ADM_ENDOPTS) 
	    != ADM_SUCCESS) && (errbuf->code != SYS_ERR_NO_ENTRY)) {
		adm_err_setf(ADM_NOCATS,
		    SYS_ERR_IN_MTHD,
		    SYSTEM_MSGS(SYS_ERR_IN_MTHD),
		    METHOD_NAME, SYS_REMOVE_LB_NTOA_MTHD, errbuf->message);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		exit (ADM_FAILURE);
	}		
	
	/*
	 * Save the current hosts file, then reset it to initial state.
	 */
	if (rename(HOSTS_FILE, HOSTS_FILE_OLD) && (errno != ENOENT)) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB_2),
		    METHOD_NAME, "rename", HOSTS_FILE, strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		exit(ADM_FAILURE);
        }		
	adm_args_dela(in_handle_p, SYS_HOSTNAME_PAR);
	adm_args_freeh(out_handle_p);
	adm_err_freeh(errbuf);

	adm_args_puta(in_handle_p, DB_IPADDR_PAR, ADM_STRING,
		     strlen(LOOPBACK_IP_ADDR), LOOPBACK_IP_ADDR);
	adm_args_puta(in_handle_p, DB_HOSTNAME_PAR, ADM_STRING,
		     strlen(LOOPBACK_HOSTNAME), LOOPBACK_HOSTNAME);
	adm_args_puta(in_handle_p, DB_ALIASES_PAR, ADM_STRING,
		     strlen(LOOPBACK_ALIASES), LOOPBACK_ALIASES);
	adm_args_puta(in_handle_p, DB_NAMESERVICE_PAR, ADM_STRING,
		     strlen(DB_VAL_NS_UFS),DB_VAL_NS_UFS);

	if (adm_perf_method(DB_SET_HOSTS_MTHD, in_handle_p, 
	    &out_handle_p, &errbuf, ADM_CLASS, DB_CLASS, ADM_LOCAL_DISPATCH, B_TRUE, 
	    ADM_ENDOPTS) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_MTHD),
		    METHOD_NAME, DB_SET_HOSTS_MTHD, errbuf->message);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		exit (ADM_FAILURE);
	}		
	adm_args_freeh(in_handle_p);
	adm_args_freeh(out_handle_p);
	adm_err_freeh(errbuf);
	
	/*
	 * Get the list of network interfaces currently installed and
	 * remove the contents of their initialization files.  The files
	 * must exist with zero length in order for 'ifconfig plumb' to work.
	 */
	in_handle_p = adm_args_newh();
	if (adm_perf_method(SYS_GET_NET_IF_NAMES_MTHD, 
	    in_handle_p, &out_handle_p, &errbuf,
	    ADM_CLASS, SYS_CLASS, ADM_LOCAL_DISPATCH, B_TRUE, ADM_ENDOPTS) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_ERR_IN_MTHD,
		    SYSTEM_MSGS(SYS_ERR_IN_MTHD),
		    METHOD_NAME, SYS_GET_NET_IF_NAMES_MTHD, errbuf->message);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		exit (ADM_FAILURE);
	}		
	while (adm_args_geta(out_handle_p, SYS_NETIF_PAR, 
	    ADM_STRING, &arg_p) == ADM_SUCCESS) {
		if (strcmp(arg_p->valuep, LOOPBACK_IF_NAME) != 0) {
			sprintf(t_hostname, IF_NAME_FMT, arg_p->valuep);
			if ((fd = open(t_hostname, O_WRONLY|O_CREAT|O_TRUNC)) == -1) {
				adm_err_setf(ADM_NOCATS,
				    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB_2),
				    METHOD_NAME,
				    "open", t_hostname, strerror(errno));
				adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
				exit(ADM_FAILURE);
			} else
				(void) close(fd);
		}
		if (adm_args_nextr(out_handle_p) != ADM_SUCCESS)
			break;
	}

	/*
	 * Now create the file used by bcheckrc to control retries on
	 * RARP & bootparams requests during boot.
	 */
	if ((fd = open(UNCONFIGURED_FILE, O_CREAT)) == -1) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB_2),
		    METHOD_NAME, "open", UNCONFIGURED_FILE, strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		exit(ADM_FAILURE);
	} else
		(void) close(fd);

	/*
	 * Now create the devfs reconfiguration file.
	 */
	if ((fd = open(RECONFIGURE_FILE, O_CREAT)) == -1) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_IN_LIB_2),
		    METHOD_NAME, "open", RECONFIGURE_FILE, strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		exit(ADM_FAILURE);
	} else
		(void) close(fd);

	adm_args_freeh(out_handle_p);
    	adm_args_freeh(in_handle_p);
	adm_err_freeh(errbuf);
	exit(ADM_SUCCESS);

}
