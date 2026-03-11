#ifndef lint
#ident   "@(#)disk.c 1.10 92/07/13 SMI"
#endif	/* lint */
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
#include "disk_def.h"

char            errbuf[2048];

Units_t         display_units = D_MBYTE;
Install_t       install_type = D_STANDALONE;
int             num_clients = NUM_CLIENTS;
int             client_swap = 24;

struct disk    *disks = NULL;

static void update_cyls(struct disk *);
static int pres_ok(struct disk *, int);

#ifdef DEBUG
int debug_set_size=0;
#endif DEBUG

/* save the disk state */
commit_disk(struct disk *dp)
{
    int i;

    if (dp == NULL) return(D_NODISK);
    if (disk_state(dp) != D_OK) return(D_BADDISK);

    dp->commit = 1;

    /* save the slice structs */
    for (i=0; i < NUMPARTS; i++) {
         strcpy(dp->comm[i].mount_pt, mount(dp, i));
         dp->comm[i].start_cyl  = start(dp, i);
         dp->comm[i].num_blocks = size(dp, i);
         dp->comm[i].preserve   = preserve(dp, i);
    }
    dp->comm_hog = free_hog(dp);
    dp->comm_c_status = touch2(dp);

    return(D_OK);
}

void undo_disk(struct disk *dp)
{
    int i;

    if (dp == NULL) return;
    if (disk_state(dp) != D_OK) return;
    
    _reset_disk(dp);

    if (! dp->commit) return;

    free_hog(dp) = dp->comm_hog;
    touch2(dp) = dp->comm_c_status;
    /* restore the slice structs */
    for (i=0; i < NUMPARTS; i++) {
         strcpy(mount(dp, i), dp->comm[i].mount_pt);
         start(dp, i) = dp->comm[i].start_cyl;
         size(dp, i) = dp->comm[i].num_blocks;
         preserve(dp, i) = dp->comm[i].preserve;
    }
}

void init_disk(struct disk *dp, Label_t label)
{
    if (dp == NULL) return;
    if (disk_state(dp) != D_OK) return;

    _reset_disk(dp);

    switch (label) {
    case D_NONE:
        break;
    case D_DEFAULT:
        /* make the free hog the last part & make it the whole disk */
        free_hog(dp) = NUMPARTS - 1;
        start(dp, NUMPARTS-1) = 0;
        size(dp, NUMPARTS-1) = NUM_BLKS_ON_DISK(dp);
        _setup_default(dp);
        break;
    case D_EXISTING:
        _setup_existing(dp);
        break;
    case D_SAVED:
        break;
    }
}

void _reset_disk(struct disk *dp)
{
    int i;

    if (dp == NULL) return;

    free_hog(dp) = -1;
    touch2(dp) = 0;
    /* reset the slice structs */
    for (i=0; i < NUMPARTS; i++) {
         mount(dp, i)[0] = 0;
         start(dp, i)    = 0;
         size(dp, i)     = 0;
         preserve(dp, i) = PRES_NO;
    }
}

/* set the free hog for the disk to slice */
set_free_hog(struct disk *dp, int slice)
{
    int i, update=0;
    daddr_t size;

    if (dp == NULL) return(D_NODISK);
    if (disk_state(dp) != D_OK) return(D_BADDISK);

    if (slice < -1 || slice >= NUMPARTS) return(D_BADARG);

    if (slice != -1)
        if (preserve(dp, slice) == PRES_YES) return(D_FREEHOG);

    if (free_hog(dp) == slice) return(D_OK);    /* just return */

    if (slice == -1) {
        /* disabling free hog, just return */
        free_hog(dp) = slice;
        return(D_OK);
    }

    /* Is there a preserved partition before the free hog */
    /* XXX might need to redo this whole thing with enabling free hogs
     *     when using existing labels & preserved slices
     */
    for (i=0; i < slice; i++)
        if (preserve(dp, i) == PRES_YES)
            return (D_UPDATE);
     
    /* we are either enabling free hog or changing from one slice to another */

    /* we're just changing it */
    if (free_hog(dp) != -1) { 
        /* if new hog is slice 2 & not touched, 0 it first */
        if (slice == 2 && ! touch2(dp))
            size(dp, slice) = 0;
        /* give space to new hog if no mnt pnt on current hog */
        if (mount(dp, free_hog(dp))[0] == 0) {
            size(dp, slice) += size(dp, free_hog(dp));
            size(dp, free_hog(dp)) = 0;
        }
    }
    else {
        /* we're enabling it, who knows what state the disk is in */

        /* determine the size of the new free hog */
        for (i=0, size=0; i < NUMPARTS; i++)
            if (mount(dp, i)[0] != 0 && i != slice)
                size += size(dp, i);

        /* lets be paranoid here */
        if (NUM_BLKS_ON_DISK(dp) - size < 0)
            return (D_NOSPACE);

        /* zero out all parts w/ no mount pnt */
        for (i=0; i < NUMPARTS; i++)
            if (mount(dp, i)[0] == 0)
                size(dp, i) = 0;

        /* update the size of the new free hog */
        size(dp, slice) = NUM_BLKS_ON_DISK(dp) - size;
    }

    free_hog(dp) = slice;

    if (slice == 2) touch2(dp) = 1;

    /* Fix slice starting cylinder boundries */
    update_cyls(dp);

    return(D_OK);
}

