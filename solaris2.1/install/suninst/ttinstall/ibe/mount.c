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
#ident "@(#)mount.c 1.9 92/09/22"

#include <stdio.h>
#include <sys/param.h>
#include <sys/types.h>
#include <unistd.h>
#include <errno.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mntent.h>
#include "disk.h"
#include "software.h"
#include "filesys.h"

/* local function declarations */
static int mount_sort(const mount_list_t **part1, const mount_list_t **part2);


/*
 * mount_fs()
 *
 * This function ufs mounts a filesystem on the directory specified.
 * The device passed in must be in the form /dev/dsk/cXtYdZsT.
 *
 * This function nfs mounts a filesystem on the directory specified.
 * The remote filesystem must be specified in server:directory form.
 * Each nfs mount is attempted only once.  
 *
 * Return Values :
 *	0 = no error
 *	non-zero = an error occurred
 */
int
mount_fs(char *from_target, char *mnt_pt, char *fstype)
{
	char cmd[2 * MAXPATHLEN];

	if (strcmp(fstype, MNTTYPE_UFS) == 0) {
		sprintf(cmd, "/usr/sbin/mount -F %s %s %s > /dev/null 2>&1",
			 fstype, from_target, mnt_pt);
	} else if (strcmp(fstype, MNTTYPE_NFS) == 0) {
		sprintf(cmd, 
		"/usr/sbin/mount -o retry=0 -F %s %s %s > /dev/null 2>&1",
			fstype, from_target, mnt_pt);
	} else
		/* neither NFS nor UFS */
		return(ERROR);
	
	return(system(cmd));
}


/*
 * create_mount_fs()
 *
 * This function mounts all the disk partitions in order.
 * 
 * It assumes that
 * 	1. mount_list contains a sorted list of mount points
 * 	2. basedir should be prepended to all mount points
 *
 * Return Value :
 * 	0 : no error
 * 	-1: error occurred
 * 
 */
int
create_mount_fs(mount_list_t *mount_list[], char * basedir, int fiodio_on,
		FILE *restart_fp)
{
	char	mount_point[MAXPATHLEN];
	int	mnt_cnt;

	/* mount the fs specified by the mount list */
	for (mnt_cnt = 0; mount_list[mnt_cnt] != NULL; mnt_cnt++) {

		/* swap is a special case, it's handled via add_swap() */
		if (!strcmp(MNTTYPE_SWAP, mount_list[mnt_cnt]->mount_pt))
			continue;
	
		/* if basedir exists, prepend it to the mount_points */
		if (basedir != NULL) {
			sprintf(mount_point, "%s%s", basedir, 
				mount_list[mnt_cnt]->mount_pt);
		} else {
			strcpy(mount_point, mount_list[mnt_cnt]->mount_pt);
		}

		/* strip off any trailing "/"s */
		if (mount_point[strlen(mount_point)-1] == '/')
			mount_point[strlen(mount_point)-1] = '\0';

		if (create_dir(mount_point) != NOERR)
			return(ERROR);

		/* don't mount the nfs partitions */
		if(!strcmp(MNTTYPE_NFS, mount_list[mnt_cnt]->fs_type) )
			continue;
		
		/* don't mount the optional /export/home* partitions */
		if(!strncmp("/export/home", mount_list[mnt_cnt]->mount_pt, 12))
			continue;
		
		/* mount the disk partitions */
		if (mount_fs(mount_list[mnt_cnt]->part_name,
			mount_point, mount_list[mnt_cnt]->fs_type)) {
			write_status(gettext("Mount of %s failed"), 
							mount_point);
			return(ERROR);
		}

		/* setup to restart suninstall if necessary */
		if(restart_fp != NULL) {
			fprintf(restart_fp,"umount %s\n",mount_point);
			fflush(restart_fp);
		}
	
		/* turn on asynch directory writes if so configured */
		if (fiodio_on == 1)
			fiodio(mount_point, 1);
	}

	return(NOERR);
}

/*
 * find_mnt_pt()
 *
 * This function finds the mount_list entry for the mount point with the
 * name of the passed in arg mnt_pt.  The mount_list must be null terminated.
 *
 * Return Value
 *	pointer to mount_list_t : if the mnt_pt is in the mount_list
 *	(mount_list_t *)NULL : if the mnt_pt is NOT in the mount_list
 */
