#ifndef lint
#ident   "@(#)disk_dflt.c 1.7 92/08/25"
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
#include <sys/stat.h>
#include <sys/types.h>
#include <stdlib.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/mntent.h>
#include <sys/vtoc.h>
#include <sys/dklabel.h>
#include <kvm.h>
#include <nlist.h>
#include "disk_def.h"

extern struct disk *disks;

#ifdef DEBUG
int debug_get_default_size = 1;
#endif DEBUG

daddr_t get_space_used(char *);
static void try_usr();
static long memsize();

/* Free space after filesystems are installed */
#define    DSK_FREE_SPACE_PERCENT    .15

#define MEGABYTE   0x100000L    /* bytes in a megabyte */

#define MINSIZE 20480  /* min part size for free hog - in blocks */

/* File system default sizes: */
#define STAND_ROOT_SIZE     (20 * MEGABYTE)
#define SERVER_ROOT_SIZE    (25 * MEGABYTE)

#define STAND_OPT_SIZE      (20 * MEGABYTE)
#define SERVER_OPT_SIZE     (50 * MEGABYTE)

#define STAND_USR_SIZE      (70 * MEGABYTE)        /* No OW or Man pages */
#define SERVER_USR_SIZE     (270 * MEGABYTE)
#define STAND_USROWN_SIZE   (80 * MEGABYTE)

#define STAND_VAR_SIZE      (20 * MEGABYTE)
#define SERVER_VAR_SIZE     (20 * MEGABYTE)

#define SERVER_EXPORT_SIZE  (20 * MEGABYTE)  /* dflt overhead size wo clients */
#define MIN_XROOT           (15 * MEGABYTE)
#define MIN_XSWAP           (24 * MEGABYTE)
#define MIN_CLIENT          (MIN_XROOT + MIN_XSWAP)

/* scaling factors for SWAP size - multiplied by memory size to get swap size */
#define SWAP_SERVER  3
#define SWAP_STAND   2
/* SWAP floor and ceiling */
#define SWAP_MIN     (32 * MEGABYTE)
#define SWAP_MAX     (256 * MEGABYTE)

#define ROOT       "/"
#define SWAP       "swap"
#define USR        "/usr"
#define USROWN     "/usr/openwin"
#define OPT        "/opt"
#define VAR        "/var"
#define EXPORT     "/export"
#define EXPORTROOT "/export/root"
#define EXPORTEXEC "/export/exec"
#define EXPORTSWAP "/export/swap"

static void try_usr(struct disk *);
static int try_dflt(struct disk *, char *, int, daddr_t);
static void try_sub_dflt(struct disk *, char *, daddr_t, char *, daddr_t);

/*
 * setup_default()
 *
 * Function: Set up reasonable defaults for partition sizes.
 */
