#ident "@(#)si_mount.c 1.16 92/03/30"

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
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mntent.h>
#include <stdio.h>
#include <sys/socket.h>
#include <sys/stream.h>
#include <sys/dditypes.h>
#include <netdb.h>
#include <netdir.h>

#include "suninstall.h"

/*
 * This is the max mount pts the mount code can handle. I would use a system
 * parameter, but there are 2 "NMOUNT" #defines, one in sys/mnttent.h (100)
 * and one in sys/param.h (40)  I don't know which is correct, so I'm making
 * the number bigger than both.
 */
#define	MAX_MOUNT_PTS	128

/*
 *  #device	device		mount	FS	fsck	auto-	mount
 *  #to mount	to fsck		point	type	pass	mount?	options
 */
#define SI_UFS_VFSTAB_ENTRY "/dev/dsk/%s \t/dev/rdsk/%s \t%s \t%s \t%d \t%s \t%s\n"
#define SI_NFS_VFSTAB_ENTRY "%s \t- \t%s \t%s \t- \t%s \t%s\n"
#define SI_SWAP_VFSTAB_ENTRY "/dev/dsk/%s \t- \t- \t%s \t- \tno \t-\n"

int total_active_partitions = 0;/* total # partitions to be mounted */

/*
 * Local Variables and typedefs
 */
static mount_list_t *mount_list[MAX_MOUNT_PTS];

/*
 * local function declarations
 */
static int si_partitions_cmp(const mount_list_t **part1,
			     const  mount_list_t **part2);
static int add_mnt_ent(FILE *fp, mount_list_t *mp, int fsck_pass,
		       const char *automount, const char *mnt_opts);

/*
 * si_mount_part()
 *
 * This function ufs mounts a filesystem on the device specified.
 * The device passed in must be the simple form (i.e. cXtYdZsT).
 *
 * A fatal error is returned when the mount fails, as it must not at the
 * installation stage... something must be hosed.
 *
 * Return Values :
 *	0 = no error
 *	non-zero = an error occurred
 */
int
si_mount_part(const char *from_target, const char *mnt_pt, const char *fstype)
{
	char cmd[2 * MAXPATHLEN];

	if (strcmp(fstype, MNTTYPE_UFS) == 0) {
		sprintf(cmd, "%s -F %s %s/%s %s > /dev/null 2>&1",
			SI_MOUNT, fstype, SI_BLK_DISK, from_target, mnt_pt);
	} else if (strcmp(fstype, MNTTYPE_NFS) == 0) {
		sprintf(cmd, "%s -F %s %s %s > /dev/null 2>&1",
			SI_NFS_MOUNT, fstype, from_target, mnt_pt);
	} else
		/* neither NFS nor UFS */
		return(-1);
	
	return(si_system(cmd));
}

/*
 * si_mount_disks()
 *
 * This function sorts and mounts all the disk partitions in order.
 * 
 * It assumes that
 * 	1. all the filesystems have been created and/or fsck'ed.
 *  	2. si_disk_head must be pointing to the head of the list of disks.
 * 	3. total_active_partitions must be set and correct.
 *
 * Return Value :
 * 	0 : no error
 * 	-1: error occurred
 * 
 */
