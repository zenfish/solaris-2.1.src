/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident  "@(#)select.c 1.2 92/07/30"

#include "software.h"
#include <string.h>
#include <time.h>
#ifndef SVR4
#include <memory.h>
#endif

/*
 * local definitions
 */
#ifdef __STDC__
static int calc_inst_space(Node *, caddr_t);
static int calc_rm_space(Node *, caddr_t);
static void mark_submodules(Modlist *, int, Function);
static void dopkgdir(Module *);
#else
static int calc_inst_space();
static int calc_rm_space();
static void mark_submodules();
static void dopkgdir();
#endif

int
incluster(mod, cluster)
	Module	 *mod;
	Module	 *cluster;
{
	register Modlist *pp;

	if (cluster) {
		for (pp = mod->parent; pp; pp = pp->ml_next) {
			if (pp->ml_data == cluster)
				break;
		}
		/*
		 * Doing cluster expansion -- return "skip" if
		 * not claimed by any cluster or by this cluster
		 */
		if (pp == (Modlist *)0)
			return (0);
	} else if (mod->parent != (Modlist *)0)
		/*
		 * Not doing cluster expansion -- return
		 * "skip" if module claimed by any cluster
		 */
		return (0);
	return (1);
}

FSlist *
update_space_usage(host, func)
	char	*host;
	Function func;
{
	FSlist	*fslist;
	Media	*m;

	/*
	 * used to track space as modules selected/deselected
	 * got very hard to keep from counting packages multiple times
	 * traversing the list of packages each time is probably slower
	 * but it's guaranteed to be correct in its sums.
	 */
	fslist = update_fs_list();
	if (func == INSTALL) {
		for (m = avail_media; m != (Media *)0; m = m->med_next)
			(void) walklist(
			    m->med_hash, calc_inst_space, (caddr_t)fslist);
	}
	else if (func == REMOVE) {
		m = find_media(INSTALLED, host,
			(char *)0, (char *)0, (char *)0);
		if (m)
			(void) walklist(m->med_hash,
			    calc_rm_space, (caddr_t)fslist);
	}
	return (fslist);
}

static int
calc_inst_space(tnode, data)
	Node	*tnode;
	caddr_t	data;
{
	/*LINTED [alignment ok]*/
	FSlist	*fslist = (FSlist *)data;
	register int i;
	Module	*mod = (Module *)tnode->data;
	int	basei, mounti;

	/*
	 * Don't count "aliases" -- only count the entry that
	 * matches the directory name on the source media.
	 */
	if (strcmp(tnode->key, mod->dir_name))
		return (0);

	basei = fsindex(mod->instdir, REAL_MP);

	if ((mod->refcnt || mod->class == REQUIRED) && mod->type != CLUSTER) {
		/*
		 * add req'd space for this package (in KB)
		 * to running total
		 */
		for (i = 0; i < FS_MAX; i++) {
			/*
			 * Get index of f/s mount point
			 */
			if (fslist[i].fs_index != FS_MNTP)
				mounti = fslist[i].fs_index;
			else
				mounti = i;
			/*
			 * Update mount point total
			 */
			fslist[mounti].fs_used += mod->reqd[ABS][i];
			fslist[mounti].fs_free -= mod->reqd[ABS][i];
			/*
			 * Get index of basedir f/s mount point,
			 * if not installing relative to root.
			 * XXX What happens if /usr/openwin is a
			 * mount point and basedir is /usr?
			 */
			if (strcmp(mod->instdir, "/") != 0) {
				/*
				 * Hack for /usr/openwin
				 * XXX Need to test this
				 */
				if (i == FS_USROWN &&
				    fslist[FS_USROWN].fs_index == FS_MNTP &&
				    strcmp(mod->instdir, "/usr") == 0)
					mounti = FS_USROWN;
				else if (fslist[basei].fs_index != FS_MNTP)
					mounti = fslist[basei].fs_index;
				else
					mounti = basei;
			}
			/*
			 * Update total for mount point of reloc f/s
			 */
			fslist[mounti].fs_used += mod->reqd[REL][i];
			fslist[mounti].fs_free -= mod->reqd[REL][i];
		}
	}
	return (0);
}

