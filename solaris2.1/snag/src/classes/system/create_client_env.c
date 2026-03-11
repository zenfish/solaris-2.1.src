#ident "@(#)create_client_env.c 1.45 92/08/31 SMI"


/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 * create_client_env
 *
 * Administrative method to set up the new client's booting
 * environment on the server system.
 */

#include <stdio.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/statvfs.h>
#include <sys/stat.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include <dirent.h>
#include <sys/dirent.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "system_impl.h"
#include "cl_database_parms.h"
#include "cl_database_errs.h"
#include "cl_install_parms.h"


#define EXECUTABLE_NAME SYS_CREATE_CLIENT_ENV_MTHD
#define METHOD_NAME method_id

/* all disk space numbers in this module are kept in units of "KBytes" */
typedef long diskspace_t;

/*
 * Data shared by all the routines in this module
 */
static char thishost[SYS_NMLN];	/* for error messages */
static char method_id[2*SYS_NMLN] = EXECUTABLE_NAME;	/* for error messages */


static int
fsinfo(const char *proposed_pathname, statvfs_t *const info)
{
	char pathname[SYS_NMLN];
	char *rightmost_slash;
	statvfs_t nullit = { 0 };
	int rc;

	timestamp("entering fsinfo(", proposed_pathname, TS_NOELAPSED);
	*info = nullit;

	if ((! proposed_pathname) || (strlen(proposed_pathname) == 0))
		return -1;

	strcpy(pathname, proposed_pathname);
	while ((rc = statvfs(pathname, info)) < 0) {
		if ((! (rightmost_slash = strrchr(pathname, '/'))) ||
		    (rightmost_slash < pathname))
			return rc;
		if (rightmost_slash != pathname)
			*(rightmost_slash) = '\0';
		else
			*(rightmost_slash + 1) = '\0';
	}

	timestamp("returning fs found from fsinfo()", pathname, TS_NOELAPSED);
	return rc;
}

static int
nonempty_root_exists(const char *rootpath)
{
	DIR *dirptr;
	dirent_t *direntptr;
	int space_used = 0;
	struct stat file;
	char full_filename[SYS_MAXLINELEN];

	timestamp("entering nonempty_root_exists(", rootpath, TS_NOELAPSED);
	if ((dirptr = opendir(rootpath)) == NULL) {
		timestamp("returning no existing root at all", "", TS_NOELAPSED);
		return FALSE;
	} else {
		/*
		 * SOMETHING exists, return TRUE
		 */
		return TRUE;
	}
}

static int
copyfile(char *topathname, char *frompathname)
{
	char command[SYS_MAXLINELEN];
	int rc;

	if ((topathname == NULL) || (*topathname == '\0')
	    || (frompathname == NULL) || (*frompathname == '\0')) 
		return(-1);
	sprintf(command, "cp %s %s", frompathname, topathname);
	rc = system(command);
	return(rc);
}

void
create_root_cleanup(char *clientroot,
		char *clientswap,
		char *clientdump)
{
	char tmpstr[SYS_MAXLINELEN];

	sprintf(tmpstr, "rm -rf %s", clientroot);
	system(tmpstr);

	if (clientswap != (char *) NULL) {
		unlink(clientswap);
	}

	if (clientdump != (char *) NULL) {
		unlink(clientdump);
	}
}

