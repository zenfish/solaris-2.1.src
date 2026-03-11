/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*LINTLIBRARY*/
#ident	"@(#)eptstat.c	1.6	92/07/14 SMI"	/* SVr4.0 1.4.1.1	*/

#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#ifdef SUNOS41
#include <mntent.h>
#else
#include <sys/mnttab.h>
#include <sys/mntent.h>
#endif
#include <pkgstrct.h>
#include <pkginfo.h>
#include <limits.h>
#include <locale.h>
#include "install.h"

int	otherstoo;
int	usedbycore;
char	*useclass;
int	pkg_admin_server = 0;

int	nfsys = 0;
int	rootfsys = 0;

struct fstable	table[NFSYS];

#define ERR_MEMORY	"memory allocation failure, errno=%d"
#define	PKGDBROOT	"/var/sadm"

#ifdef SUNOS41
#define	MOUNT_TABLE	MOUNTED
#define	MNTTYPE_RFS	"rfs"
#define mnt_special	mnt_fsname
#define	mnt_mountp	mnt_dir
#define	mnt_fstype	mnt_type
#define	mnt_mntopts	mnt_opts
#define mnttab		mntent
#else
#define	setmntent	fopen
#define endmntent	fclose
#define	MOUNT_TABLE	MNTTAB
#endif

extern int	errno;

extern void	*calloc();
extern void	progerr(),
		quit(),
		free();

static int	fsyscmp();


struct pinfo *
eptstat(entry, pkg, c)
struct cfent *entry;
char	*pkg;
char	c;
{
	struct pinfo *pinfo, *last, *me, *myparent;

	usedbycore = otherstoo = 0;
	useclass = entry->pkg_class;

	me = myparent = last = (struct pinfo *)0;
	for(pinfo=entry->pinfo; pinfo; pinfo=pinfo->next) {
		if(!strcmp(pkg, pinfo->pkg)) {
			if(*pinfo->aclass)
				useclass = pinfo->aclass;
			myparent = last;
			me = pinfo;
		} else
			otherstoo++;
		if(!strcmp(COREPKG, pinfo->pkg))
			usedbycore++;
		last = pinfo;
	}

	if(c) {
		/* use a delete/add strategy to keep package list
		 * ordered by modification time
		 */
		if(me) {
			/* remove from list first */
			if(myparent)
				myparent->next = me->next;
			else
				entry->pinfo = me->next;
			if(me == last)
				last = myparent;
			entry->npkgs--;
			/* leave 'me' around until later! */
		}
		if((c != '@') && (me || (c != '-'))) {
			/* need to add onto end */
			entry->npkgs++;
			if(me == NULL) {
				me = (struct pinfo *)calloc(1, 
					sizeof(struct pinfo));
				if(me == NULL) {
					progerr(gettext(ERR_MEMORY), errno);
					quit(99);
				}
			} else {
				me->next = (struct pinfo *)NULL;
				if(entry->npkgs == 1) {
					if(me->aclass[0])
						(void) strcpy(entry->pkg_class, 
							me->aclass);
					useclass = entry->pkg_class;
				} else
					useclass = me->aclass;
			}
			(void) strncpy(me->pkg, pkg, PKGSIZ);

			/*
			 * Only change status for local objects.  Need
			 * to maintain "shared" status for objects that
			 * are provided from a server.
			 */
			if (me->status != '%')
				me->status = ((c == '#') ? '\0' : c);

			if(last)
				last->next = me; /* add to end */
			else
				entry->pinfo = me; /* only item */
		} else {
			/* just wanted to remove this package from list */
			if(me) {
				free(me);
				me = (struct pinfo *) 0;
			}
		}
	}
	return(me);
}





/*
 * Utilities for getting filesystem information from the mount table.
 *
 * Note: vanilla SVr4 code (pkginstall/dockspace.c) used the output from
 * popen() on the "/etc/mount" command.  However, we need to get more
 * information about mounted filesystems, so we use the C interfaces to
 * the mount table, which also happens to be much faster than running
 * another process.  Since several of the pkg commands need access to the
 * the code has been placed here, to be included in the libinst library.
 */


/*
 * get_mntinfo - get the mount table
 */