int
si_mount_disks(struct disk *disk_head)
{
	char	disk_part_name[MAXPATHLEN];
	char	mount_point[MAXPATHLEN];
	struct disk	*disk_p = disk_head;
	mount_list_t *mount_list_p;
	int	mnt_cnt = 0;
	int	part_count;

	if (total_active_partitions > MAX_MOUNT_PTS - 1) {
		si_log(SI_E_MAX_PARTS, total_active_partitions, MAX_MOUNT_PTS);
		return(-1);
	}

	/*
	 * Let's make a sorted mount list... in mount_list_t structures and
 	 * put the pointers to each structure into the mount_list[] array
 	 */
	/* for each disk */
	while (disk_p != (struct disk *)NULL) {

		/* for each partition on each disk */
		for (part_count = 0; part_count < NUMPARTS; part_count++) {

			/* if we arent' using it, skip it */
			if (!is_valid_partition(disk_p, part_count))
				continue;

			/* allocate a mount_lisst_t structure */
			if ((mount_list_p = (mount_list_t *)malloc(
			   sizeof(mount_list_t))) == (mount_list_t *)NULL) {
				si_log(SI_E_MALLOC, "si_mount_disks()");
				return(-1);
			}

			/* put in array and nullify it */
			mount_list[mnt_cnt] = mount_list_p;
			bzero(mount_list_p, sizeof(mount_list_t));

			/*
			 * form partition name from disk name
			 * 
			 * XXX -  depending on if names change for
			 * disks 
			 */
			sprintf(disk_part_name, "%ss%d", disk_p->name,
				part_count);

			strcpy(mount_list_p->part_name,	disk_part_name);

			strcpy(mount_list_p->mount_pt,
				disk_p->part[part_count].mount_pt);

			/*
			 * assume fs_type of ufs, except for the swap
			 * partitions.
			 */
			if (!strcmp(MNTTYPE_SWAP,
				    disk_p->part[part_count].mount_pt))
				strcpy(mount_list_p->fs_type, MNTTYPE_SWAP);
			else
				strcpy(mount_list_p->fs_type, MNTTYPE_UFS);
				       
#ifdef DEBUG
			si_log("mount_pt = %s, part_name = %s\n",
			       mount_list[mnt_cnt]->mount_pt,
			       mount_list[mnt_cnt]->part_name);
#endif

			mnt_cnt++;
		}
		disk_p = disk_p->next;
	}

	/*
	 * sort the list to make the mounts correct, 
	 * XXX - unfortunatly, this qsort routine bars with a warning about
	 * the compare routine, that I just don't know how to shut up.
	 */
	qsort((char *)mount_list, total_active_partitions,
	      sizeof(mount_list_t *),
	      (int (*)(const void *, const void *))si_partitions_cmp);

	/* do the actual mounts */

	for (mnt_cnt = 0;
	     mnt_cnt < total_active_partitions;
	     mnt_cnt++) {

		/*
		 * We don't mount swap during install, so let's special case
		 * it here 
		 */
		if (strcmp(MNTTYPE_SWAP, mount_list[mnt_cnt]->fs_type) == 0)
			continue;
		
		if (strcmp(mount_list[mnt_cnt]->mount_pt, SI_ROOT_STRING)== 0) {
			/* if root, don't append the "/" to "/a" */
			strcpy(mount_point, SI_MOUNT_DIR);
		} else {
			/* prepend the SI_MOUNT_DIR */
			sprintf(mount_point, "%s%s", SI_MOUNT_DIR, 
				mount_list[mnt_cnt]->mount_pt);
		}
		
		if (si_make_mount_pt(mount_point) != 0)
			return(-1);

		if (si_mount_part(mount_list[mnt_cnt]->part_name,
			mount_point, MNTTYPE_UFS)) {
			si_log(SI_E_MOUNT, mount_point);
			return(-1);
		}
		fiodio(mount_point, 1);
	}

	return(0);
}

/*
 * si_partitions_cmp()
 *
 * This function is used as the comparison function of qsort used in
 * si_mount_disks.
 *
 */
static int
si_partitions_cmp(const mount_list_t **part1, const mount_list_t **part2)
{
	return(strcmp((**part1).mount_pt, (**part2).mount_pt));
}


/*
 * setup_vfstab
 *
 * This function sets up the /etc/vfstab.  In order to have it copied to the
 * correct file system at the end, it is made and then put in /tmp/root/etc,
 * to be copied over when the real filesystem would be.
 *
 * Return Value :
 * 		0 if no error occured
 * 		-1 if an error occured
 */
