
/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
 */

#pragma	ident	"@(#)db_method_wrappers.c	1.10	92/06/09 SMI"

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/param.h>
#include "admin/adm_fw.h"
#include "cl_system_parms.h"
#include "cl_database_parms.h"
#include "sysidtool.h"

#define ROOT_NAME	"root"
#define ROOT_UID	"0"
#define ROOT_GID	"1"
#define ROOT_PATH	"/"

extern	int	dispatch_flag;

/*
 * Get the netmask from the name service.
 */

int
get_ent_netmask( netmask, ns_type, netnum )
char *netmask, *ns_type, *netnum;
{
        Adm_data        *inargs, *outargs;
        Adm_error       *errbuf;
        Adm_arg         *argp;

	inargs = adm_args_newh();
	adm_args_puta(inargs, DB_NAMESERVICE_PAR, ADM_STRING,
		strlen(ns_type), ns_type);
	adm_args_puta(inargs, DB_NETNUM_PAR, ADM_STRING,
		strlen(netnum), netnum);
	adm_args_puta(inargs, DB_DISABLE_LOCKING_PAR, ADM_STRING,
		strlen(DB_VAL_TRUE), DB_VAL_TRUE);

#ifdef DEBUG
	printf("calling get_netmasks_mthd for name service %s, netnum %s\n",
		ns_type, netnum);
	fflush(stdout);
#endif DEBUG

	outargs = NULL;
	errbuf = NULL;
	if (adm_perf_method(DB_GET_NETMASKS_MTHD, inargs,
		&outargs, &errbuf, ADM_CLASS,
		DB_CLASS, ADM_HOST, ADM_LOCALHOST,
		ADM_LOCAL_DISPATCH, dispatch_flag,
		ADM_ENDOPTS) == ADM_SUCCESS) {

#ifdef DEBUG
		printf("method succeeded, ");
		fflush(stdout);
#endif DEBUG
		/*
		 * See if we got the netmask.
		 */
		adm_err_freeh(errbuf);

		adm_args_geta(outargs, SRCH_RES_PAR,
			ADM_STRING, &argp);

		if (!strcmp(argp->valuep, DB_VAL_SRCH_FOUND)) {
			adm_args_geta(outargs,
				NETMASK_PAR, ADM_STRING,
				&argp);
			strcpy(netmask, argp->valuep);
#ifdef DEBUG
			printf("and netmask %s found\n", netmask);
			fflush(stdout);
#endif DEBUG
			return(ADM_SUCCESS);
		}
#ifdef DEBUG
		else {
			printf("but no netmask found\n");
			fflush(stdout);
		}
#endif DEBUG
		adm_args_freeh(outargs);
	}
#ifdef DEBUG
	printf("get_netmask - method failed\n");
	fflush(stdout);
#endif DEBUG
	return(ADM_FAILURE);
}

/*
 * Get a timezone entry from the NIS maps.
 */

int
get_timezone( ns_type, hostname, timezone )
char *ns_type, *hostname, *timezone;
{
        Adm_data        *inargs, *outargs;
        Adm_error       *errbuf;
        Adm_arg         *argp;
	int		ret_stat;

	inargs = adm_args_newh();
	adm_args_puta(inargs, DB_NAMESERVICE_PAR, ADM_STRING,
		strlen(ns_type), ns_type);
	adm_args_puta(inargs, HOSTNAME_PAR, ADM_STRING,
		strlen(hostname), hostname);
	adm_args_puta(inargs, DB_DISABLE_LOCKING_PAR, ADM_STRING,
		strlen(DB_VAL_TRUE), DB_VAL_TRUE);

	/*
	 * Get the timezone from the NIS database.
	 */
	outargs = NULL;
	errbuf = NULL;
	ret_stat = ADM_FAILURE;
	if (adm_perf_method(DB_GET_TIMEZONE_MTHD, inargs,
			    &outargs, &errbuf, ADM_CLASS, DB_CLASS,
			    ADM_HOST, ADM_LOCALHOST,
			    ADM_LOCAL_DISPATCH, dispatch_flag,
			    ADM_ENDOPTS) == ADM_SUCCESS) {

		/*
		 * See if we got the timezone.
		 */

		adm_args_geta(outargs, SRCH_RES_PAR, ADM_STRING, &argp);

		if (!strcmp(argp->valuep, DB_VAL_SRCH_FOUND)) {

			adm_args_geta(outargs, TIMEZONE_PAR, ADM_STRING,
				&argp);
			strcpy(timezone, argp->valuep);
			ret_stat = ADM_SUCCESS;
		}
	}
	adm_args_freeh(inargs);
	adm_args_freeh(outargs);
	adm_err_freeh(errbuf);
	return(ret_stat);
}


/*
 * Write an entry in the ethers database
 */