mount_list_t *
find_mnt_pt(char *mnt_pt, mount_list_t *mount_list[])
{
	int mnt_cnt;
	
	for (mnt_cnt = 0; mount_list[mnt_cnt] != NULL; mnt_cnt++) {
		if (!strcmp(mount_list[mnt_cnt]->mount_pt, mnt_pt))
			return(mount_list[mnt_cnt]); /* got it */
	}
	return((mount_list_t *)NULL);	/* nope, it's not here */

}

/*
 * unmount_all()
 *
 * This function unmounts all the filesystems in the mount_list, in reverse
 * alphabetical order. 
 */
void
unmount_all(mount_list_t * mount_list[], char *basedir)
{
	char	cmd[MAXPATHLEN + 32];
	char	mount_point[MAXPATHLEN];
	int 	mnt_cnt;
	
	for (mnt_cnt = 0; mount_list[mnt_cnt] != NULL; mnt_cnt++) 
		;

	for (mnt_cnt--; mnt_cnt >= 0; mnt_cnt--) {
		/* skip swap mount pt */
		if (!strcmp(mount_list[mnt_cnt]->mount_pt, MNTTYPE_SWAP))
			continue;
		
		/* nfs partitions aren't mounted, so ignore */
		if(!strcmp(MNTTYPE_NFS, mount_list[mnt_cnt]->fs_type) )
			continue;
		
		/* /export/home* partitions aren't mounted, so ignore */
		if(!strncmp("/export/home", mount_list[mnt_cnt]->mount_pt, 12))
			continue;

		/* if basedir exists, prepend it to the mount_points */
		if (basedir != NULL) {
			sprintf(mount_point, "%s%s", basedir, 
				mount_list[mnt_cnt]->mount_pt);
		} else 
			strcpy(mount_point, mount_list[mnt_cnt]->mount_pt);

		/* strip off any trailing "/"s */
		if (mount_point[strlen(mount_point)-1] == '/') {
			mount_point[strlen(mount_point)-1] = '\0';
		}

		/* unmount, ignore failure */
		sprintf(cmd, "/usr/sbin/umount %s", mount_point);
		system(cmd);
	}
}

void
free_mount_list(mount_list_t * mount_list[])
{
	int mnt_cnt;

	for (mnt_cnt = 0; mount_list[mnt_cnt] != NULL; mnt_cnt++) {
		free((void *)mount_list[mnt_cnt]);
		mount_list[mnt_cnt] = (mount_list_t *)NULL;
	}
}


void
cleanup_mounts(mount_list_t * mount_list[])
{
	int mnt_cnt;
	char	mount_point[MAXPATHLEN];

	for (mnt_cnt = 0; mount_list[mnt_cnt] != NULL; mnt_cnt++)  {
		/* ignore those mount points that weren't mounted */
		if((!strcmp(MNTTYPE_SWAP, mount_list[mnt_cnt]->mount_pt)) ||
		  (!strcmp(MNTTYPE_NFS, mount_list[mnt_cnt]->fs_type)))
			continue;

		/* if basedir exists, prepend it to the mount_points */
		if (get_inst_bdir() != NULL) {
			sprintf(mount_point, "%s%s", get_inst_bdir(), 
				mount_list[mnt_cnt]->mount_pt);
		} else {
			strcpy(mount_point, mount_list[mnt_cnt]->mount_pt);
		}

		/* strip off any trailing "/"s */
		if (mount_point[strlen(mount_point)-1] == '/')
			mount_point[strlen(mount_point)-1] = '\0';
	
		if(!strncmp("/export/home", mount_list[mnt_cnt]->mount_pt, 12)){
			/* mount ufs partitions not previously mounted */	
			if(mount_fs(mount_list[mnt_cnt]->part_name,
				mount_point, mount_list[mnt_cnt]->fs_type)) {
				write_status(gettext("Mount of %s failed"), 
							mount_point);
			}
		} else 
			/* turn off async writes */
			fiodio(mount_point, 0);
	}
}



/*
 * create_mount_list()
 *
 * This function makes and sorts a list of all mount points
 * 
 * It assumes that
 * 	1. all the filesystems have been created and/or fsck'ed.
 *  	2. disk_head must be pointing to the head of the list of disks.
 *
 *
 * Make a list of all mount points... in mount_list_t structures and
 * put the pointers to each structure into the mount_list[] array
 * 
 * Return Value :
 * 	0 : no error
 * 	-1: error occurred
 * 
 */
