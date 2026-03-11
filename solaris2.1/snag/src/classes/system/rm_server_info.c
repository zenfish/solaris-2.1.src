#ident "@(#)rm_server_info.c 1.14 92/05/27 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 * rm_server_info
 *
 * Administrative method to cleanup server tasks for diskless client support
 */

#include <stdio.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "system_impl.h"


#define EXECUTABLE_NAME SYS_RM_SERVER_INFO_MTHD
#define METHOD_NAME method_id

/*
 * Data shared by all the routines in this module
 */
static char thishost[SYS_NMLN];	/* for error messages */
static char method_id[2*SYS_NMLN] = EXECUTABLE_NAME;	/* for error messages */

static int
useful_pathname(char *pathname)
{
	if (pathname == NULL)
		return(0);	/* must not be null */
	if (strlen(pathname) == 0)
		return(0);	/* must not be empty */
	if (strcmp(pathname, MINUS) == 0)
		return(1);	/* treat special value as okay */
	if (strcmp(pathname, LOCAL) == 0)
		return(1);	/* treat special value as okay */
	if (pathname[0] != '/')
		return(0);	/* must be absolute pathname */
	if (strchr(&(pathname[1]), '/') == NULL)
		return(0);	/* must be at least two levels deep */
	return(1);		/* passed all exception tests, okay */
}

int
main(int argc, char *argv[])
{
	Adm_data *inargs, *outargs;
	int err;
	Adm_error *errbuf;
	Adm_arg *argp;
	char *clientname;
	char *clientroot;
	char *clientswap;
	char *clientdump;
	char workbuffer[SYS_MAXLINELEN];
	int failures = 0, successes = 0;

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
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);

	/* Parse params from command line */

	/* Get the client's host name - no default */

	if (adm_args_geti(SYS_HOSTNAME_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_HOSTNAME_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep)) {
		clientname = argp->valuep;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, "\"\"", SYS_HOSTNAME_PAR);
		exit(ADM_FAILURE);
	}

	/*
	 * Get the root directory pathname
	 */

	if (adm_args_geti(SYS_ROOTPATH_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_ROOTPATH_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep)) {
		if (useful_pathname(argp->valuep)) {
			clientroot = argp->valuep;
		} else {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
			    METHOD_NAME,
			    argp->valuep, SYS_ROOTPATH_PAR);
			exit(ADM_FAILURE);
		}
	} else {
		clientroot = "";
	}

	/*
	 * Get the swap directory pathname
	 */

	if (adm_args_geti(SYS_SWAPPATH_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_SWAPPATH_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep)) {
		if (useful_pathname(argp->valuep)) {
			clientswap = argp->valuep;
		} else {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
			    METHOD_NAME,
			    argp->valuep, SYS_SWAPPATH_PAR);
			exit(ADM_FAILURE);
		}
	} else {
		clientswap = "";
	}

	/*
	 * Get the dump directory pathname
	 */

	if (adm_args_geti(SYS_DUMPPATH_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_DUMPPATH_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep)) {
		if (useful_pathname(argp->valuep)) {
			clientdump = argp->valuep;
		} else {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
			    METHOD_NAME,
			    argp->valuep, SYS_DUMPPATH_PAR);
			exit(ADM_FAILURE);
		}
	} else {
		clientdump = "";
	}

	/*
	 * at least one of root/swap/dump must be non-empty,
	 * else this method becomes a nop and that shouldn't happen
	 */
	if ((strlen(clientroot) + strlen(clientswap)
	    + strlen(clientdump)) == 0) {
		sprintf(workbuffer, "%s, %s, %s", SYS_ROOTPATH_PAR,
		    SYS_SWAPPATH_PAR, SYS_DUMPPATH_PAR);
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_OPT_PAR),
		    METHOD_NAME, workbuffer);
		exit(ADM_FAILURE);
	}

	/* done with parameter parsing */

	/* begin execution phase */

	if (clientroot && *clientroot
	    && (strcmp(clientroot, MINUS) != 0) 
	    && (strcmp(clientroot, LOCAL) != 0)) {
		/*
		 * Unshare the root filesystem for
		 * the client that no longer exists.  
		 *
		 * (Let DFSTYPE default to "nfs")
		 *
		 * provide client hostname so unsharefs could 
		 * double-check that it's not removing an entry that
		 * would affect any other host
		 */
		err = unsharefs(NULL, clientroot, clientname, 
		    NULL, METHOD_NAME);

		if (err != 0)
			++failures;
		else
			++successes;
	}

	if (clientswap && *clientswap
	    && (strcmp(clientswap, MINUS) != 0) 
	    && (strcmp(clientswap, LOCAL) != 0)) {
		/*
		 * Unshare the swap space for
		 * the client that no longer exists.  
		 *
		 * (Let DFSTYPE default to "nfs")
		 *
		 * provide client hostname so unsharefs could 
		 * double-check that it's not removing an entry that
		 * would affect any other host
		 */
		err = unsharefs(NULL, clientswap, clientname, 
		    NULL, METHOD_NAME);

		if (err != 0)
			++failures;
		else
			++successes;
	}

	if (clientdump && *clientdump
	    && (strcmp(clientdump, MINUS) != 0) 
	    && (strcmp(clientdump, LOCAL) != 0)) {
		/*
		 * Unshare the dump space for
		 * the client that no longer exists.  
		 *
		 * (Let DFSTYPE default to "nfs" and we don't want any description)
		 *
		 * provide client hostname so unsharefs could 
		 * double-check that it's not removing an entry that
		 * would affect any other host
		 */
		err = unsharefs(NULL, clientdump, clientname, 
		    NULL, METHOD_NAME);

		if (err != 0)
			++failures;
		else
			++successes;
	}

	/*
	 * we finished successfully
	 *
	 * figure out whether we're "clean" or "dirty"
	 * either way we exit(ADM_SUCCESS) since we got all the way here
	 *
	 * if a submethod returned "dirty" or a subroutine set "dirty",
	 * then we will also return "dirty"
	 *
	 * regardless of exactly how "dirty" got set,
	 * err->message will have also been set to a "warning" message,
	 * so we don't need to explicitly set err->message to anything here
	 */
	if ((failures > 0) && (successes > 0))
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
	exit(ADM_SUCCESS);

}
