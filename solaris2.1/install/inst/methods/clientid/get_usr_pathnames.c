/*      Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
        Sun considers its source code as an unpublished, proprietary
        trade secret, and it is available only under strict license
        provisions.  This copyright notice is placed here only to protect
        Sun in the event the source is deemed a published work.  Dissassembly,
        decompilation, or other means of reducing the object code to human
        readable form is prohibited by the license agreement under which
        this code is provided to the user or company in possession of this
        copy.

        RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the 
        Government is subject to restrictions as set forth in subparagraph 
        (c)(1)(ii) of the Rights in Technical Data and Computer Software 
        clause at DFARS 52.227-7013 and in similar clauses in the FAR and 
        NASA FAR Supplement.
 */

#ident	 "@(#)get_usr_pathnames.c 1.11 92/06/15 SMI"


/*
 * This is the main module for the get_usr_pathnames installation method.
 * This method is intended to be used during diskless client setup, in
 * order to find the location of installed usr and kvm directories on the
 * server. If a "share" directory is specified in the softinfo file, this
 * is also returned as an output parameter.
 *
 * Input to the method are the following parameters:
 *
 *	inst_set_arch	{ SPARC }
 *	imp_arch	{ sun4, sun4c, sun4m, ... }
 *	os_prod		{ sunos, ... }
 *	os_version	{ 5.0, 5.1, ... }
 *
 * The method returns the following values to the framework:
 *
 *	usr_path	{ Path to usr directory appropriate to architecture }
 *	kvm_path	{ Path to kvm directory appropriate to architecture }
 *	share_path	{ Path to share directory appropriate to architecture }
 */

#include	<limits.h>		/* For PATH_MAX */
#include	<stdio.h>
#include	<stdlib.h>
#include	<locale.h>
#include	<admin/adm_fw.h>
#include	"cl_install_parms.h"
#include	"field_parse.h"
#include	"fw_interface.h"
#include	"store_string.h"
#include	"infofile.h"
#include	"path_type.h"
#include	"softinfo_scan.h"


#ifndef		TRUE
#define		TRUE	1
#define		FALSE	0
#endif


#define	METHOD_NAME	INST_GET_USR_PATHNAMES_MTHD  /* "get_usr_pathnames" */
#define	METHOD_CLASS	INST_CLASS		/* "install" */


/*
 * Lookup table for softinfo file
 */
static struct field_looktb	softinfo_tbl[] = {
	INFO_OS_STR,		INFO_OS_ID,		/* "OS=" */
	INFO_VERSION_STR,	INFO_VERSION_ID,	/* "VERSION=" */
	INFO_USR_PATH_STR,	INFO_USR_PATH_ID,	/* "USR_PATH=" */
	INFO_KVM_PATH_STR,	INFO_KVM_PATH_ID,	/* "KVM_PATH=" */
	INFO_SHARE_PATH_STR,	INFO_SHARE_PATH_ID,	/* "SHARE_PATH=" */
	NULL,			-1
};


/*
 * Steps involved:
 *	1.  Pick up architecture/product/version from framework
 *	2.  Construct name of softinfo file, open it
 *	3.  Read each entry, watching for:
 *	3a. "OS=", making sure it matches requested os
 *	3b. "VERSION=", making sure it matches requested version
 *	3c. "USR_PATH=", saving value
 *	3d. "KVM_PATH=", saving value
 *	3e. "SHARE_PATH=", saving value
 *	4.  If "USR_PATH", "KVM_PATH"  or "SHARE_PATH" found:
 *	4a. Make sure each exists as directory
 *	5.  If either "USR_PATH" or "KVM_PATH" not found, return FAILURE
 *	6.  Return output parameters to framework
 */

