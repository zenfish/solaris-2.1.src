#ident "@(#)client.c 1.6 92/06/22"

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

#include <stdio.h>
#include <sys/param.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <stdlib.h>

#include "software.h"
#include "filesys.h"
#include "install.h"

extern FILE	* softfile;

/*
 * sort_pkgs()
 */
int
sort_pkgs(Product * product, Arch *architectures, Package_def **root_pkgs, 
	  Package_def **usr_pkgs, Package_def **kvm_pkgs)
{
	static Package_def ** rtmp;
	static Package_def ** utmp;
	static Package_def ** ktmp;
	Package_def * cur_pkg;

	rtmp = root_pkgs;
	utmp = usr_pkgs;
	ktmp = kvm_pkgs;

	for (cur_pkg = product->pkgs ; cur_pkg != NULL; 
        					     cur_pkg = cur_pkg->next) {
		/* if pkg is not selected, cont */
		if (cur_pkg->info->status != SELECTED ) {
			continue;
		}
		
		if(cur_pkg->info->sunw_ptype == PTYPE_ROOT) {
			*rtmp = (Package_def *)malloc(sizeof(Package_def));
			if(*rtmp == NULL)
				return(ERROR);
			(*rtmp)->info = cur_pkg->info;
			(*rtmp)->next = NULL;
			rtmp = &((*rtmp)->next);
		}

		if(cur_pkg->info->sunw_ptype == PTYPE_USR) {
			*utmp = (Package_def *)malloc(sizeof(Package_def));
			if(*utmp == NULL)
				return(ERROR);
			(*utmp)->info = cur_pkg->info;
			(*utmp)->next = NULL;
			utmp = &((*utmp)->next);
		}

		if(cur_pkg->info->sunw_ptype == PTYPE_KVM) {
			*ktmp = (Package_def *)malloc(sizeof(Package_def));
			if(*ktmp == NULL)
				return(ERROR);
			(*ktmp)->info = cur_pkg->info;
			(*ktmp)->next = NULL;
			ktmp = &((*ktmp)->next);
		}
	}
	return(NOERR);
}