int
setup_vfstab(ClientFS cfs[])
{
	FILE 	*fp;
	FILE 	*hostsfp;
	char 	cmd[2 * MAXPATHLEN];
	int	fsck_pass;
	mount_list_t *tmp_mp;
	int mnt_cnt;
#define TMP_VFSTAB	"/tmp/vfstab"
	
	/*
	 * if the  user  specified a /tmp mount pt, get rid of  the tmpfs
	 * entry in the default /etc/vfstab
	 */
	if (find_mnt_pt(SI_TMP_NAME)) {
		/* get rid of the /tmp swap entry */
		sprintf(cmd, "grep -v %s %s%s > %s",
			SI_TMP_NAME, SI_MOUNT_DIR, VFSTAB, TMP_VFSTAB);
		if (si_system(cmd)) {
			si_log(SI_E_CMD_FAILED, cmd);
			return(-1);
		}
	} else {
		/* put vfstab in /tmp */
		sprintf(cmd, "cp %s%s %s", SI_MOUNT_DIR, VFSTAB, TMP_VFSTAB);
		if (si_system(cmd)) {
			si_log(SI_E_CMD_FAILED, cmd);
			return(-1);
		}
	}

	/*
	 * Now, lets add the entries to the vfstab
		
		fclose(fp);

	 * The /tmp should already be in the fstab, from the default.
	 * 
	 * Add / and /usr first
	 */
	if ((fp = fopen(TMP_VFSTAB, "a")) == (FILE *)NULL) {
		si_log(SI_E_OPEN, TMP_VFSTAB, strerror(errno));
		return(-1);
	}
	fsck_pass = 1;
	tmp_mp = find_mnt_pt("/");
	if (tmp_mp == (mount_list_t *)NULL) {
		si_log(SI_E_FIND_MOUNT_PT, "root");
		return(-1);
	}
	if (add_mnt_ent(fp, tmp_mp, fsck_pass,"no", "-") == EOF) {
		si_log(SI_E_ADD_MOUNT_ENT, "root");
		fclose(fp);
		return(-1);
	}
	

	fsck_pass++;
	switch (install_type) {
	case SI_STANDALONE:
	case SI_SERVER:
		tmp_mp = find_mnt_pt("/usr");
		if (tmp_mp != (mount_list_t *)NULL) {
			if (add_mnt_ent(fp,tmp_mp,fsck_pass,"no","-") == EOF) {
				si_log(SI_E_ADD_MOUNT_ENT, "/usr");
				fclose(fp);
				return(-1);
			}
		}
		break;
	case SI_DATALESS: {
		mount_list_t tmp_ml;
		char tmpmnt_pt[MAXPATHLEN+1];

		bzero((char *)&tmp_ml, sizeof(tmp_ml));
		
		/* /usr path */
		
		tmp_mp = &tmp_ml;
	
		sprintf(tmp_ml.part_name,"%s:%s", cfs[CLIENT_USR].hostname,
			cfs[CLIENT_USR].export_path);
		strcpy(tmp_ml.mount_pt, "/usr");
		strcpy(tmp_ml.fs_type, MNTTYPE_NFS);
		
		if (add_mnt_ent(fp, tmp_mp, fsck_pass,"no", "ro") == EOF) {
			si_log(SI_E_ADD_MOUNT_ENT, "/usr");
			fclose(fp);
			return(-1);
		}

		sprintf(tmp_ml.part_name,"%s:%s", cfs[CLIENT_KVM].hostname,
			cfs[CLIENT_KVM].export_path);
		strcpy(tmp_ml.mount_pt, "/usr/kvm");
		strcpy(tmp_ml.fs_type, MNTTYPE_NFS);
		
		if (add_mnt_ent(fp, tmp_mp, fsck_pass,"no", "ro") == EOF) {
			si_log(SI_E_ADD_MOUNT_ENT, "/usr/kvm");
			fclose(fp);
			return(-1);
		} /* end of if */

		/* create mount point and add mount entry for optional mt_pts */
		if (cfs[CLIENT_OPT1].mnt_pt[0] != NULL) {
			sprintf(tmp_ml.part_name,"%s:%s", 
			cfs[CLIENT_OPT1].hostname,cfs[CLIENT_OPT1].export_path);
			strcpy(tmp_ml.mount_pt, cfs[CLIENT_OPT1].mnt_pt);
			strcpy(tmp_ml.fs_type, MNTTYPE_NFS);
			if (add_mnt_ent(fp, tmp_mp, fsck_pass,"yes", "ro") 
								== EOF) {
				si_log(SI_E_ADD_MOUNT_ENT, 
						cfs[CLIENT_OPT1].mnt_pt);
				fclose(fp);
				return(-1);
			} /* end of if */
			sprintf(tmpmnt_pt, "%s%s",SI_MOUNT_DIR, 
						cfs[CLIENT_OPT1].mnt_pt);
			if(!(FILE_EXISTS(tmpmnt_pt))){
				if (si_make_mount_pt(tmpmnt_pt) != 0)
					return(-1);
			}
		} /* end of if */

		if (cfs[CLIENT_OPT2].mnt_pt[0] != NULL) {
			sprintf(tmp_ml.part_name,"%s:%s", 
			cfs[CLIENT_OPT2].hostname,cfs[CLIENT_OPT2].export_path);
			strcpy(tmp_ml.mount_pt, cfs[CLIENT_OPT2].mnt_pt);
			strcpy(tmp_ml.fs_type, MNTTYPE_NFS);
		
			if (add_mnt_ent(fp, tmp_mp, fsck_pass,"yes", "ro") 
								== EOF) {
				si_log(SI_E_ADD_MOUNT_ENT, 
						cfs[CLIENT_OPT2].mnt_pt);
				fclose(fp);
				return(-1);
			} /* end of if */
			sprintf(tmpmnt_pt, "%s%s",SI_MOUNT_DIR, 
						cfs[CLIENT_OPT2].mnt_pt);
			if(!(FILE_EXISTS(tmpmnt_pt))){
				if (si_make_mount_pt(tmpmnt_pt) != 0)
					return(-1);
			}
		} /* end of if */

		/*
		 * Add entries to /etc/hosts for servers of dataless mount 
		 * points -- add both /usr and /usr/kvm as well as optional
		 * mount points in case a name service is not running.
		 */
		if((hostsfp = fopen("/etc/hosts", "a")) == (FILE *)NULL)
			return(-1);

		/* Add entry to to mount /usr from */
		fprintf(hostsfp,"%s\t%s\n",cfs[CLIENT_USR].ip_addr, 
						cfs[CLIENT_USR].hostname);

		/* Add entry to to mount /usr/kvm from */
		if(strcmp(cfs[CLIENT_USR].hostname, cfs[CLIENT_KVM].hostname)){
			fprintf(hostsfp,"%s\t%s\n",cfs[CLIENT_KVM].ip_addr, 
						cfs[CLIENT_KVM].hostname);
		}

		/* Add entry to mount first optional file system from */
		if(cfs[CLIENT_OPT1].mnt_pt[0] != '/0') {
			if((strcmp(cfs[CLIENT_USR].hostname, 
						cfs[CLIENT_OPT1].hostname)) ||
				(strcmp(cfs[CLIENT_KVM].hostname, 
						cfs[CLIENT_OPT1].hostname))) {
				fprintf(hostsfp,"%s\t%s\n",
						cfs[CLIENT_OPT1].ip_addr, 
						cfs[CLIENT_OPT1].hostname);
			}
		}

		/* Add entry to mount second optional file system from */
		if(cfs[CLIENT_OPT2].mnt_pt[0] != '/0') {
			if((strcmp(cfs[CLIENT_USR].hostname, 
						cfs[CLIENT_OPT2].hostname)) ||
				(strcmp(cfs[CLIENT_KVM].hostname, 
						cfs[CLIENT_OPT2].hostname)) ||
				(strcmp(cfs[CLIENT_OPT1].hostname, 
						cfs[CLIENT_OPT2].hostname))) {
				fprintf(hostsfp,"%s\t%s\n",
						cfs[CLIENT_OPT2].ip_addr, 
						cfs[CLIENT_OPT2].hostname);
			}
		}

		fclose(hostsfp);

		} /* end of this one case */
		break;
		
	}
	
	/*
	 * Add entries, except for / and /usr, which we just added
	 *
	 * XXX - the fsck_pass should be made to take advantage of paralell
	 *  	fsck's. Think of large servers with many disks.
	 */
	for (mnt_cnt = 0;
	     mnt_cnt < total_active_partitions;
	     mnt_cnt++) {
		tmp_mp = mount_list[mnt_cnt];
		
		if (!strcmp(tmp_mp->mount_pt, "/") ||
		    !strcmp(tmp_mp->mount_pt, "/usr"))
			continue;
		fsck_pass++;
		
		if (add_mnt_ent(fp, tmp_mp, fsck_pass, "yes", "-") == EOF) {
			si_log(SI_E_ADD_MOUNT_ENT, tmp_mp->mount_pt);
			fclose(fp);
			return(-1);
		}
	}
	
	fclose(fp);
	
	/*
	 * put vfstab where it belongs, in /etc/vfstab, so it get's copied
	 * at the end correctly and to cover for copyback, copy it to the
	 * real filesystem also, just in case.
	 */
	sprintf(cmd, "cp %s %s%s", TMP_VFSTAB, SI_WRITABLE_ROOT, VFSTAB);
	/* HACK-- to avoid problem with system calls, try try again! */
	if (si_system(cmd)) {
		if (si_system(cmd)) {
			if (si_system(cmd)) {
				if (si_system(cmd)) {
					if (si_system(cmd)) {
						si_log(SI_E_CMD_FAILED, cmd);
						return(-1);
					}
				}
			}
		}
	}
	sprintf(cmd, "cp %s %s%s", TMP_VFSTAB, SI_MOUNT_DIR, VFSTAB);
	/* HACK-- to avoid problem with system calls, try try again! */
	if (si_system(cmd)) {
		if (si_system(cmd)) {
			if (si_system(cmd)) {
				if (si_system(cmd)) {
					if (si_system(cmd)) {
						si_log(SI_E_CMD_FAILED, cmd);
						return(-1);
					}
				}
			}
		}
	}
	return(0);
}

