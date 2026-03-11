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
#ident "@(#)sys_setup.c 1.16 92/08/04"

#include <stdio.h>
#include <sys/param.h>
#include <sys/types.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <sys/vfstab.h>
#include <sys/mntent.h>
#include <stdlib.h>
#include "functions.h"
#include "install.h"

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
setup_vfstab(mount_list_t *mount_list[])
{
	FILE 	*fp;
	char 	cmd[2 * MAXPATHLEN];
	int	fsck_pass;
	mount_list_t *tmp_mp;
	int mnt_cnt;
	
	/*
	 * if the  user  specified a /tmp mount pt, get rid of  the tmpfs
	 * entry in the default /etc/vfstab
	 */
	if (find_mnt_pt("/tmp", mount_list)) {
		/* get rid of the /tmp swap entry */
		sprintf(cmd, "grep -v /tmp /a/etc/vfstab > /tmp/vfstab");
		if (system(cmd)) {
#ifdef DEBUG
			write_status("System command: %s failed", cmd);
#endif
			return(ERROR);
		}
	} else {
		/* put vfstab in /tmp */
		sprintf(cmd, "cp /a/etc/vfstab /tmp/vfstab");
		if (system(cmd)) {
#ifdef DEBUG
			write_status("System command: %s failed", cmd);
#endif
			return(ERROR);
		}
	}

	/*
	 * add the entries to the vfstab /tmp is already in the vfstab
	 * Add / and /usr and swap first
	 */

	if ((fp = fopen("/tmp/vfstab", "a")) == (FILE *)NULL) {
#ifdef DEBUG
		write_status("open of /tmp/vfstab failed", NULL);
#endif
		return(ERROR);
	}
	
	fsck_pass = 1;
	tmp_mp = find_mnt_pt("/", mount_list);
	if (tmp_mp == (mount_list_t *)NULL) {
#ifdef DEBUG
		write_status("Could not find %s mount point", "root");
#endif
		fclose(fp);
		return(ERROR);
	}
	if (add_vfs_ent(fp, tmp_mp, fsck_pass,"no", NULL) == EOF) {
#ifdef DEBUG
		write_status("Add of %s mount entry failed", "root");
#endif
		fclose(fp);
		return(ERROR);
	}
	
	fsck_pass++;
	tmp_mp = find_mnt_pt("/usr",mount_list);

	if (tmp_mp != (mount_list_t *)NULL) {
		if (add_vfs_ent(fp, tmp_mp, fsck_pass,"no", NULL) == EOF) {
#ifdef DEBUG
			write_status("Add of %s mount entry failed", "/usr");
#endif
			fclose(fp);
			return(ERROR);
		}
	}
	
	/* Add entries to vfstab, except for / and /usr, which we just added */
	for (mnt_cnt = 0; mount_list[mnt_cnt] != NULL; mnt_cnt++) {
		
		if (!strcmp(mount_list[mnt_cnt]->mount_pt, "/") ||
		    !strcmp(mount_list[mnt_cnt]->mount_pt, "/usr"))
			continue;
		
		if(strcmp(mount_list[mnt_cnt]->fs_type, MNTTYPE_SWAP)) {
			fsck_pass++;
			if (add_vfs_ent(fp,  mount_list[mnt_cnt], fsck_pass, 
							"yes", NULL) == EOF) {
#ifdef DEBUG
				write_status("Add of %s mount entry failed", 
						mount_list[mnt_cnt]->mount_pt);
#endif
				fclose(fp);
				return(ERROR);
			}
		} else {
			if (add_vfs_ent(fp, mount_list[mnt_cnt], NULL, "no", 
								NULL) == EOF) {
#ifdef DEBUG
				write_status("Add of %s mount entry failed", 
						mount_list[mnt_cnt]->mount_pt);
#endif
				fclose(fp);
				return(ERROR);
			}
		}
	}

	fclose(fp);
	
	/*
	 * put vfstab where it belongs, in /etc/vfstab, so it get's copied
	 * at the end 
	 */
	sprintf(cmd, "cp /tmp/vfstab /tmp/root/etc/vfstab");
	if (system(cmd)) {
#ifdef DEBUG
		write_status("System command: %s failed", cmd);
#endif
		return(ERROR);
	}

	return(NOERR);
}


static int
add_vfs_ent(FILE *fp, mount_list_t *mp, int fsck_pass, char *automount, 
								char *mnt_opts)
{
	struct vfstab vfs;
	char *tmp;
	char fsckdev[20];
	char fsck_num[2];

	/* clear out vfs table entry */
	vfsnull(&vfs);

	/* set up vfstab structure based on file type */
	vfs.vfs_special = mp->part_name;
	vfs.vfs_fstype = mp->fs_type;
	vfs.vfs_automnt = automount;
	vfs.vfs_mntopts = mnt_opts;

	if (!strcmp(MNTTYPE_UFS, mp->fs_type)) {
		tmp = strrchr(mp->part_name, '/');
		sprintf(fsckdev, "/dev/rdsk%s",tmp);
		vfs.vfs_fsckdev = fsckdev;
		vfs.vfs_mountp = mp->mount_pt;
		fsck_num[0] = fsck_pass + '0';
		fsck_num[1] = '\0';
		vfs.vfs_fsckpass = fsck_num;
	}
	if (!strcmp(MNTTYPE_NFS, mp->fs_type)) {
		vfs.vfs_mountp = mp->mount_pt;
		/* default nfs filesystems to read only */
		if(vfs.vfs_mntopts == NULL)
			vfs.vfs_mntopts = "ro";
	}

	return(putvfsent(fp, &vfs));
}