int
main(int argc, char *argv[])
{
	Adm_data *inargs, *outargs;
	int err, loop_count;
	Adm_error *errbuf;
	Adm_arg *argp;
	char *instruction_set;
	char *implementation_arch;
	char *os_name;
	char *os_version;
	char *clienttype;
	int clienttype_inx;
	char *clientname;
	char *servername = "";
	char *bootname = "";
	char *clientroot;
	char *ipaddr;
	char *clientswap, *clientswapdir;
	char *clientdump, *clientdumpdir;
	char *execsrc;
	char *kvmsrc;
	char *sharesrc;		/* for Multi-os project */
	char *swapsize;
	char *dumpsize;
	/* all diskspace values are in units of "KBytes" */
	diskspace_t diskspace_needed_for_root;
	diskspace_t diskspace_needed_for_swap;
	diskspace_t diskspace_needed_for_dump;
	diskspace_t diskspace_avail_1 = 0;
	diskspace_t diskspace_avail_2 = 0;
	diskspace_t diskspace_avail_3 = 0;
	diskspace_t *diskspace_avail_for_root_p = &diskspace_avail_1;
	diskspace_t *diskspace_avail_for_swap_p = &diskspace_avail_2;
	diskspace_t *diskspace_avail_for_dump_p = &diskspace_avail_3;
	statvfs_t fs_root;
	statvfs_t fs_swap;
	statvfs_t fs_dump;
	struct stat existing_swap;
	struct stat existing_dump;
	char tmpstr[SYS_MAXLINELEN];
	char *tmpstr2;
	char *metricp;
	int dodump;
	long addr;
	char *tempstringpointer;
	FILE *cmd_results;
	char msgbuffer[SYS_MAXLINELEN];
	char flushbuffer[SYS_MINSTR];

	timestamp("initial entry into method", METHOD_NAME, TS_NOELAPSED);
	adm_init();	/* give framework a hook */
	/* get name of host we're running on for error messages */
	if (sysinfo(SI_HOSTNAME, thishost, sizeof(thishost)) <= 0) {
		strcpy(thishost, "");
	} else {
		strcpy(method_id, thishost);
		strcat(method_id, ".");
		strcat(method_id, EXECUTABLE_NAME);
	}
	/* all exits during parameter parsing and setup are clean */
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
	 * Get the flag saying what kind of client this is
	 * The default for this parameter is true diskless client
	 */

	if (adm_args_geti(SYS_CLIENTTYPE_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_CLIENTTYPE_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep))
		clienttype = argp->valuep;
	else
		clienttype = SYS_VAL_CLIENTTYPE_DISKLESS;
	if ((strcmp(clienttype, SYS_VAL_CLIENTTYPE_DISKLESS)) == 0) {
		clienttype_inx = SYS_INX_CLIENTTYPE_DISKLESS;
	} else if ((strcmp(clienttype, SYS_VAL_CLIENTTYPE_DATALESS)) == 0) {
		clienttype_inx = SYS_INX_CLIENTTYPE_DATALESS;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, clienttype, SYS_CLIENTTYPE_PAR);
		exit(ADM_FAILURE);
	}

	/*
	 * set internal flags based on the above values,
	 * then get the rest of the parameters
	 */

	/* Get the server's hostname - no default */

	if (adm_args_geti(SYS_RUN_HOSTNAME_PAR, ADM_STRING, &argp) !=
	    ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_RUN_HOSTNAME_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep)) {
		servername = argp->valuep;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, "\"\"", SYS_RUN_HOSTNAME_PAR);
		exit(ADM_FAILURE);
	}

	/* Get the client's architecture - no default */

	if ((err = get_arch_strings(&instruction_set, &implementation_arch,
				&os_name, &os_version)) != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, arch_xlate(err));
		exit(ADM_FAILURE);
	}

	/*
	 * Get values for client root/swap/dump
	 * normally expect these to be "" for dataless and
	 * have *real* values for diskless
	 */

	if (adm_args_geti(SYS_ROOTPATH_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_ROOTPATH_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep))
		clientroot = argp->valuep;
	else
		clientroot = "";

	if (adm_args_geti(SYS_SWAPPATH_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_SWAPPATH_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep))
		clientswap = argp->valuep;
	else
		clientswap = "";

	/*
	 * Get the size of the client's swap file
	 * default is 24 megabytes for 5.0 client, 16 megabytes for 4.x client
	 */

	if (adm_args_geti(SYS_SWAPSIZE_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_SWAPSIZE_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep)) {
		swapsize = argp->valuep;
	} else {
		swapsize = SYS_VAL_SWAPSIZE_DEF;
		/* parrot changed value back to caller */
		adm_args_set(SYS_SWAPSIZE_PAR, ADM_STRING, 
		    strlen(swapsize), swapsize);
	}

	/*
	 * Get the client's pathname for the dump file
	 * default is to do nothing and let swap be used
	 *
	 * If a dump file is specified, get the size of
	 * this file, too.
	 */

	if (adm_args_geti(SYS_DUMPPATH_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_DUMPPATH_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep)) {
		dodump = SYS_INX_DUMP_USE_DUMP;
		clientdump = argp->valuep;
		if (adm_args_geti(SYS_DUMPSIZE_PAR,
			ADM_STRING, &argp) != ADM_SUCCESS) {
				adm_err_setf(ADM_NOCATS,
				    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
				    METHOD_NAME, SYS_DUMPSIZE_PAR);
				exit(ADM_FAILURE);
		}
		if (argp->valuep && *(argp->valuep)) {
			dumpsize = argp->valuep;
		} else {
			dumpsize = SYS_VAL_DUMPSIZE_DEF;
			/* parrot changed value back to caller */
			adm_args_set(SYS_DUMPSIZE_PAR, ADM_STRING, 
			    strlen(dumpsize), dumpsize);
		}
	} else {
		dodump = SYS_INX_DUMP_USE_SWAP;
		clientdump = "";
		dumpsize = "";
	}

	timestamp("done handling input parameters", "", TS_NOELAPSED);


	/*
	 * look up some additional information on our own,
	 * and munge the input parameters a little
	 *
	 * all exits are still clean
	 */

	/*
	 * Get the real exec and exec/kvm directory pathnames:
	 * 	call get_usr_pathnames method
	 */

	inargs = adm_args_newh();
	adm_args_puta(inargs, INST_INST_SET_ARCH_PAR, ADM_STRING,
			strlen(instruction_set), instruction_set);
	adm_args_puta(inargs, INST_IMP_ARCH_PAR, ADM_STRING,
			strlen(implementation_arch), implementation_arch);
	adm_args_puta(inargs, INST_OS_PROD_PAR, ADM_STRING,
			strlen(os_name), os_name);
	adm_args_puta(inargs, INST_OS_VERSION_PAR, ADM_STRING,
			strlen(os_version), os_version);
	/* since we're run-service we let DIRPATH default below us */

	err = adm_perf_method(INST_GET_USR_PATHNAMES_MTHD, inargs, &outargs,
			&errbuf,
			ADM_CLASS, INST_CLASS,
			ADM_HOST, ADM_LOCALHOST,
			ADM_ENDOPTS);

	if (err != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_ERR_IN_MTHD_ON_HOST,
		    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
		    METHOD_NAME,
				INST_GET_USR_PATHNAMES_MTHD, thishost,
		    errbuf->message ? errbuf->message : "");
		exit(ADM_FAILURE);
	}

	if ((adm_args_htype(outargs) & ADM_FORMATTED) == 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_ARCH_NOT_SERVED),
		    METHOD_NAME, servername,
		    instruction_set, implementation_arch, os_name, os_version);
		exit(ADM_FAILURE);
	}

	adm_args_reset(outargs);	/* reset output handle */

	adm_args_geta(outargs, INST_USR_PATH_PAR, ADM_STRING, &argp);
	execsrc = strdup(argp->valuep);
	adm_args_geta(outargs, INST_KVM_PATH_PAR, ADM_STRING, &argp);
	kvmsrc = strdup(argp->valuep);

	err = adm_args_geta(outargs, INST_SHARE_PATH_PAR, ADM_STRING, &argp);
	if (err == ADM_SUCCESS) {
		sharesrc = strdup(argp->valuep);
	} else {
		sharesrc = "";
	}

	adm_args_freeh(inargs);		/* free input args */
	adm_args_freeh(outargs);	/* free output args */
	adm_err_freeh(errbuf);

	/*
	 * do all default value processing on all paths
	 */
	if (clienttype_inx == SYS_INX_CLIENTTYPE_DISKLESS) {
		default_run_paths(METHOD_NAME, clientname,
		    instruction_set, implementation_arch, os_name, os_version,
		    &bootname, &clientroot, &clientswap, &clientdump);
	} else {	/* client type is dataless */
		;
	}

	if (strcmp(clientdump, "") == 0) {
		/* default handling subroutine noted that dump was same as swap */
		dodump = SYS_INX_DUMP_USE_SWAP;
		dumpsize = "";
	}

	/*
	 * If this method were called for dataless clients, then
	 * we only need to do a couple of things...do those first
	 * then exit for dataless clients to avoid all the other
	 * munging of data necessary for diskless clients.
	 */

	/* we need an exec for this client */

	/*
	 * Pass back out the *real* locations so they
	 * can be used by subsequent methods.
	 */
	adm_args_set(SYS_EXECPATH_PAR, ADM_STRING,
	    strlen(execsrc), execsrc);

	adm_args_set(SYS_KVMPATH_PAR, ADM_STRING,
	    strlen(kvmsrc), kvmsrc);

	adm_args_set(SYS_SHAREPATH_PAR, ADM_STRING,
	    strlen(sharesrc), sharesrc);

	timestamp("finished setting up links for exec kvm and share", "", TS_NOELAPSED);

	/*
	 * We *may* need a usr/kvm and/or usr/share mount
	 * point in the server's exec directory tree.
	 * If the software was just loaded on the server, these
	 * directories will not exist, so we need to be sure
	 * they get created...Once created, ignore the errors
	 */

	/*
	 * create kvm pathname
	 * create a mount point for kvm in the exec the server shares
	 */
	sprintf(tmpstr, "%s/kvm", execsrc);
	err = mkdir_path(tmpstr);
	if ((err != 0) && (err != SYS_RET_DIRECTORY_EXISTS)) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_PATHCREATE_FAILED),
		    METHOD_NAME,
			tmpstr);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	/*
	 * create share pathname
	 * create a mount point for share in the exec the server shares
	 */
	sprintf(tmpstr, "%s/share", execsrc);
	err = mkdir_path(tmpstr);
	if ((err != 0) && (err != SYS_RET_DIRECTORY_EXISTS)) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_PATHCREATE_FAILED),
		    METHOD_NAME,
			tmpstr);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		exit(ADM_FAILURE);
	}

	/*
	 * For dataless clients, we are done, so exit:
	 */
	if (clienttype_inx == SYS_INX_CLIENTTYPE_DATALESS) {
		exit(ADM_SUCCESS);
	}

	/*
	 * From here to the end of this method, we are only
	 * working on DISKLESS clients. There is no need
	 * to check a bunch of flags.
	 */

	/*
	 * Because we just finished changing some things, any
	 * failure after this will be dirty
	 */
	adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);


	/*
	 * create working variable, client swap directory
	 * (as opposed to filename) by removing last component
	 */
	clientswapdir = strdup(clientswap);
	tempstringpointer = strrchr(clientswapdir, '/');
	if (tempstringpointer && (tempstringpointer > clientswapdir))
		*tempstringpointer = '\0';

	/*
	 * create working variable, client dump directory
	 * (as opposed to filename) by removing last component
	 */
	clientdumpdir = strdup(clientdump);
	tempstringpointer = strrchr(clientdumpdir, '/');
	if (tempstringpointer && (tempstringpointer > clientdumpdir))
		*tempstringpointer = '\0';

	/*
	 * e.g. we're going to need a root for this client
	 * for performance reasons we make this operation conditional
	 * on client type, doing it only if we'll need it
	 */

	/*
	 * Call a method supplied from the software object
	 * that will return the size of the root package
	 * so that we can reserve disk space for it from the
	 * disk object
	 */

	inargs = adm_args_newh();
	adm_args_puta(inargs, INST_INST_SET_ARCH_PAR, ADM_STRING,
			strlen(instruction_set), instruction_set);
	adm_args_puta(inargs, INST_IMP_ARCH_PAR, ADM_STRING,
			strlen(implementation_arch), implementation_arch);
	adm_args_puta(inargs, INST_OS_PROD_PAR, ADM_STRING,
			strlen(os_name), os_name);
	adm_args_puta(inargs, INST_OS_VERSION_PAR, ADM_STRING,
			strlen(os_version), os_version);

	err = adm_perf_method(INST_GET_ROOT_PKG_SIZE_MTHD, inargs,
			&outargs, &errbuf,
			ADM_CLASS, INST_CLASS,
			ADM_HOST, ADM_LOCALHOST,
			ADM_ENDOPTS);

	if (err != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_ERR_IN_MTHD_ON_HOST,
		    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
		    METHOD_NAME,
				INST_GET_ROOT_PKG_SIZE_MTHD, thishost,
		    errbuf->message ? errbuf->message : "");
		exit(ADM_FAILURE);
	}

	if((adm_args_htype(outargs) & ADM_FORMATTED) == 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_ARCH_NOT_SERVED),
		    METHOD_NAME, servername,
		    instruction_set, implementation_arch, os_name, os_version);
		exit(ADM_FAILURE);
	}

	/*
	 * the value returned from this method is specified in
	 * kilobytes... which is our standard unit inside this method
	 * - so we're all set without doing any conversion
	 * nevertheless we'll try to account for leading 0x,
	 * or trailing 'm' unit suffix
	 * We don't currently support trailing 'b' unit suffix because
	 * we're not sure how big a "block" is and so don't know how
	 * to convert it to kilobytes.  
	 * Unlike 'mkfile', the default metric on this value is
	 * kilobytes.  (The default metric on 'mkfile' and the one
	 * we try to use elsewhere is bytes.)
	 */
	adm_args_geta(outargs, INST_ROOT_SIZE_PAR, ADM_STRING, &argp);
	timestamp("back fm get root pkg size sub-method:", argp->valuep, TS_NOELAPSED);
	diskspace_needed_for_root = strtol(argp->valuep, &metricp, 0);
	if (metricp[0] == 'm' || metricp[0] == 'M')
		diskspace_needed_for_root *= (MEGABYTE/KILOBYTE);
	else if (metricp[0] == '\0' ||
	    metricp[0] == 'k' || metricp[0] == 'K')
		;
	else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_INTERNAL),
		    METHOD_NAME);
		exit(ADM_FAILURE);
	}
	timestamp("root after strtol(", "", TS_NOELAPSED);

	/*
	 * next, we want to add in a little extra space for
	 * /var and /tmp for the client's root.
	 * see cl_diskless.h for value for this macro.
	 */
	diskspace_needed_for_root += (SYS_EXTRA_ROOT_SPACE/2);

	adm_args_freeh(inargs);
	adm_args_freeh(outargs);
	adm_err_freeh(errbuf);

	diskspace_needed_for_swap = strtol(swapsize, &metricp, 0);
	if (metricp[0] == '\0')
		diskspace_needed_for_swap /= KILOBYTE;
	else if (metricp[0] == 'm' || metricp[0] == 'M')
		diskspace_needed_for_swap *= (MEGABYTE/KILOBYTE);
	else if (metricp[0] == 'k' || metricp[0] == 'K')
		;
	else {
	adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME,
		    swapsize, SYS_SWAPSIZE_PAR);
		exit(ADM_FAILURE);
	}
	if (((metricp == swapsize) && (metricp[0] != '\0'))
	    || (diskspace_needed_for_swap < 0)
	    || (diskspace_needed_for_swap > 1000000)) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME,
		    swapsize, SYS_SWAPSIZE_PAR);
		exit(ADM_FAILURE);
	}
	timestamp("swap after strtol(", "", TS_NOELAPSED);
	
	if (dodump == SYS_INX_DUMP_USE_DUMP) {
		diskspace_needed_for_dump = strtol(dumpsize, &metricp, 0);
		if (metricp[0] == '\0')
			diskspace_needed_for_dump /= KILOBYTE;
		else if (metricp[0] == 'm' || metricp[0] == 'M')
			diskspace_needed_for_dump *= (MEGABYTE/KILOBYTE);
		else if (metricp[0] == 'k' || metricp[0] == 'K')
			;
		else {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
			    METHOD_NAME,
			    dumpsize, SYS_DUMPSIZE_PAR);
			exit(ADM_FAILURE);
		}
		timestamp("dump after strtol(", "", TS_NOELAPSED);
	} else {
		diskspace_needed_for_dump = 0;
	}

	timestamp("setup phases completed", "", TS_NOELAPSED);

	/* now check some things */

	/* check only do not modify, so everything is clean */
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);

	if (nonempty_root_exists(clientroot)) {
		/*
		 * If a root file system exists in the specified client root
		 * directory, this is an error, as we are only doing an straight
		 * line add. Flag this error now.
		 */
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_CLIENT_ALREADY_EXISTS),
		    METHOD_NAME,
		    thishost, clientname, clientroot);
		exit(ADM_FAILURE);
	}

	if (stat(clientswap, &existing_swap) == 0) {
		/*
		 * swap file already exists, flag as error
		 */
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_CLIENT_ALREADY_EXISTS),
		    METHOD_NAME,
		    thishost, clientname, clientswap);
		exit(ADM_FAILURE);
	}

	if ((dodump == SYS_INX_DUMP_USE_DUMP) &&
		(stat(clientdump, &existing_dump) == 0)) {
		/*
		 * dump file already exists, flag as error
		 */
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_CLIENT_ALREADY_EXISTS),
		    METHOD_NAME,
		    thishost, clientname, clientdump);
		exit(ADM_FAILURE);
	}

	if (diskspace_needed_for_root) {
		fsinfo(clientroot, &fs_root);
		*diskspace_avail_for_root_p +=
		    ((fs_root.f_frsize * fs_root.f_bavail) / KILOBYTE);
		timestamp("root space available", "", TS_NOELAPSED);
	}

	if (diskspace_needed_for_swap) {
		fsinfo(clientswap, &fs_swap);
		if ((fs_swap.f_fsid != 0) && (fs_swap.f_fsid == fs_root.f_fsid)) {
			diskspace_avail_for_swap_p = diskspace_avail_for_root_p;
		} else {
			*diskspace_avail_for_swap_p +=
			    ((fs_swap.f_frsize * fs_swap.f_bfree) / KILOBYTE);
		}
		timestamp("swap space available", "", TS_NOELAPSED);
	}

	if (diskspace_needed_for_dump) {
		fsinfo(clientdump, &fs_dump);
		if ((fs_dump.f_fsid != 0) && (fs_dump.f_fsid == fs_root.f_fsid)) {
			diskspace_avail_for_dump_p = diskspace_avail_for_root_p;
		} 
		else if ((fs_dump.f_fsid != 0) && (fs_dump.f_fsid == fs_swap.f_fsid)) {
			diskspace_avail_for_dump_p = diskspace_avail_for_swap_p;
		}
		else { 
			*diskspace_avail_for_dump_p +=
			    ((fs_dump.f_frsize * fs_dump.f_bavail) / KILOBYTE);
		}
		timestamp("dump space available", "", TS_NOELAPSED);
	}

	timestamp("done w/ file system suitability checks", "", TS_NOELAPSED);
	/*
	 * this test destroys the values in 'diskspace_avail_for...'
	 * so be sure to do it last after all other references
	 * to those variables are complete
	 */
	if (((*diskspace_avail_for_root_p -= diskspace_needed_for_root) < 0) ||
	    ((*diskspace_avail_for_swap_p -= diskspace_needed_for_swap) < 0) ||
	    ((*diskspace_avail_for_dump_p -= diskspace_needed_for_dump) < 0)) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_NOT_ENOUGH_SPACE),
		    METHOD_NAME,
		    thishost, clientname);
		exit(ADM_FAILURE);
	}

	timestamp("done with all the checks", "", TS_NOELAPSED);

	/*
	 * create the top of the client's root file system
	 */
	if (((err = mkdir_path(clientroot)) != 0)
	    && (err != SYS_RET_DIRECTORY_EXISTS)) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_PATHCREATE_FAILED),
		    METHOD_NAME, clientroot);
		exit(ADM_FAILURE);
	}

	/*
	 * Call a method supplied from the software object
	 * that will put generic files into this new client's root
	 */

	inargs = adm_args_newh();
	adm_args_puta(inargs, INST_INST_SET_ARCH_PAR, ADM_STRING,
			strlen(instruction_set), instruction_set);
	adm_args_puta(inargs, INST_IMP_ARCH_PAR, ADM_STRING,
			strlen(implementation_arch), implementation_arch);
	adm_args_puta(inargs, INST_OS_PROD_PAR, ADM_STRING,
			strlen(os_name), os_name);
	adm_args_puta(inargs, INST_OS_VERSION_PAR, ADM_STRING,
			strlen(os_version), os_version);
	adm_args_puta(inargs, INST_CLIENT_ROOT_PATH_PAR, ADM_STRING,
			strlen(clientroot), clientroot);

	err = adm_perf_method(INST_CREATE_ROOT_MTHD, inargs,
			&outargs, &errbuf,
			ADM_CLASS, INST_CLASS,
			ADM_HOST, ADM_LOCALHOST,
			ADM_ENDOPTS);

	if (err != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_ERR_IN_MTHD_ON_HOST,
		    SYSTEM_MSGS(SYS_ERR_IN_MTHD_ON_HOST),
		    METHOD_NAME,
				INST_CREATE_ROOT_MTHD, thishost, 
		    errbuf->message ? errbuf->message : "");
		if (errbuf->cleanup != ADM_FAILCLEAN)
			adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		create_root_cleanup(clientroot, (char *) NULL, (char *) NULL);
		exit(ADM_FAILURE);
	}

	adm_args_freeh(inargs);
	adm_args_freeh(outargs);
	adm_err_freeh(errbuf);

	/*
	 * Make the client's root parent directory unreadable
	 * by anyone other than the owner. This is done to prevent
	 * a security hole of being able to execute setuid programs
	 * on the server from the client's root partition.
	 */
	sprintf(tmpstr, "%s/..", clientroot);
	chmod(tmpstr, 0700);
	timestamp("finished setting up root tree", clientroot, TS_NOELAPSED);

	/*
	 * Before we check for the network boot program, we must
	 * verify the tftpboot directory first:
	 * 1) It must exist.
	 * 2) For backward compatibility, it must contain a link to itself.
	 */

	if ((err = mkdir_path(SYS_TFTPBOOT_FULLPATH)) != 0) {
		if (err != SYS_RET_DIRECTORY_EXISTS) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_PATHCREATE_FAILED),
			    METHOD_NAME, SYS_TFTPBOOT_FULLPATH);
			create_root_cleanup(clientroot, (char *) NULL, (char *) NULL);
			exit(ADM_FAILURE);
		}
	}

	sprintf(tmpstr, "%s/%s", SYS_TFTPBOOT_FULLPATH, SYS_TFTPBOOT);
	if ((err = mklink(DOT, tmpstr)) != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_PATHCREATE_FAILED),
		    METHOD_NAME, tmpstr);
		create_root_cleanup(clientroot, (char *) NULL, (char *) NULL);
		exit(ADM_FAILURE);
	}


	/*
	 * since we just copied in a new root tree,
	 * check to see if a) we need a network bootstrap
	 * program, and b) if so if there's one inside
	 * this new root
	 *
	 * this check was originally in check_server_status -
	 * it was moved here because nobody could figure out
	 * how to guarantee that the boot program was always
	 * available inside /tftpboot before create_root
	 * was executed
	 */

	/* generate full name of expected final location of bootprog */
	sprintf(tmpstr, "%s/%s", SYS_TFTPBOOT_FULLPATH, bootname);
	if (access(tmpstr, F_OK) != 0) {
		char source1[SYS_MAXLINELEN];
		char source2[SYS_MAXLINELEN];
		sprintf(source1, "%s/lib/fs/nfs/%s", execsrc, "inetboot");
		sprintf(source2, "%s/%s", clientroot, "inetboot");
		if (access(source1, F_OK) == 0) 
			copyfile(tmpstr, source1);
		else if (access(source2, F_OK) == 0 )
			copyfile(tmpstr, source2);
	}

	/* check to be sure that bootprog is available, stop if not */
	sprintf(tmpstr, "%s/%s", SYS_TFTPBOOT_FULLPATH, bootname);
	if (access(tmpstr, F_OK) != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_ARCH_NOT_BOOTABLE),
		    METHOD_NAME,
		    thishost,
		    instruction_set, implementation_arch, 
		    os_name, os_version);
		create_root_cleanup(clientroot, (char *) NULL, (char *) NULL);
		exit(ADM_FAILURE);
	}


	/*
	 * create the client's swap file parent directory
	 */
	if (((err = mkdir_path(clientswapdir)) != 0)
	    && (err != SYS_RET_DIRECTORY_EXISTS)) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_PATHCREATE_FAILED),
		    METHOD_NAME, clientswapdir);
		create_root_cleanup(clientroot, (char *) NULL, (char *) NULL);
		exit(ADM_FAILURE);
	}

	/*
	 * create the swap file
	 */
	if (diskspace_needed_for_swap > 0) {
		/* actual command string, used in error messages */
		sprintf(tmpstr, "mkfile %ldk %s",
		    diskspace_needed_for_swap, clientswap);
		tempstringpointer = strdup(tmpstr);
		/* add redirects so we get back all error messages */
		sprintf(tmpstr, "(%s) 2>&1", tempstringpointer);
		if ((cmd_results = popen(tmpstr, "r")) == NULL) { 
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_SYSCMD_FAILED),
			    METHOD_NAME, tempstringpointer, "");
			create_root_cleanup(clientroot, clientswap, (char *) NULL);
			exit(ADM_FAILURE);
		}
		loop_count = 0;	/* protect ourselves against looping */
		while (fgets(msgbuffer, sizeof(msgbuffer),
		    cmd_results) != NULL) {
			if ((++loop_count > 10) || 
			    (strstr(msgbuffer, "warning:") == NULL)) {
				/* 
				 * either a non-warning message was output by 
				 * the mkfile command  (which means it 
				 * detected some error), or we're stuck in 
				 * this loop for some reason
				 *
				 * save the first line of the error message 
				 * and return it to our caller along with 
				 * our error return
				 *
				 * let the system command complete
				 */
				while (fgets(flushbuffer,
				    sizeof(flushbuffer), cmd_results));
				/*
				 * pass the message back to our invoker
				 */
				adm_err_setf(ADM_NOCATS,
				    SYS_CODE_AND_MSG(SYS_ERR_SYSCMD_FAILED),
				    METHOD_NAME, tempstringpointer, msgbuffer);
				create_root_cleanup(clientroot, clientswap, (char *) NULL);
				exit(ADM_FAILURE);
			}
		}
		free (tempstringpointer);	/* return strdup() memory */
		/*
		 * we've made a significant change to the server
		 * if we fail after this, it's DIRTY
		 */
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		timestamp("finished setting up swapfile", clientswap, TS_NOELAPSED);
	}

	if (dodump == SYS_INX_DUMP_USE_DUMP) {
		if (((err = mkdir_path(clientdumpdir)) != 0)
		    && (err != SYS_RET_DIRECTORY_EXISTS)) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_PATHCREATE_FAILED),
			    METHOD_NAME, clientdumpdir);
			create_root_cleanup(clientroot, clientswap, (char *) NULL);
			exit(ADM_FAILURE);
		}

		/*
		 * create the dump file
		 */
		/* actual command string, used in error messages */
		sprintf(tmpstr, "mkfile %ldk %s",
		    diskspace_needed_for_dump, clientdump);
		tempstringpointer = strdup(tmpstr);
		/* add redirects so we get back all error messages */
		sprintf(tmpstr, "(%s) 2>&1", tempstringpointer);
		if ((cmd_results = popen(tmpstr, "r")) == NULL) { 
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_SYSCMD_FAILED),
			    METHOD_NAME, tempstringpointer, "");
			create_root_cleanup(clientroot, clientswap, clientdump);
			exit(ADM_FAILURE);
		}
		loop_count = 0;	/* protect ourselves against looping */
		while (fgets(msgbuffer, sizeof(msgbuffer),
		    cmd_results) != NULL) {
			if ((++loop_count > 10) || 
			    (strstr(msgbuffer, "warning:") == NULL)) {
				/* 
				 * either a non-warning message was output by 
				 * the mkfile command  (which means it 
				 * detected some error), or we're stuck in 
				 * this loop for some reason
				 *
				 * save the first line of the error message 
				 * and return it to our caller along with 
				 * our error return
				 *
				 * let the system command complete
				 */
				while (fgets(flushbuffer,
				    sizeof(flushbuffer), cmd_results));
				/*
				 * pass the message back to our invoker
				 */
				adm_err_setf(ADM_NOCATS,
				    SYS_CODE_AND_MSG(SYS_ERR_SYSCMD_FAILED),
				    METHOD_NAME, tempstringpointer, msgbuffer);
				create_root_cleanup(clientroot, clientswap, clientdump);
				exit(ADM_FAILURE);
			}
		}
		free (tempstringpointer);	/* return strdup() memory */
		timestamp("finished setting up dump file", clientdump, TS_NOELAPSED); 
	}

	/*
	 * Do this last so the client won't even try to boot
	 * until we successfully set up all its files.  Since
	 * we don't use the "hidden" disk space for other
	 * files, and since we're running as superuser, there
	 * should always be enough disk space to complete this.
	 */

	addr = inet_addr(ipaddr);	/* address from ASCII to binary */

	/*
	 * For 4.x clients the symbolic link is of the form 
	 * IPADDRINHEX->realbootprog while for 5.0 clients it's
	 * of the form IPADDRINHEX.IMPARCH->realbootprog
	 *
	 * BUG 1082817: The above is only true for very old sun3's.
	 * For newer sun4's, the same link as that which gets created
	 * for 5.0 clients is required.
	 * So make the first link conditional for 4.x clients, but
	 * always make the second link.
	 */
	if ((strncmp(os_version, "4.", 2) == 0) &&
	    ((strncmp(instruction_set, "sun3", 4) == 0) ||
	    (strncmp(instruction_set, "sun4", 4) == 0))) {
		sprintf(tmpstr, "%s/%08lX", SYS_TFTPBOOT_FULLPATH, addr);
		mklink(bootname, tmpstr);
	}

	sprintf(tmpstr, "%s/%08lX.%s", SYS_TFTPBOOT_FULLPATH,
		    addr, strupr(implementation_arch));
	mklink(bootname, tmpstr);
	timestamp("finished enabling network booting for", ipaddr, TS_NOELAPSED);

	/*
	 * we made it all the way through,
	 * so our exit is clean
	 */
	timestamp("all the way through create_client_env", "", TS_ELAPSED);
	exit(ADM_SUCCESS);
}
