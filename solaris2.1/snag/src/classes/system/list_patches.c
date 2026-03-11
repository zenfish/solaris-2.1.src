/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)list_patches.c	1.1	92/08/19 SMI"

#include <sys/param.h>
#include <pkglocs.h>
#include <dirent.h>
#include <errno.h>
#include <admin/adm_fw.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "db_entry.h"

#define	METHOD_NAME	SYS_LIST_PATCHES_MTHD
#define	NAME_VAR	"NAME"
#define	VERSION_VAR	"VERSION"
#define	PATCHID_VAR	"SUNW_PATCHID"
#define	OBSOLETES_VAR	"SUNW_OBSOLETES"

static struct patchinfo {
	char *patchid;
	char *obsoletes;
	char *pkg_name_vers;
} **pia = NULL;
static int cnt = 0;
static char *errdata;

static int
list_patches(void)
{
	DIR *dirp;
	struct dirent *dentp;
	char val[1024], val2[1024], path[MAXPATHLEN];
	int status = 0;
	int i;

	if ((dirp = opendir(PKGLOC)) == NULL) {
		errdata = "opendir";
		return (-1);
	}
	while ((dentp = readdir(dirp)) != NULL) {
		if (dentp->d_name[0] == '.')
			continue;
		sprintf(path, "%s/%s/pkginfo", PKGLOC, dentp->d_name);
		if ((errno = get_env_var(path, PATCHID_VAR, val)) == 0) {
			for (i = 0; i < cnt; ++i) {
				if (!strcmp(val, pia[i]->patchid)) {
					if (get_env_var(path, VERSION_VAR, 
					    val2) != 0)
						val2[0] = '\0';
					pia[i]->pkg_name_vers = (char *) 
					    realloc(pia[i]->pkg_name_vers,
					    (strlen(pia[i]->pkg_name_vers) +
					    strlen(dentp->d_name) + 
					    strlen(val2) + 4));
					strcat(pia[i]->pkg_name_vers, ", ");
					strcat(pia[i]->pkg_name_vers, 
					    dentp->d_name);
					strcat(pia[i]->pkg_name_vers, " ");
					strcat(pia[i]->pkg_name_vers, val2);
					break;
				}
			}
			if (i != cnt)
				continue;
			pia = (struct patchinfo **) realloc(pia, 
				    (++cnt * sizeof(struct patchinfo *)));
			pia[i] = (struct patchinfo *)
			    malloc(sizeof(struct patchinfo));
			pia[i]->patchid = strdup(val);
			pia[i]->pkg_name_vers = strdup(dentp->d_name);
			if (get_env_var(path, VERSION_VAR, val) == 0) {
				pia[i]->pkg_name_vers = (char *) realloc(
				    pia[i]->pkg_name_vers,
				    (strlen(pia[i]->pkg_name_vers) + 
				    strlen(val) + 2));
				strcat(pia[i]->pkg_name_vers, " ");
				strcat(pia[i]->pkg_name_vers, val);
			}
			if (get_env_var(path, OBSOLETES_VAR, val) == 0)
				pia[i]->obsoletes = strdup(val);
			else
				pia[i]->obsoletes = NULL;
		} else if (errno > 0) {
			errdata = (char *)malloc(strlen(dentp->d_name) + 
			    strlen(PATCHID_VAR) + 16);
			sprintf(errdata, "get_env_var(%s, %s)", 
			    dentp->d_name, PATCHID_VAR);
			status = -1;
			break;
		}
	}

	(void) closedir(dirp);
	return (status);
}

main()
{
	int status;
	int i;

	adm_init();

	if ((status = list_patches()) != 0) {
		adm_err_setf(ADM_NOCATS, SYS_CODE_AND_MSG(SYS_ERR_IN_LIB_2),
		    METHOD_NAME, errdata, strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	} else {
		for (i = 0; i < cnt; ++i) {
			adm_args_set(SYS_PATCHID_PAR, ADM_STRING,
			    strlen(pia[i]->patchid), pia[i]->patchid);
			if (pia[i]->obsoletes != NULL)
				adm_args_set(SYS_OBSOLETES_PAR, ADM_STRING,
				    strlen(pia[i]->obsoletes), 
				    pia[i]->obsoletes);
			adm_args_set(SYS_PKGS_PAR, ADM_STRING,
			    strlen(pia[i]->pkg_name_vers), 
			    pia[i]->pkg_name_vers);
			adm_args_markr();
		}
		exit(ADM_SUCCESS);
	}
}
