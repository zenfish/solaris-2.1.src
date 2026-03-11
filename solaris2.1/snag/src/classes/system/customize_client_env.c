/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident "@(#)customize_client_env.c 1.27 92/11/03 SMI"

/*
 * customize_client_env
 *
 * Administrative method to completely tailor the client's root
 * file system for later client booting. Some mount points
 * are created, and the client's vfstab is constructed.
 */

#include <stdio.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include <unistd.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include <fcntl.h>
#include <errno.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "system_impl.h"
#include "cl_database_parms.h"
#include "cl_install_parms.h"


#define EXECUTABLE_NAME SYS_CUSTOMIZE_CLIENT_ENV_MTHD
#define METHOD_NAME method_id

/*
 * Data shared by all the routines in this module
 */
static char thishost[SYS_NMLN];	/* for error messages */
static char method_id[2*SYS_NMLN] = EXECUTABLE_NAME;	/* for error messages */

int
main(int argc, char *argv[])
{
	Adm_data *inargs, *outargs;
	int err;
	Adm_error *errbuf;
	Adm_arg *argp;
	char *clientname;
	char *clientipaddr;
	char *servername;
	char *serveripaddr;
	char *hierarchy;
	char *clientroot;
	char *clientswap;
	char *clientexec;
	char *clientkvm;
	char *clientshare;
	char *instruction_set;
	char *implementation_arch;
	char *os_name;
	char *os_version;
	char *clienttype;
	char vfstabname[SYS_MAXLINELEN];
	char refigname[SYS_MAXLINELEN];
	char tmpstr[SYS_MAXLINELEN];
	char *tempstringpointer;
	FILE *file;
	int fd;
	int saverrno;

	adm_init();	/* give framework a hook */
	/* get name of host we're running on for error messages */
	if (sysinfo(SI_HOSTNAME, thishost, sizeof(thishost)) <= 0) {
		strcpy(thishost, "");
	} else {
		strcpy(method_id, thishost);
		strcat(method_id, ".");
		strcat(method_id, EXECUTABLE_NAME);
	}
	/* all exits during parameter parsing are clean */ 
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);

	/* Parse params from command line */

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
	if ((strcmp(clienttype, SYS_VAL_CLIENTTYPE_DISKLESS)) != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, clienttype, SYS_CLIENTTYPE_PAR);
		exit(ADM_FAILURE);
	}


	/* Get the client's hostname - no default */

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

	/* Get the client's ipaddr - no default */

	if (adm_args_geti(SYS_IPADDR_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_IPADDR_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep)) {
		clientipaddr = argp->valuep;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, "\"\"", SYS_IPADDR_PAR);
		exit(ADM_FAILURE);
	}

	/* Get the server's hostname - no default */

	if (adm_args_geti(SYS_RUN_HOSTNAME_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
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

	/*
	 * Get the server's IP address
	 * (if not passed in, we'll try to look it up ourselves
	 * before complaining about it's being missing)
	 */
	if ((adm_args_geti(SYS_RUN_IPADDR_PAR, ADM_STRING, &argp) == ADM_SUCCESS)
	    && (argp->valuep) && (*(argp->valuep)))
		serveripaddr = argp->valuep;
	else
		serveripaddr = "";

	/* Get the client's architecture - no default */

	if ((err = get_arch_strings(&instruction_set, &implementation_arch,
				&os_name, &os_version)) != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, arch_xlate(err));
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
		clientroot = argp->valuep;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_ROOTPATH_PAR);
		exit(ADM_FAILURE);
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
		clientswap = argp->valuep;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_SWAPPATH_PAR);
		exit(ADM_FAILURE);
	}

	/*
	 * Get the client's pathname for the /usr area
	 */

	if (adm_args_geti(SYS_EXECPATH_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_EXECPATH_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep)) {
		clientexec = argp->valuep;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_EXECPATH_PAR);
		exit(ADM_FAILURE);
	}

	/*
	 * Get the client's pathname for the /usr/kvm area
	 */

	if (adm_args_geti(SYS_KVMPATH_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_KVMPATH_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep)) {
		clientkvm = argp->valuep;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_KVMPATH_PAR);
		exit(ADM_FAILURE);
	}

	/*
	 * Get the client's pathname for the /usr/share area
	 */

	if (adm_args_geti(SYS_SHAREPATH_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_SHAREPATH_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep))
		clientshare = argp->valuep;
	else
		clientshare = "";

	/* done with parameter parsing */

	/* begin execution phase */

	/*
	 * Invoke method for mounting (at boot-time) several
	 * mount points. But before we do that, remove the
	 * existing version of /etc/vfstab, which is not
	 * valid.
	 */
	sprintf(vfstabname, "%s%s", clientroot, SYS_DEF_VFSTAB);
	unlink(vfstabname);

	/*
	 * Make entry for /
	 */

	sprintf(tmpstr, "%s:%s", servername, clientroot);

	err = mntadd(vfstabname, tmpstr, SYS_DEF_MNT_OPT,
			"/", SYS_DEF_DFS_TYPE, SYS_DEF_MNT_OPT,
			SYS_DEF_MNT_OPT, SYS_DEF_OPTION);

	if (err != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_UPDATING_TABLE),
		    METHOD_NAME,
				tmpstr, vfstabname);
		exit(ADM_FAILURE);
	}

	/*
	 * we've made a significant change, so future failures
	 * will be dirty
	 */
	adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);

	/*
	 * Invoke method for mounting (at boot-time) several
	 * mount points. Next, make two entries for swap:
	 */

	sprintf(tmpstr, "%s:%s", servername, clientswap);

	err = mntadd(vfstabname, tmpstr, SYS_DEF_MNT_OPT,
			"/dev/swap", SYS_DEF_DFS_TYPE, SYS_DEF_MNT_OPT,
			SYS_DEF_MNT_OPT, MINUS);

	if (err != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_UPDATING_TABLE),
		    METHOD_NAME,
				tmpstr, vfstabname);
		exit(ADM_FAILURE);
	}

	err = mntadd(vfstabname, "/dev/swap", SYS_DEF_MNT_OPT,
			MINUS, "swap", SYS_DEF_MNT_OPT,
			SYS_DEF_MNT_OPT, MINUS);

	if (err != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_UPDATING_TABLE),
		    METHOD_NAME,
				"/dev/swap", vfstabname);
		exit(ADM_FAILURE);
	}

	/*
	 * Invoke method for mounting (at boot-time) several
	 * mount points. Next, make entry for /usr:
	 */

	/*
	 * create a mount point for usr on client's root
	 * just in case there isn't one already
	 */
	sprintf(tmpstr, "%s/usr", clientroot);
	if (((err = mkdir_path(tmpstr)) != 0) &&
	    (err != SYS_RET_DIRECTORY_EXISTS)) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_PATHCREATE_FAILED),
		    METHOD_NAME,
				tmpstr);
		exit(ADM_FAILURE);
	}

	sprintf(tmpstr, "%s:%s", servername, clientexec);

	err = mntadd(vfstabname, tmpstr, SYS_DEF_MNT_OPT,
			"/usr", SYS_DEF_DFS_TYPE, SYS_DEF_MNT_OPT,
			SYS_DEF_MNT_OPT, SYS_DEF_ROOPTION);

	if (err != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_UPDATING_TABLE),
		    METHOD_NAME,
				tmpstr, vfstabname);
		exit(ADM_FAILURE);
	}

	/*
	 * Invoke method for mounting (at boot-time) several
	 * mount points. Next, make entry for /usr/kvm:
	 */

	sprintf(tmpstr, "%s:%s", servername, clientkvm);

	err = mntadd(vfstabname, tmpstr, SYS_DEF_MNT_OPT,
			"/usr/kvm", SYS_DEF_DFS_TYPE, SYS_DEF_MNT_OPT,
			SYS_DEF_MNT_OPT, SYS_DEF_ROOPTION);

	if (err != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_UPDATING_TABLE),
		    METHOD_NAME,
				tmpstr, vfstabname);
		exit(ADM_FAILURE);
	}

	/*
	 * Invoke method for mounting (at boot-time) several
	 * mount points. Next, make entry for /usr/share:
	 */

	if (strlen(clientshare) > (size_t)0) {
		sprintf(tmpstr, "%s:%s", servername, clientshare);

		err = mntadd(vfstabname, tmpstr, SYS_DEF_MNT_OPT,
				"/usr/share", SYS_DEF_DFS_TYPE, SYS_DEF_MNT_OPT,
				SYS_VAL_AUTOMNT_YES, SYS_DEF_ROOPTION);

		if (err != 0) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_UPDATING_TABLE),
			    METHOD_NAME,
					tmpstr, vfstabname);
			exit(ADM_FAILURE);
		}
	}

	/*
	 * Invoke method for mounting (at boot-time) several
	 * mount points. Next, make entries for pesudo file systems
	 * "proc" and "tmpfs":
	 */

	/* make entry for procfs */
	err = mntadd(vfstabname, "/proc", SYS_DEF_MNT_OPT,
			"/proc", "proc", SYS_DEF_MNT_OPT,
			SYS_VAL_AUTOMNT_NO, SYS_DEF_MNT_OPT);

	if (err != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_UPDATING_TABLE),
		    METHOD_NAME,
				tmpstr, vfstabname);
		exit(ADM_FAILURE);
	}

	/*
	 * create a mount point for tmp on client's root
	 * just in case there isn't one already
	 */
	sprintf(tmpstr, "%s/tmp", clientroot);
	if (((err = mkdir_path(tmpstr)) != 0) &&
	    (err != SYS_RET_DIRECTORY_EXISTS)) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_PATHCREATE_FAILED),
		    METHOD_NAME,
				tmpstr);
		exit(ADM_FAILURE);
	}

	/* make entry for tmpfs */
	err = mntadd(vfstabname, "swap", SYS_DEF_MNT_OPT,
			"/tmp", "tmpfs", SYS_DEF_MNT_OPT,
			SYS_VAL_AUTOMNT_YES, SYS_DEF_MNT_OPT);

	if (err != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_UPDATING_TABLE),
		    METHOD_NAME,
				tmpstr, vfstabname);
		exit(ADM_FAILURE);
	}

	/* end of vfstab handling */

	/* set up a minimal hosts file so client can boot */

	/* name of the file we'll be working on */
	sprintf(tmpstr, "%s/%s", clientroot, SYS_DEF_HOSTSFILE);

	err = set_hosts(tmpstr, clientipaddr, clientname);
	if (err != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_UPDATING_TABLE),
		    METHOD_NAME,
				clientname, tmpstr);
		exit(ADM_FAILURE);
	}
		
	err = set_hosts(tmpstr, serveripaddr, servername);
	if (err != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_UPDATING_TABLE),
		    METHOD_NAME,
				servername, tmpstr);
		exit(ADM_FAILURE);
	}

	/*
	 * Force client to recalculate all /dev and /devices
	 * files the first time it boots
	 * Do this by "touch"ing the well-known file that the
	 * bootup scripts key off of
	 *
	 * (This makes "devfs" do at boot time what we used
	 * to do at setup time with "mknod")
	 */
	sprintf(refigname, "%s/%s", clientroot, SYS_REFIGDEVFILE);
	if ((fd = open(refigname, O_CREAT, 0644)) == -1) {
		saverrno = errno;
		sprintf(tmpstr, "%s: %s", refigname, strerror(saverrno));
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_FILEACCESS_FAILED),
		    METHOD_NAME, tmpstr);
		exit(ADM_FAILURE);
	} else {
		(void) close(fd);
	}

	/*
	 * This is a temporary kluge to work around bugid 
	 * 1105797 invisibly to users.
	 * This code should go away again when 1105797
	 * is fixed properly -- that will probably involve:
	 *  a) changing the kernel, and
	 *  b) inserting different code here that creates
	 *     file <clientroot>/etc/path_to_inst and
	 *     puts a magic string in it
	 * That's expected to happen for the s4_93 release,
	 * so there's no reason to put this code into the
	 * sources at RMTC.
	 *
	 * Because this is just a temporary kluge, and to
	 * minimize changes and hence risk to Mars, it will
	 * silently absorb errors rather than trying to 
	 * report them.  
	 */
	sprintf(tmpstr, "%s/etc/system", clientroot);
	if ((file = fopen(tmpstr, "a+")) != NULL) {
		fprintf(file, "set path_to_inst_bootstrap = 1\n");
		fflush(file);
		fsync(fileno(file));
		fclose(file);
	}

	/* we made it all the way so our exit will be clean */
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
	exit(ADM_SUCCESS);
}
