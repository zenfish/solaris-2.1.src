
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)modify_dir.c	1.3	92/08/25 SMI"

/*
 * This method modifies the access modes on a directory.
 */

#include <sys/types.h>
#include <sys/stat.h>
#include <string.h>
#include <errno.h>
#include "adm_fw.h"
#include "cl_directory_parms.h"
#include "cl_directory_errs.h"

#define METHOD_NAME     DIR_MODIFY_MTHD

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
	char *dirname;
	uid_t uid;
	boolean_t check_uid;
	struct stat stbuf;
	char *cp;

        /* parse parameters from command line */

	/* get the pathname for the directory */
	if (adm_args_geti(DIR_PATH_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS, DIR_ERR_REQ_PAR, DIR_ERR_REQ_PAR_TXT,
                    METHOD_NAME, DIR_PATH_PAR);
                adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	dirname = argp->valuep;

	/* get the permissions for the directory */
	if (adm_args_geti(DIR_MODE_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS, DIR_ERR_REQ_PAR, DIR_ERR_REQ_PAR_TXT,
                    METHOD_NAME, DIR_MODE_PAR);
                adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	dir_mode = strtol(argp->valuep, NULL, 0);

        /* get the believed owning UID for the directory */
        if (adm_args_geti(DIR_UID_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
                adm_err_setf(ADM_NOCATS, DIR_ERR_REQ_PAR, DIR_ERR_REQ_PAR_TXT,
                    METHOD_NAME, DIR_UID_PAR);
                adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
                exit(ADM_FAILURE);
        }
	check_uid = (strcmp(argp->valuep, DIR_VAL_UID_ANY) != 0);
	if (check_uid) {
		uid = strtol(argp->valuep, &cp, 10);
		if ((cp == argp->valuep) || (*cp != NULL)) {
                	adm_err_setf(ADM_NOCATS, DIR_ERR_BAD_VAL,
				DIR_ERR_BAD_VAL_TXT, METHOD_NAME,
				argp->valuep, DIR_UID_PAR);
                	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
                	exit(ADM_FAILURE);
		}
	}

	/* check for the existence of the file/directory */
        if(stat(dirname,&stbuf) < 0) {
		if (errno == ENOENT) {
			adm_err_setf(ADM_NOCATS, DIR_ERR_MISSING,
                    		DIR_ERR_MISSING_TXT, METHOD_NAME, dirname);
                	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
                	exit(ADM_FAILURE);
		} else {
                	sprintf(error,DIR_ERR_STAT_TXT,dirname,strerror(errno));
			adm_err_setf(ADM_NOCATS, DIR_ERR_VIEW_FAILED,
                    		DIR_ERR_VIEW_FAILED_TXT, METHOD_NAME,
				dirname, error);
                	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
                	exit(ADM_FAILURE);
		}
        }

	/* check the ownership on the directory */
	if (check_uid) {
		if (uid != stbuf.st_uid) {
                	adm_err_setf(ADM_NOCATS, DIR_ERR_WRONG_UID,
				DIR_ERR_WRONG_UID_TXT, METHOD_NAME, dirname);
                	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
                	exit(ADM_FAILURE);
		}
	}

	/* Reset the correct mode */
	if (chmod( dirname, dir_mode) != 0) {
		adm_err_setf(ADM_NOCATS, DIR_ERR_CHMOD_FAILED, 
		    DIR_ERR_CHMOD_FAILED_TXT, METHOD_NAME,
		    dirname, errno);
		    adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	return(ADM_SUCCESS);
}

