#ident "@(#)get_mountpts.c 1.34 92/05/27 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 * get_mountpts
 *
 * Administrative method to locate existing remote install
 * images and pass back the paths to them.
 */

/*
 * Currently this is a placeholder.  It processes input args,
 * emits some error messages, and emits some output
 * args.  But the input arg is not checked to see if it
 * really exists.  And the output args it emits are a canned list --
 * they do not reflect reality.  Full implementation of
 * variable remote install path location in HostMgr will
 * require putting real code in this method.  At that time,
 * delete both these comments and the adm_args_set("warning"...
 * calls below.
 */

#include <stdio.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "system_impl.h"


#define METHOD_NAME SYS_GET_RMINSTALL_MOUNTPTS_MTHD
static char thishost[SYS_NMLN];	/* for error messages */
/* could be pointer rather than array if we get hostname another way */


int
main(int argc, char *argv[])
{
	Adm_data *inargs, *outargs;
	int err;
	Adm_error *errbuf;
	Adm_arg *argp;
	char *path;
	char *mountptptr;

	adm_init();	/* give framework a hook */
	/* get name of host we're running on for error messages */
	if (sysinfo(SI_HOSTNAME, thishost, sizeof(thishost)) <= 0)
		strcpy(thishost, "");
	/* 
	 * since this method doesn't significantly modify anything,
	 * all its exits are always clean 
	 *
	 * (actually it could start some daemons but fail to start others,
	 * but we ignore that as a situation that shouldn't happen)
	 */
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);

	/* Parse params from command line */

	/*
	 * get whatever the invoker passed in 
	 * for our starting path -- if nothing,
	 * go with the default
	 */
	if (adm_args_geti(SYS_PATH_PAR, ADM_STRING, &argp) == ADM_SUCCESS) {
		path = argp->valuep;
	} else {
		path = "/export/install";	/* set default */
	}
	if (strlen(path) == 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, path, SYS_PATH_PAR);
		exit(ADM_FAILURE);
	}

	/* end of processing of input parameters */

	/*
	 * begin actions
	 *
	 * all exits from the action part of this method are considered "clean"
	 * so we just continue relying on the "failclean" call at the
	 * beginning of the input parameter processing section
	 */

		mountptptr = "/export/install/Solaris_2.0";
		adm_args_set(SYS_MOUNTPT_PAR, ADM_STRING,
		    strlen(mountptptr), mountptptr);
		adm_args_set("warning", ADM_STRING,
		    strlen("placeholder incomplete"), "placeholder_incomplete");
		adm_args_markr();

		mountptptr = "/export/install/Solaris_2.1";
		adm_args_set(SYS_MOUNTPT_PAR, ADM_STRING,
		    strlen(mountptptr), mountptptr);
		adm_args_set("warning", ADM_STRING,
		    strlen("placeholder incomplete"), "placeholder_incomplete");
		adm_args_markr();

	exit(ADM_SUCCESS);
}