static int
calc_rm_space(tnode, data)
	Node	*tnode;
	caddr_t	data;
{
	/*LINTED [alignment ok]*/
	FSlist	*fslist = (FSlist *)data;
	register int i;
	Module	*mod = (Module *)tnode->data;
	int	basei, mounti;

	/*
	 * Don't count "aliases" -- only count the
	 * entry that matches the installed name.
	 */
	if (strcmp(tnode->key, mod->dir_name))
		return (0);

	basei = fsindex(mod->basedir, REAL_MP);

	if (mod->refcnt && mod->type != CLUSTER) {
		/*
		 * subtract space that would be freed by removing
		 * this package (in KB) from running total
		 */
		for (i = 0; i < FS_MAX; i++) {
			/*
			 * Skip [unused] file systems for
			 * which we have no information
			 */
			if (fslist[i].fs_used == -1 || fslist[i].fs_free == -1)
				continue;
			/*
			 * Get index of f/s mount point
			 */
			if (fslist[i].fs_index != FS_MNTP)
				mounti = fslist[i].fs_index;
			else
				mounti = i;
			/*
			 * Update mount point total
			 */
			fslist[mounti].fs_used -= mod->reqd[ABS][i];
			fslist[mounti].fs_free += mod->reqd[ABS][i];
			/*
			 * Get index of basedir f/s mount point,
			 * if not installing relative to root.
			 * XXX What happens if /usr/openwin is a
			 * mount point and basedir is /usr?
			 */
			if (strcmp(mod->instdir, "/") != 0) {
				/*
				 * Hack for /usr/openwin
				 * XXX Need to test this
				 */
				if (i == FS_USROWN &&
				    fslist[FS_USROWN].fs_index == FS_MNTP &&
				    strcmp(mod->instdir, "/usr") == 0)
					mounti = FS_USROWN;
				else if (fslist[basei].fs_index != FS_MNTP)
					mounti = fslist[basei].fs_index;
				else
					mounti = basei;
			}
			/*
			 * Update total for mount point of reloc f/s
			 */
			fslist[mounti].fs_used -= mod->reqd[REL][i];
			fslist[mounti].fs_free += mod->reqd[REL][i];
			if (fslist[mounti].fs_used < 0)
				fslist[mounti].fs_used = 0;
		}
	}
	return (0);
}

void
calc_cluster_space(clu, mod)
	Module	*clu;	/* cluster whose total we're calculating */
	Module	*mod;	/* current module we're examining (recursion) */
{
	register int i;
	Modlist	*mlp;
	Module	*mp;
	time_t	gen;

	if (clu == mod)	{ /* top level of recursion */
		(void) memset((char *)clu->reqd, 0, sizeof (clu->reqd));
		/*
		 * Mark packages as not counted
		 * We only want to count pkgs once
		 */
		for (mlp = mod->component; mlp; mlp = mlp->ml_next)
			mlp->ml_data->gen = 0;
		(void) time(&gen);
	}
	for (mlp = mod->component; mlp; mlp = mlp->ml_next) {
		mp = mlp->ml_data;
		if (mp->type == CLUSTER)
			calc_cluster_space(clu, mp);
		else if (mp->type == PACKAGE && mp->gen != gen) {
			if (strcmp(mp->instdir, "/") == 0) {
				for (i = 0; i < FS_MAX; i++) {
					clu->reqd[ABS][i] += mp->reqd[ABS][i];
					clu->reqd[ABS][i] += mp->reqd[REL][i];
				}
			} else {
				for (i = 0; i < FS_MAX; i++) {
					clu->reqd[ABS][i] += mp->reqd[ABS][i];
					clu->reqd[ABS][mp->basei] +=
						mp->reqd[REL][i];
				}
			}
			mp->gen = gen;	/* mark as counted */
		}
	}
}

int
toggle_module(mod, func)
	Module	*mod;
	Function func;
{
	/*
	 * mark module as SELECTED or UNSELECTED
	 * update reference counter if already selected...
	 *
	 * don't like the select/deselect semantics for sub-modules
	 * non-intuitive when one module is selected and several
	 * others also show up as selected...
	 */
	if (mod->class != REQUIRED) {
		if (ISSELECTED(mod->status))
			/*
			 * if explicitly deselecting a package,
			 * set refcnt to 0.
			 */
			if (mod->type == PACKAGE)
				mod->refcnt = 0;
			else
				mod->refcnt -= 1; /* module still selected */
		else {
			if (mod->refcnt == 0) {
				if (func == INSTALL)
					notinstalled++;
				else
					notremoved++;
			}
			SELECT(mod->status);
			mod->refcnt += 1;
		}

		if (mod->refcnt == 0) {
			if (ISSELECTED(mod->status)) {
				if (func == INSTALL)
					notinstalled--;
				else
					notremoved--;
			}
			DESELECT(mod->status);
		}
	}
	/*
	 * mark all subclusters with the same status as their parent
	 */
	if (mod->type == CLUSTER)
		mark_submodules(mod->component, mod->status, func);

	return (mod->status);
}

/*
 * all required packages are in a single module.
 * however, other modules may include required packages
 * those packages must still show up as required...
 * and marked selected
 */

