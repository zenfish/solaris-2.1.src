
#ident "@(#)update_bootparams.c 1.4 92/08/28 SMI"


/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 * update_bootparams
 *
 * This file contains routines used to update the bootparams
 * database for a particular diskless, diskfull, or dataless
 * system.
 */

#include <stdio.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/statvfs.h>
#include <sys/stat.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include <dirent.h>
#include <sys/dirent.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "system_impl.h"
#include "cl_database_parms.h"
#include "cl_database_errs.h"
#include "cl_install_parms.h"


/*
 * Data shared by all the routines in this module
 */

/*
 * Routine to build the bootparams entry for a diskless
 * client and to invoke the subroutine to add this entry
 * to bootparams
 */
void
diskless_bootparams(char *method_name,
		char *clientname, char *namingserv, char *domain,
		char *db_hostname, char *servername, char *interfacename,
		char *clientroot, char *clientswap, char *clientdump)
{
	char tmpstr[SYS_MAXLINELEN];

	/*
	 * Build the bootparams entry for diskless
	 */
	if (strlen(clientdump)) {
		sprintf(tmpstr, "root=%s:%s swap=%s:%s dump=%s:%s ",
			interfacename, clientroot,
			interfacename, clientswap,
			interfacename, clientdump);
	} else {
		sprintf(tmpstr, "root=%s:%s swap=%s:%s dump=: ",
			interfacename, clientroot,
			interfacename, clientswap);
	}

	/*
	 * Call the subroutine to actually do the update to the
	 * appropriate bootparams database(s)
	 */
	update_bootparams( method_name,
		clientname, namingserv, domain, db_hostname, 
		servername, tmpstr);
}


/*
 * Routine to build the bootparams entry for a standalone or
 * dataless system that requires remote install privileges
 * and to invoke the subroutine to add this entry to bootparams
 */
void
install_bootparams(char *method_name,
		char *clientname, char *namingserv, char *domain,
		char *db_hostname, char *install_servername,
		char *install_interfacename,
		char *os_name, char *os_version,
		char *instruction_set, char *implementation_arch,
		char *install_hierarchy)
{
	char tmpstr[SYS_MAXLINELEN];
	char *tmpstr2;
	char *clientroot = "";

	/*
	 * Build the appropriate bootparams entry
	 */

	tmpstr[0] = '\0';	/* initially the empty string */
	tmpstr2 = tmpstr;

	/*
	 * Get the client root for the remote install case
	 */
	default_install_paths(method_name, install_servername,
	    instruction_set, implementation_arch, os_name, os_version,
	    &install_hierarchy, NULL, &clientroot);

	/*
	 * Build the bootparams entry
	 */
	sprintf(tmpstr2, "root=%s:%s ", install_interfacename, clientroot);
		tmpstr2 = strchr(tmpstr2, '\0');

	/*
	 * Call the subroutine to actually do the update to the
	 * appropriate bootparams datbase(s)
	 */
	update_bootparams( method_name,
		clientname, namingserv, domain, db_hostname, 
		install_servername, tmpstr);
}


/*
 * Routine to call the appropriate method to make an entry in
 * the bootparams database
 */

update_bootparams(char *method_name,
		char *clientname, char *namingserv, char *domain,
		char *db_hostname, char *servername, char *datum)
{
	Adm_data *inargs, *outargs;
	Adm_error *errbuf;
	Adm_arg *argp;
	int err;

	/*
	 * Invoke method for adding an entry to bootparams
	 *
	 * Now that we have values, we can make a complete entry.
	 * This entry will probably replace a pre-existing entry
	 * that had a key but no datum.   So we don't ask the
	 * submethod for 'addonly' semantics and don't expect to
	 * get back any "entry already exists" errors.  
	 *
	 * This behaves exactly the same way as the calls to
	 * config_system in addclient:
	 * if nameservice is /etc then update not only the repository
	 * host but also all relevant servers
	 */

	inargs = adm_args_newh();
	adm_args_puta(inargs, DB_HOSTNAME_PAR, ADM_STRING,
	    strlen(clientname), clientname);
	adm_args_puta(inargs, DB_NAMESERVICE_PAR, ADM_STRING,
	    strlen(namingserv), namingserv);
	if (strlen(domain))
		adm_args_puta(inargs, DB_DOMAIN_PAR, ADM_STRING,
		    strlen(domain), domain);
	if (datum && strlen(datum))
		adm_args_puta(inargs, DB_FS_PAR, ADM_STRING,
		    strlen(datum), datum);

	/*
	 * Call the method on the specified host. In the case of /etc
	 * db_hostname is set to the /etc server, otherwise it is set
	 * to the localhost.
	 */
	err = adm_perf_method(DB_SET_BOOTPARAMS_MTHD, inargs, &outargs,
			&errbuf,
			ADM_CLASS, DB_CLASS,
			ADM_HOST, db_hostname,
			ADM_ENDOPTS);

	if (err != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_ERR_IN_MTHD_ON_HOST,
		    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
		    method_name, DB_SET_BOOTPARAMS_MTHD,
		    db_hostname, errbuf->message);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		exit(ADM_FAILURE);
	}

	adm_args_freeh(outargs);
	adm_err_freeh(errbuf);

	if( servername && (strlen(servername) != 0) &&
	    (strcmp(namingserv, DB_VAL_NS_UFS) == 0) &&
	    (strcmp(servername, db_hostname) != 0)) {

		/*
		 * Need update to the server's database
		 * as well as network-wide database
		 */
		err = adm_perf_method(DB_SET_BOOTPARAMS_MTHD, inargs, &outargs,
				&errbuf,
				ADM_CLASS, DB_CLASS,
				ADM_HOST, servername,
				ADM_ENDOPTS);
		if (err != ADM_SUCCESS) {
			adm_err_setf(ADM_NOCATS,
			    SYS_ERR_IN_MTHD_ON_HOST,
			    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
			    method_name, DB_SET_BOOTPARAMS_MTHD,
			    servername, errbuf->message);
			adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
			exit(ADM_FAILURE);
		}

		adm_args_freeh(outargs);
		adm_err_freeh(errbuf);
	}

	adm_args_freeh(inargs);		/* free input args */
}
