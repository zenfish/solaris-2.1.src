#ifndef lint
#ident   "@(#)findcd.c 1.3 92/07/16 SMI"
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
#include <sys/openpromio.h>
#include <kvm.h>
#include <nlist.h>
#include <sys/systeminfo.h>

#ifdef DEBUG
int debug_find_disks=1;
#endif DEBUG

#define MACHLEN 257

/* Local prototypes */
static void is_cd(char *);
static int whole_disk_name(char *, int);
static void oldname(char *);
static void newname(char *);
char *prom_val(char *cmd);
static int controller(char *);
static int target(char *);
static int slice(char *);

/* This program looks for cd drives with a solaris 2.x install cd in it.
 * if found, it returns the correct (for the prom) boot command and device
 * name to boot from that cd.
 *
 * needs libadm - read_vtoc 
 *       libkvm - to rummage around in kernel for prom version (namelist)
 *       libelf - to rummage around in kernel for prom version (namelist)
 */
main()
{
    int slice;
	DIR		*dir;
	struct dirent	*dp;
	char		pathname[MAXPATHLEN+1], oldpath[MAXPATHLEN + 1], mach[MACHLEN];
	char		*directory = "/dev/rdsk";

    sysinfo(SI_MACHINE, mach, MACHLEN);

#ifdef DEBUG
    printf("%s\n", mach);
#endif DEBUG

    /* XXX this must change for new architectures, if we still use slices
     * to boot off of
     */
         if (strcmp(mach, "sun4" ) == 0) slice=1;
    else if (strcmp(mach, "sun4c") == 0) slice=2;
    else if (strcmp(mach, "sun4m") == 0) slice=3;
    else if (strcmp(mach, "sun4d") == 0) slice=4;
    else if (strcmp(mach, "sun4e") == 0) slice=5;
    else slice=0;

    /* before doing all the work, check for cd at standard name */
	sprintf(pathname, "/dev/rdsk/c0t6d0s%d", slice);
	is_cd(pathname);

    /* remember where we are */
    if (getcwd(oldpath, MAXPATHLEN) == NULL) {
        fprintf(stderr, "getcwd\n");
        exit(1);
    }

	/* Change directory to the device directory.  This
	 * gives us the most efficient access to that directory.
	 */
	if (chdir(directory) == -1) {
		fprintf(stderr, "Cannot set directory to %s\n",
			directory);
		exit(1);
	}

	/* Open the device directory */
	if ((dir = opendir(".")) == NULL) {
		fprintf(stderr, "Cannot open %s\n", directory);
		exit(1);
	}

	/* Find all nodes with the standard device naming conventions */
	while ((dp = readdir(dir)) != NULL) {
		if (strcmp(dp->d_name, ".") == 0 || strcmp(dp->d_name, "..") == 0)
			continue;
		if (whole_disk_name(dp->d_name, slice)) {
			(void) strcpy(pathname, directory);
			(void) strcat(pathname, "/");
			(void) strcat(pathname, dp->d_name);
			is_cd(pathname);
		}
	}

	/* Close the directory */
	if (closedir(dir) == -1) {
		fprintf(stderr, "Cannot close directory %s\n",
			directory);
		exit(1);
	}

    /* go back to where we were */
    if (chdir(oldpath) == -1) {
        fprintf(stderr, "Cannot chdir to %s\n", oldpath);
        return(-1);
    }

	exit(1);
}

static void
is_cd(char *pathname)
{
	struct dk_cinfo   dkcinfo;
    struct vtoc vtoc;
	struct stat		stbuf;
	struct stat		*st = &stbuf;
    struct openpromio parg;
	int			fd;

#ifdef DEBUG
    printf("is_cd: %s\n", pathname);
#endif DEBUG

	/* Attempt to open the disk.  If it fails, skip it.  */
	if ((fd = open(pathname, O_RDONLY | O_NDELAY)) < 0)
		return;

	/* Must be a character device */
	if (fstat(fd, st) == -1 || !S_ISCHR(st->st_mode)) {
		(void) close(fd);
		return;
	}

	/* Attempt to read the configuration info on the disk.
	 * If it fails, we assume the disk's not there.
	 */
	if (ioctl(fd, DKIOCINFO, &dkcinfo) < 0) {
		(void) close(fd);
		return;
	}

	/* have we found a CD-ROM? */
    if (dkcinfo.dki_ctype == DKC_CDROM) {
#ifdef DEBUG
        printf("cdrom: %s\n", pathname);
#endif DEBUG

        /* read_vtoc here while we have disk open */
        if (read_vtoc(fd, &vtoc) < 0) {
#ifdef DEBUG
            printf("read vtoc error\n");
#endif DEBUG
	    	(void) close(fd);
           return;
        }

#ifdef DEBUG
        printf("%s\n", vtoc.v_asciilabel);
#endif DEBUG

        if (strstr(vtoc.v_asciilabel, "Install") == NULL &&
            strstr(vtoc.v_asciilabel, "install") == NULL) {
#ifdef DEBUG
            printf("not an install cd\n");
#endif DEBUG
            (void) close(fd);
            return;
        }

        (void) close(fd);

        convert_name(pathname);
        exit(0);
    }
#ifdef DEBUG
    printf("dkcinfo.dki_ctype != cdrom: ");
    switch (dkcinfo.dki_ctype) {
    case DKC_SCSI_CCS:   printf("DKC_SCSI_CCS\n");
                         break;
    case DKC_SUN_IPI1:   printf("DKC_SUN_IPI1\n");
                         break;
    case DKC_XY450:      printf("DKC_XY450\n");
                         break;
    default:             printf("other\n");
                         break;
    }
#endif DEBUG

    (void) close(fd);
}