/*
 * find_mnt_pt()
 *
 * This function finds the mount_list entry for the mount point with the
 * name of the passed in arg mnt_pt.  total_active_partitions must be
 * correct.
 *
 * Return Value
 *	pointer to mount_list_t : if the mnt_pt is in the mount_list
 *	(mount_list_t *)NULL : if the mnt_pt is NOT in the mount_list
 */
mount_list_t *
find_mnt_pt(const char *mnt_pt)
{
	int mnt_cnt;
	
	for (mnt_cnt = 0;
	     mnt_cnt < total_active_partitions;
	     mnt_cnt++) {
		if (!strcmp(mount_list[mnt_cnt]->mount_pt, mnt_pt))
			return(mount_list[mnt_cnt]); /* got it */
	}
	return((mount_list_t *)NULL);	/* nope, it's not here */

}

/*
 *  #device	device		mount	FS	fsck	auto-	mount
 *  #to mount	to fsck		point	type	pass	mount?	options
 */

static int
add_mnt_ent(FILE *fp, mount_list_t *mp, int fsck_pass, const char *automount,
	    const char *mnt_opts)
{
	char entry [4 * MAXPATHLEN];
	char *format_str;

	if (!strcmp(MNTTYPE_SWAP, mp->fs_type)) {
		format_str = SI_SWAP_VFSTAB_ENTRY;
		sprintf(entry, format_str, mp->part_name, mp->fs_type);  
	} else if (!strcmp(MNTTYPE_UFS, mp->fs_type)) {
		format_str = SI_UFS_VFSTAB_ENTRY;
		sprintf(entry, format_str, mp->part_name, mp->part_name,
			mp->mount_pt, mp->fs_type, fsck_pass, automount,
			mnt_opts);
	} else if (!strcmp(MNTTYPE_NFS, mp->fs_type)) {
		format_str = SI_NFS_VFSTAB_ENTRY;
		sprintf(entry, format_str, mp->part_name, 
			mp->mount_pt, mp->fs_type, automount, mnt_opts);
        }
#ifdef DEBUG
        si_log("vfstab entry = %s", entry);
#endif
	return(fputs(entry, fp));
}


