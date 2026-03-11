#ifndef lint
#ident   "@(#)disk_chk.c 1.7 92/07/13 SMI"
#endif                /* lint */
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
#include <sys/mntent.h>
#include <sys/vtoc.h>
#include <sys/dklabel.h>
#include <libintl.h>
#include "disk_def.h"

extern struct disk *disks;

extern Units_t      display_units;
extern Install_t    install_type;
extern int          num_clients;

char err_text[256];  /* this should be way longer then what is needed for
                        internationalized messages */

static int dup_mnts();
static int overlap();
static int zero();
static int begin();
static int end();
static int gap();

/* look over the list of current disks, checking for a valid layout
 *
 * we only look at slices that actually have mnt pnts on them
 *
 * return 0 if all of the disks are ok
*
 * errors - return < 0
 *   duplicate mnt pnt names
 *   overlapping slices
 *   slices w/ size  < cylinder
 *
 * warnings - return > 0
 *   slice doesn't start at beginning of disk
 *   last slice doesn't go to end of disk
 *   gaps between slices
 *
 */
int chk_disks()
{
    if (zero()) return(D_ZERO);
    if (dup_mnts()) return(D_DUPMNT);
    if (overlap()) return(D_OVER);

    if (begin()) return(D_BEGIN);
    if (end()) return(D_END);
    if (gap()) return(D_GAP);

    return(D_OK);
}

/* check for duplicate mount points
 * XXX allow multiple swaps on different disks
 */
static int dup_mnts()
{
    int i, j;
    struct disk *p, *q;
 
    for (p = disks; p; p = p->next)
        for (i = 0; i < NUMPARTS; i++)
            if (mount(p, i)[0] && strcmp(mount(p, i), "swap")) {
                /* check on this disk that each slice has a uniq mnt pnt */
                for (j = i+1; j < NUMPARTS; j++)
                    if (strcmp(mount(p, i), mount(p, j)) == 0) {
                        sprintf(err_text, gettext(
              "duplicate mount points on disk %s slice %d and disk %s slice %d"
                        ), p->name, i, p->name, j);
                        return (1);
                    }

                /* check all subsequent disks for uniq mnt pnts as well */
                for (q = p->next; q; q = q->next)
                    for (j = 0; j < NUMPARTS; j++)
                        if (strcmp(mount(p, i), mount(q, j))==0){
                            sprintf(err_text, gettext(
              "duplicate mount points on disk %s slice %d and disk %s slice %d"
                            ), p->name, i, q->name, j);
                            return (1);
                        }
            }
    return (0);
}

/* check for overlapping slices
 */
static int overlap()
{
    int i, j;
    struct disk *disk;
 
    for (disk = disks; disk; disk = disk->next)
        for (i = 0; i < NUMPARTS; i++)
            if (mount(disk, i)[0])
                for (j = i+1; j < NUMPARTS; j++)
                    if (mount(disk, j)[0])
                        if (start(disk, i) <= start(disk, j)){
                            if (start(disk, i) +
                                blocks_to_cyls(disk, size(disk, i))
                                > start(disk, j)) {

                                sprintf(err_text, gettext(
                                "overlapping slices on disk %s slice %d and %d"
                                ), disk->name, i, j);
                                return (1);
                            }
                        }
                        else if (start(disk, j) +
                                blocks_to_cyls(disk, size(disk, j))
                                > start(disk, i)) {

                                sprintf(err_text, gettext(
                                "overlapping slices on disk %s slice %d and %d"
                                ), disk->name, j, i);
                                return (1);
                            }
    return (0);
}

/* check that a mounted slice has a size >= at least 1 cylinder
 */
static int zero()
{
    int i;
    struct disk *disk;
 
    for (disk = disks; disk; disk = disk->next)
        for (i = 0; i < NUMPARTS; i++)
            if (mount(disk, i)[0])
                if (size(disk, i) < (disk->nhead * disk->nsect)) {
                    sprintf(err_text,
                    gettext("the size is to small for a filesystem on slice %d on disk %s"),
                            i, disk->name);
                    return (1);
                }
    return(0);
}

/* check that a mounted slice starts at the beginning of the disk
 */
static int begin()
{
    int i, bad;
    struct disk *disk;
 
    for (disk = disks; disk; disk = disk->next) {
        bad=0;
        for (i = 0; i < NUMPARTS; i++) {
            if (mount(disk, i)[0]) {
                bad=1;
                if (start(disk, i) == 0) {
                    bad=0;
                    break;
                }
            }
        }
        if (bad) {
            sprintf(err_text,
                    gettext("unused space at the beginning of disk %s"),
                    disk->name);
            return (1);
        }
    }
    return(0);
}

/* check that a mounted slice goes to the end of the disk
 */
static int end()
{
    int i, bad;
    struct disk *disk;
 
    for (disk = disks; disk; disk = disk->next) {
        bad=0;
        for (i = 0; i < NUMPARTS; i++) {
            if (mount(disk, i)[0]) {
                bad=1;
                if (cyls_to_blocks(disk, start(disk, i)) +
                    size(disk, i) == cyls_to_blocks(disk, disk->ncyl)) {
                    bad=0;
                    break;
                }
            }
        }
        if (bad) {
            sprintf(err_text,
                 gettext("unused space at the end of disk %s"), disk->name);
            return (1);
        }
    }
    return(0);
}

/* check that mounted slices are contiguous
 *  - since we know there are no overlaps, just check sizes & see if they
 *    total to the size of the disk
 */
static int gap()
{
    int i, check;
    daddr_t size;
    struct disk *disk;
 
    for (disk = disks; disk; disk = disk->next) {
        check = 0;
        for (i=0, size=0; i < NUMPARTS; i++)
            if (mount(disk, i)[0]) {
                check = 1;
                size += size(disk, i);
            }

        if (check && size < cyls_to_blocks(disk, disk->ncyl)) {
            if (free_hog(disk) >= 0 && mount(disk, free_hog(disk))[0] == 0)
                sprintf(err_text,
                    gettext("unused space in free hog on disk %s"),
                    disk->name);
            else
                sprintf(err_text,
                    gettext("all space not allocated to filesystem(s) on disk %s"),
                    disk->name);
            return (1);
        }
    }
    return(0);
}
