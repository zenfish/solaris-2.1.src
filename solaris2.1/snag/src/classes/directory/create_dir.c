
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)create_dir.c	1.2	92/07/16 SMI"

/*
 * This method creates a directory and copies files into that directory,
 *	if requested.
 */

#include <sys/types.h>
#include <sys/stat.h>
#include <string.h>
#include <errno.h>
#include "adm_fw.h"
#include "cl_directory_parms.h"
#include "cl_directory_errs.h"
#include "cl_user_parms.h"
#include "system_impl.h"

#define METHOD_NAME     DIR_CREATE_MTHD

/*
 * Global defines
 */
char	error[MAXPATHLEN];
extern	int errno;

main(int argc, char *argv)
{
	Adm_arg *argp;
	int err;
	mode_t dir_mode;
	char *owner, *group, *dirname, *copy_path="";
	int uid, gid;

        /* parse parameters from command line */

	/* get the pathname for the directory */
	if (adm_args_geti(DIR_PATH_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS, DIR_ERR_REQ_PAR, DIR_ERR_REQ_PAR_TXT,
                    METHOD_NAME, DIR_PATH_PAR);
                adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	dirname = argp->valuep;

	/* get the uid for the owner of the directory */
	if (adm_args_geti(DIR_UID_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS, DIR_ERR_REQ_PAR, DIR_ERR_REQ_PAR_TXT,
                    METHOD_NAME, DIR_UID_PAR);
                adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	owner = argp->valuep;

	/* get the group id for the directory */
	if (adm_args_geti(DIR_GID_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS, DIR_ERR_REQ_PAR, DIR_ERR_REQ_PAR_TXT,
                    METHOD_NAME, DIR_GID_PAR);
                adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	group = argp->valuep;

	/* get the permissions for the directory */
	if (adm_args_geti(DIR_MODE_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS, DIR_ERR_REQ_PAR, DIR_ERR_REQ_PAR_TXT,
                    METHOD_NAME, DIR_MODE_PAR);
                adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	dir_mode = strtol(argp->valuep, NULL, 0);

	/* get the pathname for another directory from which to copy files */
	/* this is an optional parameter.				   */
	if (adm_args_geti(DIR_COPYPATH_PAR, ADM_STRING, &argp) == ADM_SUCCESS) {
		copy_path = argp->valuep;
	}

	/* convert input parms to integers */
	uid = atoi(owner);
	gid = atoi(group);

	/* Now make the directory */ 
	err = mkdir_path(dirname);
	if (err != 0) {
		if (err != SYS_RET_DIRECTORY_EXISTS) {
			adm_err_setf(ADM_NOCATS, DIR_ERR_CREATE_FAILED, 
		    	    DIR_ERR_CREATE_FAILED_TXT,
                    	    METHOD_NAME, dirname);
                	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		} else {
			adm_err_setf(ADM_NOCATS, DIR_ERR_DIR_EXISTS, 
		    	    DIR_ERR_DIR_EXISTS_TXT,
                    	    METHOD_NAME, dirname);
                	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}
	}

	/* And set the correct ownership */
	if (chown( dirname, uid, gid) != 0) {
		adm_err_setf(ADM_NOCATS, DIR_ERR_CHOWN_FAILED, 
		    DIR_ERR_CHOWN_FAILED_TXT, METHOD_NAME,
		    dirname, errno);
		    adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	/* And set the correct mode */
	if (chmod( dirname, dir_mode) != 0) {
		adm_err_setf(ADM_NOCATS, DIR_ERR_CHMOD_FAILED, 
		    DIR_ERR_CHMOD_FAILED_TXT, METHOD_NAME,
		    dirname, errno);
		    adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	/* Now copy files into that directory, if requested to do so */
	if(strlen(copy_path) != 0) {
		if ((copy_files(dirname, copy_path, uid, gid) != 0)) {
			adm_err_setf(ADM_NOCATS, DIR_ERR_COPY_FAILED, 
			    DIR_ERR_COPY_FAILED_TXT, METHOD_NAME,
			    copy_path, dirname, error);
                	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}
	}

	return(ADM_SUCCESS);
}

