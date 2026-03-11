#ifndef lint
#ident   "@(#)disk_exist.c 1.2 92/06/01"
#endif                                /* lint */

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
#include <unistd.h>
#include <sys/param.h>
#include <sys/types.h>
#include <stdlib.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/fs/ufs_fs.h>
#include "disk_def.h"

static void get_sb(struct disk *, int, char *);

/*
 * setup_existing()
 *
 * Function: Set up original mount points on slices
 */
void
_setup_existing(struct disk *dp)
{
    int i, j;
    char buff[80];

    if (dp == NULL) return;

    for (i=0; i < NUMPARTS; i++) {
        start(dp, i) = dp->orig[i].start_cyl;
        size(dp, i) = dp->orig[i].num_blocks;
    }

    free_hog(dp) = -1;  /* no free hog when using existing */

    for (i=0; i<NUMPARTS; i++) {
        sprintf(buff, "/dev/dsk/%ss%d", dp->name, i);
        get_sb(dp, i, buff);
    }

    /* get rid of overlapping mnts on disk (start same but differ lengths)
     * if 2 slices overlap - use the shorter
     * this also gets rid of duplicate mnts (removes 2nd dup)
     */
    for (i=0; i < NUMPARTS; i++)
        for (j = i+1; j < NUMPARTS; j++)
            if (strcmp(mount(dp, i), mount(dp, j)) == 0)
                /* get rid of longer duplicate */
                if (size(dp, i) > size(dp, j))
                    strcpy(mount(dp, i), "");
                else
                    strcpy(mount(dp, j), "");

    /* try handling swap as a special case - slice 1 has no fs & is non-zero */
    if (strcmp(mount(dp, 1), "") == 0 && size(dp, 1) > 0)
        /* if there are other fs's on this disk, then set up swap */
        for (i=0; i < NUMPARTS; i++)
            if (mount(dp, i)[0]) {
                strcpy(mount(dp, 1), "swap");
                break;
            }

    /* try to preserve each part - will just fail for fs we can't preserve */
    for (i=0; i < NUMPARTS; i++)
        set_preserve(dp, i, PRES_YES);
}

/* get the superblock from a slice & put the last mounted fs name into the
 * slice struct if there was a valid fs mounted on the slice
 * Return 0 if fail, 1 if found a valid fs
 */
static void
get_sb(struct disk *dp, int slice, char *pathname)
{
	int			fd;
    struct fs fs;

	/* Attempt to open the disk.  If it fails, skip it.  */
	if ((fd = open(pathname, O_RDONLY)) < 0)
		return;

    if (lseek(fd, SBOFF, SEEK_SET) == -1) {
        (void) close(fd);
        return;
    }

    if (read(fd, &fs, sizeof(fs)) == -1) {
        (void) close(fd);
        return;
    }
    (void) close(fd);

    if (fs.fs_magic != FS_MAGIC) return;

    strcpy(mount(dp, slice), fs.fs_fsmnt);
}
