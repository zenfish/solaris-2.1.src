/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)setup_files.c	1.1	92/04/24 SMI"

/*
 * setup_files
 *
 * This method copies a series of template files over to a user's new home directory.
 */

#include <admin/adm_fw.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <string.h>
#include "cl_user_parms.h"
#include "cl_user_errs.h"
#include "cl_user_impl.h"


#define METHOD_NAME USR_SETUP_FILES_MTHD

copy(source, target)
char *source, *target;
{
	register int fi, fo, n;
	register mode_t savemode;
	char buf[8192];

	fi = open(source, O_RDONLY);
	if (fi < 0) {
		adm_err_setf(ADM_NOCATS, USR_ERR_OFILE_FAIL, USR_ERR_OFILE_FAIL_TXT, METHOD_NAME, source);
		adm_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		return (ADM_FAILURE);
	}

	fo = open(target, O_WRONLY | O_CREAT | O_EXCL, 0);
	if (fo < 0) {
		adm_err_setf(ADM_NOCATS, USR_ERR_CREAT_FAIL, USR_ERR_CREAT_FAIL_TXT, METHOD_NAME, target);
		close(fi);
		adm_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		return (ADM_FAILURE);
	}

	for (;;) {
		n = read(fi, buf, sizeof(buf));
		if (n == 0) {
			break;
		} else if (n < 0) {
			adm_err_setf(ADM_NOCATS, USR_ERR_READ_FAIL, USR_ERR_READ_FAIL_TXT, METHOD_NAME, source);
			close(fi);
			close(fo);
			unlink(target);
			adm_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			return (ADM_FAILURE);
		} else if (write(fo, buf, n) != n) {
			adm_err_setf(ADM_NOCATS, USR_ERR_WRITE_FAIL, USR_ERR_WRITE_FAIL_TXT, METHOD_NAME, target);
			close(fi);
			close(fo);
			unlink(target);
			adm_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			return (ADM_FAILURE);
		}
	}

	close(fi);
	if (close(fo) < 0) {
		adm_err_setf(ADM_NOCATS, USR_ERR_CLOSE_FAIL, USR_ERR_CLOSE_FAIL_TXT, METHOD_NAME, target);
		adm_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		return (ADM_FAILURE);
	}
	return (ADM_SUCCESS);
}



int
main(int argc, char *argv[])
{
	static char *template_dir = "/usr/lib";
	static char *template_src[] =	 {"/Cshrc",
					  "/Login",
					  "/Desktop",
					  "/.sunview",
					  "/.rootmenu",
					  (char *) NULL};
	static char *template_tar[] =	 {"/.cshrc",
					  "/.login",
					  "/.desktop",
					  "/.sunview",
					  "/.rootmenu",
					  (char *) NULL};
	int err, srcdirlen, homedirlen, i;
	mode_t file_mode;
	char *owner, *group, *homedirname;
	int uid, gid;
	char *source, *target;
	Adm_arg *argp;
	int err;

        /* parse parameters from command line */

        if (adm_args_geti(USR_HOME_DIRECTORY_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
                adm_err_setf(ADM_NOCATS, USR_ERR_MISSARGS, USR_ERR_MISSARGS_TXT,
			METHOD_NAME, USR_HOME_DIRECTORY_PAR);
		adm_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
                exit(ADM_FAILURE);
        }
	homedirname = argp->valuep;

        if (adm_args_geti(USR_UID_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
                adm_err_setf(ADM_NOCATS, USR_ERR_MISSARGS, USR_ERR_MISSARGS_TXT,
			METHOD_NAME, USR_UID_PAR);
		adm_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
                exit(ADM_FAILURE);
        }
	owner = argp->valuep;

        if (adm_args_geti(USR_GID_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
                adm_err_setf(ADM_NOCATS, USR_ERR_MISSARGS, USR_ERR_MISSARGS_TXT,
			METHOD_NAME, USR_GID_PAR);
		adm_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
                exit(ADM_FAILURE);
        }
	group = argp->valuep;

	uid = atoi(owner);
	gid = atoi(group);

	srcdirlen = strlen(template_dir);
	homedirlen = strlen(homedirname);

	file_mode = S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH;

	for (i = 0; template_src[i]; i++) {
		if ((source = (char *) malloc(srcdirlen+template_src[i])) == (char *) NULL) {
			adm_err_setf(ADM_NOCATS, USR_ERR_NOMEMORY, USR_ERR_NOMEMORY_TXT, METHOD_NAME);
			adm_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}
		strcpy(source, template_dir);
		strcat(source, template_src[i]);

		if ((target = (char *) malloc(homedirlen+template_tar[i])) == (char *) NULL) {
			adm_err_setf(ADM_NOCATS, USR_ERR_NOMEMORY, USR_ERR_NOMEMORY_TXT, METHOD_NAME);
			adm_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}
		strcpy(target, homedirname);
		strcat(target, template_tar[i]);

		if ((err = copy(source, target)) != ADM_SUCCESS) {
			free(source);
			free(target);
			exit(err);
		}

		free(source);

		if ((chown(target, uid, gid)) != 0) {
			adm_err_setf(ADM_NOCATS, USR_ERR_CHOWN_FAIL, USR_ERR_CHOWN_FAIL_TXT,
					METHOD_NAME);
			free(target);
			adm_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
			exit(ADM_FAILURE);
		}

		if ((chmod(target, file_mode)) != 0) {
			adm_err_setf(ADM_NOCATS, USR_ERR_CHMOD_FAIL, USR_ERR_CHMOD_FAIL_TXT,
					METHOD_NAME);
			free(target);
			adm_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
			exit(ADM_FAILURE);
		}
		free(target);
	}

	exit(ADM_SUCCESS);
}