/* set the start of slice */
set_start(struct disk *dp, int slice, int cyl)
{
    if (dp == NULL) return(D_NODISK);
    if (disk_state(dp) != D_OK) return(D_BADDISK);

    if (cyl < 0 || cyl > (dp->ncyl - 1)) return(D_BADARG);

    /* Free hog can't be modified.  */
    if (slice == free_hog(dp)) return(D_BADARG);

    start(dp, slice) = cyl;

    if (slice == 2) touch2(dp) = 1;

    return(D_OK);
}

/* set the size of slice */
set_size(struct disk *dp, int slice, daddr_t size)
{
    daddr_t  blks, sz;
    int  i;

#ifdef DEBUG
    if (debug_set_size) printf("set_size: %d sz: %ld\n", slice, size);
#endif DEBUG

    if (dp == NULL) return(D_NODISK);
    if (disk_state(dp) != D_OK) return(D_BADDISK);

    if (size == blocks2size(dp, size(dp, slice))) return(D_OK);

    if (size < 0) return(D_BADARG);

    /* Free hog can't be modified.  */
    if (slice == free_hog(dp)) return(D_BADARG);

    /* preserved slice can't be modified.  */
    if (preserve(dp, slice) == PRES_YES) return(D_PRESERVED);

    /* Convert size into number of blocks rounding up to a cylinder boundry */
    blks = size2blocks(dp, size);

    if (blks > NUM_BLKS_ON_DISK(dp)) return(D_NOSPACE);
         
    /* if there is no free hog, just set the size */
    if (free_hog(dp) == -1) {
        size(dp, slice) = blks;
        if (slice == 2) touch2(dp) = 1;
        return(D_OK);
    }

    /* Is there a preserved partition in between us and the free hog */
    if (slice > free_hog(dp)) { 
        for (i = free_hog(dp); i < slice; i++)
            if (preserve(dp, i) == PRES_YES)
                return (D_UPDATE);
    }
    else {                /* free_hog > slice */
        for (i = slice; i < free_hog(dp); i++)
            if (preserve(dp, i) == PRES_YES)
                return (D_UPDATE);
    }
     
    /* Update current disk partition size and the free hog size */

    /* start by getting size of allocated slices */
    for (i=0, sz=blks; i < NUMPARTS; i++)
        if (i != slice && i != free_hog(dp))
            if (i != 2 || touch2(dp))  /* is slice 2 allocated? */
                sz += size(dp, i);

#ifdef DEBUG
    if (debug_set_size) printf("set_size: hog %ld need: %ld\n",
                               size(dp, free_hog(dp)), sz);
#endif DEBUG

    /* check that enough space is available */
    if (NUM_BLKS_ON_DISK(dp) - sz < 0)
        return (D_NOSPACE);

    /* now do the update */
    size(dp, slice) = blks;
    size(dp, free_hog(dp)) = NUM_BLKS_ON_DISK(dp) - sz;

    if (slice == 2) touch2(dp) = 1;

    /* Fix cylinder boundries.  */
    update_cyls(dp);
    return(D_OK);
}

/*
 * update_cyls()
 * 
 * Change start cylinders for all slices. i indexes the partition that is
 * changing. j indexes the partition that provides the start value.
 * This function does not support overlaps.
 */