/*
 * si_unmount_all()
 *
 * This function unmounts all the filesystems in the mount_list, in reverse
 * alphabetical order. total_active_partitions must be correct.
 */
void
si_unmount_all()
{
	char	cmd[MAXPATHLEN + 32];
	char	mount_point[MAXPATHLEN];
	int 	mnt_cnt;
	
	for (mnt_cnt = total_active_partitions - 1;
	     mnt_cnt >= 0; 
	     mnt_cnt--) {
		/* skip swap mount pt */
		if (strcmp(mount_list[mnt_cnt]->mount_pt, MNTTYPE_SWAP) == 0)
			continue;

		if (strcmp(mount_list[mnt_cnt]->mount_pt, SI_ROOT_STRING)
		    == 0) {
			/* if root, don't append the "/" to "/a" */
			strcpy(mount_point, SI_MOUNT_DIR);
		} else {
			/* prepend the SI_MOUNT_DIR */
			sprintf(mount_point, "%s%s", SI_MOUNT_DIR, 
				mount_list[mnt_cnt]->mount_pt);
		}

		sprintf(cmd, "%s %s", SI_UMOUNT, mount_point);
		/*
		 * who cares if umount fails, we're going to reboot anyway
		 */
		si_system(cmd);
	}
}

void
si_free_mount_list()
{
	int mnt_cnt;

	for (mnt_cnt = 0;
	     mnt_cnt < total_active_partitions;
	     mnt_cnt++) {
		if (mount_list[mnt_cnt]) {
			free((void *)mount_list[mnt_cnt]);
			mount_list[mnt_cnt] = (mount_list_t *)NULL;
		} else {
			return;	/* no more mount structures */
		}
	}
}


