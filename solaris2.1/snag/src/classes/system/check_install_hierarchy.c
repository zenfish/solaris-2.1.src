#ident "@(#)check_install_hierarchy.c 1.3 92/05/27 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 * check_install_hierarchy
 *
 * Administrative method to check the status of a server to see if
 * it is capable of supporting the specified client.
 *
 * More specifically, this method is intended to support the GUI's
 * setting up of remote install privileges.  It checks whether
 * or not there appears to be a valid "install hierarchy" in the
 * appointed place.  
 *
 * This method is largely read-only, and does most of its work under the
 * calling client's user identity.  
 *
 * Because it may try to "fix up" the existence of the directory, its
 * ACL to start it off running suid 'root'.  The method will switch back to
 * the client's identity by itself.  
 */

#include <stdio.h>
#include <rpc/rpc.h>
#include <rpcsvc/nis.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include <dirent.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "system_impl.h"


#define EXECUTABLE_NAME SYS_CHECK_INSTALL_HIERARCHY_MTHD
#define METHOD_NAME method_id
/*
 * Data shared by all the routines in this module
 */
static char thishost[SYS_NMLN];	/* for error messages */
static char method_id[2*SYS_NMLN] = EXECUTABLE_NAME;	/* for error messages */

static int
dirempty(DIR *dirp)
{
	struct dirent *direntp = NULL;

	/*
	 * loop past any "." or ".." entries
	 */
	do {
		direntp = readdir(dirp);
	} while ((direntp != NULL) &&
	    ((strcmp(direntp->d_name, ".") == 0) ||
	    (strcmp(direntp->d_name, "..") == 0)));

	if (direntp == NULL)	/* yep, it's empty */
		return 1;
	else	/* nope, there's something in it */
		return 0;
}

