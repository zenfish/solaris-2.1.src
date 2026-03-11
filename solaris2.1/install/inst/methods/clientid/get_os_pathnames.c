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

#ident	 "@(#)get_os_pathnames.c 1.9 92/08/21 SMI"


/*
 * This is the main module for the get_os_pathnames installation method.
 * This method is intended to be run when setting up a diskfull machine
 * to do a remote installation. The inputs are the mount point of an
 * installation CD, and a product/architecture/version specification.
 * The method returns paths to: the root directory on the CD; the swap
 * directory on the CD; and the path to the tftp boot program.
 *
 * Input to the method are the following parameters:
 *
 *	dirpath		{ Path to mounted CD }
 *	inst_set_arch	{ SPARC }
 *	imp_arch	{ sun4, sun4c, sun4m, ... }
 *	os_prod		{ sunos, ... }
 *	os_version	{ 5.0, 5.1, ... }
 *
 * The method returns the following values to the framework:
 *
 *	root_path	{ Path to root directory appropriate to architecture }
 *	swap_path	{ Path to swap area }
 *	boot_prog	{ Path to boot program }
 *
 */

#include	<limits.h>		/* For PATH_MAX */
#include	<stdio.h>
#include	<locale.h>
#include	<admin/adm_fw.h>
#include	"cl_install_parms.h"
#include	"field_parse.h"
#include	"fw_interface.h"
#include	"store_string.h"
#include	"cd_pathnames.h"
#include	"path_type.h"


#ifndef		TRUE
#define		TRUE	1
#define		FALSE	0
#endif


#define	METHOD_NAME	INST_GET_OS_PATHNAMES_MTHD	/* "get_os_pathnames" */
#define	METHOD_CLASS	INST_CLASS		/* "install" */


/*
 * Prototypes for "static" functions
 */
static char	*get_dirpath(char *);


/*
 * Steps involved:
 *	1.  Pick up dirpath (CD root) from framework
 *	2.  Pick up architecture/product/version from framework
 *	3.  Construct root path name, check for existence
 *	4.  Construct boot program path name, check for existence
 *	5.  Return output parameters to framework
 */

main(int argc, char *argv[])
{
	/* Input parameters */
	char		*dirpath;	/* Root of CD */
	char		*inst_set_arch;	/* sparc, for now */
	char		*imp_arch;	/* Implementation, sun4c, sun4m etc. */
	char		*os_prod;	/* OS Product name (sunos) */
	char		*os_version;	/* OS version (5.0, 5.1 etc.) */
	/* Output parameters */
	char		root_path[PATH_MAX];	/* Root path name */
	char		boot_prog[PATH_MAX];	/* Boot program path name */

	static char	method[] = METHOD_NAME;

	setlocale(LC_ALL, "");
	textdomain("install_msgs");

	fw_init(argc, argv);		/* Pass command line to fw_interface */

	/*
	 * Step 1. Get dirpath from framework
	 * dirpath is the path to where the installation CD is mounted.
	 * Upon return, we know that dirpath was valid, and that it
	 * is an existing directory.
	 */
	dirpath = get_dirpath(method);	/* May exit if error */

	/*
	 * Step 2. Pick up the 4 parameters that indicate the
	 * architecture/product/version from the framework. The architeture
	 * strings are translated to lower case before used.
	 */
	inst_set_arch =
		store_lc_string(fw_req_arg(method, INST_INST_SET_ARCH_PAR));
	imp_arch = store_lc_string(fw_req_arg(method, INST_IMP_ARCH_PAR));
	os_prod = store_string(fw_req_arg(method, INST_OS_PROD_PAR));
	os_version = store_string(fw_req_arg(method, INST_OS_VERSION_PAR));

	/*
	 * Step 3.  Construct root path name, check for existence
	 */
							/*LINTED*/
	CD_ROOTPATH(root_path, dirpath, inst_set_arch, imp_arch,
		os_prod, os_version, (char *)NULL);
	if (! path_is_directory(root_path)) {
		OLD_CD_ROOTPATH(root_path, dirpath, inst_set_arch, imp_arch,
			os_prod, os_version, (char *)NULL);
		if (! path_is_directory(root_path)) {
			fw_reqarch_fail(method, inst_set_arch, imp_arch,
				os_prod, os_version);
			/*NOTREACHED*/
		}
	}

	/*
	 * Step 4.  Construct boot program path name, check for existence
	 */
							/*LINTED*/
	CD_BOOTPATH(boot_prog, dirpath, inst_set_arch, imp_arch,
		os_prod, os_version, (char *)NULL);
	if (! path_exists(boot_prog)) {
		OLD_CD_BOOTPATH(boot_prog, dirpath, inst_set_arch, imp_arch,
			os_prod, os_version, (char *)NULL);
		if (! path_exists(boot_prog)) {
			fw_badfile_fail(method, INST_BOOT_PROG_PAR,
				boot_prog);	/* Never returns */
			/*NOTREACHED*/
		}
	}

	/*
	 * Step 5.  Return output parameters to framework
	 */
	fw_stringarg_set(INST_ROOT_PATH_PAR, root_path);
	fw_stringarg_set(INST_BOOT_PROG_PAR, boot_prog);

	return (ADM_SUCCESS);
}



static char *
get_dirpath(char *method_name)
{
	char		*dirpath;

	/*
	 * fw_req_arg never returns if the argument was missing
	 */
	dirpath = fw_req_arg(method_name, INST_DIRPATH_PAR);

	/*
	 * dirpath must name a valid directory
	 */
	if (! path_is_directory(dirpath))
		fw_badval_fail(method_name, INST_DIRPATH_PAR,
			dirpath);	/* Never returns */
	
	return (dirpath);
}
