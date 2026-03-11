#ifndef lint
#ident	"@(#)label_disk.c 1.3 92/06/01"
#endif	lint

/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

/* write label on the disk */

#include <stdio.h>
#include <sys/fcntl.h>
#include <sys/dkio.h>
#include <sys/dklabel.h>
#include <sys/vtoc.h>
#include <string.h>
#include "disk_def.h"

extern struct disk *disks;

#ifdef DEBUG
int debug_label_disks=1;
static void show_vtoc(struct vtoc *);
#endif DEBUG

static int write_label(struct disk *);

label_disks()
{
    int i;
    struct disk *disk;
 
    for (disk = disks; disk; disk = disk->next)
        for (i = 0; i < NUMPARTS; i++)
            /* just label the disks that have mount pnts on them */
            if (disk->part[i].mount_pt[0]) {
                if (write_label(disk) == -1) return(0);
                break;
            }

    return(1);
}

/* get the current vtoc, update it and write it with the new partition info
 * Return 0 for success, -1 for failure.
 */
static int
write_label(struct disk *disk)
{
    ushort i;
    struct vtoc vtoc;
    int fd;

#ifdef DEBUG
    if (debug_label_disks) printf("write_label: %s\n", disk->path);
#endif DEBUG

    /* Use O_NDELAY to fix bug w/ opening 0 size slice being an error */
    if ((fd = open(disk->path, O_RDWR | O_NDELAY)) == -1) {
#ifdef DEBUG
       if (debug_label_disks) printf("write_label: open error %s\n",disk->path);
#endif DEBUG
       return(-1);
    }

    if (read_vtoc(fd, &vtoc) < 0) {
       /*printf("read vtoc error\n");*/
       close(fd);
       return(-1);
    }

    for (i=0; i < NUMPARTS; i++) {
        vtoc.v_part[i].p_start = cyls_to_blocks(disk, start(disk, i));
        vtoc.v_part[i].p_size = disk->part[i].num_blocks;

        /* set the p_flag field */
        vtoc.v_part[i].p_flag = 0;

        /* set the p_tag field & maybe update the p_flag */
        if (strcmp(mount(disk, i), "/") == 0)
            vtoc.v_part[i].p_tag = V_ROOT;
        else if (strcmp(mount(disk, i), "swap") == 0) {
            vtoc.v_part[i].p_tag = V_SWAP;
            vtoc.v_part[i].p_flag = V_UNMNT;
        }
        else if (strncmp(mount(disk, i), "/usr", 4) == 0)
            vtoc.v_part[i].p_tag = V_USR;
        else if (strcmp(mount(disk, i), "/var") == 0)
            vtoc.v_part[i].p_tag = V_VAR;
        else if (strncmp(mount(disk, i), "/home", 5) == 0)
            vtoc.v_part[i].p_tag = V_HOME;
        else if (strncmp(mount(disk, i), "/export/home", 12) == 0)
            vtoc.v_part[i].p_tag = V_HOME;
        else if (mount(disk, i)[0])  /* XXX is this right? */
            vtoc.v_part[i].p_tag = V_STAND;
        else if (!mount(disk, i)[0] && size(disk, i) ==
                 cyls_to_blocks(disk, disk->ncyl))
            vtoc.v_part[i].p_tag = V_BACKUP;
        else
            vtoc.v_part[i].p_tag = V_UNASSIGNED;
    }

#ifdef DEBUG
    show_vtoc(&vtoc);
#endif DEBUG

#ifndef DEBUG
#ifndef NONEWFS
    if (write_vtoc(fd, &vtoc) < 0) {
       /*printf("write vtoc error\n");*/
       close(fd);
       return(-1);
    }
#endif NONEWFS
#endif DEBUG

    close(fd);

	return(0);
}

#ifdef DEBUG
static void
show_vtoc(struct vtoc *vtoc)
{
    ushort i;

    printf("label: %s\n", vtoc->v_asciilabel);
    printf("sanity: 0x%lx version: %ld sectsz: %d nparts: %d\n",
           vtoc->v_sanity, vtoc->v_version, vtoc->v_sectorsz, vtoc->v_nparts);

    for (i=0; i < vtoc->v_nparts; i++)
        printf("  %d tag: %d flg: %d start: %7ld size %7ld\n",
               i, vtoc->v_part[i].p_tag, vtoc->v_part[i].p_flag,
               vtoc->v_part[i].p_start, vtoc->v_part[i].p_size);
}
#endif DEBUG
