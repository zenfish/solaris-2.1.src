#ifndef lint
#ident   "@(#)find_disk.c 1.3 92/06/01 SMI"
#endif				/* lint */
/*
 * Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved. Sun
 * considers its source code as an unpublished, proprietary trade secret, and
 * it is available only under strict license provisions.  This copyright
 * notice is placed here only to protect Sun in the event the source is
 * deemed a published work.  Dissassembly, decompilation, or other means of
 * reducing the object code to human readable form is prohibited by the
 * license agreement under which this code is provided to the user or company
 * in possession of this copy.
 * 
 * RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the Government
 * is subject to restrictions as set forth in subparagraph (c)(1)(ii) of the
 * Rights in Technical Data and Computer Software clause at DFARS 52.227-7013
 * and in similar clauses in the FAR and NASA FAR Supplement.
 */

#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <fcntl.h>
#include <errno.h>
#include <memory.h>
#include <malloc.h>
#include <dirent.h>
#include <sys/fcntl.h>
#include <sys/param.h>
#include <sys/stat.h>
#include <assert.h>
#include <sys/dkio.h>
#include <sys/vtoc.h>
#include "disk_def.h"

extern struct disk *disks;

extern int	errno;
extern char	*sys_errlist[];

#ifdef DEBUG
int debug_find_disks=0;
#endif DEBUG

/* Local prototypes */
static int build_disk_list(void);
static void bad_disk(char *, char *, Dstate_t);
static void add_device_to_disklist(char *, char *);
static int disk_is_known(char *);
static int whole_disk_name(char *);
static void canonicalize_name(char *, char *);

/*
 * find_disks()
 * 
 * Function: Determine the list of disks attached to the system.
 * Returns: the number of disks found
 */
struct disk *
find_disks()
{
    build_disk_list();
    _sort_disks();
	return(disks);
}


/*
 * This routine performs the disk search.  It looks for
 * all the disks in the device dir, and creates a list of those that
 * are found.
 */
static int
build_disk_list()
{
	DIR		*dir;
	struct dirent	*dp;
	char		logicalname[MAXPATHLEN];
	char		pathname[MAXPATHLEN+1], oldpath[MAXPATHLEN + 1];
	char		*directory = "/dev/rdsk";

    /* remember where we are */
    if (getcwd(oldpath, MAXPATHLEN) == NULL) {
        fprintf(stderr, "getcwd: %s\n", sys_errlist[errno]);
        return(-1);
    }

	/*
	 * Change directory to the device directory.  This
	 * gives us the most efficient access to that directory.
	 */
	if (chdir(directory) == -1) {
		fprintf(stderr, "Cannot set directory to %s - %s\n",
			directory, sys_errlist[errno]);
		return(-1);
	}

	/* Open the device directory */
	if ((dir = opendir(".")) == NULL) {
		fprintf(stderr, "Cannot open %s - %s\n",
			directory, sys_errlist[errno]);
		return(-1);
	}

	/*
	 * Find all nodes corresponding to the standard
	 * device naming conventions.
	 */
	while ((dp = readdir(dir)) != NULL) {
		if (strcmp(dp->d_name, ".") == 0 || strcmp(dp->d_name, "..") == 0)
			continue;
		if (whole_disk_name(dp->d_name)) {
			(void) strcpy(pathname, directory);
			(void) strcat(pathname, "/");
			(void) strcat(pathname, dp->d_name);
			canonicalize_name(logicalname, dp->d_name);
			add_device_to_disklist(logicalname, pathname);
		}
	}

	/* Close the directory */
	if (closedir(dir) == -1) {
		fprintf(stderr, "Cannot close directory %s - %s\n",
			directory, sys_errlist[errno]);
		return(-1);
	}

    /* go back to where we were */
    if (chdir(oldpath) == -1) {
        fprintf(stderr, "Cannot chdir to %s: %s\n", oldpath,sys_errlist[errno]);
        return(-1);
    }

	return(0);
}



/*
 * Add a device to the disk list, if it appears to be a disk,
 * and we haven't already found it under some other name.
 */