int
set_ent_ethers(ether_addr, hostname, ns_type, errmess)
	char		*ether_addr, *hostname, *ns_type, *errmess;
{
	Adm_data	*inargs, *outargs;
	Adm_error	*errbuf;

	inargs = adm_args_newh();
	adm_args_puta(inargs, ETHERADDR_PAR, ADM_STRING,
		strlen(ether_addr), ether_addr);
	adm_args_puta(inargs, HOSTNAME_PAR, ADM_STRING,
		strlen(hostname), hostname);
	adm_args_puta(inargs, DB_NAMESERVICE_PAR, ADM_STRING,
		strlen(ns_type), ns_type);
	adm_args_puta(inargs, DB_DISABLE_LOCKING_PAR, ADM_STRING,
		strlen(DB_VAL_TRUE), DB_VAL_TRUE);

	outargs = NULL;
	errbuf = NULL;
	if (adm_perf_method(DB_SET_ETHERS_MTHD, inargs,
			&outargs, &errbuf, ADM_CLASS, DB_CLASS,
			ADM_HOST, ADM_LOCALHOST,
			ADM_LOCAL_DISPATCH, dispatch_flag,
			ADM_ENDOPTS) != ADM_SUCCESS) {

		/*
		 * Couldn't set the ethers entry. Return the error.
		 */
#ifdef DEBUG
                printf("set_ethers: method failed, %s \n", errbuf->message);
                fflush(stdout);
#endif DEBUG

                strcpy(errmess, errbuf->message);
                return(ADM_FAILURE);
        }
        else {
                return(ADM_SUCCESS);
        }
}

int
set_ent_hosts(ip_addr, hostname, alias, ns_type, errmess)
	char		*ip_addr, *hostname, *alias, *ns_type, *errmess;
{
	Adm_data	*inargs, *outargs;
	Adm_error	*errbuf;

	inargs = adm_args_newh();
	adm_args_puta(inargs, IPADDR_PAR, ADM_STRING,
		strlen(ip_addr), ip_addr);
	adm_args_puta(inargs, HOSTNAME_PAR, ADM_STRING,
		strlen(hostname), hostname);
	if (alias != NULL) {
		adm_args_puta(inargs, DB_ALIASES_PAR, ADM_STRING,
			strlen(alias), alias);
	}
	adm_args_puta(inargs, DB_NAMESERVICE_PAR, ADM_STRING,
		strlen(ns_type), ns_type);
	adm_args_puta(inargs, DB_DISABLE_LOCKING_PAR, ADM_STRING,
		strlen(DB_VAL_TRUE), DB_VAL_TRUE);

	outargs = NULL;
	errbuf = NULL;
	if (adm_perf_method(DB_SET_HOSTS_MTHD, inargs,
		&outargs, &errbuf, ADM_CLASS, DB_CLASS,
		ADM_HOST, ADM_LOCALHOST,
		ADM_LOCAL_DISPATCH, dispatch_flag,
		ADM_ENDOPTS) != ADM_SUCCESS) {

		/*
		 * We couldn't set the entry in hosts database. Return the
		 * error.
		 */
#ifdef DEBUG
                printf("set_hosts: method failed, %s \n", errbuf->message);
                fflush(stdout);
#endif DEBUG

                strcpy(errmess, errbuf->message);
                return(ADM_FAILURE);
        }
        else {
                return(ADM_SUCCESS);
        }
}

int
set_ent_bootp(hostname, ns_type, errmess)
	char		*hostname, *ns_type, *errmess;
{
	Adm_data	*inargs, *outargs;
	Adm_error	*errbuf;

	inargs = adm_args_newh();
	adm_args_puta(inargs, HOSTNAME_PAR, ADM_STRING,
		strlen(hostname), hostname);
	adm_args_puta(inargs, DB_NAMESERVICE_PAR, ADM_STRING,
		strlen(ns_type), ns_type);
	adm_args_puta(inargs, DB_DISABLE_LOCKING_PAR, ADM_STRING,
		strlen(DB_VAL_TRUE), DB_VAL_TRUE);

	outargs = NULL;
	errbuf = NULL;
	if (adm_perf_method(DB_SET_BOOTPARAMS_MTHD, inargs,
			    &outargs, &errbuf, ADM_CLASS, DB_CLASS,
			    ADM_HOST, ADM_LOCALHOST,
			    ADM_LOCAL_DISPATCH, dispatch_flag,
			    ADM_ENDOPTS) != ADM_SUCCESS) {

		/*
		 * We couldn't set the hostname in bootparams. Return the
		 * error.
		 */
#ifdef DEBUG
                printf("set_bootp: method failed, %s \n", errbuf->message);
                fflush(stdout);
#endif DEBUG

                strcpy(errmess, errbuf->message);
                return(ADM_FAILURE);
        }
        else {
                return(ADM_SUCCESS);
        }
}


