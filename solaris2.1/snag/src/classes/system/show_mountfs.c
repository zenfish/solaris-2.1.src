#ident "@(#)show_mountfs.c 1.3 92/05/27 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 * This method adds an entry to /etc/vfstab and mounts a filesystem.
 */

#include <stdio.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "db_entry.h"
#include "system_impl.h"

#define	MOUNT		"mount"
#define	UMOUNT		"umount"

#define	METHOD_NAME SYS_SHOW_MOUNTFS_MTHD

#define	COLUMN_SEP	UFS_DEFAULT_COLUMN_SEP
#define	COMMENT_SEP	UFS_DEFAULT_COMMENT_SEP

main(u_int argc, char *argv[])
{
	Adm_arg *argp;
	char *which = "";
	char *vfstabname = "";
	char *showmountscmd = "";
	FILE *mount_table;
	char workbuffer[SYS_MAXLINELEN];
	int entries;
	int columns;
	Col_list *clp = NULL;
	Column *colp;
	char *value;

	adm_init();	/* give framework a hook */
	/* all exits during parameter parsing are clean */
	/* most exits during execution are also clean */
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);

	/* parse the optional input parameters */

	if ((adm_args_geti(SYS_TAKEEFFECT_PAR, ADM_STRING, &argp)
	    == ADM_SUCCESS) && (argp->valuep) && (*(argp->valuep)))
		which = argp->valuep;
	else
		which = SYS_TE_NOW;

	if ((strcmp(which, SYS_TE_NOW) != 0) &&
	   (strcmp(which, SYS_TE_BOOT) != 0)) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
			    METHOD_NAME,
			    which, SYS_TAKEEFFECT_PAR);
			exit(ADM_FAILURE);
	}

	if (strcmp(which, SYS_TE_BOOT) == 0) {
		/* try to also get name of vfstab file to be read */
		if ((adm_args_geti(SYS_VFSTABNAME_PAR, ADM_STRING, &argp)
		    == ADM_SUCCESS) && (argp->valuep) && (*(argp->valuep)))
			vfstabname = argp->valuep;
		else
			vfstabname = SYS_DEF_VFSTAB;
	}

	/* end of input parameter parsing */

	/* now do something */

	/*
	 * provide a FILE handle on the object we should read
	 *
	 * object may be a pipe (for current settings) or a file
	 * (for boottime settings) --
	 * once we get the handle there's no difference
	 */
	if (strcmp(which, SYS_TE_NOW) == 0) {
		/* Create a mount command for execution */
		sprintf(workbuffer, "(%s -p) 2>&1", MOUNT);
		showmountscmd = strdup(workbuffer);

		if ((mount_table = popen(showmountscmd, "r")) == NULL) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_SYSCMD_FAILED),
			    METHOD_NAME, showmountscmd, "");
			exit(ADM_FAILURE);
		}
	} else /* (strcmp(which, SYS_TE_BOOT) == 0) */ {
		if ((mount_table = fopen(vfstabname, "r")) == NULL) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_FILEACCESS_FAILED),
			    METHOD_NAME, vfstabname);
			exit(ADM_FAILURE);
		}
	}

	while (fgets(workbuffer, sizeof (workbuffer), mount_table)) {
		columns = parse_db_buffer(workbuffer, COLUMN_SEP,
		    COMMENT_SEP, &clp);
		if (columns == 0) {
			/* probably a comment line */
			free_col_list(&clp);
			continue;
		}
		if (columns != UFS_VFSTAB_COLUMNS) {
			/*
			 * a non-conforming entry
			 *
			 * if this is the very first entry and it has
			 * something real in ite, it's probably
			 * a system error message that came to us via popen()
			 *
			 * otherwise, just give up and say "internal error"
			 */
			if ((columns > 0) && (entries == 0))
				adm_err_setf(ADM_NOCATS,
				    SYS_CODE_AND_MSG(SYS_ERR_SYSCMD_FAILED),
				    METHOD_NAME, showmountscmd, workbuffer);
			else
				adm_err_setf(ADM_NOCATS,
				    SYS_CODE_AND_MSG(SYS_ERR_INTERNAL),
				    METHOD_NAME);
			exit(ADM_FAILURE);
		}

		if (colp = find_column(clp, UFS_VFSTAB_RESOURCE_COL)) {
			if (strcmp(colp->match_val, MINUS) == 0)
				value = "";
			else
				value = colp->match_val;
			adm_args_set(SYS_RESOURCE_PAR, ADM_STRING,
			    strlen(value), value);
		}
		if (colp = find_column(clp, UFS_VFSTAB_FSCKDEV_COL)) {
			if (strcmp(colp->match_val, MINUS) == 0)
				value = "";
			else
				value = colp->match_val;
			adm_args_set(SYS_FSCKDEV_PAR, ADM_STRING,
			    strlen(value), value);
		}
		if (colp = find_column(clp, UFS_VFSTAB_MOUNTPT_COL)) {
			if (strcmp(colp->match_val, MINUS) == 0)
				value = "";
			else
				value = colp->match_val;
			adm_args_set(SYS_MOUNTPT_PAR, ADM_STRING,
			    strlen(value), value);
		}
		if (colp = find_column(clp, UFS_VFSTAB_FSTYPE_COL)) {
			if (strcmp(colp->match_val, MINUS) == 0)
				value = "";
			else
				value = colp->match_val;
			adm_args_set(SYS_FSTYPE_PAR, ADM_STRING,
			    strlen(value), value);
		}
		if (colp = find_column(clp, UFS_VFSTAB_FSCKPASS_COL)) {
			if (strcmp(colp->match_val, MINUS) == 0)
				value = "";
			else
				value = colp->match_val;
			adm_args_set(SYS_FSCKPASS_PAR, ADM_STRING,
			    strlen(value), value);
		}
		if (colp = find_column(clp, UFS_VFSTAB_AUTOMNT_COL)) {
			if (strcmp(colp->match_val, MINUS) == 0)
				value = "";
			else
				value = colp->match_val;
			adm_args_set(SYS_AUTOMNT_PAR, ADM_STRING,
			    strlen(value), value);
		}
		if (colp = find_column(clp, UFS_VFSTAB_OPTIONS_COL)) {
			if (strcmp(colp->match_val, MINUS) == 0)
				value = "";
			else
				value = colp->match_val;
			adm_args_set(SYS_OPTIONS_PAR, ADM_STRING,
			    strlen(value), value);
		}

		free_col_list(&clp);
		adm_args_markr();
		++entries;
	}

	exit(ADM_SUCCESS);
}