int
main(int argc, char *argv[])
{
	/*
	 * do checks on the install hierarchy
	 *
	 * if addflag=add_overwrite, create it if it
	 *   doesn't already exist
	 * if it doesn't exist, 
	 *   exit(ADM_FAILURE:SYS_ERR_NO_HIERARCHY)
	 * if it exists but for some other reason the path
	 *   isn't usable, exit(ADM_FAILURE:SYS_ERR_BAD_HIERARCHY)
	 * if it exists and is usable but is currently empty,
	 *   exit(ADM_FAILURE:SYS_ERR_EMPTY_HIERARCHY)
	 *   [this is a signal to the invoker to try a "mount"] 
	 * if it exists and the path is usable but the contents
	 *   (or what's mounted on it -- we can't easily
	 *   tell which and don't try to) don't look like an 
	 *   installation image, 
	 *   exit(ADM_FAILURE:SYS_ERR_NOT_INSTALL_HIERARCHY)
	 * if it appears to be legit and usable as is,
	 *   exit(ADM_SUCCESS)
	 */

	Adm_data *inargs, *outargs;
	int err;
	Adm_error *errbuf;
	Adm_arg *argp;
	Adm_cpn *cpn_pp;
	char *hierarchy;
	char *addflag;
	u_int type, flavor;
	uid_t client_uid;
	char workbuffer[SYS_MAXLINELEN];
	DIR *dirp = NULL;
	enum { H_OK, H_NO, H_BAD, H_EMPTY, H_NOT_INSTALL } result;

	adm_init();	/* give framework a hook */
	/* get name of host we're running on for error messages */
	if (sysinfo(SI_HOSTNAME, thishost, sizeof(thishost)) <= 0) {
		strcpy(thishost, "");
	} else {
		strcpy(method_id, thishost);
		strcat(method_id, ".");
		strcat(method_id, EXECUTABLE_NAME);
	}
	/* 
	 * since this method doesn't modify anything,
	 * all its exits are always clean 
	 */
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);

	/* Parse params from command line */

	/*
	 * get the install hierarchy we're supposed to check
	 * no default
	 */
	if ((adm_args_geti(SYS_INSTALL_HIERARCHY_PAR, ADM_STRING,
	    &argp) == ADM_SUCCESS) &&
	    (argp->valuep) && (*(argp->valuep))) {
		hierarchy = argp->valuep;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME,
		    SYS_INSTALL_HIERARCHY_PAR);
		exit(ADM_FAILURE);
	}

	/*
	 * Get flag controlling whether or not to silently
	 * create the directory
	 *
	 * Default is to go ahead and create it
	 */
	if ((adm_args_geti(SYS_ADDFLAG_PAR, ADM_STRING,
	    &argp) == ADM_SUCCESS) &&
	    (argp->valuep) && (*(argp->valuep))) {
		addflag = argp->valuep;
	} else {
		addflag = SYS_VAL_ADDFLAG_ADD_OVERWRITE;
	}
	if ((strcmp(addflag, SYS_VAL_ADDFLAG_ADD_OVERWRITE) != 0) &&
	    (strcmp(addflag, SYS_VAL_ADDFLAG_REUSE) != 0)) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME,
		    addflag, SYS_ADDFLAG_PAR);
		exit(ADM_FAILURE);
	}

	/* end of processing of input parameters */

	/*
	 * this routine is not foolproof - there is a tradeoff
	 * between accuracy and performance - it's possible
	 * (though unlikely) that a sysadmin "fooling around"
	 * under this path name could create all the right 
	 * files and directories to fool this method into thinking
	 * there was real legit/usable data there
	 *
	 * a little bit of knowledge of the internal  directory structure 
	 * of an install CD is hard-coded into this subroutine;
	 * if the directory structure of an install CD is changed, this
	 * routine may also need to be changed
	 */

	/*
	 * create the directory hierarchy if specified and necessary
	 */
	if (strcmp(addflag, SYS_VAL_ADDFLAG_ADD_OVERWRITE) == 0) {
		if (getuid() != 0) {
			/*
			 * we must be root to do this - 
			 *
			 * if we got here and are not running as root, 
			 * then our ACL must be screwed up
			 */
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_INTERNAL),
			    METHOD_NAME);
			exit(ADM_FAILURE);
		}
		if (((err = mkdir_path(hierarchy)) != 0)
		    && (err != SYS_RET_DIRECTORY_EXISTS)) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_PATHCREATE_FAILED),
			    METHOD_NAME, hierarchy);
			exit(ADM_FAILURE);
		}
	}

	/*
	 * fall back to client's uid
	 */
	adm_auth_client(&type, &flavor, &client_uid, &cpn_pp);
	setuid(client_uid);

	/*
	 * check out the contents of the specified path
	 */
	if (access(hierarchy, F_OK) != 0) 
		result = H_NO;
	else if (access(hierarchy, (R_OK | X_OK)) != 0)
		result = H_BAD;
	else if ((dirp = opendir(hierarchy)) == NULL)
		result = H_BAD;
	else if (dirempty(dirp))
		result = H_EMPTY;
	else if (access((sprintf(workbuffer, "%s/export/exec/kvm", hierarchy),
	    workbuffer), F_OK) != 0)
		result = H_NOT_INSTALL;
	else if (access((sprintf(workbuffer, "%s/archinfo", hierarchy),
	    workbuffer), F_OK) != 0)
		result = H_NOT_INSTALL;
	else if (access((sprintf(workbuffer, "%s/.archinfotoc", hierarchy),
	    workbuffer), F_OK) != 0)
		result = H_NOT_INSTALL;
	else if (access((sprintf(workbuffer, "%s/.pkginfotoc", hierarchy), 
	    workbuffer), F_OK) != 0)
		result = H_NOT_INSTALL;
	else
		result = H_OK;

	/* free up any working storage we caused to be allocated */
	if (dirp)
		closedir(dirp);

	switch(result) {
	case H_OK:
		exit(ADM_SUCCESS);
		break;
	case H_NO:
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_NO_DIRECTORY),
		    METHOD_NAME, hierarchy);
		exit(ADM_FAILURE);
		break;
	case H_BAD:
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_DIRECTORY),
		    METHOD_NAME, hierarchy);
		exit(ADM_FAILURE);
		break;
	case H_EMPTY:
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_EMPTY_DIRECTORY),
		    METHOD_NAME, hierarchy);
		exit(ADM_FAILURE);
		break;
	case H_NOT_INSTALL:
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_NOT_INSTALL_HIERARCHY),
		    METHOD_NAME, hierarchy);
		exit(ADM_FAILURE);
		break;
	default:
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_INTERNAL),
		    METHOD_NAME, hierarchy);
		exit(ADM_FAILURE);
		break;
	}
}
