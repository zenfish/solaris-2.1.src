/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)remove_dir.c	1.3	92/08/20 SMI"

/*
 * This method deletes a directory and all associated files and
 * subdirectories.
 */

#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>
#include <string.h>
#include "adm_fw.h"
#include "cl_directory_parms.h"
#include "cl_directory_errs.h"

#define METHOD_NAME     DIR_REMOVE_MTHD
#define REMOVEALL     	"rm -r "

main(int argc, char *argv)
{
	short err;
	char *dirname;
	uid_t uid;
	boolean_t check_uid;
	Adm_arg *argp;
	char systemstr[MAXPATHLEN];
	char error[MAXPATHLEN];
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

	/* delete the directory and its contents */
	sprintf(systemstr, "%s%s", REMOVEALL, dirname);
	err = system(systemstr);
	if (err != 0) {
                adm_err_setf(ADM_NOCATS, DIR_ERR_REMOVE_FAILED, 
		    DIR_ERR_REMOVE_FAILED_TXT,
                    METHOD_NAME, dirname);
                adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
                exit(ADM_FAILURE);
	}

	exit(ADM_SUCCESS);
}