void
_setup_default(struct disk *dp)
{
    int i;
    char buff[80];
    Units_t u;
    
    if (dp == NULL) return;

    /*
     * if a filesystem hasn't been assigned, see if we can fit it into the
     * space left on this disk.
     * 
     * simple strategy: try to fit in / and swap first, then /usr then /opt, and
     * for servers, /export/root and /export/exec and /export/swap last.
     * 
     * /            into slice 0
     * swap         into slice 1
     * /usr         into slice 6
     * /export/home into slice 7
     *
     * /opt         into slice 5
     * /export      into slice 3
     * /export/swap into slice 4
     * /usr/openwin into slice 6
     * 
     */

    u = get_units();
    set_units(D_BLOCK);  /* work in blocks during this function */

    /* since we're doing a default layout, make slice 2 the whole disk */
    start(dp, 2) = 0;
    size(dp, 2) = NUM_BLKS_ON_DISK(dp);

    start(dp, 0) = 0;

    /* check root & swap, no matter what type of system */
    try_dflt(dp, ROOT, 0, _get_default_size(ROOT));
        
    try_dflt(dp, SWAP, 1, _get_default_size(SWAP));

    switch (get_type()) {
    case D_STANDALONE:
        try_usr(dp);
        try_dflt(dp, OPT, 5, _get_default_size(OPT));
        break;

    case D_SERVER:
        try_usr(dp);
        try_dflt(dp, EXPORT, 3, _get_default_size(EXPORT));
        try_dflt(dp, EXPORTSWAP, 4, _get_default_size(EXPORTSWAP));
        try_dflt(dp, OPT, 5, _get_default_size(OPT));
        break;

    case D_DATALESS:
        /* dataless is done after root & swap */
        break;
    }

    /* do something with extra space on disk
     * The extra space is in the free hog
     * if the free hog has a mount point, we're done
     * otherwise if the space is small, give it to a mounted partition
     * otherwise put an /export/home on it
     */

    if (mount(dp, free_hog(dp))[0] == 0)
        if (size(dp, free_hog(dp)) < MINSIZE) {
            for (i=0; i < NUMPARTS; i++)
                if (mount(dp, i)[0] != 0) {
                    /* what if this *is* the free hog ? */
                    i=set_size(dp, i, size(dp, i) + size(dp, free_hog(dp)));
                    i = NUMPARTS;
                }
        }
        else {
            /* make free hog /export/homex */
            i=0;
            do {
                if (i == 0)
                    strcpy(buff, "/export/home");
                else
                    sprintf(buff, "/export/home%d", i);
                i++;
            } while (!try_dflt(dp, buff, free_hog(dp), size(dp, free_hog(dp))));
        }

    set_units(u);  /* put units back */
}

/* code to try to put usr and/or usr/openwin onto the disk
 */
static void try_usr(struct disk *dp)
{
    struct mnt_pnt  p;
    daddr_t size;

    size = _get_default_size(USR) + _get_default_size(USROWN);
    if (find_mnt_pnt(USR, &p))
        /* /usr already mounted, check if it includes openwin  */
        try_sub_dflt(dp, USR, size, USROWN, _get_default_size(USROWN));
    else
        /* try & set up /usr with /usr/openwin included first */
        if (!try_dflt(dp, USR, 6, size))
           /* need seperate /usr/openwin */
           if (!try_dflt(dp, USR, 6, _get_default_size(USR)))
                /* usr failed, try usr/openwin */
                try_dflt(dp, USROWN, -1, _get_default_size(USROWN));
}

/* Try and put mnt onto slice with size
 * return 1 if suceed, 0 if fail
 * if slice == -1, use any free slice on disk
 */
static int try_dflt(struct disk *dp, char *mnt, int slice, daddr_t size)
{
    int i;
    struct mnt_pnt  p;

    if (size == 0)
        return(0);

    if (find_mnt_pnt(mnt, &p))
        return(0);

    /* if slice == -1, try any free slice */
    if (slice == -1) {
        for (i = 0; i < NUMPARTS; i++)
            if (i != C_PART && i != free_hog(dp) && mount(dp, i)[0] == 0)
                break;
        if (i >= NUMPARTS) return(0);  /* no free slice on this disk */
        slice = i;
    }

    /* something already on this slice */
    if (mount(dp, slice)[0] != 0) return(0);

    if (free_hog(dp) == slice)
        if (size(dp, slice) >= size) {
            set_mnt_pnt(dp, slice, mnt);
            return(1);
        }
        else
            return(0);
    else
        if (set_size(dp, slice, size) == D_OK) {
            set_mnt_pnt(dp, slice, mnt);
            return(1);
        }
        else
            return(0);
}

/* check if the top dir contains the sub dir
 *  do this by checking the size of the top dir & see if it is big enough
 * if the top dir doesn't contain the subdir, try making a seperate mnt pnt
 *  for the sub dir of size subsize
 */
static void try_sub_dflt(struct disk *dp, char *top, daddr_t topsize, char *sub,
daddr_t subsize)
{
    struct mnt_pnt  p;

    /* top dir already mounted, check if it includes subdir  */
    find_mnt_pnt(top, &p);
    if (size(p.dp, p.slice) < topsize)
        /* missing subdir */
        try_dflt(dp, sub, -1, subsize);
}

