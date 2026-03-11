/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident	"@(#)software.c 1.14 92/04/27"

#include "software.h"
#include "admin.h"
#include "ui.h"

#include <time.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/time.h>
#include <signal.h>
#include <string.h>

int	notinstalled;		/* number modules selected but not installed */
int	notremoved;		/* ditto for removal */

#ifdef __STDC__
static int doinstall(Module *);
static int doremove(Module *);
#ifdef notdef
static int install_pkg(Module *);
static int remove_pkg(Module *);
#endif
/*
 * XXX broken header files
 */
extern int select(int, fd_set *, fd_set *, fd_set *, struct timeval *);
#else
static int doinstall();
static int doremove();
#ifdef notdef
static int install_pkg();
static int remove_pkg();
#endif
#endif

/*
 * Exported names:
 *
 * install_software() is the function which actually goes off and installs
 * the selected software.
 *
 * remove_software() is the function which removes the selected software
 *
 */

static int
doinstall(mod)
	Module	*mod;
{
	char    *prod_dir;
	int	status = 0;

	if (mod->type == PACKAGE)
		status = pkg_exec(mod, INSTALL);
	else {
		if (mod->install == (File *)0) {
			asktoproceed(
			    "Sorry, I don't know how to install %s\n",
				mod->full_name);
			mod->refcnt = 0;
			LOAD(mod->status);
			DESELECT(mod->status);
			return (-1);
		}
		if (mod->parent)
			prod_dir = mod->parent->ml_data->dir_name;
		else
			prod_dir = (char *)0;
		status = runfile(mod->install,
			mod->media->med_dir,	/* media directory */
			prod_dir,		/* top-level product */
			mod->dir_name);		/* component directory */
	}

	if (status == 0) {
#ifdef DEBUG
		if (mod->refcnt != 1)
			asktoproceed("refcnt for %s = %d\n",
				mod->short_name, mod->refcnt);
#endif
		mod->refcnt = 0;
		DESELECT(mod->status);
	}
	return (status);
}

static int
doremove(mod)
	Module	*mod;
{
	Module	*avail;
	Node	*tnode;
	int	status;

	if (mod->type == PACKAGE)
		status = pkg_exec(mod, REMOVE);
	else {
		asktoproceed(
	    "Removal of 4.x unbundled software is not supported\n");
		return (-1);
	}

	if (status == 0) {
		/*
		 * This is somewhat unnecessary since
		 * we'll be rebuilding the installed
		 * list soon...
		 */
		mod->refcnt = 0;
		UNLOAD(mod->status);

		tnode = findnode(avail_mods, mod->hash_name);
		if (tnode) {
			avail = (Module *)tnode->data;
			if (ISLOADED(avail->status))
				UNLOAD(avail->status);
		}
	} else {
		asktoproceed("Removal of %s failed, status %d\n",
			mod->full_name, status);
	}

#ifdef notdef
	if (info->type == CLUSTER) {
		for (pkg = mod->mod_sub; pkg; pkg = pkg->mod_next) {
			info->refcnt = 0;
			UNLOAD(info->status);	/* XXX demo only */
		}
	}
#endif
	return (status);
}

void
#ifdef __STDC__
install_software(void)
#else
install_software()
#endif
{
	Media	*m, *loaded;
	Modlist	*mlp;
	char	*adminfile;
	Admin	tmpadmin;

	/*
	 * Get current admin parameters, get current
	 * admin file name and save for later, make
	 * new [temporary] admin file and install as
	 * current file.
	 */
	admin_get(&tmpadmin);
	adminfile = admin_tmp(&tmpadmin);
	(void) admin_file(adminfile);

	tty_mode();

	for (m = avail_media; m; m = m->med_next) {
		if (m->med_contents == (Modlist *)0)
			continue;
		/*
		 * Make sure something on this media is
		 * selected for installation before we
		 * go through the mount/load process.
		 */
		for (mlp = m->med_contents; mlp; mlp = mlp->ml_next)
			if (ISSELECTED(mlp->ml_data->status))
				break;
		if (mlp == (Modlist *)0)
			continue;		/* nothing selected */
		if (m->med_type == CDROM) {
			scr_mode();	/* handle mount protocol in curses */
			loaded = mount_media(m->med_type,
			    m->med_host, m->med_device,
			    m->med_dir, m->med_volume, m->med_basedir,
			    m->med_contents->ml_data->full_name);
			if (loaded != m) {
				asktoproceed(
	"By not mounting this CD-ROM at the present time, you are electing to\n\
skip installation of the software on this disk.  This software will\n\
remain selected and you may install it later if you wish.\n");
				continue;
			} else
				msg(1, (char *)0);	/* clear last msg */
		}
		tty_mode();
		/*
		 * TODO: we run one pkgadd command per package
		 * at the moment.  In the future, should probably
		 * run one per group of packages with the same
		 * basedir (per media, of course) and check for
		 * successful installation by looking in /var/sadm.
		 */
		for (mlp = m->med_contents; mlp; mlp = mlp->ml_next)
			if (ISSELECTED(mlp->ml_data->status))
				if (doinstall(mlp->ml_data) == 0 ||
				    mlp->ml_data->type == UNBUNDLED_4X)
					notinstalled--;	/* XXX */
	}

	msg(1, "Re-initializing list of installed software\n");

	/*
	 * Blow away the old installed software list
	 * (including any removal selections not yet
	 * satisfied) and re-read /var/sadm/pkg
	 */
	notremoved = 0;
	clear_installed(thishost);
	(void) load_installed(thishost);

	(void) unlink(adminfile);

	scr_mode();	/* back to curses */
}

void
#ifdef __STDC__
remove_software(void)
#else
remove_software()
#endif
{
	Media	*m;
	Modlist	*mlp;
	char	*adminfile;
	Admin	tmpadmin;

	/*
	 * Get current admin parameters, get current
	 * admin file name and save for later, make
	 * new [temporary] admin file and install as
	 * current file.
	 */
	admin_get(&tmpadmin);
	adminfile = admin_tmp(&tmpadmin);
	(void) admin_file(adminfile);

	tty_mode();

	for (m = inst_media; m; m = m->med_next) {
		/*
		 * TODO: we run one pkgrm command per package
		 * at the moment.  In the future, should probably
		 * run one per group of packages with the same
		 * basedir (per media, of course) and check for
		 * successful removal by looking in /var/sadm.
		 */
		for (mlp = m->med_contents; mlp; mlp = mlp->ml_next) {
			if (ISSELECTED(mlp->ml_data->status) &&
			    doremove(mlp->ml_data) == 0)
				notremoved--;	/* XXX */
		}
	}
	/*
	 * Re-read /var/sadm/pkg
	 */
	msg(1, "Re-initializing list of installed software\n");
	notremoved = 0;			/* clear removal list */
	clear_installed(thishost);
	(void) load_installed(thishost);

	(void) unlink(adminfile);

	scr_mode();
}
