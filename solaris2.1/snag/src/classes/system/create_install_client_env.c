#ident "@(#)create_install_client_env.c 1.20 92/05/27 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 * create_install_client_env
 *
 * Administrative method to set up the new client's booting
 * environment on the server system for install clients.
 *
 * From the point of view of this method, 
 * install clients are diskfull clients that wish to upgrade
 * their system disks to the latest OS rev. 
 *
 * From the larger point of view of the whole system class,
 * "install" is an attribute that either a dataless or a
 * diskfull client may or may not have.  
 */

#include <stdio.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include <unistd.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "system_impl.h"
#include "cl_database_parms.h"
#include "cl_database_errs.h"


#define EXECUTABLE_NAME SYS_CREATE_INSTALL_CLIENT_ENV_MTHD
#define METHOD_NAME method_id



static int
copyfile(char *topathname, char *frompathname)
{
	char command[SYS_MAXLINELEN];
	int rc;

	if ((topathname == NULL) || (*topathname == '\0') ||
	    (frompathname == NULL) || (*frompathname == '\0'))
		return(-1);
	sprintf(command, "cp %s %s", frompathname, topathname);
	rc = system(command);
	return(rc);
}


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
	char *instruction_set;
	char *implementation_arch;
	char *os_name;
	char *os_version;
	char *clientname;
	char *ipaddr;
	char *install_servername;
	char *bootname = "";
	char *bootsrc;
	char *clientroot;
	char *install_hierarchy;
	char tmpstr[SYS_MAXLINELEN];
	long addr;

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

	/* Get the client's host name - no default */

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

	/* Get the client's ip address - no default */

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

	/* Get the install server's hostname - no default */

	if (adm_args_geti(SYS_INSTALL_HOSTNAME_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_INSTALL_HOSTNAME_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep)) {
		install_servername = argp->valuep;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, "\"\"", SYS_INSTALL_HOSTNAME_PAR);
		exit(ADM_FAILURE);
	}

	/* Get the client's architecture - no default */

	if ((err = get_arch_strings(&instruction_set, &implementation_arch,
				&os_name, &os_version)) != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, arch_xlate(err));
		exit(ADM_FAILURE);
	}

	/* Get the mount point for the CD - default to standard place */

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

	/*
	 * Get the root directory pathname - default is:
	 * 	/export/root/<clientname>
	 */

	if ((adm_args_geti(SYS_ROOTPATH_PAR, ADM_STRING, &argp) ==
	    ADM_SUCCESS) &&
	    (argp->valuep) && (*(argp->valuep)))
		clientroot = argp->valuep;
	else
		clientroot = "";

	/* 
	 * call subroutine to check value of install_hierarchy and
	 * to set a default if needed
	 * also get value of clientroot if not overridden
	 * also get actual name of bootprog
	 */
	default_install_paths(METHOD_NAME, thishost, instruction_set,
		implementation_arch, os_name, os_version,
		&install_hierarchy, &bootname,
		(strlen(clientroot) == 0) ? &clientroot : NULL);

	/*
	 * Set up and/or check the tftpboot directory
	 * 1) It must exist.
	 * 2) For backward compatibility, it must contain a link to itself.
	 */

	if ((err = mkdir_path(SYS_TFTPBOOT_FULLPATH)) != 0) {
		if (err != SYS_RET_DIRECTORY_EXISTS) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_PATHCREATE_FAILED),
			    METHOD_NAME, SYS_TFTPBOOT_FULLPATH);
			exit(ADM_FAILURE);
		}
	}

	sprintf(tmpstr, "%s/%s", SYS_TFTPBOOT_FULLPATH, SYS_TFTPBOOT);
	if ((err = mklink(DOT, tmpstr)) != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_PATHCREATE_FAILED),
		    METHOD_NAME, tmpstr);
		exit(ADM_FAILURE);
	}

	/* 
	 * See if the boot program is available in the tftpboot
	 * directory.
	 */ 
	sprintf(tmpstr, "%s/%s", SYS_TFTPBOOT_FULLPATH, bootname);
	if (access(tmpstr, F_OK) != 0) {
		/*
		 * we may be the first install client
		 * try to put the file where we need it
		 */
		bootsrc = install_bootprog_location(METHOD_NAME, thishost,
		    install_hierarchy, instruction_set, implementation_arch,
		    os_name, os_version);
		if (copyfile(tmpstr, bootsrc) != 0) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_ARCH_NOT_BOOTABLE),
			    METHOD_NAME,
			    thishost,
			    instruction_set, implementation_arch,
			    os_name, os_version);
			exit(ADM_FAILURE);
		}
	}

	/*
	 * Play with the /tftpboot directory:
	 * We assume it exists and has correct contents before we get here.
	 * What we need to do is create specific links for this client. 
	 * We got the name of the actual bootstrap prog a while back
	 * as one of the effects of calling the default_paths subroutine.  
	 */

	addr = inet_addr(ipaddr);
	sprintf(tmpstr, "%s/%08lX.%s",
	    SYS_TFTPBOOT_FULLPATH, addr, strupr(implementation_arch));
	mklink(bootname, tmpstr);

	exit(ADM_SUCCESS);
}
