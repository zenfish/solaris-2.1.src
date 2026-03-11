/*      Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
        Sun considers its source code as an unpublished, proprietary
        trade secret, and it is available only under strict license
        provisions.  This copyright notice is placed here only to protect
        Sun in the event the source is deemed a published work.  Dissassembly,
        decompilation, or other means of reducing the object code to human        readable form is prohibited by the license agreement under which
        this code is provided to the user or company in possession of this        copy.

        RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
        Government is subject to restrictions as set forth in subparagraph
        (c)(1)(ii) of the Rights in Technical Data and Computer Software
        clause at DFARS 52.227-7013 and in similar clauses in the FAR and
        NASA FAR Supplement.
 */

#ident	"@(#)install_prod.c 1.2 92/06/22"

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <ulimit.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include <sys/param.h>
#include "software.h"
#include "install.h"

extern FILE * softfile;

int
install_prod( Product * product_def, REQ_PROPS * pkg_parms, 
			Arch * architectures, Admin_file * admin)
{

	Product * cur_prod;
	int stat = NOERR;
	int ret;
	Package_def *root_pkgs, *usr_pkgs, *kvm_pkgs;
	char root_bdir[MAXPATHLEN];
	char kvm_bdir[MAXPATHLEN];
	char usr_bdir[MAXPATHLEN];

	for(cur_prod = product_def; cur_prod != NULL;
	        		cur_prod = cur_prod->next) {

		/* if there are no packages in this product, skip it */
		if(cur_prod->pkgs == NULL) {
			continue;
		}

		/* Print copyright for product to stdout and status file */
		if (pkg_parms->silent == TRUE) 
			write_copyright(cur_prod);

		if ((ret=install_pkgs(cur_prod, pkg_parms, admin)) == NOERR) {
			write_status(gettext("%s Installation successful"),
							cur_prod->name);
		} else if(ret == ERROR) {
			write_status(
			gettext("Installation failed, aborting"), NULL);
			return(ERROR);
		} else {
			write_status(
			gettext("%s Installation failed, continuing"), 
							cur_prod->name);
			stat = WARNING;
		}
		
		/* create release and softinfo files for product */
		if (write_release(cur_prod) != NOERR)  {
			write_status(
			gettext("Unable to create release file"), NULL);
			return(ERROR);
		}
		
		if(opensoft(cur_prod) != NOERR)  {
			write_status(gettext("Unable to create softinfo file"), NULL);
			return(ERROR);
		}

		/* set up requested clients if server */
		if (get_machinetype() == SERVER) {
			if(sort_pkgs(cur_prod, architectures, &root_pkgs, 
						&usr_pkgs, &kvm_pkgs) != NOERR)
				return(ERROR);
			build_template_bdir(&root_bdir[0], &usr_bdir[0], 
						&kvm_bdir[0], cur_prod);
			if(install_client_templates(root_pkgs, root_bdir,
					cur_prod, architectures) != NOERR)
				return(ERROR);
			if(install_client_usr_kvm(usr_bdir, kvm_bdir, usr_pkgs,
						kvm_pkgs, admin, pkg_parms, 
						cur_prod) != NOERR)
				return(ERROR);
			if(install_share(cur_prod) != NOERR)
				return(ERROR);
			if(install_var_sadm(cur_prod) != NOERR)
				return(ERROR);
		}
		
		closesoft();
	} /* for current prod ... */
	return(stat);
}

int
install_pkgs (Product * product, REQ_PROPS * pkg_parms, Admin_file * admin)
{
	Package_def * cur_pkg;
	int return_stat = NOERR;
	int stat = NOERR;
	char machine_arch[257];
	char machine_impl[257];

	/* get machine architecture */
	if(get_arch(machine_arch, machine_impl) == ERROR) {
		write_status(gettext("Error returned from sysinfo call"),
								NULL);	
		return(ERROR);
	}

	for (cur_pkg = product->pkgs ; cur_pkg != NULL; 
        					     cur_pkg = cur_pkg->next) {

		/* if pkg is not selected, or pkg_arch is not sys_arch, cont */
		if (cur_pkg->info->status != SELECTED || 
		   (arch_cmp(cur_pkg, machine_arch, machine_impl) != TRUE)) {
			cur_pkg->status = UNTOUCHED; 
			continue;
		}

		/* create admin file if package should be installed */
		set_basedir(admin, cur_pkg->info->basedir);
		if(build_admin(admin) != NOERR)
			return(ERROR);

		/* add current package */
		return_stat = add_pkg(cur_pkg, pkg_parms, product->pkgdir);
		if(return_stat == NOERR)
			cur_pkg->status = INSTALLED;
		else {
			stat = PARTIALLY;
			cur_pkg->status = PARTIALLY;
		}

	} /* for */

	if(stat == NOERR)
		product->status = INSTALLED;
	else
		product->status = PARTIALLY;
	return (stat);
}


