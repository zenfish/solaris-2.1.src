#ifndef lint
#ident	"@(#)newfs_disk.c 1.5 92/07/14"
#endif	lint

/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

/* newfs the unpreserved mounted slices on the disks */

#include <stdio.h>
#include <sys/fcntl.h>
#include <sys/dkio.h>
#include <sys/dklabel.h>
#include <sys/vtoc.h>
#include <libintl.h>
#include "disk_def.h"

extern struct disk *disks;

int _newfs_disk(char *, char *);
void _fsck_disk(char *);

int newfs_disks()
{
    int i, status;
    struct disk *disk;
    char name[128];
 
    for (disk = disks; disk; disk = disk->next)
        for (i = 0; i < NUMPARTS; i++)
            /* newfs the slices that are not preserved and that have
             * mount pnts on them
             */
            if (disk->part[i].mount_pt[0])
                if (preserve(disk, i) == PRES_NO) {
                    if (strcmp(disk->part[i].mount_pt, "swap")) {
                        sprintf(name, "/dev/rdsk/%ss%d", disk->name, i);
                        status = _newfs_disk(name, disk->part[i].mount_pt);
                        if (status)
                            return(status);
                    }
                }
                else {
                    sprintf(name, "/dev/rdsk/%ss%d", disk->name, i);
                    _fsck_disk(name);
                }
    return(0);
}

int _newfs_disk(char *disk, char *mnt)
{
    int i, wait, status=0;
    char cmd[128], nice[15];
    static char *fs_wait = "/export/home";

    printf(gettext("creating filesystem on %s ...\n"), disk);

    /* don't wait for free hog filesystems to finish */ 
    wait=1; 
    nice[0] = 0; 
    if (strncmp(mnt, fs_wait, strlen(fs_wait)) == 0) 
        wait=0;  
 
    if (! wait)
        strcpy(nice, "nice -19");

    sprintf(cmd, "%s /usr/sbin/newfs %s </dev/null >/dev/null %s", nice, disk,
                wait ? "" : "&");

#ifdef DEBUG
    printf("_newfs_disk: %s\n", cmd);
#endif DEBUG
 
#ifndef DEBUG
#ifndef NONEWFS
    status = system(cmd);
    status >>= 8;
#endif NONEWFS
#endif DEBUG
    return(status);
}

void _fsck_disk(char *disk)
{
    char cmd[128];

    printf(gettext("checking filesystem on %s ...\n"), disk);

    sprintf(cmd, "/usr/sbin/fsck %s </dev/null >/dev/null", disk);

#ifdef DEBUG
    printf("_fsck_disk: %s\n", cmd);
#endif DEBUG

    system(cmd);
}