main(int argc, char *argv[])
{
	/* Input parameters */
	char		*inst_set_arch;	/* sparc, for now */
	char		*imp_arch;	/* Implementation, sun4c, sun4m etc. */
	char		*os_prod;	/* OS Product name (sunos) */
	char		*os_version;	/* OS version (5.0, 5.1 etc.) */
	/* Output parameters */
	char		usr_path[PATH_MAX];	/* Usr path name */
	char		kvm_path[PATH_MAX];	/* Kvm path name */
	char		share_path[PATH_MAX];	/* Usr path name */

	static char	method[] = METHOD_NAME;
	char		softinfo_path[PATH_MAX];	/* Softinfo file */
	FILE		*si_fp;			/* Softinfo file stream */

	int		checked_os;	 /* TRUE if found matching OS= entry */
	int		checked_version; /* TRUE if found matching VERSION= */

	char		*field_stringp[INFO_NFIELDS];/* For parsing X=Y lines */

	char		keyword[PATH_MAX];
	char		value[PATH_MAX];
	int		nentries, entry_type, i;

	setlocale(LC_ALL, "");
	textdomain("install_msgs");

	fw_init(argc, argv);		/* Pass command line to fw_interface */

	/*
	 * Step 1. Pick up the 4 parameters that indicate the
	 * architecture/product/version from the framework. The architecture
	 * strings are translated to lower case before used.
	 */
	inst_set_arch =
		store_lc_string(fw_req_arg(method, INST_INST_SET_ARCH_PAR));
	imp_arch = store_lc_string(fw_req_arg(method, INST_IMP_ARCH_PAR));
	os_prod = store_string(fw_req_arg(method, INST_OS_PROD_PAR));
	os_version = store_string(fw_req_arg(method, INST_OS_VERSION_PAR));

	/*
	 * Step 2.  Construct name of softinfo file, open it
	 */
	SOFTINFO_PATH(softinfo_path, inst_set_arch, imp_arch,
		os_prod, os_version, (char *)NULL);

	si_fp = fopen(softinfo_path, "r");
	if (si_fp == NULL) {
		fw_badfile_fail(method, SOFTINFO_DATABASE,
			softinfo_path);		/* Never returns */
		/*NOTREACHED*/
	}

	/*
	 * Step 3.  Read each entry, watching for:
	 *	3a. "OS=", making sure it matches requested os
	 *	3b. "VERSION=", making sure it matches requested version
	 *	3c. "USR_PATH=", saving value
	 *	3d. "KVM_PATH=", saving value
	 *	3e. "SHARE_PATH=", saving value
	 */
	usr_path[0] = '\0';		/* Start paths out as NULL */
	kvm_path[0] = '\0';
	share_path[0] = '\0';
	checked_os = FALSE;		/* Make sure we find OS=, VERSION= */
	checked_version = FALSE;

	for (;;) {
		/*
		 * field_input breaks input line into substrings. Should
		 * always get 2 substrings
		 */
		nentries = field_input(si_fp, INFO_DELIMITER, INFO_NFIELDS,
			field_stringp);
		if (nentries != INFO_NFIELDS) {
			if (nentries == 0)	/* EOF? */
				break;
			else
				continue;	/* Ignore errors for now */
		}

		/*
		 * Save copies of strings because field_input uses a static
		 * area
		 */
		strcpy(value, field_stringp[INFO_FLD_VALUE]);
		strcpy(keyword,  field_stringp[INFO_FLD_KEYWORD]);

		entry_type =
			field_lookup(softinfo_tbl, keyword,
				TRUE /* ignore case */);
		
		switch (entry_type) {
		  case INFO_OS_ID:		/* "OS=" string */
			if (strcoll(value, os_prod) == 0){
				/*
				 * Could complain if two OS= lines, but why
				 * look for trouble?
				 */
				checked_os = TRUE;
				continue;
			}
			else
				break;		/* Only break on invalid entry*/

		  case INFO_VERSION_ID:		/* "VERSION=" string */
			if (strcoll(value, os_version) == 0){
				checked_version = TRUE;
				continue;
			}
			else
				break;		/* Only break on invalid entry*/

		  case INFO_USR_PATH_ID:	/* "USR_PATH=" string */
			/*  If we've already found a USR_PATH, don't
			 *  try to find another one
			 */
			if (usr_path[0] == '\0') {
				i = process_path(value, inst_set_arch,
					imp_arch, usr_path, TRUE);
				if (i == 0)		/* Success */
					continue;
				else
					break;
			}
			else
				continue;
		
		  case INFO_KVM_PATH_ID:	/* "KVM_PATH=" string */
			/*  If we've already found a KVM_PATH, don't
			 *  try to find another one
			 */
			if (kvm_path[0] == '\0') {
				i = process_path(value, inst_set_arch,
					imp_arch, kvm_path,
					FALSE /* Disallow "all" */);
				if (i == 0)		/* Success */
					continue;
				else
					break;
			}
			else
				continue;
			
		  case INFO_SHARE_PATH_ID:	/* "SHARE_PATH=" string */
			/*  If we've already found a SHARE_PATH, don't
			 *  try to find another one
			 */
			if (share_path[0] == '\0') {
				i = process_path(value, inst_set_arch,
					imp_arch, share_path, TRUE);
				if (i == 0)		/* Success */
					continue;
				else
					break;
			}
			else
				continue;
		
		  default:		/* Several entries we don't care about*/
			continue;
		}

		/*
		 * We break out of the switch only on an invalid field error
		 */
		fw_badentry_fail(method, keyword,
			SOFTINFO_DATABASE, softinfo_path);  /* Never returns */
		/*NOTREACHED*/
	}

	/*
	 * Step 4.  If "USR_PATH", "KVM_PATH" or "SHARE_PATH" found:
	 * Step 4a. Make sure each exists as directory
	 * Step 5.  If either USR_PATH or KVM_PATH not found, return FAILURE
	 */

	if ((usr_path[0] == '\0') && (kvm_path[0] == '\0')) {
		fw_reqarch_fail(method, inst_set_arch, imp_arch,
			os_prod, os_version);
		/*NOTREACHED*/
	}
	if (usr_path[0] == '\0') {	/* Did we find a USR_PATH? */
		fw_noentry_fail(method, INFO_USR_PATH_STR, SOFTINFO_DATABASE,
			softinfo_path);	/* Never returns */
		/*NOTREACHED*/
	} else {
		if (! path_is_directory(usr_path)) {
			fw_baddir_fail(method, INFO_USR_PATH_STR,
				usr_path, FALSE /* non-dirty */);
			/*NOTREACHED*/
		}
	}

	if (kvm_path[0] == '\0') {	/* Did we find a KVM_PATH? */
		fw_noentry_fail(method, INFO_KVM_PATH_STR, SOFTINFO_DATABASE,
			softinfo_path);	/* Never returns */
		/*NOTREACHED*/
	} else {
		if (! path_is_directory(kvm_path)) {
			fw_baddir_fail(method, INFO_KVM_PATH_STR,
				kvm_path, FALSE /* non-dirty */);
			/*NOTREACHED*/
		}
	}

	if (share_path[0] != '\0') {	/* Did we find a SHARE_PATH? */
		/* Since it is optional, only check if it exists */
		if (! path_is_directory(share_path)) {
			fw_baddir_fail(method, INFO_SHARE_PATH_STR,
				share_path, FALSE /* non-dirty */);
			/*NOTREACHED*/
		}
	}

	/*
	 * Step 6.  Return output parameters to framework
	 */
	fw_stringarg_set(INST_USR_PATH_PAR, usr_path);
	fw_stringarg_set(INST_KVM_PATH_PAR, kvm_path);
	if (share_path[0] != '\0') {	/* Did we find a SHARE_PATH? */
		fw_stringarg_set(INST_SHARE_PATH_PAR, share_path);
	}

	return (ADM_SUCCESS);
}
