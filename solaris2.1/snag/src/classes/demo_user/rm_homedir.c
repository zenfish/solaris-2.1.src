/*
 * This method deletes the home directory and all associated files and
 * subdirectories.
 */

#include <sys/types.h>
#include <sys/stat.h>
#include <string.h>
#include <fcntl.h>
#include "adm_fw.h"
#include "cl_user.h"


main(argc, argv)
int argc;
char **argv;
{
	short err;
	char *homedirname;
	Adm_arg *argp;
	char systemstr[MAXSTRLEN];

        /* parse parameters from command line */

        if (adm_args_geti(HOMEDIR, ADM_STRING, &argp) != ADM_SUCCESS) {
                adm_err_seto(CLUSR_MISSARGS, CLUSR_MISSARGS_TXT,
				CLUSR_HOMEDIR, HOMEDIR);
                exit(ADM_FAILCLEAN);
        }
	homedirname = argp->valuep;

	sprintf(systemstr, "%s%s", REMOVEALL, homedirname);

	err = system(systemstr);

	if (err != 0) {
		adm_err_seto(CLUSR_RM_FILES_FAIL, CLUSR_RM_FILES_FAIL_TXT,
				CLUSR_DELHD, homedirname);
		exit(ADM_FAILCLEAN);
	}

	exit(ADM_SUCCESS);
}