int
set_ent_netmasks(netmask, netnum, ns_type, errmess)
	char		*netmask, *netnum, *ns_type, *errmess;
{
	Adm_data	*inargs, *outargs;
	Adm_error	*errbuf;

	inargs = adm_args_newh();
	adm_args_puta(inargs, DB_NETNUM_PAR, ADM_STRING,
		strlen(netnum), netnum);
	adm_args_puta(inargs, NETMASK_PAR, ADM_STRING,
		strlen(netmask), netmask);
	adm_args_puta(inargs, DB_NAMESERVICE_PAR, ADM_STRING,
		strlen(ns_type), ns_type);
	adm_args_puta(inargs, DB_DISABLE_LOCKING_PAR, ADM_STRING,
		strlen(DB_VAL_TRUE), DB_VAL_TRUE);

	outargs = NULL;
	errbuf = NULL;
	if (adm_perf_method(DB_SET_NETMASKS_MTHD, inargs,
		&outargs, &errbuf, ADM_CLASS, DB_CLASS,
		ADM_HOST, ADM_LOCALHOST,
		ADM_LOCAL_DISPATCH, dispatch_flag,
		ADM_ENDOPTS) != ADM_SUCCESS) {

		/*
		 * We couldn't set the netmask. Return the error.
		 */
#ifdef DEBUG
                printf("set_netmasks: method failed, %s \n", errbuf->message);
                fflush(stdout);
#endif DEBUG

                strcpy(errmess, errbuf->message);
                return(ADM_FAILURE);
        }
        else {
                return(ADM_SUCCESS);
        }
}


int
set_ent_timezone(hostname, timezone, ns_type, errmess)
	char		*hostname, *timezone, *ns_type, *errmess;
{
	Adm_data	*inargs, *outargs;
	Adm_error	*errbuf;

	inargs = adm_args_newh();
	adm_args_puta(inargs, HOSTNAME_PAR, ADM_STRING,
		strlen(hostname), hostname);
	adm_args_puta(inargs, TIMEZONE_PAR, ADM_STRING,
		strlen(timezone), timezone);
	adm_args_puta(inargs, DB_NAMESERVICE_PAR, ADM_STRING,
		strlen(ns_type), ns_type);
	adm_args_puta(inargs, DB_DISABLE_LOCKING_PAR, ADM_STRING,
		strlen(DB_VAL_TRUE), DB_VAL_TRUE);

	outargs = NULL;
	errbuf = NULL;
	if (adm_perf_method(DB_SET_TIMEZONE_MTHD, inargs,
		&outargs, &errbuf, ADM_CLASS, DB_CLASS,
		ADM_HOST, ADM_LOCALHOST,
		ADM_LOCAL_DISPATCH, dispatch_flag,
		ADM_ENDOPTS) != ADM_SUCCESS) {

#ifdef DEBUG
                printf("set_timezone: method failed, %s \n", errbuf->message);
                fflush(stdout);
#endif DEBUG

                strcpy(errmess, errbuf->message);
                return(ADM_FAILURE);
        }
        else {
                return(ADM_SUCCESS);
        }
}

/*
 * Create the password entry for the root user.
 *
 *  Input: Encrypted root password.
 *
 *  Output: If successful, this routine returns 0.  If an error occcurs,
 *	    this routine returns -1, and writes an appropriate error
 *	    message at the location pointed to by errmess.
 */
