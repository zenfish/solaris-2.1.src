#ident "@(#)unsharefs.c 1.10 92/05/27 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 * This method causes a filesystem/directory to be unshared for other clients
 */

#include <stdio.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include "cl_system_parms.h"
#include "system_impl.h"


#define EXECUTABLE_NAME SYS_UNSHAREFS_MTHD
#define METHOD_NAME method_id

/*
 * Data shared by all the routines in this module
 */
static char thishost[SYS_NMLN];	/* for error messages */
static char method_id[2*SYS_NMLN] = EXECUTABLE_NAME;	/* for error messages */


main(u_int argc, char *argv[])
{
/*
 * this is a method-interface "wrapper" --
 * the actual guts of this method are contained
 * in a subroutine that is usually called directly
 * rather than as a separate method
 *
 * all parameter validation, error checking, etc.
 * is done inside the subroutine
 */
	char *dfstype = NULL, *pathname = NULL;
	char *hostname = NULL, *takeeffect = NULL;
	Adm_arg *argp;
	int err;

	adm_init();	/* give framework a hook */
	/* get name of host we're running on for error messages */
	if (sysinfo(SI_HOSTNAME, thishost, sizeof(thishost)) <= 0) {
		strcpy(thishost, "");
	} else {
		strcpy(method_id, thishost);
		strcat(method_id, ".");
		strcat(method_id, EXECUTABLE_NAME);
	}
	/* all failures are clean until further notice */
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);

	/* get parameters so we can pass them to subroutine */

	/* get the distributed filesystem type */
	if (adm_args_geti(SYS_DFSTYPE_PAR, ADM_STRING, &argp) == ADM_SUCCESS)
		dfstype = argp->valuep;

	/* get the pathname of the filesystem/directory to be unshared */
	if (adm_args_geti(SYS_PATHNAME_PAR, ADM_STRING, &argp) == ADM_SUCCESS)
		pathname = argp->valuep;

	/* get the value for when this should take effect */
	if (adm_args_geti(SYS_TAKEEFFECT_PAR, ADM_STRING, &argp) == ADM_SUCCESS)
		takeeffect = argp->valuep;

	/*
	 * Get optional parameter restricting this command to
	 * a specific host
	 */
	if (adm_args_geti(SYS_HOSTNAME_PAR, ADM_STRING, &argp) == ADM_SUCCESS)
		hostname = argp->valuep;

	/*
	 * now call the subroutine to actually do the work
	 * -- return code from unsharefs() is the "method" return code, e.g.
	 * a duplicate of Adm_error.code which we can't easily access
	 * directly ourselves
	 */

	err = unsharefs(dfstype, pathname, hostname, takeeffect, METHOD_NAME);

	/*
	* subroutine calls adm_err_setf() and/or adm_err_cleanup()
	 * directly so all we need to do is exit appropriately
	 */

	if (err != 0)
		exit(ADM_FAILURE);
	else
		exit(ADM_SUCCESS);
}
