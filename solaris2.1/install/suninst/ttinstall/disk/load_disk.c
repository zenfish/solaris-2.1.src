#ifndef lint
#ident   "@(#)load_disk.c 1.3 92/06/01 SMI"
#endif    /* lint */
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
#include <stdlib.h>
#include <sys/param.h>
#include <string.h>
#include "disk_def.h"

extern struct disk    *disks;

/* build a disk list for testing purposes */
struct disk *
_load_disks()
{
	struct disk		*disk, *dp;
    ushort      i;
    char name[30], path[80];
    int ncyl, nhead, nsect;
    FILE *fp;

    if ((fp = fopen("disklist", "r")) == NULL)
        return(NULL);

    while (fscanf(fp, "%s %s %d %d %d\n", name, path, &ncyl, &nhead, &nsect)
           != EOF) {

        disk = _alloc_disk(name, path);

        disk_state(disk) = D_OK;
        disk->ncyl  = ncyl;
        disk->nhead = nhead;
        disk->nsect = nsect;
        for (i=0; i < NUMPARTS; i++) {
            disk->orig[i].start_cyl = 0;
            disk->orig[i].num_blocks = 0;
        }
    }

    _sort_disks();
    return(disks);
}