static void
update_cyls(struct disk *dp)
{
    int             i, j;

    for (i = 0; i < NUMPARTS; i++) {
        if (i == 0)
            start(dp, i) = 0;
        else if (i == 2 && ! touch2(dp)) {
            /* Force slice 2 to be the entire disk */
            start(dp, i) = 0;
            size(dp, i) = NUM_BLKS_ON_DISK(dp);
        } else if (!size(dp, i)) {
            /* This partition has no blocks associated with it */
            start(dp, i) = 0;
        } else {
            /* Move backward through the partition table to find the first
             * previous partition with disk space.  This partition provides
             * the starting cylinder.
             */
            for (j = i - 1; j > 0; j--)
                if (size(dp, j) && (j != 2 || touch2(dp)))
                   break;

            if (size(dp, j) == 0)
                start(dp, i) = 0;
            else
                start(dp, i) = start(dp, j) + blocks_to_cyls(dp, size(dp, j));
        }
    }
}

/*
 * set_mnt_pnt()
 * 
 * Function: Does the following check on the mount name: - One swap partition
 * per disk. - Unique mount point. - Mount point is absolute (except for
 * swap).
 */
set_mnt_pnt(struct disk *dp, int slice, char *mnt)
{
    int             i;
    struct mnt_pnt tmp;

    if (dp == NULL) return(D_NODISK);
    if (disk_state(dp) != D_OK) return(D_BADDISK);

    /* if this mnt pnt is the same as whats already there, do nothing */
    if (strcmp(mount(dp, slice), mnt) == 0)
        return(D_OK);

    /* Empty mount points are valid.  */
    if (mnt == NULL || *mnt == 0) {
        strcpy(mount(dp, slice), "");
        return(D_OK);
    }

    /* Mount point except for swap must begin with slash.  */
    if (*mnt != '/' && strcmp(mnt, "swap") != 0)
        return(D_BADARG);

    /* Does this mount point already exist */
    if (strcmp(mnt, "swap"))
        if (find_mnt_pnt(mnt, &tmp))
            return(D_DUPMNT);         /* mount point already exists */

    /* special case for slice 2 */
    /* zero the size for slice 2 if still set to full disk */
    if (slice == 2 && ! touch2(dp))
        size(dp, slice) = 0;

    strcpy(mount(dp, slice), mnt);

    if (slice == 2) touch2(dp) = 1;

    /* if we're putting a mnt pnt on that can't be preserved - reset pres */
    if (preserve(dp, slice) == PRES_YES)
        if (pres_ok(dp, slice) == D_CANTPRES)
            preserve(dp, slice) = PRES_NO;

    return(D_OK);
}

set_preserve(struct disk *dp, int slice, Pres_t val)
{
    int x;

    if (dp == NULL) return(D_NODISK);
    if (disk_state(dp) != D_OK) return(D_BADDISK);
    
    if (val == PRES_NO) {
        /* if we're disabling preserve, just do it */
        preserve(dp, slice) = PRES_NO;
        return(D_OK);
    }

    /* can't preserve a slice with no fs on it */
    if (strcmp(mount(dp, slice), "") == 0)
        return(D_NOMNT); 

    if ((x = pres_ok(dp, slice)) < D_OK)
        return(x); 

    preserve(dp, slice) = PRES_YES;
    return(D_OK);
}

/* check if preserve allowed on this slice
 * Return status
 */
static int
pres_ok(struct disk *dp, int slice)
{
    int i;
    static char *cant_preserve[] = {
        "/",
        "swap",
        "/usr",
        "/var",
        NULL
    };

    /* check if slice already has been changed for start or size */
    if (start(dp, slice) != dp->orig[slice].start_cyl ||
         size(dp, slice) != dp->orig[slice].num_blocks)
        return(D_CHANGED); 

    /* check for fs that can't be preserved
     * - this is initial install specific
     */
    for (i = 0; cant_preserve[i] != NULL; i++)
        if (strcmp(mount(dp, slice), cant_preserve[i]) == 0)
            return(D_CANTPRES);

    return(D_OK);
}

/*
 * find_mnt_pnt
 * Look at all of the disk structures to find a matching mount point.
 * Parameters: mnt_pt - The name of the mount point.
 *             info - mnt_pnt struct to pass back disk pointer & slice
 * Returns: 1 if we find the mount point and 0 otherwise.
 *          if found, info is filled in
 */
int
find_mnt_pnt(char *fs, struct mnt_pnt *info)
{
    int             i;
    struct disk    *p = disks;

    while (p) {
        for (i = 0; i < NUMPARTS; i++) {
            if (!strcmp(fs, mount(p, i))) {
                info->dp = p;
                info->slice = i;
                return (1);
            }
        }
        p = p->next;
    }                
    return (0);
}
