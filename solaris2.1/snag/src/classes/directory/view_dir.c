
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)view_dir.c	1.3	92/08/20 SMI"

/*
 * This method returns the access modes on a directory.
 */

#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include <string.h>
#include <errno.h>
#include <sys/param.h>
#include <sys/fcntl.h>
#include "adm_fw.h"
#include "cl_directory_parms.h"
#include "cl_directory_errs.h"

#define METHOD_NAME     DIR_VIEW_MTHD
#define ACCESS_MODES	0007777

/*
 * Global defines
 */
char	error[MAXPATHLEN];
extern	int errno;

main(int argc, char *argv)
{
	Adm_arg *argp;
	int fi, err;
	char dir_mode[16];
	char *dirname;
	struct stat stbuf;
	mode_t tmp_mode;

        /* parse parameters from command line */

	/* get the pathname for the directory */
	if (adm_args_geti(DIR_PATH_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS, DIR_ERR_REQ_PAR, DIR_ERR_REQ_PAR_TXT,
                    METHOD_NAME, DIR_PATH_PAR);
                adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	dirname = argp->valuep;

	/* Get the directory modes */
        if(stat(dirname,&stbuf) < 0) {
		if (errno == ENOENT) {
			adm_err_setf(ADM_NOCATS, DIR_ERR_MISSING,
				DIR_ERR_MISSING_TXT, METHOD_NAME, dirname);
	                adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
	                exit(ADM_FAILURE);
		} else {
	                sprintf(error,"Could not stat %s: %s",
					dirname,strerror(errno));
			adm_err_setf(ADM_NOCATS, DIR_ERR_VIEW_FAILED,
	                    DIR_ERR_VIEW_FAILED_TXT, METHOD_NAME, dirname,
			    error);
	                adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
	                exit(ADM_FAILURE);
		}
        }

	if((stbuf.st_mode & S_IFMT) == S_IFDIR) {
		/* Strip off the file type */
		tmp_mode = stbuf.st_mode & ACCESS_MODES;
		sprintf(dir_mode,"0%o",tmp_mode);
	} else {
                sprintf(error,"%s is not a directory",dirname);
		adm_err_setf(ADM_NOCATS, DIR_ERR_VIEW_FAILED,
                    DIR_ERR_VIEW_FAILED_TXT, METHOD_NAME, dirname, error);
                adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
                exit(ADM_FAILURE);
	}
 
	/* return the permissions on the directory */
	adm_args_set(DIR_MODE_PAR, ADM_STRING, strlen(dir_mode), dir_mode);
	return(ADM_SUCCESS);
}

