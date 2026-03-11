/*
 * This method copies a series of template files over to a user's new home directory.
 */

#include <sys/types.h>
#include <sys/stat.h>
#include <string.h>
#include <fcntl.h>
#include "adm_fw.h"
#include "cl_user.h"

copy(source, target)
char *source, *target;
{
	register int fi, fo, n;
	register mode_t savemode;
	char buf[8192];

	fi = open(source, O_RDONLY);
	if (fi < 0) {
		adm_err_seto(CLUSR_OFILE_FAIL, CLUSR_OFILE_FAIL_TXT, CLUSR_FILE, source);
		return(ADM_FAILCLEAN);
	}

	fo = open(target, O_WRONLY | O_CREAT | O_EXCL, 0);
	if (fo < 0) {
		adm_err_seto(CLUSR_CREAT_FAIL, CLUSR_CREAT_FAIL_TXT, CLUSR_FILE, target);
		close(fi);
		return (ADM_FAILCLEAN);
	}

	for (;;) {
		n = read(fi, buf, sizeof(buf));
		if (n == 0) {
			break;
		} else if (n < 0) {
			adm_err_seto(CLUSR_READ_FAIL, CLUSR_READ_FAIL_TXT, CLUSR_FILE, source);
			close(fi);
			close(fo);
			unlink(target);
			return (ADM_FAILCLEAN);
		} else if (write(fo, buf, n) != n) {
			adm_err_seto(CLUSR_WRITE_FAIL, CLUSR_WRITE_FAIL_TXT, CLUSR_FILE, target);
			close(fi);
			close(fo);
			unlink(target);
			return (ADM_FAILCLEAN);
		}
	}

	close(fi);
	if (close(fo) < 0) {
		adm_err_seto(CLUSR_CLOSE_FAIL, CLUSR_CLOSE_FAIL_TXT, CLUSR_FILE, target);
		return (ADM_FAILCLEAN);
	}
	return(ADM_SUCCESS);
}


main(argc, argv)
int argc;
char **argv;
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
	short err, srcdirlen, homedirlen, i;
	mode_t file_mode;
	char *owner, *group, *homedirname;
	int uid, gid;
	char *source, *target;
	Adm_arg *argpp;

        /* parse parameters from command line */

        if (adm_args_geti(HOMEDIR, ADM_STRING, &argpp) != ADM_SUCCESS) {
                adm_err_seto(CLUSR_MISSARGS, CLUSR_MISSARGS_TXT, CLUSR_HOMEDIR, HOMEDIR);
                exit(ADM_FAILCLEAN);
        }
	homedirname = argpp->valuep;

        if (adm_args_geti(UID, ADM_STRING, &argpp) != ADM_SUCCESS) {
                adm_err_seto(CLUSR_MISSARGS, CLUSR_MISSARGS_TXT, CLUSR_HOMEDIR, UID);
                exit(ADM_FAILCLEAN);
        }
	owner = argpp->valuep;

        if (adm_args_geti(GID, ADM_STRING, &argpp) != ADM_SUCCESS) {
                adm_err_seto(CLUSR_MISSARGS, CLUSR_MISSARGS_TXT, CLUSR_HOMEDIR, GID);
                exit(ADM_FAILCLEAN);
        }
	group = argpp->valuep;

	uid = atoi(owner);
	gid = atoi(group);

	srcdirlen = strlen(template_dir);
	homedirlen = strlen(homedirname);

	file_mode = S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH;

	for (i = 0; template_src[i]; i++) {
		if ((source = (char *) malloc(srcdirlen+template_src[i])) == (char *) NULL) {
			adm_err_seto(CLUSR_NOMEMORY, CLUSR_NOMEMORY_TXT, CLUSR_FILE);
			exit(ADM_FAILCLEAN);
		}
		strcpy(source, template_dir);
		strcat(source, template_src[i]);

		if ((target = (char *) malloc(homedirlen+template_tar[i])) == (char *) NULL) {
			adm_err_seto(CLUSR_NOMEMORY, CLUSR_NOMEMORY_TXT, CLUSR_FILE);
			exit(ADM_FAILCLEAN);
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
			adm_err_seto(CLUSR_CHOWN_FAIL, CLUSR_CHOWN_FAIL_TXT);
			free(target);
			exit(ADM_FAILDIRTY);
		}

		if ((chmod(target, file_mode)) != 0) {
			adm_err_seto(CLUSR_CHMOD_FAIL, CLUSR_CHMOD_FAIL_TXT);
			free(target);
			exit(ADM_FAILDIRTY);
		}
		free(target);
	}

	return(ADM_SUCCESS);
}
