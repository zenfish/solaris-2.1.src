#ifndef lint
static	char sccsid[] = "@(#)mountfs.c 1.14 92/05/27 SMI";
#endif

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 * This method adds an entry to /etc/vfstab and mounts a filesystem.
 */

#include <stdio.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "system_impl.h"


#define EXECUTABLE_NAME SYS_MOUNTFS_MTHD
#define METHOD_NAME method_id

/*
 * Data shared by all the routines in this module
 */
static char thishost[SYS_NMLN];	/* for error messages */
static char method_id[2*SYS_NMLN] = EXECUTABLE_NAME;	/* for error messages */

main(u_int argc, char *argv[])
{
	char *options = NULL, *fstype = NULL;
	char *resourcename = NULL, *mountpt = NULL;
	char *fsckdev = NULL, *fsckpass = NULL;
	char *automnt = NULL, *vfstabname = NULL;
	char *takeeffect = NULL;
	int err;
	Adm_arg *argp;

	adm_init();	/* give framework a hook */
	/* get name of host we're running on for error messages */
	if (sysinfo(SI_HOSTNAME, thishost, sizeof(thishost)) <= 0) {
		strcpy(thishost, "");
	} else {
		strcpy(method_id, thishost);
		strcat(method_id, ".");
		strcat(method_id, EXECUTABLE_NAME);
	}
	/* all failures during parameter parsing are clean */
	/* most exits during execution are also clean */
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);

	/* get parameters so we can pass them to subroutine */

	/* get the filesystem type */
	if (adm_args_geti(SYS_FSTYPE_PAR, ADM_STRING, &argp) == ADM_SUCCESS)
		fstype = argp->valuep;

	/* get the hard device for fsck */
	if (adm_args_geti(SYS_FSCKDEV_PAR, ADM_STRING, &argp) == ADM_SUCCESS)
		fsckdev = argp->valuep;

	/* get an optional string of options */
	if (adm_args_geti(SYS_OPTIONS_PAR, ADM_STRING, &argp) == ADM_SUCCESS)
		options = argp->valuep;

	/* get an optional number for fsck pass */
	if (adm_args_geti(SYS_FSCKPASS_PAR, ADM_STRING, &argp) == ADM_SUCCESS)
		fsckpass = argp->valuep;

	/* get whether or not to mount this device during init stage 3 */
	if (adm_args_geti(SYS_AUTOMNT_PAR, ADM_STRING, &argp) == ADM_SUCCESS)
		automnt = argp->valuep;

	/* get the name of the filesystem/directory to be mounted */
	if (adm_args_geti(SYS_RESOURCE_PAR, ADM_STRING, &argp) == ADM_SUCCESS)
		resourcename = argp->valuep;

	/* get the mount point */
	if (adm_args_geti(MOUNTPT_PAR, ADM_STRING, &argp) == ADM_SUCCESS)
		mountpt = argp->valuep;

	/* get the value for when this should take effect */
	if (adm_args_geti(SYS_TAKEEFFECT_PAR, ADM_STRING, &argp) == ADM_SUCCESS)
		takeeffect = argp->valuep;

	/*
	 * get the name of the vfstab to edit (could be diskless
	 * client's vfstab, so we have to make this an optional arg)
	 */
	if (adm_args_geti(SYS_VFSTABNAME_PAR, ADM_STRING, &argp) == ADM_SUCCESS)
		vfstabname = argp->valuep;

	/*
	 * Create the mount point, if necessary
	 */
	if (*mountpt) {
		err = mkdir_path(mountpt);
        	if ((err != 0) && (err != SYS_RET_DIRECTORY_EXISTS)) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_PATHCREATE_FAILED),
			    METHOD_NAME,
                        	mountpt);
                	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
                	exit(ADM_FAILURE);
        	}
	}

	/*
	 * now call the subroutine to actually do the work
	 * -- return code from unsharefs() is the "method" return code, e.g.
	 * a duplicate of Adm_error.code which we can't easily access
	 * directly ourselves
	 */
	err = mountfs(resourcename, fsckdev, mountpt, fstype, fsckpass,
	    automnt, options, takeeffect, vfstabname, METHOD_NAME);

	/*
	* subroutine calls adm_err_setf() and/or adm_err_cleanup()
	 * directly so all we need to do is exit appropriately
	 */

	if (err != 0)
		exit(ADM_FAILURE);
	else
		exit(ADM_SUCCESS);
}