int
set_root_password(e_passwd, errmess)
	char		*e_passwd, *errmess;
{
	char		*gcos, *home_path, *shell, *gid,
			*minimum, *maximum, *warn, *inactive, *expire;
	Adm_data	*inargs, *outargs;
	Adm_error	*errbuf;
	Adm_arg		*argp;

	gid = ROOT_GID;
	gcos = NULL;
	home_path = ROOT_PATH;
	shell = NULL;
	minimum = NULL;
	maximum = NULL;
	warn = NULL;
	inactive = NULL;
	expire = NULL;

	/* See if there is an existing entry for the root user */

	inargs = adm_args_newh();
	adm_args_puta(inargs, DB_USERNAME_PAR, ADM_STRING,
		strlen(ROOT_NAME), ROOT_NAME);
	adm_args_puta(inargs, DB_UID_PAR, ADM_STRING,
		strlen(ROOT_UID), ROOT_UID);
	adm_args_puta(inargs, DB_NAMESERVICE_PAR, ADM_STRING,
		strlen(DB_VAL_NS_UFS), DB_VAL_NS_UFS);
	adm_args_puta(inargs, DB_DISABLE_LOCKING_PAR, ADM_STRING,
		strlen(DB_VAL_TRUE), DB_VAL_TRUE);

	outargs = NULL;
	errbuf = NULL;
	if (adm_perf_method(DB_GET_PASSWD_MTHD, inargs,
			&outargs, &errbuf, ADM_CLASS, DB_CLASS,
			ADM_HOST, ADM_LOCALHOST,
			ADM_LOCAL_DISPATCH, dispatch_flag,
			ADM_ENDOPTS) == ADM_SUCCESS) {
	    if ((adm_args_geta(outargs, SRCH_RES_PAR,
			       ADM_STRING, &argp) == ADM_SUCCESS) &&
		(argp->valuep != NULL) &&
		(strcmp(argp->valuep, DB_VAL_SRCH_FOUND) == 0)) {

		/*
		 * Use as many existing field values as possible when
		 * setting up the root password entry.
		 */

		if ((adm_args_geta(outargs, DB_GID_PAR, ADM_STRING,
				   &argp) == ADM_SUCCESS) 	&&
		    (argp->valuep != NULL)) {
			gid = argp->valuep;
		}
		if (adm_args_geta(outargs, DB_GCOS_PAR, ADM_STRING,
				   &argp) == ADM_SUCCESS) {
			gcos = argp->valuep;
		}
		if ((adm_args_geta(outargs, DB_PATH_PAR, ADM_STRING,
				   &argp) == ADM_SUCCESS)	&&
		    (argp->valuep != NULL)) {
			home_path = argp->valuep;
		}
		if (adm_args_geta(outargs, DB_SHELL_PAR, ADM_STRING,
				   &argp) == ADM_SUCCESS) {
			shell = argp->valuep;
		}
		if (adm_args_geta(outargs, DB_MINIMUM_PAR, ADM_STRING,
				   &argp) == ADM_SUCCESS) {
			minimum = argp->valuep;
		}
		if (adm_args_geta(outargs, DB_MAXIMUM_PAR, ADM_STRING,
				   &argp) == ADM_SUCCESS) {
			maximum = argp->valuep;
		}
		if (adm_args_geta(outargs, DB_WARN_PAR, ADM_STRING,
				   &argp) == ADM_SUCCESS) {
			warn = argp->valuep;
		}
		if (adm_args_geta(outargs, DB_INACTIVE_PAR, ADM_STRING,
				   &argp) == ADM_SUCCESS) {
			inactive = argp->valuep;
		}
		if (adm_args_geta(outargs, DB_EXPIRE_PAR, ADM_STRING,
				   &argp) == ADM_SUCCESS) {
			expire = argp->valuep;
		}
	    }
	}

	/* Set up the new password entry */

	adm_args_puta(inargs, DB_GID_PAR, ADM_STRING, strlen(gid), gid);
	adm_args_puta(inargs, DB_PASSWD_PAR, ADM_STRING,
		strlen(e_passwd), e_passwd);
	adm_args_puta(inargs, DB_PATH_PAR, ADM_STRING,
		strlen(home_path), home_path);
	if (gcos != NULL) {
		adm_args_puta(inargs, DB_GCOS_PAR, ADM_STRING,
			strlen(gcos), gcos);
	}
	if (shell != NULL) {
		adm_args_puta(inargs, DB_SHELL_PAR, ADM_STRING,
			strlen(shell), shell);
	}
	if (minimum != NULL) {
		adm_args_puta(inargs, DB_MINIMUM_PAR, ADM_STRING,
			strlen(minimum), minimum);
	}
	if (maximum != NULL) {
		adm_args_puta(inargs, DB_MAXIMUM_PAR, ADM_STRING,
			strlen(maximum), maximum);
	}
	if (warn != NULL) {
		adm_args_puta(inargs, DB_WARN_PAR, ADM_STRING,
			strlen(warn), warn);
	}
	if (inactive != NULL) {
		adm_args_puta(inargs, DB_INACTIVE_PAR, ADM_STRING,
			strlen(inactive), inactive);
	}
	if (expire != NULL) {
		adm_args_puta(inargs, DB_EXPIRE_PAR, ADM_STRING,
			strlen(expire), expire);
	}
	adm_args_puta(inargs, DB_DISABLE_LOCKING_PAR, ADM_STRING,
		strlen(DB_VAL_TRUE), DB_VAL_TRUE);

	outargs = NULL;
	errbuf = NULL;
	if (adm_perf_method(DB_SET_PASSWD_MTHD, inargs,
			&outargs, &errbuf, ADM_CLASS, DB_CLASS,
			ADM_HOST, ADM_LOCALHOST,
			ADM_LOCAL_DISPATCH, dispatch_flag,
			ADM_ENDOPTS) != ADM_SUCCESS) {

		/*
		 * Couldn't set password.
		 */
#ifdef DEBUG
                printf("set_password: method failed, %s \n", errbuf->message);
                fflush(stdout);
#endif DEBUG

                strcpy(errmess, errbuf->message);
                return(ADM_FAILURE);
        }
        else {
                return(ADM_SUCCESS);
        }
}