int
install_client_usr_kvm( char * cl_usr_bdir, char * cl_kvm_bdir, 
			Package_def * usr_pkgs, Package_def * kvm_pkgs,
			Admin_file * admin, REQ_PROPS * pkg_parms, 
			Product * product) 
{

	Package_def * cur_pkg;
	char   usr_bdir[MAXPATHLEN];
	char   kvm_bdir[MAXPATHLEN];
	char   usr_path[MAXPATHLEN];
	char   kvm_path[MAXPATHLEN];
	char   *inst_bdir;
	char   entry[MAXPATHLEN];
	char   machine[MAXPATHLEN];
	char   arch[MAXPATHLEN];
	int    usr_linked = 0;
	int    kvm_linked = 0;


	if (get_arch(machine, arch)) {
		return(ERROR);
	}

	/* make sure that globals are set */
	inst_bdir = (char*)get_inst_bdir();
	if((softfile == NULL) && (opensoft(product) != NOERR))
		return(ERROR);

	for (cur_pkg = usr_pkgs ; cur_pkg != NULL; cur_pkg = cur_pkg->next) {

                /* see if this USR package matches the machines arch */
		if((arch_cmp(cur_pkg, machine, arch)) == 1) {
			if (!usr_linked) {
				/* build client basedir */
				sprintf(usr_path, "%s/%s_%s.all", inst_bdir,
						cl_usr_bdir, arch);
				if(create_dir(usr_path) != NOERR)
					return(ERROR);
				sprintf(entry, "%s/usr", inst_bdir);
				if(create_dir(entry) != NOERR)
					return(ERROR);
				sprintf(usr_bdir, "%s_%s.all/usr", cl_usr_bdir,
								arch);
				sprintf(usr_path, "%s/%s", inst_bdir, usr_bdir);
				if (symlink("/usr", usr_path) < 0 ) {
#ifdef DEBUG
					write_status(
						"Unable to link %s -> /usr", 
						usr_bdir);
#endif
					return(ERROR);
				}
				usr_linked = 1;

                		/* write softinfo: */
				/* USR_PATH=<inst_arch>.<impl>:/path */
 				sprintf(entry,"USR_PATH=%s.all:%s\n",
						arch, usr_bdir);
				fprintf(softfile, entry);
			}			
		} else {
			/* build client basedir */
			sprintf(usr_bdir,"%s_%s/usr",cl_usr_bdir, 
							cur_pkg->info->arch);
			set_basedir(admin, usr_bdir);
			if(build_admin(admin) != NOERR)
				return(ERROR);

			if(add_pkg(cur_pkg, pkg_parms, product->pkgdir) 
								!= NOERR) {
#ifdef DEBUG
					write_status("add_pkg failed", NULL);
#endif
				return(ERROR);
			}

                	/* write softinfo: */
			/* USR_PATH=<inst_arch>.<impl>:/path */
 			sprintf(entry,"USR_PATH=%s:%s\n", 
				cur_pkg->info->arch, usr_bdir);
			fprintf(softfile, entry);
		}
 
	}

	for (cur_pkg = kvm_pkgs ; cur_pkg != NULL; cur_pkg = cur_pkg->next) {

                /* see if this KVM package matches the machines arch */
		if((arch_cmp(cur_pkg, machine, arch)) == 1) {
			if (!kvm_linked) {
				/* build client basedir */
				sprintf(kvm_path,"%s%s_%s.%s/usr", inst_bdir,
						cl_kvm_bdir, arch, machine);
				if(create_dir(kvm_path) != NOERR)
					return(ERROR);
				sprintf(entry, "%s/usr/kvm", inst_bdir);
				if(create_dir(entry) != NOERR)
					return(ERROR);
				sprintf(kvm_bdir,"%s_%s.%s/usr/kvm", 
						cl_kvm_bdir, arch, machine);
				sprintf(kvm_path,"%s/%s", inst_bdir, kvm_bdir);
				if (symlink("/usr/kvm", kvm_path) < 0 ) {
#ifdef DEBUG
					write_status(
						"Unable to link %s -> /usr/kvm",
						kvm_bdir);
#endif
					return(ERROR);
				}
				kvm_linked = 1;

                		/* write softinfo: */
				/* KVM_PATH=<inst_arch>.<impl>:/path */
 				sprintf(entry,"KVM_PATH=%s.%s:%s\n", 
					arch, machine, kvm_bdir);
				fprintf(softfile, entry);
			}			
		} else {
			/* build client basedir */
			sprintf(kvm_bdir,"%s_%s",cl_kvm_bdir,
						cur_pkg->info->arch);

			set_basedir(admin, kvm_bdir);
			if(build_admin(admin) != NOERR)
				return(ERROR);

			if(add_pkg(cur_pkg, pkg_parms, product->pkgdir) 
								!= NOERR) {
#ifdef DEBUG
					write_status("add_pkg failed", NULL);
#endif
				return(ERROR);
			}

			sprintf(kvm_bdir,"%s_%s/usr/kvm",cl_kvm_bdir,
						cur_pkg->info->arch);

                	/* write softinfo: */
			/* KVM_PATH=<inst_arch>.<impl>:/path */
 			sprintf(entry,"KVM_PATH=%s:%s\n", 
				cur_pkg->info->arch, kvm_bdir);
			fprintf(softfile, entry);
		}
	}
	return(NOERR);
}

int
install_share(Product * prod)
{
	char	share_bdir[MAXPATHLEN];
	char	entry[MAXPATHLEN];
	char	share_path[MAXPATHLEN];
	char	*inst_bdir;

	/* make sure that globals are set */
	inst_bdir = (char*)get_inst_bdir();
	if(softfile == NULL)
		return(ERROR);

	sprintf(entry,"%s/export/share", inst_bdir);
	if(create_dir(entry) != NOERR)
		return(ERROR);
	sprintf(share_bdir,"%s/usr/share", inst_bdir);
	if(create_dir(share_bdir) != NOERR)
		return(ERROR);
	sprintf(share_path,"/export/share/%s_%s", prod->name, prod->version);
	sprintf(entry,"%s%s", inst_bdir, share_path);
	if(symlink("/usr/share", entry) != NOERR)
		return(ERROR);
	sprintf(entry, "SHARE_PATH=all.all:%s\n", share_path);
	fprintf(softfile, entry);
	return(NOERR);
}

