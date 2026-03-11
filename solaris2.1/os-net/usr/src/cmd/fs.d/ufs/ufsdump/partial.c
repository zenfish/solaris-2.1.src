#ident	"@(#)partial.c	1.11	92/07/14 SMI"

/*
 * Copyright (c) 1989 by Sun Microsystems, Inc.
 */

#include "dump.h"
#include <ftw.h>
#ifdef USG
#include <sys/mnttab.h>
#define	setmntent	fopen
#define	endmntent	fclose
#define	mntent		mnttab
#define	mnt_fsname	mnt_special
#define	mnt_dir		mnt_mountp
#define	mnt_type	mnt_fstype
#define	MNTTYPE_42	"ufs"
#define	MNTINFO_DEV	"dev"
#define	MOUNTED		MNTTAB
#else
#include <mntent.h>
#endif

static dev_t blockdev;
static int partial;

extern int errno;

static dev_t devfromopts();
static int ftw_mark();
#ifndef USG
static char *strerror();
#endif

#ifdef USG
static struct mnttab *
mygetmntent(f)
	FILE *f;
{
	static struct mnttab mt;

	if (getmntent(f, &mt) == 0)
		return (&mt);
	return (NULL);
}

#define	lftw(a, b, c)	nftw((a), (b), (c), FTW_PHYS|FTW_MOUNT)
#else
#define	mygetmntent	getmntent
#endif

partial_check()
{
	FILE *mounted;
	struct mntent *mnt;
	struct stat st;

	if (stat(disk, &st) < 0 ||
		(st.st_mode & S_IFMT) == S_IFCHR ||
		(st.st_mode & S_IFMT) == S_IFBLK)
		return;

	blockdev = st.st_dev;

	if ((mounted = setmntent(MOUNTED, "r")) == NULL) {
		msg("can't open %s\n", MOUNTED);
		dumpabort();
		/* NOTREACHED */
	}
	while ((mnt = mygetmntent(mounted)) != NULL) {
		if (strcmp(mnt->mnt_type, MNTTYPE_42) != 0)
			continue;
		st.st_dev = devfromopts(mnt);
		if (st.st_dev == NODEV &&
		    stat(mnt->mnt_dir, &st) < 0)
			continue;
		if (blockdev == st.st_dev) {
			disk = rawname(mnt->mnt_fsname);
			(void) endmntent(mounted);

			partial = 1;
			incno = '0';
			uflag = 0;
			return;
		}
	}
	(void) endmntent(mounted);
	msg("%s is not on a locally mounted filesystem\n", disk);
	dumpabort();
	/* NOTREACHED */
}

/*
 *  The device id for the mount should be available in
 *  the mount option string as "dev=%04x".  If it's there
 *  extract the device id and avoid having to stat.
 */
static dev_t
devfromopts(mnt)
	struct mntent *mnt;
{
	char *str;
	extern long strtol();

	str = hasmntopt(mnt, MNTINFO_DEV);
	if (str != NULL && (str = strchr(str, '=')))
		return ((dev_t)strtol(str + 1, (char **)NULL, 16));

	return (NODEV);
}

partial_mark(argc, argv)
	int argc;
	char *argv[];
{
	char *path;
	struct stat st;

	if (partial == 0)
		return 1;

	while (--argc >= 0) {
		path = *argv++;

		if (stat(path, &st) < 0 ||
			st.st_dev != blockdev) {
			msg("%s is not on device %s\n",
				path, disk);
			dumpabort();
		}

		if (mark_root(blockdev, path)) {
			msg("Cannot find filesystem mount point for %s\n",
 				path);
			dumpabort();
		}

		if (lftw(path, ftw_mark, getdtablesize() / 2) < 0) {
			msg("Error in ftw (%s)\n", strerror(errno));
			dumpabort();
		}
	}

	return 0;
}

/* mark directories between target and root */
static
mark_root(dev, path)
	dev_t dev;
	char *path;
{
	struct stat st;
	char dotdot[MAXPATHLEN + 16];
	char *slash;

	strcpy(dotdot, path);

	if (stat(dotdot, &st) < 0)
		return 1;

	/* if target is a regular file, find directory */
	if ((st.st_mode & S_IFMT) != S_IFDIR)
		if (slash = strrchr(dotdot, '/'))
			/* "/file" -> "/" */
			if (slash == dotdot)
				slash[1] = 0;
			/* "dir/file" -> "dir" */
			else
				slash[0] = 0;
		else
			/* "file" -> "." */
			strcpy(dotdot, ".");

	/* keep marking parent until we hit mount point */
	do {
		if (stat(dotdot, &st) < 0 ||
			(st.st_mode & S_IFMT) != S_IFDIR ||
			st.st_dev != dev)
			return 1;
		markino(st.st_ino);
		strcat(dotdot, "/..");
	} while (st.st_ino != 2);

	return 0;
}

/*ARGSUSED*/
static
ftw_mark(name, st, flag)
	char *name;
	struct stat *st;
	int flag;
{
	if (flag != FTW_NS)
		markino(st->st_ino);

	return 0;
}

static
markino(i)
	ino_t i;
{
	struct dinode *dp;

	dp = getino(ino = i);
	mark(dp);
}

#ifndef USG
static char *
strerror(err)
	int err;
{
	extern int sys_nerr;
	extern char *sys_errlist[];

	static char errmsg[32];

	if (err >= 0 && err < sys_nerr)
		return sys_errlist[sys_nerr];

	(void) sprintf(errmsg, "Error %d", err);
	return errmsg;
}
#endif