#define k2b(k)     (k * 2)
#define bytes2b(b) (((b)+511) / 512)

/*
 * get_default_size()
 * 
 * Function: Determine a reasonable size for a partition. - Call get_space_used
 * which returns a pre-calculated value or 0 if it doesn't have information
 * on that partition. - If get_space_used returns a value then add some extra
 * space to it and return. - If get_space_used returns 0 then use a #defined
 * default.
 *
 * Returns: A default size in blocks for the requested partition.
 * 
 * Notes: For now just try and size usr according to what software is being
 * installed.
 * 
 * Try to do real partition sizing based on what software is selected.  (2-8-92
 * - rac)
 */
daddr_t
_get_default_size(char *fs)
{

    daddr_t size;

#ifdef DEBUG
    if (debug_get_default_size) printf("_get_default_size: %s ", fs);
#endif DEBUG

    if (strcmp(fs, ROOT) == 0) {
        size = get_space_used(ROOT) + get_space_used(VAR);
        if (size)
            size = k2b(size) * (1+DSK_FREE_SPACE_PERCENT);
        else
            if (get_type() == D_SERVER)
                size = bytes2b(SERVER_ROOT_SIZE);
            else
                size = bytes2b(STAND_ROOT_SIZE);
    }
    else if (strcmp(fs, SWAP) == 0) {
        if (get_type() == D_SERVER)
            size = memsize() * SWAP_SERVER;
        else
            size = memsize() * SWAP_STAND;
        if (size < SWAP_MIN) size = SWAP_MIN;
        if (size > SWAP_MAX) size = SWAP_MAX;
        size = bytes2b(size);
    }
    else if (strcmp(fs, USR) == 0) {
        size = get_space_used(USR);
        if (size)
            size = k2b(size) * (1+DSK_FREE_SPACE_PERCENT);
        else
            if (get_type() == D_SERVER)
                size = bytes2b(SERVER_USR_SIZE);
            else
                size = bytes2b(STAND_USR_SIZE);
    }
    else if (strcmp(fs, USROWN) == 0) {
        size = get_space_used(USROWN);
        if (size)
            size = k2b(size) * (1+DSK_FREE_SPACE_PERCENT);
        else
            size = bytes2b(STAND_USROWN_SIZE);
    }
    else if (strcmp(fs, OPT) == 0) {
        size = get_space_used(OPT);
        if (size)
            size = k2b(size) * (1+DSK_FREE_SPACE_PERCENT);
        else
            if (get_type() == D_SERVER)
                size = bytes2b(SERVER_OPT_SIZE);
            else
                size = bytes2b(STAND_OPT_SIZE);
    }
    else if (strcmp(fs, EXPORT) == 0) {
        if (get_type() == D_SERVER) {
            size = get_space_used(EXPORTROOT) + get_space_used(EXPORTEXEC);
            size = k2b(size);

            if (! size)
	    {
                size = bytes2b(SERVER_EXPORT_SIZE);
		size += bytes2b(get_clients() * MIN_XROOT); 
                size *= (1 + DSK_FREE_SPACE_PERCENT);
	    }
        }
        else
            size=0;
    }
    else if (strcmp(fs, EXPORTSWAP) == 0) {
        if (get_type() == D_SERVER) {
            size = get_space_used(EXPORTSWAP);
            size = k2b(size);

	    if (! size) {
	        size = get_client_swap() * MEGABYTE;
		size = bytes2b(get_clients() * (size > 0 ? size:MIN_XSWAP)); 
	        size *= (1 + DSK_FREE_SPACE_PERCENT);
	    }
        }
        else
            size=0;
    }
    else
        size = 0;  /* unknown fs - just return 0 as std size */

#ifdef DEBUG
    if (debug_get_default_size) printf("%ld\n", size);
#endif DEBUG

    return(size);
}

static long memsize()
{
    long physmem;

    physmem = sysmem();

#ifdef DEBUG
    printf("physmem: %ld\n", physmem);
#endif DEBUG

    if (physmem == (long)-1)
        physmem = 16 * MEGABYTE;

    return(physmem);
}
