#ident "@(#)setup_server_info.c 1.18 92/05/27 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 * setup_server_info
 *
 * Administrative method to complete server tasks for diskless client support
 */

#include <stdio.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "system_impl.h"


#define METHOD_NAME SYS_SETUP_SERVER_INFO_MTHD

int
main(int argc, char *argv[])
{
	int err;
	Adm_arg *argp;
	char *clientname;
	char *instruction_set;
	char *implementation_arch;
	char *os_name;
	char *os_version;
	char *servername;
	char *clientroot;
	char *clientswap;
	char *clientdump;
	char *clientexec;
	char *clientkvm;
	char *clientshare;	/* Multi-os */
	char *clienttype;
	int clienttype_inx;
	char *servicetype;
	int servicetype_inx;
	char workbuffer[SYS_MAXLINELEN];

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

	/*
	 * Get the flags indicating what kind of client we're 
	 * setting up for.  
	 *
	 * The possibilities are either a run-time client (probably
	 * either true diskless or dataless), or a client that
	 * "pretends" to be diskless while performing an installation
	 * remotely off our server's CD-ROM.  This method currently
	 * doesn't do anything for the "pretend" client, as everything
	 * that's necessary is already done in check_server_status.  
	 *
	 * The default for these parameters is true diskless client.
	 */

	/* get whatever the invoker passed in, */
	if (adm_args_geti(SYS_CLIENTTYPE_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_CLIENTTYPE_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep))
		clienttype = argp->valuep;
	else
		clienttype = "";

	if (adm_args_geti(SYS_SERVICETYPE_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_SERVICETYPE_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep))
		servicetype = argp->valuep;
	else
		servicetype = "";

	/* set whatever defaults we can */
	if ((strcmp(clienttype, "") == 0) &&
	    ((strcmp(servicetype, "") == 0) ||
	    (strcmp(servicetype, SYS_VAL_SERVICETYPE_DEF) == 0))) {
		clienttype = SYS_VAL_CLIENTTYPE_DEF;
		/* parrot changed/defaulted value back to caller */
		adm_args_set(SYS_CLIENTTYPE_PAR, ADM_STRING,
		    strlen(clienttype), clienttype);
	}

	if ((strcmp(servicetype, "") == 0) &&
	    ((strcmp(clienttype, "") == 0) ||
	    (strcmp(clienttype, SYS_VAL_CLIENTTYPE_DEF) == 0))) {
		servicetype = SYS_VAL_SERVICETYPE_DEF;
		/* parrot changed/defaulted value back to caller */
		adm_args_set(SYS_SERVICETYPE_PAR, ADM_STRING,
		    strlen(servicetype), servicetype);
	}

	/* finally check that all values are meaningful */
	if ((strcmp(clienttype, SYS_VAL_CLIENTTYPE_DISKLESS)) == 0) {
		clienttype_inx = SYS_INX_CLIENTTYPE_DISKLESS;
	} else if ((strcmp(clienttype, SYS_VAL_CLIENTTYPE_DATALESS)) == 0) {
		clienttype_inx = SYS_INX_CLIENTTYPE_DATALESS;
	} else if ((strcmp(clienttype, SYS_VAL_CLIENTTYPE_DISKFULL)) == 0) {
		clienttype_inx = SYS_INX_CLIENTTYPE_DISKFULL;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, clienttype, SYS_CLIENTTYPE_PAR);
		exit(ADM_FAILURE);
	}

	if ((strcmp(servicetype, SYS_VAL_SERVICETYPE_RUN)) == 0) {
		servicetype_inx = SYS_INX_SERVICETYPE_RUN;
	} else if ((strcmp(servicetype, SYS_VAL_SERVICETYPE_INSTALL)) == 0) {
		servicetype_inx = SYS_INX_SERVICETYPE_INSTALL;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_VAL),
		    METHOD_NAME, servicetype, SYS_SERVICETYPE_PAR);
		exit(ADM_FAILURE);
	}

	/*
	 * Get the client's architecture type - no default
	 */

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
	 * Get the dump directory pathname
	 */

	if (adm_args_geti(SYS_DUMPPATH_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_DUMPPATH_PAR);
		exit(ADM_FAILURE);
	}
	if (argp->valuep && *(argp->valuep))
		clientdump = argp->valuep;
	else
		clientdump = "";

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
	 * default is /export/exec/kvm/<implementation_arch>.<os_name>.<os_version>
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
	 * For Multi-os:
	 * Get the client's pathname for the /usr/share area
	 */
	if (adm_args_geti(SYS_SHAREPATH_PAR, ADM_STRING, &argp) == ADM_SUCCESS)
		clientshare = argp->valuep;
	else
		clientshare = "";

	/* done with parameter parsing */

	/* begin execution phase */

	/*
	 * we haven't done anything yet,
	 * so an immediate failure will be clean
	 */
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);

	/*
	 * For root/swap/dump, give options
	 * of rw to clientname only and root access
	 * to client only (rw=<clientname>,root=<clientname>)
	 */
	sprintf(workbuffer, "rw=%s,root=%s", clientname, clientname);

	if (clientroot && *clientroot
	    && (strcmp(clientroot, MINUS) != 0) 
	    && (strcmp(clientroot, LOCAL) != 0)) {
		/*
		 * Invoke method for sharing client's root directory:
		 * (Let DFSTYPE default to "nfs" and we don't want any description)
		 */

		err = sharefs(NULL, workbuffer, NULL,
		    clientroot, NULL, METHOD_NAME);

		if (err != 0)
			exit(ADM_FAILURE);

		/*
		 * now that we've modified something,
		 * any future failure will be dirty
		 */
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
	}

	if (clientswap && *clientswap
	    && (strcmp(clientswap, MINUS) != 0) 
	    && (strcmp(clientswap, LOCAL) != 0)) {
		/*
		 * Invoke method for sharing client's swap directory:
		 * (Let DFSTYPE default to "nfs" and we don't want any description)
		 */
		err = sharefs(NULL, workbuffer, NULL,
		    clientswap, NULL, METHOD_NAME);

		if (err != 0)
			exit(ADM_FAILURE);

		/*
		 * now that we've modified something,
		 * any future failure will be dirty
		 */
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
	}

	if (clientdump && *clientdump
	    && (strcmp(clientdump, MINUS) != 0) 
	    && (strcmp(clientdump, LOCAL) != 0)) {
		/*
		 * Invoke method for sharing client's dump directory:
		 * (Let DFSTYPE default to "nfs" and we don't want any description)
		 */
		err = sharefs(NULL, workbuffer, NULL,
		    clientdump, NULL, METHOD_NAME);

		if (err != 0)
			exit(ADM_FAILURE);

		/*
		 * now that we've modified something,
		 * any future failure will be dirty
		 */
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
	}

	/*
	 * For exec and exec/kvm, 
	 * use different options than for root/swap/dump
	 */
	sprintf(workbuffer, "ro");


	if (clientexec && *clientexec
	    && (strcmp(clientexec, MINUS) != 0) 
	    && (strcmp(clientexec, LOCAL) != 0)) {
		/*
		 * Invoke method for sharing client's exec directory:
		 */
		err = sharefs(NULL, workbuffer, NULL,
		    clientexec, NULL, METHOD_NAME);
		
		if (err != 0)
			exit(ADM_FAILURE);
		/*
		 * now that we've modified something,
		 * any future failure will be dirty
		 */
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
	}

	if (clientkvm && *clientkvm
	    && (strcmp(clientkvm, MINUS) != 0) 
	    && (strcmp(clientkvm, LOCAL) != 0)) {
		/*
		 * Invoke method for sharing client's exec/kvm directory:
		 */
		err = sharefs(NULL, workbuffer, NULL,
		    clientkvm, NULL, METHOD_NAME);
		
		if (err != 0)
			exit(ADM_FAILURE);
		/*
		 * now that we've modified something,
		 * any future failure will be dirty
		 */
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
	}

	if (clientshare && *clientshare
	    && (strcmp(clientshare, MINUS) != 0) 
	    && (strcmp(clientshare, LOCAL) != 0)) {
		/*
		 * Invoke method for sharing client's exec/share directory:
		 */
		err = sharefs(NULL, workbuffer, NULL,
		    clientshare, NULL, METHOD_NAME);
		
		if (err != 0)
			exit(ADM_FAILURE);
		/*
		 * now that we've modified something,
		 * any future failure will be dirty
		 */
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
	}

	/*
	 * we finished successfully, so mark failure as clean
	 *
	 * this may be paranoid since we're going to exit(success),
	 * but it won't hurt anything and may make this method more robust
	 */
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
	exit(ADM_SUCCESS);

}
