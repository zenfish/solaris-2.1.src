/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)dockspace.c	1.9	92/07/14 SMI"       /* SVr4.0 1.7.1.1 */

#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#ifdef SUNOS41
#include <sys/vfs.h>
#else
#include <sys/statvfs.h>
#endif
#include <sys/param.h>
#include <limits.h>
#include <locale.h>
#include <pkgstrct.h>
#include "install.h"

extern struct cfent
		**eptlist;
extern char	*basedir;
extern char	**class;
extern struct fstable
		table[];
extern int	nfsys;

#define PBLK		512	/* 512 byte "physical" block */
#define LSIZE		256
#define LIM_BFREE	150
#define LIM_FFREE	25
#define WRN_STATVFS	"WARNING: unable to stat filesystem mounted on <%s>"
#define	INDIRECT	10	/*Number of logical blocks before indirection*/

#ifdef SUNOS41
#define	f_frsize	f_bsize
#define	f_favail	f_ffree
#endif

extern char	*strrchr();
extern void	progerr(),
		logerr(),
		mappath(),
		basepath();
extern int	fsys();

static void	warn();
static int	readspace(), readmap(), fsys_stat();
static long	nblk();


int
dockspace(spacefile)
char	*spacefile;
{
	FILE	*pp;
	char	line[LSIZE];
	long	bfree, ffree;
	int	i, error;
	struct mnttab	*mt;

	/* initialize variables */
	for(i=0; i<NFSYS; i++) {
		table[i].bused = 0;
		table[i].fused = 0;
		table[i].bsize = 0;
	}

	error = 0;


	/*
	 * Note!  The code to statvfs each mounted filesystem
	 * has been moved to the function fsys_stat(),
	 * called by readmap() and readspace(), below.
	 * This was done because doing it here caused the
	 * automounter to mount up everything, even filesystems
	 * that the package didn't require.  Not to mention
	 * the performance penalty.  Instead, we will
	 * only statvfs filesystems that the package explicitly
	 * requires, in the routine readmap().
	 *
	 * Also, vanilla SVr4 code used the output from popen()
	 * on the "/etc/mount" command.  However, we need to get more
	 * information about mounted filesystems, so we use the C
	 * interfaces to the mount table, which also happens to be
	 * much faster than running another process.  Since several
	 * of the pkg commands need access to the mount table, this 
	 * code is now in libinst.  However, mount table info is needed
	 * at the time the base directory is determined, so the call
	 * to get the mount table information is in main.c
	 */



	if(readmap(&error) || readspace(spacefile, &error))
		return(-1);

	for(i=0; i < nfsys; ++i) {
		if((!table[i].fused) && (!table[i].bused))
			continue; /* not used by us */
		bfree = (long) table[i].bfree - (long) table[i].bused;
		ffree = (long) table[i].ffree - (long) table[i].fused;
		/* bug id 1091292 */
		if((unsigned long) bfree < (unsigned long) LIM_BFREE) {
			warn("blocks", table[i].name, table[i].bused, 
				table[i].bfree, LIM_BFREE);
			error++;
		}
		/* bug id 1091292 */
		if((unsigned long) ffree < (unsigned long) LIM_FFREE) {
			warn("file nodes", table[i].name, table[i].fused, 
				table[i].ffree, LIM_FFREE);
			error++;
		}
	}
	return(error);
}

static void
warn(type, name, need, avail, limit)
char *type, *name;
ulong need, avail;
int  limit;
{
	logerr("WARNING:");
	logerr("%lu free %s are needed in the %s filesystem,",
		 need, type, name);
	logerr("but only %lu %s are currently available.", avail, type);
	logerr("A minimum limit of %d %s is required.", limit, type);
}