int
install_var_sadm(Product * prod)
{
	char	path[MAXPATHLEN];
	char	*inst_bdir;

	inst_bdir = (char*)get_inst_bdir();

	sprintf(path,"%s/export/%s_%s/var",inst_bdir,prod->name, prod->version);
	if(create_dir(path) != NOERR)
		return(ERROR);
	sprintf(path,"%s/export/%s_%s/var/sadm", inst_bdir, prod->name, 
								prod->version);
	if(symlink("/var/sadm", path) != NOERR)
		return(ERROR);
	return(NOERR);
}


void
build_template_bdir(char *root_bdir, char *usr_bdir, char *kvm_bdir, 
								Product *prod)
{
	char	*inst_bdir;

	inst_bdir = (char*)get_inst_bdir();
	sprintf(root_bdir, "/export/root/templates/%s_%s",  prod->name, 
								prod->version);
	sprintf(usr_bdir, "/export/exec/%s_%s",  prod->name, 
						prod->version);
	sprintf(kvm_bdir, "/export/exec/kvm/%s_%s", prod->name, prod->version);
}

int
bld_bdir(char ** ret_basedir, char * bdir, Package_def * pkg, Arch * arch)
{
	Arch * this_arch;
	char	*inst_bdir;

	inst_bdir = (char*)get_inst_bdir();

	*ret_basedir = malloc(strlen(bdir)+strlen(inst_bdir)+
			strlen(pkg->info->pkgid)+strlen(pkg->info->version)
			+strlen(pkg->info->arch)+3);

	if (*ret_basedir != (char*)NULL) {
		sprintf(*ret_basedir, "%s%s/%s_%s_%s", inst_bdir, bdir, 
				pkg->info->pkgid, pkg->info->version,
				pkg->info->arch);

		return (NOERR);
	}

	else {
		/* malloc failed return error */
		return (ERROR);
	}

}

	
/* pkgadd root packages in template area for client support */
int 
install_client_templates (Package_def * root_pkgs, char * root_bdir, 
			  Product * product, Arch * arch)
{
	char *cl_bdir;
	char *cl_path;
	char entry[MAXPATHLEN+ 1];
	Package_def * cur_pkg;
	REQ_PROPS pkg_parms;
	int	return_stat = NOERR;
	int	size;
	char *astr;
	char *cp;

	if((softfile == NULL) && (opensoft(product) != NOERR))
		return(ERROR);

	for (cur_pkg = root_pkgs ; cur_pkg != NULL; cur_pkg = cur_pkg->next) {

		/* set up base directory for client packages to be spooled to */
		if(bld_bdir(&cl_bdir, root_bdir, cur_pkg, arch) == ERROR) {
#ifdef DEBUG
			write_status("Unable to setup up basedir for clients", 
					(char *)NULL);
#endif
			return(ERROR);
		}
		if(create_dir(cl_bdir) != NOERR)
			return(ERROR);
		setup_for_spool(&pkg_parms);
		if(strncmp(cl_bdir, get_inst_bdir(), 2) == 0)
			cl_path = &(cl_bdir[strlen(get_inst_bdir())]);
		else
			cl_path = cl_bdir;
		set_spool(&pkg_parms, cl_path);
		if(add_pkg(cur_pkg, pkg_parms, product->pkgdir) == ERROR) {
#ifdef DEBUG
			write_status("Spool of package for server failed", 
					(char *)NULL);
#endif
			return(ERROR);
		}

		for(astr = cur_pkg->info->arch; astr != NULL; astr = cp) {
			if(cp = (char*)strchr(astr, ','))
				*cp = '\0';

			/* SPOOLED_ROOT=<inst_arch>.<impl_arch>:/path */
			sprintf(entry, "SPOOLED_ROOT=%s:%s", astr, cl_path);
			strcat(entry, "\n");
			fprintf(softfile, entry);

                	/* ROOT=<inst_arch.impl_arch><pkg>,<size>,<version> */
			size = (int) ((cur_pkg->info->reqd_in_root + 
		   			cur_pkg->info->reqd_in_usr + 
					cur_pkg->info->reqd_in_opt + 
					cur_pkg->info->reqd_in_var + 
					cur_pkg->info->reqd_in_export + 
					cur_pkg->info->reqd_in_usrown) / KBYTE);
			sprintf(entry, "ROOT=%s:%s,%d,%s\n", astr, 
			cur_pkg->info->pkgid, size, cur_pkg->info->version);
			fprintf(softfile, entry);

			if(cp) {
				*cp = ',';
				cp++;
			}
		}
	}
	return (NOERR);
}



