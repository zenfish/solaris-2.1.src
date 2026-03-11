#ident "@(#)rm_client_env.c 1.19 92/05/27 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 * rm_client_env
 *
 * Administrative method to remove the client's booting
 * environment from the server system.
 */

#include <stdio.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include <unistd.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include <errno.h>
#include <regexpr.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "system_impl.h"
#include "cl_database_parms.h"
#include "cl_database_errs.h"


#define EXECUTABLE_NAME SYS_RM_CLIENT_ENV_MTHD
#define METHOD_NAME method_id

/*
 * Data shared by all the routines in this module
 */
static char thishost[SYS_NMLN];	/* for error messages */
static char method_id[2*SYS_NMLN] = EXECUTABLE_NAME;	/* for error messages */

/*
 * Local utility routines and macros
 */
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

/* Note this modifies 'fromname' in place */
#define get_parent_dir(tobuffer,fromname)              \
	strcpy(tobuffer, fromname);                    \
	lastslashptr = strrchr(tobuffer, '/');         \
	if (lastslashptr && (lastslashptr > tobuffer)) \
		*lastslashptr = '\0';

int
main(int argc, char *argv[])
{
	Adm_data *inargs, *outargs;
	int err;
	Adm_error *errbuf;
	Adm_arg *argp;
	char *clientname;
	char *clientroot;
	char *clientflag;
	char *ipaddr;
	char *clientswap;
	char *clientdump;
	char tmpstr[SYS_MAXLINELEN];
	long addr;
	char *lastslashptr;
	char *matchstring = NULL;
	int successes = 0, failures = 0;
	FILE *cmd_results;
	char msgbuffer[SYS_MAXLINELEN];
	char flushbuffer[SYS_MINSTR];
	int serrno;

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

	/* Get the client's ip address - no default */

	if (adm_args_geti(SYS_IPADDR_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_IPADDR_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep)) {
		ipaddr = argp->valuep;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, "\"\"", SYS_IPADDR_PAR);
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

	/* done with parameter parsing */


	/* begin execution phase */

	if (clientroot && *clientroot
	    && (strcmp(clientroot, MINUS) != 0) 
	    && (strcmp(clientroot, LOCAL) != 0)) {
		/*
		 * remove the client's root file system
		 * if it doesn't appear to be part of an install hierarchy
		 *
		 * if both it and its parent are both readable and writable,
		 * it's unlikely it's an install hierarchy since many install
		 * hierarchies are CDs
		 *
		 * we also check the name in case the files have been copied
		 * from CD to magnetic media and inadvertently made writable
		 */
		get_parent_dir(tmpstr, clientroot);
		matchstring = compile("../export/exec/kvm/..", NULL, NULL);
		if (access(clientroot, F_OK) != 0) {
			sprintf(tmpstr, "rm %s", clientroot);
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_SYSCMD_FAILED),
			    METHOD_NAME, tmpstr, strerror(ENOENT));
			++failures;
		} else if ((access(clientroot, (R_OK | W_OK)) == 0)
		    && (access(tmpstr, (R_OK | W_OK)) == 0)
		    && (step(clientroot, matchstring) == 0)) {
			sprintf(tmpstr, "rm -rf %s", clientroot);
			if ((cmd_results = popen(tmpstr, "r")) == NULL) { 
				adm_err_setf(ADM_NOCATS,
				    SYS_CODE_AND_MSG(SYS_ERR_SYSCMD_FAILED),
				    METHOD_NAME, tmpstr, "");
				++failures;
			}
			if (fgets(msgbuffer, sizeof(msgbuffer), cmd_results)) {
				/* 
				 * a message was output by the rm command,
				 * which means it detected some error
				 *
				 * let the system command complete
				 */
				while (fgets(flushbuffer, sizeof(flushbuffer),
				    cmd_results));
				/*
				 * pass the message back to our invoker
				 */
				adm_err_setf(ADM_NOCATS,
				    SYS_CODE_AND_MSG(SYS_ERR_SYSCMD_FAILED),
				    METHOD_NAME, tmpstr, msgbuffer);
				++failures;
			} else {
				++successes;
			}
		}
		if (matchstring)
			free(matchstring);
	}

	if (clientswap && *clientswap
	    && (strcmp(clientswap, MINUS) != 0) 
	    && (strcmp(clientswap, LOCAL) != 0)) {
		/*
		 * remove the client's swap file and parent directory
		 *
		 * checks that this isn't part of an install hierarchy
		 * have been omitted since it seems that the install
		 * hierarchy will never contain a swap system anyway
		 */
		if (unlink(clientswap) != 0) {
			serrno = errno;
			sprintf(tmpstr, "unlink(\"%s\")", clientswap);
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_SYSCMD_FAILED),
			    METHOD_NAME, tmpstr, strerror(serrno));
			++failures;
		} else {
			++successes;
		}
	}

	if (clientdump && *clientdump
	    && (strcmp(clientdump, MINUS) != 0) 
	    && (strcmp(clientdump, LOCAL) != 0)) {
		/*
		 * remove the client's dump file and parent directory
		 *
		 * no need to check if this is part of an install hierarchy
		 * since we know for sure that an install hierarchy never
		 * includes a dump file system
		 */
		if (unlink(clientdump) != 0) {
			serrno = errno;
			sprintf(tmpstr, "unlink(\"%s\")", clientdump);
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_SYSCMD_FAILED),
			    METHOD_NAME, tmpstr, strerror(serrno));
			++failures;
		} else {
			++successes;
		}
	}

	/*
	 * Now, play with the /tftpboot directory:
	 * We need to remove if they exist (i) the link which is named according
	 * to the hex representation of the client's IP address,
	 * (ii) the link that also includes the architecture name,
	 * and (iii) the config file [which almost certainly doesn't exist].
	 *
	 * We don't care that some or even all of these do not exist.  
	 *
	 * We don't know the architecture for sure, and the IP
	 * address is supposed to be unique, so we just attempt
	 * to remove all possible architectures.  Since there's no
	 * way to get a list of known architectures, we've hard-coded
	 * one right here.  
	 */
	addr = inet_addr(ipaddr);
	sprintf(tmpstr, "rm %s/%08lX*", SYS_TFTPBOOT_FULLPATH, addr);
	system(tmpstr);
	++successes;

	/*
	 * we finished successfully
	 *
	 * figure out whether we're "clean" or "dirty"
	 * either way we exit(ADM_SUCCESS) since we got all the way here
	 *
	 * no matter how we return "dirty", err->message will have been set
	 */
	if ((failures > 0) && (successes > 0))
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
	exit(ADM_SUCCESS);
}
