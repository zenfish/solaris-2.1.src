/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident "@(#)customize_4xclient_env.c 1.6 92/05/27 SMI"

/*
 * customize_4xclient_env
 *
 * Administrative method to completely tailor the client's root
 * file system for later client booting. Some mount points
 * are created, and the client's fstab is constructed.
 * This method is specific to 4.x clients.
 */

#include <stdio.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include <unistd.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "system_impl.h"
#include "cl_database_parms.h"
#include "cl_install_parms.h"


#define METHOD_NAME SYS_CUSTOMIZE_4XCLIENT_ENV_MTHD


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
	char *clientroot;
	char *clientswap;
	char *clientexec;
	char *clientkvm;
	char *clientshare;
	char *clienttype;
	int clienttype_inx;
	char *namingserv;
	int namingserv_flag;
	char *domain;
	char pathname[SYS_MAXLINELEN];
	char tmpstr[SYS_MAXLINELEN];
	char *tempstringpointer;
	FILE *hostsfile;
	char *termtype;
	char *timezone;		/* bug 1078370 */

	adm_init();	/* give framework a hook */
	/* all exits during parameter parsing are clean */ 
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);

	/* Parse params from command line */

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

	/* Get the client's termtype - no default */

	if (adm_args_geti(SYS_TERM_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_TERM_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep)) {
		termtype = argp->valuep;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, "\"\"", SYS_TERM_PAR);
		exit(ADM_FAILURE);
	}

	/* BUG 1078370: Get the client's timezone - no default */

	if (adm_args_geti(TIMEZONE_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, TIMEZONE_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep)) {
		timezone = argp->valuep;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, "\"\"", TIMEZONE_PAR);
		exit(ADM_FAILURE);
	}

	/*
	 * Get the server's IP address.
	 */
	if ((adm_args_geti(SYS_RUN_IPADDR_PAR, ADM_STRING, &argp) == ADM_SUCCESS)
	    && (argp->valuep) && (*(argp->valuep)))
		serveripaddr = argp->valuep;
	else
		serveripaddr = "";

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
	} else {
	/*
	 * This method can only be called for diskless 4x systems,
	 * so for other client types, issue an error
	 */
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, clienttype, SYS_CLIENTTYPE_PAR);
		exit(ADM_FAILURE);
	}

	/* Get the type of naming service - no default */

	if (adm_args_geti(DB_NAMESERVICE_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, DB_NAMESERVICE_PAR);
		exit(ADM_FAILURE);
	}
	namingserv = argp->valuep;
	if (strcmp(namingserv, DB_VAL_NS_UFS) == 0) {
		namingserv_flag = SYS_NS_UFS_BIT;
	} else if (strcmp(namingserv, DB_VAL_NS_NIS) == 0) {
		namingserv_flag = SYS_NS_NIS_BIT;
	} else if (strcmp(namingserv, DB_VAL_NS_NIS_PLUS) == 0) {
		namingserv_flag = SYS_NS_NIS_PLUS_BIT;
	} else if (strcmp(namingserv, DB_VAL_NS_ALL) == 0) {
		namingserv_flag = SYS_NS_ALL_BITS;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, namingserv, DB_NAMESERVICE_PAR);
		exit(ADM_FAILURE);
	}

	/*
	 * Get the name of the domain, if applicable
	 */

	if (namingserv_flag & SYS_NS_HASDOMAIN) {
		if (adm_args_geti(DB_DOMAIN_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
			    METHOD_NAME, DB_DOMAIN_PAR);
			exit(ADM_FAILURE);
		}
		domain = argp->valuep;
	} else {
		/*
		 * some kind of naming service (probably local files)
		 * that has no domain name associated with it
		 */
		domain = "";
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
	if (argp->valuep && *(argp->valuep))
		clientroot = argp->valuep;
	else
		clientroot = "";

	/*
	 * Get the swap directory pathname
	 */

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
	 * Get the client's pathname for the /usr area
	 */

	if (adm_args_geti(SYS_EXECPATH_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_EXECPATH_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep))
		clientexec = argp->valuep;
	else
		clientexec = "";

	/*
	 * Get the client's pathname for the /usr/kvm area
	 */

	if (adm_args_geti(SYS_KVMPATH_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_KVMPATH_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep))
		clientkvm = argp->valuep;
	else
		clientkvm = "";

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
	 * existing version of /etc/fstab, which is not
	 * valid.
	 */
	sprintf(pathname, "%s%s", clientroot, SYS_DEF_FSTAB);
	unlink(pathname);

	/*
	 * Make entry for /
	 */

	sprintf(tmpstr, "%s:%s", servername, clientroot);

	err = mntadd4x(pathname, tmpstr, "/", SYS_DEF_DFS_TYPE,
			SYS_DEF_RWOPTION, SYS_DEF_4XFSCKPASS, SYS_DEF_4XFSCKPASS);

	if (err != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_UPDATING_TABLE),
		    METHOD_NAME,
				tmpstr, pathname);
		exit(ADM_FAILURE);
	}

	/*
	 * we've made a significant change, so future failures
	 * will be dirty
	 */
	adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);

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

	/*
	 * Invoke method for mounting (at boot-time) several
	 * mount points. Next, make entry for /usr:
	 */

	sprintf(tmpstr, "%s:%s", servername, clientexec);

	err = mntadd4x(pathname, tmpstr, "/usr", SYS_DEF_DFS_TYPE,
			SYS_DEF_ROOPTION, SYS_DEF_4XFSCKPASS, SYS_DEF_4XFSCKPASS);

	if (err != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_UPDATING_TABLE),
		    METHOD_NAME,
				tmpstr, pathname);
		exit(ADM_FAILURE);
	}

	/*
	 * Invoke method for mounting (at boot-time) several
	 * mount points. Next, make entry for /usr/kvm:
	 */

	sprintf(tmpstr, "%s:%s", servername, clientkvm);

	err = mntadd4x(pathname, tmpstr, "/usr/kvm", SYS_DEF_DFS_TYPE,
			SYS_DEF_ROOPTION, SYS_DEF_4XFSCKPASS, SYS_DEF_4XFSCKPASS);

	if (err != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_UPDATING_TABLE),
		    METHOD_NAME,
				tmpstr, pathname);
		exit(ADM_FAILURE);
	}

	/*
	 * Invoke method for mounting (at boot-time) several
	 * mount points. Next, make entry for /usr/share
	 */

	sprintf(tmpstr, "%s:%s", servername, clientshare);

	err = mntadd4x(pathname, tmpstr, "/usr/share", SYS_DEF_DFS_TYPE,
			SYS_DEF_ROOPTION, SYS_DEF_4XFSCKPASS, SYS_DEF_4XFSCKPASS);

	if (err != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_UPDATING_TABLE),
		    METHOD_NAME,
				tmpstr, pathname);
		exit(ADM_FAILURE);
	}
	
	/* end of fstab handling */

	/* set up a minimal hosts file so client can boot */

	/* name of the file we'll be working on */
	sprintf(pathname, "%s/%s", clientroot, SYS_DEF_4XHOSTSFILE);

	err = set_hosts(pathname, clientipaddr, clientname);
	if (err != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_UPDATING_TABLE),
		    METHOD_NAME,
				clientname, pathname);
		exit(ADM_FAILURE);
	}
		
	err = set_hosts(pathname, serveripaddr, servername);
	if (err != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_UPDATING_TABLE),
		    METHOD_NAME,
				servername, pathname);
		exit(ADM_FAILURE);
	}


	/*
	 * Next, set up the client's default domain name in 
	 * /etc/defaultdomain
	 */

	sprintf(pathname, "%s%s", clientroot, SYS_4XDOMAINFILE);
	if ((hostsfile = fopen(pathname, "a")) == NULL) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_FILEACCESS_FAILED),
		    METHOD_NAME, pathname);
		exit(ADM_FAILURE);
	}
	
	if (strlen(domain) != 0) {
		fprintf(hostsfile, "%s\n", domain);
	} else {
		/*
		 * BUG ID 1082923: for clients that don't have a domain, create
		 * an /etc/defaultdomain file with "noname" specified. Then
		 * be sure to mv /var/yp to /var/yp-
		 */
		fprintf(hostsfile, "noname\n");
	}
	if (fclose(hostsfile) != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_FILEACCESS_FAILED),
		    METHOD_NAME, pathname);
		exit(ADM_FAILURE);
	}

	/*
	 * Continuing the fix for 1082923:
	 * For NIS clients, remove /var/yp/Makefile and /var/yp/updaters.
	 * For clients with /etc, mv /var/yp to /var/yp-
	 */

	if (strlen(domain) != 0) {
		sprintf(tmpstr, "%s/var/yp/Makefile", clientroot);
		unlink (tmpstr);
		sprintf(tmpstr, "%s/var/yp/updaters", clientroot);
		unlink (tmpstr);
	} else {
		sprintf(tmpstr, "mv %s/var/yp %s/var/yp-", clientroot, clientroot);
		system(tmpstr);
	}


	/*
	 * Now do something with the terminal type
	 */

	sprintf(pathname, "%s%s", clientroot, SYS_TTYTABFILE);

	sprintf(tmpstr, "sed \"s/sun/%s/\" < %s > /tmp/ttytab;cp /tmp/ttytab %s;rm /tmp/ttytab",
		termtype, pathname, pathname);

	system(tmpstr);

	/*
	 * For bug 1078370, we need to explicitly create a link
	 * in the server's /export/share/<os>/lib/zoneinfo directory
	 * to the timezone specified as input to this method. The link
	 * must be named "localtime". This (hard) link exists after the
	 * software is installed, but it it linked to "factory" which
	 * has a value of "GMT".
	 *
	 * Note that this link is created in the server's /export tree
	 * and not in the client's root. This is only needed for the 4.x
	 * clients, so it was added here, rather than in create_client_env.
	 */
	sprintf(tmpstr, "cd %s/lib/zoneinfo; ln %s localtime",
		clientshare, timezone);

	system(tmpstr);

	/*
	 * Next, make some special devices
	 */

	sprintf(pathname, "%s%s", clientroot, SYS_DEVFILE);
	err = makedevs(pathname, SYS_STD_DEVICES);
	if (err != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_MAKING_DEVICES),
		    METHOD_NAME,
				SYS_STD_DEVICES, pathname);
		exit(ADM_FAILURE);
	}

	/* we made it all the way so our exit will be clean */
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
	exit(ADM_SUCCESS);
}
