#ident "@(#)si_disk.c 1.10 92/03/25"

/*      Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
        Sun considers its source code as an unpublished, proprietary
        trade secret, and it is available only under strict license
        provisions.  This copyright notice is placed here only to protect
        Sun in the event the source is deemed a published work.  Dissassembly,
        decompilation, or other means of reducing the object code to human
        readable form is prohibited by the license agreement under which
        this code is provided to the user or company in possession of this
        copy.
	
        RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the 
        Government is subject to restrictions as set forth in subparagraph 
        (c)(1)(ii) of the Rights in Technical Data and Computer Software 
        clause at DFARS 52.227-7013 and in similar clauses in the FAR and 
        NASA FAR Supplement.
	*/

#include <stdio.h>
#include <sys/param.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mntent.h>
#include <sys/reboot.h>
#include <sys/signal.h>
#include <sys/procset.h>

#include "suninstall.h"
#include "disk.h"


/*
 * Local Function Declarations
 */
static int si_newfs_part(const char *device);
static int si_fsck_part(const char *device);

/*
 * si_init_disks()
 *
 * This function sets up swap
 * Return Values :
 *	0 = no error
 *	-1 = an error occurred
 */
int
si_init_disks()
{
	int	part_count;
	char 	swap_cmd[MAXPATHLEN];
	struct disk *disk_p = disk_head;

	/* for each disk */
	while (disk_p != (struct disk *)NULL) {

		for (part_count = 0; part_count < NUMPARTS; part_count++) {

			if (!is_valid_partition(disk_p, part_count))
				continue;

			total_active_partitions++;

			if (strcmp(disk_p->part[part_count].mount_pt,
				   MNTTYPE_SWAP) == 0) {
				sprintf(swap_cmd, "%s%s/%ss%d",
					SI_ADD_SWAP_CMD, SI_BLK_DISK,
					disk_p->name, part_count);
				si_system(swap_cmd);
			}
		}

		disk_p = disk_p->next;
	}
	return(0);
}



/*
 * is_valid_partition()
 *
 * This function checks to see if this partition is a valid one to be
 * mounted or newfs'ed. The whole disk is not valid, unless there are no
 * other mount pts.
 *
 * A valid partition is defined as 
 *   1. a used partition (dkl_nblk != 0) and
 *   2. if it is to be mounted (option = SI_MOUNTABLE)
 * 		there must be a mount pt for this partition.
 *		(mount_pt != (char *)NULL)
 *	if it is only to be a non mounted partition, we partition the disk,
 *	but don't mount it or newfs it.
 *
 * Return values :
 * 	1 : if this is a valid partition
 * 	0 : if this is NOT a valid partition
 */

int
is_valid_partition(struct disk *disk_p, int part_count)
{
	if (disk_p->part[part_count].mount_pt[0] != '\0')
		return(1);
	else
		return(0);
}



/*
 * setup_bootblock
 *
 * This function sets up the boot block
 */
int
setup_bootblock()
{
	char path[MAXPATHLEN];
	mount_list_t *mp;
	
	/* we need the device of the root partition */

	mp = find_mnt_pt("/");	/* it can't be NULL here, it's been checked */
					   
	
	/* install boot block */
	sync(); sync(); sync();		/* just to make sure */
	
	sprintf(path, "cd %s; %s %s  %s/%s",
		SI_MOUNT_DIR, SI_INSTALLBOOT, SI_UFS_BOOT_BLOCK,
		SI_CHR_DISK,  mp->part_name);
	
	if (si_system(path)) {
		si_log(SI_E_CMD_FAILED, path);
		return(-1);
	}
	return(0);
}