/*
 * setup_bootblock
 *
 * This function sets up the boot block
 */
int
setup_bootblock(mount_list_t * mount_list[], char * prod_basedir)
{
	char cmd[MAXPATHLEN];
	char *tmp;
	mount_list_t *mp;
	
	/* we need the device of the root partition */
	if((mp = find_mnt_pt("/", mount_list)) == NULL)
		return(ERROR);
					   
	/* locate target part of name to conver to rdsk format */
	tmp = strrchr(mp->part_name, '/');
	sprintf(cmd, "cd %s; /usr/sbin/installboot /usr/lib/fs/ufs/bootblk  \
			/dev/rdsk%s", prod_basedir, tmp);
	
	if (system(cmd)) {
		return(ERROR);
	}
	return(NOERR);
}


/*
 * setup_etc_hosts
 *
 * This function sets up /etc/hosts.  In order to have it copied to the
 * correct file system at the end, it is made and then put in /tmp/root/etc,
 * to be copied over when the real filesystem would be.
 *
 * Return Value :
 */
int
setup_etc_hosts(ClientFS cfs[])
{
	FILE 	*hostsfp;
	int	i,j;
	int	match;

	if((hostsfp = fopen("/tmp/root/etc/hosts", "a")) == (FILE *)NULL)
		return(ERROR);

	for(i=0; i < N_CLIENT_FS; i++) {
		match = 0;
		for(j=0; j < i; j++) {
			if(!strcmp(cfs[j].hostname, cfs[i].hostname)){
				match = 1;
				break;
			}
		}
		if (match == 0) 
			fprintf(hostsfp,"%s\t%s\n",cfs[i].ip_addr, 
							cfs[i].hostname);
	}

	fclose(hostsfp);
		
	return(NOERR);
}


/*
 * setup_results
 *
 * This function copies the results of the install into /var/sadm.  It also
 * sets up the clustertoc and CLUSTER files needed by upgrade.
 */
int
setup_results(Product * prod)
{
	char	file[MAXPATHLEN];
	char	tmp[MAXPATHLEN];
	char	cmd[100];
	FILE * 	fp;
	int	results = 0;

	/* check for existence of /var/sadm/install_data directory */
	sprintf(file,"%s/var/sadm/install_data", get_inst_bdir());
	if(access(file, X_OK) != EXIT_SUCCESS) {
		if(create_dir(file) != NOERR) {
#ifdef DEBUG
			write_status("Error creating install_data directory", 
				(char *)NULL);
#endif
			return(ERROR);
		}
	} 

	sprintf(cmd, "cp %s %s/.clustertoc", get_clustertoc_path(), file);
	system(cmd);

	sprintf(tmp,"%s/CLUSTER", file);
	if((fp = fopen(tmp, "a")) == NULL) {
#ifdef DEBUG
		write_status("open of %s failed", tmp );
#endif
		return(ERROR);
	}

	sprintf(file, "CLUSTER=%s\n", (get_default_metaclst())->info->pkgid);
	fprintf(fp, file);
	fclose(fp);

	return(NOERR);
}


/* function to clean up from previous incomplete installations */
int
cleanup_from_prev_inst()
{
	char	file[MAXPATHLEN];
	FILE * 	fp;
	char	buf[BUFSIZ+1];
	char	*unmount[NMOUNTS];
	int	i = 0;
	
	sprintf(file, "/tmp/restart");
	if(access(file, X_OK) != EXIT_SUCCESS) 
		return(NOERR);

	printf("Cleaning up from previous installation attempt...");	
	if((fp = fopen(file, "r")) == NULL) 
		return(ERROR);
	
	while(fgets(buf, BUFSIZ, fp)) {
		/* umounts happen last */
		if(strncmp(buf, "umount", 6) == 0) {
			unmount[i++] = strdup(buf);
			continue;
		}
		if(system(buf) != EXIT_SUCCESS) 
			return(errno);
	}

	/* do the unmounts in reverse order */
	for(i--;i >= 0; i--) {
		if(system(unmount[i]) != EXIT_SUCCESS) 
			return(errno);
	}

		
	fclose(fp);
	system("rm /tmp/restart");

	/* kill any newfs's and fsck's that are still around */
	if(system("ps -e | egrep newfs > /dev/null") == 0) 
		system("kill -9 `ps -e | egrep newfs | awk '{print $1}'` \
				`ps -e | egrep mkfs | awk '{print $1}'` \
				`ps -e | egrep fsirand | awk '{print $1}'` \
							2>&1 >/dev/null");
	if(system("ps -e | egrep fsck > /dev/null") == 0) 
		system("kill -9 `ps -e | egrep fsck | awk '{print $1}'` \
							2>&1 >/dev/null");

	sprintf(file, "/tmp/mnttab.sav");
	if(access(file, X_OK) == EXIT_SUCCESS) {
		sprintf(file, "mv /tmp/mnttab.sav /tmp/root/etc/mnttab");
		system(file);
	}
	printf("\n");
	return(NOERR);
}