get_mntinfo()
{
	FILE		*pp;
	struct mnttab	*mt;
	char		*p;

	pp = setmntent(MOUNT_TABLE, "r");
	if (pp == NULL) {
		progerr(gettext("unable to open mount table %s"), MOUNT_TABLE);
		return(-1);
	}

	nfsys = 0;
#ifdef SUNOS41
	while ((mt = getmntent(pp)) != NULL) {
#else
	mt = (struct mnttab *)malloc(sizeof (struct mnttab));
	while (!getmntent(pp, mt)) {
#endif
		if(!strcmp(mt->mnt_mountp, "/"))
			rootfsys = nfsys;

		(void) strcpy(table[nfsys].name, mt->mnt_mountp);
		(void) strcpy(table[nfsys].fstype, mt->mnt_fstype);
		(void) strcpy(table[nfsys].remote_name, mt->mnt_special);
		if (strstr(mt->mnt_mntopts, MNTOPT_RO) == NULL)
			table[nfsys].writeable = 1;
		else
			table[nfsys].writeable = 0;

		/*
		 * Check to see if we are processing this pkg from
		 * a server for a client machine.  We determine this
		 * based on whether or not a filesystem is mounted
		 * on top of the server's /var/sadm.
		 */
		if (!pkg_admin_server) {
			if ((p = strstr(mt->mnt_mountp, PKGDBROOT)) != NULL)
				if (!strcmp(p, PKGDBROOT))
					pkg_admin_server = 1;
		}

		nfsys++;
	}

	endmntent(pp);
#ifndef SUNOS41
	free(mt);
#endif
}



/*
 * fsys - given a path, return the table index of the filesystem
 *	  the file resides on.
 *	(Lifted from vanilla SVr4 code, from pkginstall/dockspace.c)
 */
int
fsys(path)
char *path;
{
	register int i;
	int n, level, found;

	found = rootfsys;
	level = 0;
	for(i=0; i < nfsys; i++) {
		if(i == rootfsys)
			continue;
		if(n = fsyscmp(table[i].name, path)) {
			if(n > level) {
				level = n;
				found = i;
			}
		}
	}
	return(found);
}


/*
 * fsyscmp - determine if a given path is on a given filesystem.
 *	(Lifted from vanilla SVr4 code, from cmd/pkginstall/dockspace.c)
 */
static int
fsyscmp(fsystem, path)
char *fsystem, *path;
{
	int level;

	level = 0;
	while(*fsystem) {
		if(*fsystem != *path)
			break;
		if(*fsystem++ == '/')
			level++;
		path++;
	}
	if((*fsystem != '\0') || (*path && (*path != '/')))
		return(0);
	return(level);
}



/*
 * is_fs_writeable - given a filesystem table index, return 1
 *	is it's writeable, 0 if read-only.
 */
int
is_fs_writeable(n)
int	n;
{
	return (table[n].writeable);
}



/*
 * is_remote_fs - given a filesystem table index, return 1
 *	if it's a remote filesystem, 0 if local.
 *
 *	Note: we treat loopback mounts as remote filesystems.
 *	That is, anything that's not "pure" UFS is considered
 *	to be remote.
 */
int
is_remote_fs(n)
int	n;
{
	if (!strcmp(table[n].fstype, MNTTYPE_NFS) ||
	    !strcmp(table[n].fstype, MNTTYPE_RFS) ||
	    !strcmp(table[n].fstype, MNTTYPE_LO))
		return (1);
	return (0);
}


/*
 * get_remote_path - given a filesystem table index, return the
 *	path of the filesystem on the remote system.  Otherwise,
 *	return NULL if it's a local filesystem.
 */
char *
get_remote_path(n)
int	n;
{
	char	*p;

	if (!is_remote_fs(n))
		return (NULL);	/* local */
	p = strchr(table[n].remote_name, ':');
	if (!p)
		p = table[n].remote_name;	/* Loopback */
	else
		p++;	/* remote */
	return (p);
}


/*
 * get_mount_point - given a filesystem table index, return the
 *	path of the mount point.  Otherwise,
 *	return NULL if it's a local filesystem.
 */
char *
get_mount_point(n)
int	n;
{
	if (!is_remote_fs(n))
		return (NULL);	/* local */
	return (table[n].name);
}