static int
fsys_stat(n)
int	n;	/* index into filesys table */
{
	long	frsize;
#ifdef SUNOS41
	struct statfs statvfsbuf;
#else
	struct statvfs statvfsbuf;
#endif

	/*
	 * This is the code that was in the function dockspace(),
	 * above.  At this point, we know we need information
	 * about a particular filesystem, so we can do the
	 * statvfs() now.  For performance reasons, we only want to
	 * stat the filesystem once, at the first time we need to,
	 * and so we can key on whether or not we have the
	 * block size for that filesystem.
	 */
	if (table[n].bsize != 0)
		return (0);

#ifdef SUNOS41
	if(statfs(table[n].name, &statvfsbuf)) {
#else
	if(statvfs(table[n].name, &statvfsbuf)) {
#endif
		logerr(WRN_STATVFS, table[n].name);
		return (1);
	}

	/*
	 * statvfs returns number of fragment size blocks
	 * so will change this to number of 512 byte blocks
	 */
	table[n].bfree = statvfsbuf.f_bavail;
	frsize = statvfsbuf.f_frsize;
	table[n].bfree *= (((frsize - 1) / PBLK) + 1);
	table[n].ffree = statvfsbuf.f_favail;
	table[n].bsize = statvfsbuf.f_bsize;

	return (0);
}

static int
readmap(error)
int	*error;
{
	struct cfent *ept;
	struct stat statbuf;
	long	blk;
	int	i, n;

	for(i=0; (ept = eptlist[i]) != NULL; i++) {
		if(ept->ftype == 'i')
			continue;

		n = fsys(ept->path);
		if (fsys_stat(n)) {
			(*error)++;
			continue;
		}

		/*
		 * Don't accumulate space requirements on read-only
		 * remote filesystems.
		 */
		if (!is_remote_fs(n) && !table[n].writeable)
			continue;

		if(stat(ept->path, &statbuf)) {
			/* path cannot be accessed */
			table[n].fused++;
			if(strchr("dxlspcb", ept->ftype))
				blk = nblk((long)table[n].bsize,table[n].bsize);
			else if((ept->ftype != 'e') && 
			(ept->cinfo.size != BADCONT))
				blk = nblk(ept->cinfo.size, table[n].bsize);
			else
				blk = 0;
		} else {
			/* path already exists */
			if(strchr("dxlspcb", ept->ftype))
				blk = 0;
			else if((ept->ftype != 'e') && 
			(ept->cinfo.size != BADCONT)) {
				blk = nblk(ept->cinfo.size, table[n].bsize);
				blk -= nblk(statbuf.st_size, table[n].bsize);
				/* negative blocks show room freed, but since
				 * order of installation is uncertain show
				 * 0 blocks usage 
				 */
				if(blk < 0)
					blk = 0;
			} else
				blk = 0;
		}
		table[n].bused += blk;
	}
	return(0);
}

static long 
nblk(size, bsize)
long	size;
ulong	bsize;
{
	long	tot, count, count1, d_indirect, t_indirect, ind;

	if(size == 0)
		return(1);

	/*Need to keep track of indirect blocks.
	 *However, for convenience, will assume an s5 type
	 *of structure, which should be approximately
	 *correct for most file system types
	 */
	ind=(bsize + 1)/sizeof(daddr_t);
	d_indirect=ind + INDIRECT; 	/*double indirection*/
	t_indirect=ind*(ind + 1) + INDIRECT;	/*triple indirection*/

	tot = ((size - 1) / bsize) + 1; 
	if (tot > t_indirect) {
		count1 = (tot - ind*ind - (INDIRECT + 1))/ind;
		count = count1 + count1/ind + ind + 3;
	}
	else if (tot > d_indirect) 
		count = (tot - (INDIRECT + 1))/ind + 2;
	     else if (tot > INDIRECT)
			count = 1;
	     	  else
			count = 0;	

	/*Accounting for the indirect blocks, the total becomes*/
	tot += count;

	/* calculate number of 512 byte blocks */
	tot *= (((bsize-1)/PBLK)+1);
	return(tot);
}

static int
readspace(spacefile, error)
char	*spacefile;
int	*error;
{
	FILE	*fp;
	char	*pt, path[256], line[LSIZE];
	long	blocks, nodes;
	int	n;

	if(spacefile == NULL)
		return(0);

	if((fp=fopen(spacefile, "r")) == NULL) {
		progerr(gettext("unable to open spacefile %s"), spacefile);
		return(-1);
	}

	while(fgets(line, LSIZE, fp)) {
		for(pt=line; isspace(*pt);)
			pt++;
		if((*line == '#') || !*line)
			continue;

		(void) sscanf(line, "%s %ld %ld", path, &blocks, &nodes);
		mappath(2, path);
		basepath(path, basedir);

		n = fsys(path);
		if (fsys_stat(n)) {
			(*error)++;
			continue;
		}

		/*
		 * Don't accumulate space requirements on read-only
		 * remote filesystems.
		 */
		if (!is_remote_fs(n) && !table[n].writeable)
			continue;

		table[n].bused += blocks;
		table[n].fused += nodes;
	}
	(void) fclose(fp);
	return(0);
}
