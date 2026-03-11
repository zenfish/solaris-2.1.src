/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident "@(#)setup_homedir.c 1.1 92/04/24 SMI"

/*
 * setup_homedir
 *
 * This method creates a home directory for a new user account
 */

#include <admin/adm_fw.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <string.h>
#include "cl_user_parms.h"
#include "cl_user_errs.h"
#include "cl_user_impl.h"


#define METHOD_NAME USR_SETUP_HOMEDIR_MTHD

int
main(int argc, char *argv[])
{
	Adm_data *inargs, *outargs;
	Adm_arg *argp;
	Adm_error *errbuf;
	int err;
	mode_t dir_mode;
	char *owner, *group, *homedirname;
	int uid, gid;

	/* give the framework a hook */
	adm_init();

        /* parse parameters from command line */

	/* get the pathname for the home directory */

	if (adm_args_geti(USR_HOME_DIRECTORY_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS, USR_ERR_MISSARGS, USR_ERR_MISSARGS_TXT,
				METHOD_NAME, USR_HOME_DIRECTORY_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	homedirname = argp->valuep;

	/* get the uid for the owner of the home directory */

	if (adm_args_geti(USR_UID_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS, USR_ERR_MISSARGS, USR_ERR_MISSARGS_TXT,
				METHOD_NAME, USR_UID_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	owner = argp->valuep;

	/* get the group id for the home directory */

	if (adm_args_geti(USR_GID_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS, USR_ERR_MISSARGS, USR_ERR_MISSARGS_TXT,
				METHOD_NAME, USR_GID_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	group = argp->valuep;

	dir_mode = S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH;

	if ((mkdir(homedirname, dir_mode) != 0)) {
		adm_err_setf(ADM_NOCATS, USR_ERR_CREDIR_FAIL, USR_ERR_CREDIR_FAIL_TXT,
				 METHOD_NAME, homedirname);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit (ADM_FAILURE);
	}

	uid = atoi(owner);
	gid = atoi(group);

	if ((chown(homedirname, uid, gid)) != 0) {
		adm_err_setf(ADM_NOCATS, USR_ERR_CHOWN_FAIL, USR_ERR_CHOWN_FAIL_TXT);
		if ((rmdir(homedirname)) != 0) {
			adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
			exit(ADM_FAILURE);
		} else {
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}
	}

	exit(ADM_SUCCESS);
}
