#ifndef lint
#ident   "@(#)disk_util.c 1.4 92/06/23 SMI"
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
#include "disk_def.h"

extern struct disk *disks;

extern Units_t      display_units;
extern Install_t    install_type;
extern int          num_clients;
extern int          client_swap;

/*
 * sorts disks:
 * if targets 0 & 3 exist, exchange them,
 * else if target 3 exists, make it first in list
 */
void _sort_disks()
{
    struct disk *dp, *prev, *dp0, *pr0, *dp3, *pr3;

    prev = 0;
    for (dp=disks; dp; dp=next_disk(dp)) {
        if (strcmp(disk_name(dp), "c0t3d0") == 0) {
            break;
        }
        prev = dp;
    }
    dp3 = dp;
    pr3 = prev;

    prev = 0;
    for (dp=disks; dp; dp=next_disk(dp)) {
        if (strcmp(disk_name(dp), "c0t0d0") == 0) {
            break;
        }
        prev = dp;
    }
    dp0 = dp;
    pr0 = prev;

    if (dp0 && dp3) {
        if (next_disk(dp0) == dp3) dp = dp0;
        else dp = next_disk(dp0);
        if (next_disk(dp3) != dp0) next_disk(dp0) = next_disk(dp3);
        else next_disk(dp0) = dp3;
        next_disk(dp3) = dp;

        if (pr0 == 0 ) disks = dp3;
        else if (pr0 != dp3) next_disk(pr0) = dp3;

        if (pr3 == 0 ) disks = dp0;
        else if (pr3 != dp0) next_disk(pr3) = dp0;

    }
    else if (pr3 != 0 && dp3) {
        next_disk(pr3) = next_disk(dp3);
        next_disk(dp3) = disks;
        disks = dp3;
    }
}

/*
 * blocks2size()
 * 
 * Function: Convert the number of blocks to the current units representation.
 * Parameters: size - The number of blocks. Returns: The converted size.
 */
daddr_t
blocks2size(struct disk *dp, daddr_t size)
{
    switch (display_units) {
    case D_MBYTE:
        size = blocks_to_mb(size);
        break;
    case D_KBYTE:
        size = blocks_to_kb(size);
        break;
    case D_BLOCK:
        break;
    case D_CYLS:
        size = blocks_to_cyls(dp, size);
        break;
    case D_BYTE:
        size = blocks_to_bytes(size);
        break;
    }
    return (size);
}

/*
 * convert_from_size()
 * 
 * Function: Convert the size in the current units representation to the
 * number of blocks, rounded to a cylinder boundary.
 * Parameters: size - The size. Returns: The number of blocks.
 */
daddr_t
size2blocks(struct disk *dp, daddr_t size)
{
    switch (display_units) {
    case D_MBYTE:
        size = mb_to_blocks(dp, size);
        break;
    case D_KBYTE:
        size = kb_to_blocks(dp, size);
        break;
    case D_BLOCK:
        size = blocks_to_blocks(dp, size);
        break;
    case D_CYLS:
        size = cyls_to_blocks(dp, size);
        break;
    case D_BYTE:
        size = bytes_to_blocks(dp, size);
        break;
    }
    return (size);
}

daddr_t
mnt_pnt_size(char *fs)
{
    struct mnt_pnt d;

    if (find_mnt_pnt(fs, &d))
        return(blocks2size(d.dp, size(d.dp, d.slice)));
    else
        return(0);
}

daddr_t
disk_size(struct disk *dp)
{
    return(blocks2size(dp, dp->nhead * dp->nsect * dp->ncyl));
}

void set_units(Units_t u)
{
    display_units = u;
}

Units_t get_units()
{
    return(display_units);
}

void set_type(Install_t type)
{
    install_type = type;
}

Install_t get_type()
{
    return(install_type);
}

void set_clients(int num)
{
    num_clients = num;
}

int get_clients(void)
{
    return(num_clients);
}

void set_client_swap(int swap)
{
    client_swap = swap;
}

int get_client_swap(void) 
{
    return(client_swap);
}
