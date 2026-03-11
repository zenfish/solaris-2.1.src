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

#ident	"@(#)install_setup.c 1.7 92/08/26"

#include <stdio.h>
#include <string.h>
#include <sys/param.h>
#include <locale.h>

#include "software.h"
#include "disk.h"
#include "filesys.h"
#include "install.h"

Package_def	*pkg;
extern char cur_basedir[];
static char*		basedir;

int 
create_pkg_list(Node * package)
{
	static Package_def ** tmp;
	Arch * ap;
	Node * tnp;
#define         p_data  ((Modinfo *) package->data)
#define         t_data  ((Modinfo *) tnp->data)

	if (pkg == NULL)
		tmp = &pkg;

	if((*tmp = (Package_def *)malloc(sizeof(Package_def))) == NULL)
		return(ERROR);

	(*tmp)->info = p_data;
	(*tmp)->next = NULL;

	/* mark required packages as selected */
	if ((*tmp)->info->mclass == REQUIRED)
		(*tmp)->info->status = SELECTED;

	/* deselect all non-root packages for dataless installs */
	if((get_machinetype() == DATALESS) && 
				((*tmp)->info->sunw_ptype != PTYPE_ROOT)) 
		(*tmp)->info->status = UNSELECTED;


	tmp = &((*tmp)->next);

	if (!p_data->arch_specific) {
		if(strcmp(p_data->arch, "sparc") == 0) {
			free((char *) p_data->arch);
			p_data->arch = xstrdup("sparc.all");
		}
		if(strcmp(p_data->arch, "all") == 0) {
			free((char *) p_data->arch);
			p_data->arch = xstrdup("all.all");
		}
		if(strcmp(p_data->arch, " ") == 0) {
			free((char *) p_data->arch);
			p_data->arch = xstrdup("all.all");
		}
	}
	/*
	 * figure out if we need to do any other architecture specific files.
	 * only worry about this if we're a server and the package is 
	 * architecture specific.
	 */  
	if (get_machinetype() == SERVER && p_data->arch_specific && p_data->status) {
		for (ap = get_all_arches(); ap; ap = ap->next) {
			if(!ap->selected || 
				!strcmp(ap->arch, (char*)get_default_arch())) 
				continue;
			for (tnp = p_data->instances; tnp; tnp = tnp->next) {
				if (!strcmp(t_data->arch, ap->arch)){
					/* add to the package chain */
					if((*tmp = (Package_def *) malloc
						(sizeof(Package_def))) == NULL)
						return(ERROR);
					(*tmp)->info = t_data;
					(*tmp)->next = NULL;
					(*tmp)->info->status = SELECTED;
					tmp = &((*tmp)->next);
					break;
				}
			}
		}
	}    
#undef p_data
#undef t_data
}


void
si_installation()
{
	struct disk * disks;

	Product	*product = get_current_product();
	pkg = NULL;

	/* cleanup from previous install */
	if (cleanup_from_prev_inst() != 0) {
		printf(gettext("Unable to cleanup from previous install\n"));
		exit_to_sh();
	}

	printf(gettext("Beginning system installation\n"));
	walklist(product->packages, create_pkg_list);

	product->next == NULL;
	product->pkgs = pkg;

	disks = find_disks();
	ibe_sm(product, get_all_arches(), disks, cfs, 0);

}

char*
get_inst_bdir()
{
	return(basedir);
}

void
set_inst_bdir(char* bdir)
{
	basedir = bdir;
}



/* setup for initial install only */
int
build_admin( Admin_file * admin)
{
	static char basedir[MAXPATHLEN+1] = "";

	/* verify admin is valid */
	if (admin == NULL)
		return(ERROR);

	/* if the basedir hasn't changed, return success */
	if((admin->basedir != NULL) && (!strcmp(admin->basedir, basedir)))
		return(NOERR);
	
	/* create and save admin file */
	if(admin_write(admin_file((char *)NULL), admin))
		return(ERROR);
	if(admin->basedir != NULL)
		strcpy(basedir, admin->basedir);

	return(NOERR);

}

void
setup_admin_file(Admin_file * admin)
{
	static char nocheck[10] = "nocheck";
	static char unique[10] = "unique";
	static char quit[10] = "quit";
	static char blank[3] = " ";

	admin->mail = blank;
	admin->instance = unique;
	admin->partial = nocheck;
	admin->runlevel = nocheck;
	admin->idepend = nocheck;
	admin->rdepend = quit;
	admin->space = nocheck;
	admin->setuid = nocheck;
	admin->action = nocheck;
	admin->conflict = nocheck;
	admin->basedir = blank;
}

void
setup_pkg_params(REQ_PROPS * pkg_parms)
{
	static char nocheck[20] = "nocheck";

	pkg_parms->silent = 1;
	pkg_parms->checksum = 1;
	pkg_parms->interactive = 1;
	pkg_parms->spool = NULL;
	pkg_parms->admin_file = (char *)admin_file(NULL);
	pkg_parms->basedir = get_inst_bdir();

}

void
set_basedir(Admin_file * admin, char * basedir)
{
	admin->basedir = basedir;
}


void
setup_for_spool(REQ_PROPS * pkg_parms)
{
	static char spool[MAXPATHLEN] = "/";

	pkg_parms->silent = 0;
	pkg_parms->checksum = 1;
	pkg_parms->interactive = 1;
	pkg_parms->spool = spool;
	pkg_parms->admin_file = NULL;
	pkg_parms->basedir = get_inst_bdir();
}

void
set_spool(REQ_PROPS * pkg_parms, char * spool)
{
	pkg_parms->spool = spool;
}