static void
add_device_to_disklist(char *logicalname, char *pathname)
{
	struct disk		*disk, *dp;
	struct dk_cinfo   dkcinfo;
    struct dk_geom    dk_geom;
    struct vtoc vtoc;
	struct stat		stbuf;
	struct stat		*st = &stbuf;
	int			fd;
    ushort      i;

#ifdef DEBUG
    if (debug_find_disks) printf("add_device_to_disklist: %s\n", pathname);
#endif DEBUG

	/* Attempt to open the disk.  If it fails, skip it.  */
	if ((fd = open(pathname, O_RDWR | O_NDELAY)) < 0)
		return;

	/* Must be a character device */
	if (fstat(fd, st) == -1 || !S_ISCHR(st->st_mode)) {
		(void) close(fd);
		return;
	}

	/* Attempt to read the controller info. */
	if (ioctl(fd, DKIOCINFO, &dkcinfo) < 0) {
        bad_disk(logicalname, pathname, D_BADCTRL);
		(void) close(fd);
		return;
	}

	/* If the disk is a CD-ROM, ignore it.  */
    if (dkcinfo.dki_ctype == DKC_CDROM) {
        (void) close(fd);
        return;
    }

    if (dkcinfo.dki_ctype == DKC_UNKNOWN) {
        bad_disk(logicalname, pathname, D_UNKNOWN);
        (void) close(fd);
        return;
    }

	/*
	 * Search through all disks known at this time, to
	 * determine if we're already identified this disk.
	 * If so, then there's no need to include it a
	 * second time.
	 */
	if (disk_is_known(logicalname)) {
		(void) close(fd);
		return;
	}

	/* The disk appears to be present. */

    /* get basic geometry info on disk size */
    if (ioctl(fd, DKIOCGGEOM, &dk_geom) < 0) {
        bad_disk(logicalname, pathname, D_GEOM);
		(void) close(fd);
       /* printf("read label ioctl error\n"); */
       return;
    }

    /* read_vtoc here while we have disk open */
    if (read_vtoc(fd, &vtoc) < 0) {
        bad_disk(logicalname, pathname, D_VTOC);
       /* printf("read vtoc error\n"); */
		(void) close(fd);
       return;
    }

	disk = _alloc_disk(logicalname, pathname);

    disk_state(disk) = D_OK;
    disk->ncyl  = dk_geom.dkg_ncyl;
    disk->nhead = dk_geom.dkg_nhead;
    disk->nsect = dk_geom.dkg_nsect;
    for (i=0; i < NUMPARTS; i++) {
        disk->orig[i].start_cyl = blocks_to_cyls(disk, vtoc.v_part[i].p_start);
        disk->orig[i].num_blocks = vtoc.v_part[i].p_size;
    }
 
    (void) close(fd);
}

static void bad_disk(char *logicalname, char *pathname, Dstate_t s)
{
	struct disk		*disk;

	disk = _alloc_disk(logicalname, pathname);
    disk_state(disk) = s;
}

/*  Allocate space for the disk and add it to the list of found disks */
struct disk *_alloc_disk(char *logicalname, char *pathname)
{
	struct disk		*disk, *dp;

    /*  Allocate space for the disk and add it to the list of found disks */
	disk = (struct disk *) malloc(sizeof(struct disk));
	if (disks == NULL)
		disks = disk;
    else {
		for (dp = disks; next_disk(dp) != NULL; dp = next_disk(dp)) ;
		next_disk(dp) = disk;
	}
	strcpy(disk_name(disk), logicalname);
	strcpy(disk->path, pathname);
    _reset_disk(disk);
	next_disk(disk)	= NULL;

    return(disk);
}

/*
 * Search the disk list for a disk with the identical configuration.
 * Return true if one is found.
 */
static int
disk_is_known(name)
char *name;
{
	struct disk *dp;

#ifdef DEBUG
    if (debug_find_disks) printf("disk_is_known: %s\n", name);
#endif DEBUG

	for (dp = disks; dp != NULL; dp = dp->next)
		if (strcmp(dp->name, name) == 0)
			return(1);
	return(0);
}


/*
 * Useful parsing macros
 */
#define must_be(s,c)            if (*s++ != c) return(0)
#define skip_digits(s)          while (isdigit(*s)) s++


/*
 * Return true if a device name matches the conventions
 * for a "whole disk" name for the particular system.
 * The name in this case must match exactly that which
 * would appear in the device directory itself.
 */
static int
whole_disk_name(name)
	char	*name;
{
        must_be(name, 'c');
        skip_digits(name);
        if (*name == 't') {
		name++;
                skip_digits(name);
        }
        must_be(name, 'd');
        skip_digits(name);
        must_be(name, 's');
        must_be(name, '2');
        return(*name == 0);
}



/*
 * Map a conventional name into the internal canonical form
 *
 *              Prefix          src                     dst
 *              ----------------------------------------------
 *      SVR4:   {/dev/rdsk/}    c0t0d0s0        ->      c0t0d0
 */
static void
canonicalize_name(dst, src)
char	*dst;
char	*src;
{
    char    *s;

    /*  Copy from the 'c' to the end to the destination string...  */
    s = strchr(src, 'c');
    if (s != NULL) {
       (void) strcpy(dst, s);
       /* Remove the trailing slice (partition) reference */
       s = dst + strlen(dst) - 2;
       if (*s == 's')
           *s = 0;
    }
    else
       *dst = 0;       /* be tolerant of garbage input */
}
