#ident "@(#)sharefs.c 1.16 92/05/27 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 * This method causes a filesystem/directory to be shared by other clients
 */

#include <stdio.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include "cl_system_parms.h"
#include "system_impl.h"


#define EXECUTABLE_NAME SYS_SHAREFS_MTHD
#define METHOD_NAME method_id

/*
 * Data shared by all the routines in this module
 */
static char thishost[SYS_NMLN];	/* for error messages */
static char method_id[2*SYS_NMLN] = EXECUTABLE_NAME;	/* for error messages */

#ifdef KILROY
/*
 * this has been moved into the same module as the subroutine
 * that really does the work of sharefs
 *
 * if no side effects of this move turn up, this code should
 * be removed entirely
 */
static int
enable_nfs_file_serving(char *method_name)
{
/*
 * If no files were shared when the server booted,
 * the NFS serving daemons may not be running.
 * Start them up right now so we can use them right away.
 *
 * This is needed for any kind of client that mounts
 * anything over the net, which means diskless, dataless,
 * and anything with remote install privileges. 
 *
 * Note that this routine does _not_ check for
 * inappropriate calls and will start up NFS file sharing
 * even if you call it in a situation (ex: diskfull without
 * remote install privileges) where it isn't necessary.
 */
	int err;
	int daemon_running;
	char *tempstr;
	char minibuffer[SYS_MINSTR];
	int mountd_pid, nfsd_pid;

	/*
	 * Check to make sure the mount daemon is running
	 */

#ifdef DEBUG
fflush(stdout);
printf("checking for mountd, ");
fflush(stdout);
#endif
	/*
	 * enable daemon if it's been disabled so 
	 * we can start it either right below or at
	 * next boot time
	 */
	rename(SYS_MOUNTD_FULLPATH_MINUS, SYS_MOUNTD_FULLPATH);

	daemon_running = check_daemon(SYS_MOUNTD, &mountd_pid);
#ifdef DEBUG
fflush(stdout);
printf("rc = %d, pid = %d, ", daemon_running, mountd_pid);
fflush(stdout);
#endif
	if (daemon_running == SYS_RET_NODAEMON) {
#ifdef DEBUG
fflush(stdout);
printf("will start mountd, ");
fflush(stdout);
#endif
		/*
		 * no mount daemon currently running
		 *
		 * start it now for immediate use
		 */
		if ((err = start_daemon(SYS_MOUNTD_FULLPATH, (char *)NULL))
		    != 0) {
			tempstr = strerror(err);
			if (!tempstr) {
				sprintf(minibuffer, "%d", err);
				tempstr = minibuffer;
			}
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_DAEMON_FAILED),
			    method_name, SYS_MOUNTD_FULLPATH, tempstr);
			exit(ADM_FAILURE);
		}
	}
#ifdef DEBUG
fflush(stdout);
printf("finished with mountd\n");
fflush(stdout);
#endif

	/*
	 * Check to make sure the nfs daemons are running
	 */

#ifdef DEBUG
fflush(stdout);
printf("checking for nfsds, ");
fflush(stdout);
#endif
	/*
	 * enable daemon if it's been disabled so 
	 * we can start it either right below or at
	 * next boot time
	 */
	rename(SYS_NFSD_FULLPATH_MINUS, SYS_NFSD_FULLPATH);

	daemon_running = check_daemon(SYS_NFSD, &nfsd_pid);
#ifdef DEBUG
fflush(stdout);
printf("rc = %d, pid = %d, ", daemon_running, nfsd_pid);
fflush(stdout);
#endif
	if (daemon_running == SYS_RET_NODAEMON) {
#ifdef DEBUG
fflush(stdout);
printf("will start nfsds, ");
fflush(stdout);
#endif
		/*
		 * no nfs daemons currently running
		 *
		 * start it now for immediate use
		 */
		if ((err = start_daemon(SYS_NFSD_FULLPATH, SYS_NFSD_ARG))
		    != 0) {
			tempstr = strerror(err);
			if (!tempstr) {
				sprintf(minibuffer, "%d", err);
				tempstr = minibuffer;
			}
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_DAEMON_FAILED),
			    method_name, SYS_NFSD_FULLPATH, tempstr);
			exit(ADM_FAILURE);
		}
	}
#ifdef DEBUG
fflush(stdout);
printf("finished with nfsdn\n");
fflush(stdout);
#endif

}
#endif /* KILROY */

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
	char *options = NULL, *dfstype = NULL;
	char *description = NULL, *pathname = NULL;
	char *takeeffect = NULL;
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

	/* get an optional string of options */
	if (adm_args_geti(SYS_OPTIONS_PAR, ADM_STRING, &argp) == ADM_SUCCESS)
		options = argp->valuep;

	/* get an optional description */
	if (adm_args_geti(SYS_DESCRIPTION_PAR, ADM_STRING, &argp) == ADM_SUCCESS)
		description = argp->valuep;

	/* get the pathname of the filesystem/directory to be shared */
	if (adm_args_geti(SYS_PATHNAME_PAR, ADM_STRING, &argp) == ADM_SUCCESS)
		pathname = argp->valuep;

	/* get the value for when this should take effect */
	if (adm_args_geti(SYS_TAKEEFFECT_PAR, ADM_STRING, &argp) == ADM_SUCCESS)
		takeeffect = argp->valuep;

	/*
	 * now call the subroutine to actually do the work
	 * -- return code from unsharefs() is the "method" return code, e.g.
	 * a duplicate of Adm_error.code which we can't easily access
	 * directly ourselves
	 */

	err = sharefs(dfstype, options, description,
	    pathname, takeeffect, METHOD_NAME);

	/*
	* subroutine calls adm_err_setf() and/or adm_err_cleanup()
	 * directly so all we need to do is exit appropriately
	 */

	if (err != 0)
		exit(ADM_FAILURE);
	else
		exit(ADM_SUCCESS);
}
