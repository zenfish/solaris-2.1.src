/*
 * This method creates a home directory for a new user account
 */

#include <sys/types.h>
#include <sys/stat.h>
#include <string.h>
#include "adm_fw.h"
#include "cl_user.h"


main(argc, argv)
int argc;
char **argv;
{
	Adm_arg *argp;
	int err;
	mode_t dir_mode;
	char *owner, *group, *homedirname;
	int uid, gid;

        /* parse parameters from command line */


	/* get the pathname for the home directory */

	if (adm_args_geti(HOMEDIR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_seto(CLUSR_MISSARGS, CLUSR_MISSARGS_TXT,
				CLUSR_HOMEDIR, HOMEDIR);
		exit(ADM_FAILCLEAN);
	}
	homedirname = argp->valuep;

	/* get the uid for the owner of the home directory */

	if (adm_args_geti(UID, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_seto(CLUSR_MISSARGS, CLUSR_MISSARGS_TXT,
				CLUSR_HOMEDIR, UID);
		exit(ADM_FAILCLEAN);
	}
	owner = argp->valuep;

	/* get the group id for the home directory */

	if (adm_args_geti(GID, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_seto(CLUSR_MISSARGS, CLUSR_MISSARGS_TXT,
				CLUSR_HOMEDIR, GID);
		exit(ADM_FAILCLEAN);
	}
	group = argp->valuep;

	dir_mode = S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH;

	if ((mkdir(homedirname, dir_mode) != 0)) {
		adm_err_seto(CLUSR_CREDIR_FAIL, CLUSR_CREDIR_FAIL_TXT,
				 CLUSR_HOMEDIR, homedirname);
		exit (ADM_FAILCLEAN);
	}

	uid = atoi(owner);
	gid = atoi(group);

	if ((chown(homedirname, uid, gid)) != 0) {
		adm_err_seto(CLUSR_CHOWN_FAIL, CLUSR_CHOWN_FAIL_TXT);
		if((rmdir(homedirname)) != 0)
			exit(ADM_FAILDIRTY);
		else
			exit(ADM_FAILCLEAN);
	}

	return(ADM_SUCCESS);
}