static void
mark_submodules(first, status, func)
	Modlist	*first;
	int	status;
	Function func;
{
	Modlist	*mlp;
	Module	*mod;

	for (mlp = first; mlp; mlp = mlp->ml_next) {
		mod = mlp->ml_data;
		/*
		 * maintain refcnts for packages and clusters:
		 * select an unselected package/cluster:
		 *	set selected, incr refcnt
		 * select a selected package/cluster:
		 *	incr refcnt
		 * unselect an unselected package/cluster:
		 *	do nothing
		 * unselect a selected package/cluster:
		 *	decr refcnt, if refcnt = 0 set unselected
		 */
		if (mod->class != REQUIRED)
			if (ISSELECTED(status)) {
				if (mod->refcnt == 0) {
					if (func == INSTALL)
						notinstalled++;
					else
						notremoved++;
				}
				mod->refcnt += 1;
				SELECT(mod->status);
			} else {
				if (ISSELECTED(mod->status) && mod->refcnt) {
					mod->refcnt -= 1;
					if (mod->refcnt == 0) {
						if (func == INSTALL)
							notinstalled--;
						else
							notremoved--;
						DESELECT(mod->status);
					}
				}
			}

		if (mod->type == CLUSTER)
			mark_submodules(mod->component, status, func);
	}
}

#ifdef notdef
void
set_media_dir(media)
	Media	*media;
{
	Modlist	*mlp;
	Module	*mp;
	int	fsi;

	if (media == (Media *)0)
		return;

	if (media->med_basedir[0]) {
		/*
		 * Media "default" was set
		 */
		fsi = fsindex(media->med_basedir, THEO_MP);
		for (mlp = media->med_contents; mlp; mlp = mlp->ml_next) {
			mp = mlp->ml_data;
			if ((mp->basespec & (BASE_PKG|BASE_PARENT)) == 0)
				mp->instdir = media->med_basedir;
			mp->basei = fsi;
			mp->basespec |= BASE_MEDIA;
		}
	} else {
		/*
		 * Media "default" was removed
		 */
		for (mlp = media->med_contents; mlp; mlp = mlp->ml_next) {
			mp = mlp->ml_data;
			mp->basespec &= ~BASE_MEDIA;
			if ((mp->basespec & BASE_PARENT) == 0)
				mp->instdir = mp->basedir;
			else
				/* XXX */
				mp->instdir = mp->parent->ml_data->basedir;
			mp->basei = fsindex(mp->instdir, THEO_MP);
		}
	}
}
#endif

void
set_pkg_dir(mod)
	Module	*mod;
{
	Modlist	*mlp;
	Module	*mp;
	int	fsi;

	dopkgdir(mod);

	if (mod->basedir[0] != '\0') {
		/*
		 * Cluster "default" was set
		 */
		fsi = fsindex(mod->basedir, THEO_MP);
		for (mlp = mod->component; mlp; mlp = mlp->ml_next) {
			mp = mlp->ml_data;
			mp->basespec |= BASE_PARENT;
			if ((mp->basespec & BASE_PKG) == 0)
				mp->instdir = mod->basedir;
			mp->basei = fsi;
		}
	} else {
		/*
		 * Cluster "default" was removed
		 */
		for (mlp = mod->component; mlp; mlp = mlp->ml_next) {
			mp = mlp->ml_data;
			mp->basespec &= ~BASE_PARENT;
			if (mp->basespec & BASE_PKG)
				mp->instdir = mp->basedir;
			else {
				mp->basespec = BASE_UNSPEC;
				mp->instdir = mp->basedir;
			}
			mp->basei = fsindex(mp->instdir, THEO_MP);
		}
	}

	/*
	 * Recalculate cluster sizes
	 */
	for (mlp = mod->media->med_contents; mlp; mlp = mlp->ml_next)
		if (mlp->ml_data->type == CLUSTER)
			calc_cluster_space(mlp->ml_data, mlp->ml_data);
}

static void
dopkgdir(mod)
	Module	*mod;
{
	Modlist	*mlp;
	Module	*mp;

	if (mod->basedir[0] != '\0') {
		mod->basespec |= BASE_PKG;
		mod->instdir = mod->basedir;
	} else {
		mod->basespec &= ~BASE_PKG;
		for (mlp = mod->parent; mlp; mlp = mlp->ml_next) {
			mp = mlp->ml_data;
			if (mp->basespec & BASE_PKG) {
				mod->basespec |= BASE_PKG;
				mod->instdir = mp->basedir;
				mod->basei = fsindex(mod->instdir, THEO_MP);
				return;
			}
		}
		mod->basespec = BASE_UNSPEC;
		mod->instdir = mod->basedir;
	}
	mod->basei = fsindex(mod->instdir, THEO_MP);
	return;
}