int
create_mount_list(struct disk *disks, ClientFS * cfs, 
		  mount_list_t *mount_list[])
{
	struct disk	*disk_p = disks;
	mount_list_t *mount_list_p;
	int	mnt_cnt = 0;
	int	i;

	/* for each disk, get the mount points for that disk */
	while (disk_p != (struct disk *)NULL) {

		/* for each partition on a disk */
		for (i = 0; i < NUMPARTS; i++) {
			
			/* if we arent' using it, skip it */
			if ((mount(disk_p,i))[0] == '\0')
				continue;

			/* exit if too many mount points */
			if (mnt_cnt > NMOUNTS -1) 
				return (ERROR);

			/* allocate a mount_list_t structure */
			if((mount_list[mnt_cnt] = malloc(sizeof(mount_list_t)))
								== NULL)
				return(ERROR);

			/* zero out mount_list[mnt_cnt] data structure  */
			memset(mount_list[mnt_cnt], 0, sizeof(mount_list_t));

			/* fill the mount_list data structure */
			sprintf(mount_list[mnt_cnt]->part_name, 
				"/dev/dsk/%ss%d", disk_p->name, i);
			strcpy(mount_list[mnt_cnt]->mount_pt, mount(disk_p, i));
			if(strcmp(mount(disk_p, i), MNTTYPE_SWAP) == 0)
				strcpy(mount_list[mnt_cnt]->fs_type, 
								MNTTYPE_SWAP);
			else
				strcpy(mount_list[mnt_cnt]->fs_type, 
								MNTTYPE_UFS);

			mnt_cnt++;
		}
		disk_p = next_disk(disk_p);
	}

	/* get NFS mount points */
	if (cfs != (ClientFS *)NULL) {
		for (i=0; i< N_CLIENT_FS; i++) {

			/* if we arent' using it, skip it */
			if (cfs[i].mnt_pt[0] == '\0')
				continue;

			/* exit if too many mount points */
			if (mnt_cnt > NMOUNTS -1) 
				return (ERROR);

			/* allocate a mount_list_t structure */
			if((mount_list[mnt_cnt] = malloc(sizeof(mount_list_t)))
								== NULL)
				return(ERROR);

			/* nullify it */
			memset(mount_list[mnt_cnt], 0, sizeof(mount_list_t));

			/* fill the mount list data structure */
			sprintf(mount_list[mnt_cnt]->part_name, "%s:%s", 
					cfs[i].hostname, cfs[i].export_path);
			strcpy(mount_list[mnt_cnt]->mount_pt, cfs[i].mnt_pt);
			strcpy(mount_list[mnt_cnt]->fs_type, MNTTYPE_NFS);
			mnt_cnt++;
		}
	}

	/* null terminate the mount_list array */
	mount_list[mnt_cnt] = NULL;

	/* sort the list to make the mounts correct, */
	qsort((char *)mount_list, mnt_cnt, sizeof(mount_list_t *),
	      (int (*)(const void *, const void *))mount_sort);

	return(NOERR);
}

/*
 * mount_sort()
 *
 * This function is used as the comparison function of qsort used in
 * si_mount_disks.
 *
 */
static int
mount_sort(const mount_list_t **part1, const mount_list_t **part2)
{
	return(strcmp((**part1).mount_pt, (**part2).mount_pt));
}


/*
 * swap_add()
 *
 * This function sets up swap
 * Return Values :
 *	none - always successful
 */
void
swap_add(struct disk *disks, FILE *restart_fp)
{
	int	part_count;
	char 	swap_cmd[MAXPATHLEN];
	struct disk *disk_p;

	/* for each disk */
	for(disk_p = disks; disk_p != (struct disk *)NULL; 
						disk_p = next_disk(disk_p)) {
		for (part_count = 0; part_count < NUMPARTS; part_count++) {

			/* if mount point is "swap", add it to swap space */
			if(strcmp(mount(disk_p,part_count),MNTTYPE_SWAP) == 0) {
				sprintf(swap_cmd, 
					"/usr/sbin/swap -a /dev/dsk/%ss%d",
					disk_p->name, part_count);
				system(swap_cmd);
				/* setup for restart if necessary */
				fprintf(restart_fp,"swap -d /dev/dsk/%ss%d\n",
					disk_p->name, part_count);
				fflush(restart_fp);
			}
		}

	}
}