convert_name(char *name)
{
   int x, dev=0;  /* 0 = old style, 1 = new style */

   if ((x = prom_vers()) > 0)
       dev=1;           /* new proms */

   /* if new proms, always use long name */
   /* if (strcmp(prom_val("sunmon-compat?"), "false") == 0) */

   if (dev == 0) oldname(name);
   else newname(name);
}

static void
oldname(char *pathname)
{
    printf("sd(%d,%d,%d)\n", controller(pathname), target(pathname),
          slice(pathname));
}

/* this relies a lot on knowledge about the devfs implementation and the
 * fact that /dev is really symlinks to /devices.
 * it also relies on the fact that /devices reflects the OBP dev tree
 */
static void
newname(char *pathname)
{
    int len;
    char *s, name[MAXPATHLEN+1], tree[MAXPATHLEN+1];

    /* use the std device, not the raw device */
    s = strchr(pathname, 'c');
    sprintf(name, "/dev/dsk/%s", s);

    len = readlink(name, tree, sizeof(tree));
    tree[len] = 0;
    s = strstr(tree, "devices");
    s += 7;
    printf("%s\n", s);
}

char *prom_val(char *cmd)
{
    int fd;
    static struct {
        u_int oprom_size;
        char  oprom_array[81];
    } parg;

#ifdef DEBUG
    printf("cmd: %s got: ", cmd);
#endif DEBUG

    /* Attempt to open eeprom.  If it fails, must be an old prom */
    if ((fd = open("/dev/openprom", O_RDONLY)) < 0) {
#ifdef DEBUG
        printf("eeprom open failed\n");
#endif DEBUG
        return(NULL);
    }

    parg.oprom_size = strlen(cmd);
    strcpy(parg.oprom_array, cmd);

    if (ioctl(fd, OPROMGETOPT, &parg) < 0) {
#ifdef DEBUG
        perror("eeprom ioctl");
#endif DEBUG
        (void) close(fd);
        return(NULL);
    }

#ifdef DEBUG
    printf("%s\n", parg.oprom_array);
#endif DEBUG

    close(fd);

    return(parg.oprom_array);
}

/* no other decent way to get prom rev, besides looking in the kernel */
prom_vers()
{
    int x, val;
    kvm_t *kd;
    struct nlist nl[2];

    if ((kd = kvm_open(NULL, NULL, NULL, O_RDONLY, NULL)) == NULL) {
#ifdef DEBUG
        perror("kernel open");
#endif DEBUG
        return(-1);
    }
    nl[0].n_name = "obp_romvec_version";
    nl[1].n_name = NULL;
    kvm_nlist(kd, nl);

    kvm_read(kd, nl[0].n_value, (char *) &val, sizeof(val));

#ifdef DEBUG
    printf("prom vers %d\n", val);
#endif DEBUG

    kvm_close(kd);

    return(val);
}

/* Useful parsing macros */
#define must_be(s,c)            if (*s++ != c) return(0)
#define skip_digits(s)          while (isdigit(*s)) s++

/* Return true if a device name matches the conventions for a "whole disk"
 * name for the particular slice.
 */
static int
whole_disk_name(char *name, int slice)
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
    must_be(name, (char) (slice+'0'));
    return(*name == 0);
}

static int
controller(char *name)
{
    char    *s;

    s = strchr(name, 'c');
    if (s != NULL)
       return(*(s+1) - '0');
    else
       return(-1);
}

static int
target(char *name)
{
    char    *s;

    s = strchr(name, 't');
    if (s != NULL)
       return(*(s+1) - '0');
    else
       return(-1);
}

static int
slice(char *name)
{
    char    *s;

    s = strchr(name, 't');
    if (s != NULL)
       return(*(s+5) - '0');
    else
       return(-1);
}
