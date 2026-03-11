/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident  "@(#)disk.c 1.1 92/06/22"

#include "defs.h"
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <sys/param.h>
#ifdef SVR4
#include <sys/statvfs.h>
#else
#include <sys/vfs.h>
#define	statvfs		statfs		/* func and struct */
#define	f_frsize	f_bsize
#endif

static  FSlist fslist[] = {
    {	"/",		"/",		FS_ROOT,	0, 0, 0, 0, 0, },
    {	"/usr",		"/usr",		FS_USR,		0, 0, 0, 0, 0, },
    {	"/opt",		"/opt",		FS_OPT,		0, 0, 0, 0, 0, },
    {	"/var",		"/var",		FS_VAR,		0, 0, 0, 0, 0, },
    {	"/export",	"/export",	FS_EXPORT,	0, 0, 0, 0, 0, },
    {	"/usr/openwin",	"/openwin",	FS_USROWN,	0, 0, 0, 0, 0, },
    {	"",		"",		0,		0, 0, 0, 0, 0, }
};

/*
 * local definitions
 */
#ifdef __STDC__
#else
#endif

/*
 * Initialize list of potential file system mount points with
 * real mount point name, current space usage, and available
 * space totals.
 */
FSlist *
#ifdef __STDC__
init_fs_list(void)
#else
init_fs_list()
#endif
{
	char	newname[MAXPATHLEN];
	char	*name;
	char	*cp;
	FSlist	*sp;
	float	btok;
	int	i, j, n;
	struct statvfs vfs;
	dev_t	devids[FS_MAX];

	for (i = 0, sp = fslist;
	    i < FS_MAX && fslist[i].fs_name[0]; i++, sp++) {
		name = sp->fs_mountp;
		while ((n = statvfs(name, &vfs)) < 0 &&
		    strcmp(name, "/") != 0) {
			/*
			 * Start lopping off components until
			 * we successfully get status.
			 */
			(void) strcpy(newname, name);
			cp = strrchr(newname, '/');
			*cp = '\0';
			name = newname;
			if (name[0] != '/') {
				name[0] = '/';
				name[1] = '\0';
			}
		}
		if (strcmp(name, sp->fs_mountp))
			sp->fs_mountp = xstrdup(name);
#ifdef SVR4
		devids[i] = (dev_t)vfs.f_fsid;
#else
		devids[i] = (dev_t)vfs.f_fsid.val[0];
#endif
		btok = vfs.f_frsize / 1024;
		if (n < 0) {
			sp->fs_free = -1;
			sp->fs_used = -1;
			sp->fs_size = -1;
		} else {
			sp->fs_free = (long)(vfs.f_bavail * btok);
			sp->fs_used =
			    (long)((vfs.f_blocks - vfs.f_bfree) * btok);
			sp->fs_size = (long)(vfs.f_blocks * btok);
		}
		sp->fs_frsize = vfs.f_frsize;
		sp->fs_frshift = 0;
		for (j = 1; j < sp->fs_frsize; j <<= 1)
			sp->fs_frshift++;
	}

	/*
	 * Now figure out the index of the mount point.
	 * We do this so we can tell how f/s data needs
	 * to be combined so that the real mount point's
	 * total is updated and displayed.
	 *
	 * This calculation is pretty inefficient, but
	 * the amount of data we're dealing with is small...
	 */
	for (i = 0; i < FS_MAX && fslist[i].fs_name[0]; i++) {
		for (j = (i + 1); j < FS_MAX && fslist[j].fs_name[0]; j++) {
			if (devids[i] == devids[j])
				fslist[j].fs_index = fslist[i].fs_index;
		}
		if (fslist[i].fs_index == i)
			fslist[i].fs_index = FS_MNTP;
	}
	return (fslist);
}

/*
 * Get new space totals for file systems in
 * file system list.
 */
FSlist *
#ifdef __STDC__
update_fs_list(void)
#else
update_fs_list()
#endif
{
	FSlist *sp;
	float	btok;
	struct statvfs vfs;

	for (sp = fslist; sp->fs_name[0]; sp++) {
		if (sp->fs_index != FS_MNTP ||		/* only do mount pts */
		    statvfs(sp->fs_mountp, &vfs) < 0) {
			sp->fs_free = -1;
			sp->fs_used = -1;
			sp->fs_size = -1;
		} else {
			btok = vfs.f_frsize / 1024;
			sp->fs_free = (long)(vfs.f_bavail * btok);
			sp->fs_used =
				(long)((vfs.f_blocks - vfs.f_bfree) * btok);
			sp->fs_size = (long)(vfs.f_blocks * btok);
		}
	}
	return (fslist);
}

int
fsindex(fname, mode)
	char    *fname;
	int	mode;
{
	FSlist	*sp;
	char    namebuf[MAXPATHLEN];
	char	*cp;

	namebuf[0] = '/';

	cp = fname;
	while (*cp && (*cp == '/' || isspace(*cp)))
		cp++;		/* find first non-space/non-slash */

	(void) sprintf(&namebuf[1], "%.*s", sizeof (namebuf) - 1, cp);

	while (namebuf[0]) {
		for (sp = fslist; sp->fs_mountp[0]; sp++) {
			if (strcmp(namebuf, sp->fs_mountp) == 0) {
				if (mode == THEO_MP || sp->fs_index == FS_MNTP)
					return (sp - fslist);
				return (sp->fs_index);
			}
		}
		/*
		 * Start lopping off components until
		 * we find an exact match or reach the
		 * root.
		 */
		cp = strrchr(namebuf, '/');
		*cp = '\0';
	}
	return (FS_ROOT);
}

void
fsparam(index, sizep, shiftp)
	int	index;
	u_long	*sizep;
	u_long	*shiftp;
{
	*sizep = fslist[index].fs_frsize;
	*shiftp = fslist[index].fs_frshift;
}
