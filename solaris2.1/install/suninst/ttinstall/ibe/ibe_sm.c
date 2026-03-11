#ident "@(#)ibe_sm.c 1.9 92/08/25"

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
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <locale.h>
#include <sys/mntent.h>

#include "disk.h"
#include "software.h"
#include "filesys.h"

struct fs *swapfile = NULL;

/*
 * ibe_sm()
 *
 * This is the 'back end' state machine.  It does the actually work
 * behind installing a system.  By the time this function is entered several
 * checks have been made to validate the system.
 *
 * Return Values:
 */
int
ibe_sm(Product *product_def, Arch *arch, struct disk * disks, ClientFS * cfs,
	int cleanup)
{
	mount_list_t		*mount_list[NMOUNTS+1];
	REQ_PROPS		pkg_parms;
	char			basedir[5] = "/a";
	char			path[MAXPATHLEN];
	char			cmd[MAXPATHLEN];
	int			stat = NOERR;
	Admin_file		admin;
	struct fs		*swap;
	FILE			*restart_fp;

	set_inst_bdir(basedir);
	
	/* setup for restart */
	sprintf(cmd, "cp /etc/mnttab /tmp/mnttab.sav");
	system(cmd);
	restart_fp = fopen("/tmp/restart", "a");

	open_status_file("/tmp/install_log", restart_fp);

	/* Label the disks */ 
	if (label_disks() == 0) {
		write_status(gettext("Failed to label disk"), NULL);
		exit_to_sh();
	}

	/* start swapping to the disk */ 
	swap_add(disks, restart_fp);

	/* Newfs/fsck the disks */ 
	if(newfs_disks() != 0) {
		write_status(gettext("Failed to create required file systems"),
				NULL);
		exit_to_sh();
	}

	/* create a list of disk and NFS mount points */
	if (create_mount_list(disks, cfs, mount_list)) {
		write_status(gettext("Creation of mount list failed"),NULL);
		exit_to_sh();
	}
	
	/* create all mount points and mount the disks at basedir */
	if (create_mount_fs(mount_list, basedir, 1, restart_fp)) {
		write_status(gettext("Mounting partitions failed"), NULL);
		exit_to_sh();
	}

	/* create swapfile if specified, size has been checked previously */
	for(swap = swapfile; swap != NULL; swap = swap->next) {
		sprintf(cmd, "mkfile %dm %s%s", atoi(swap->size), 
						basedir, swap->name);
		system(cmd);
		sprintf(cmd, "swap -a %s%s", basedir, swap->name);
		system(cmd);
		fprintf(restart_fp,"swap -d %s%s\n", basedir, swap->name);
		fflush(restart_fp);
	}

	/* lock for performance reasons -- don't care if it fails */
	lock_prog("/usr/sbin/pkgadd");
	lock_prog("/usr/sadm/install/bin/pkginstall");
	lock_prog("/usr/bin/cpio");

	setup_admin_file(&admin);
	setup_pkg_params(&pkg_parms);

	/* print intro message */
	write_status(gettext("Beginning software installation"),NULL);

	/* call install_prod */
	if ((stat = install_prod(product_def, pkg_parms, arch, admin)) 
								== ERROR) {
		write_status(gettext("Product installation failed"), NULL);
		exit_to_sh();
	} 

	print_results(product_def, stat);

	/* set up the install parameters so that upgrades can occur */
	if (setup_results(product_def)) {
		write_status(gettext("Unable to setup install info"), NULL);
		exit_to_sh();
	}

	/* set up the vfstab (copy proper one into /tmp/root/etc/vfstab) */
	if (setup_vfstab(mount_list)) {
		write_status(gettext("Unable to setup vfstab"), NULL);
		exit_to_sh();
	}

	/* set up the etc/hosts file */
	if (setup_etc_hosts(cfs)) {
		write_status(gettext("Unable to setup /etc/hosts"), NULL);
		exit_to_sh();
	}

	/* copy information from /tmp/root to real root */
	write_status(gettext("Copying system configuration information\n"), 
								NULL);
	sprintf(cmd, "cd /tmp/root; find . -depth ! -name passwd -print | \
			cpio -pudm %s >/dev/null 2>&1 ", basedir);
	if (system(cmd) != 0) {
		write_status(
		gettext("Unable to copy system configuration information"),
				NULL);
		exit_to_sh();
	}
	
	/*
	 * Now, to handle devfs.  We have a brand new /dev and /devices
	 * tree. We need to reconfigure on the reboot for the drivers  that
	 * were installed, but let's duplicate /dev and /devices to minimize
	 * the reconfiguration.
	 */
	write_status(gettext("Setting up /dev\n"), NULL);
	if (access("/dev", F_OK) == 0) {
		sprintf(path, "%s/dev", basedir);
		if (create_dir(path)) {
			write_status(gettext("Unable to create /dev"),NULL);
			exit_to_sh();
		}
		sprintf(cmd, 
		   "cd /dev; find . -depth -print |  \
				cpio -pudm %s >/dev/null 2>&1", path);
		if (system(cmd) != 0) {
			write_status(
			gettext("Copy of /dev to system failed"), NULL);
			exit_to_sh();
		}
	} else {
		write_status(gettext("Unable to access /dev"), NULL);
		exit_to_sh();
	}

	/*
	 * now that all the other data was copied over, let's copy over the
	 * /devices directories.
	 */
	write_status(gettext("Setting up /devices\n"), NULL);
	if (access("/devices", F_OK) == 0) {
		sprintf(path, "%s/devices", basedir);
		if (create_dir(path)) {
			write_status(gettext("Unable to create /devices"), 
								NULL);
			exit_to_sh();
		}
		sprintf(cmd,
		"cd /devices; find . -depth -print | \
				cpio -pudm %s >/dev/null 2>&1", path);
		if (system(cmd) != 0) {
			write_status(
			gettext("Copy of /devices to system failed"), NULL);
			exit_to_sh();
		}
	} else {
		write_status(gettext("Unable to access /devices"), NULL);
		exit_to_sh();
	}


	/* Add Create /reconfigure to force reconfigure on reboot */
	sprintf(path, "/usr/bin/touch %s/reconfigure",basedir);
	if(system(path))
		write_status(gettext("Unable to set up for reconfigure reboot, use boot -r to reboot system"), NULL);

	/* set up boot block and various mounted fs's */
	write_status(gettext("Setting up bootblock\n"), NULL);
	if (setup_bootblock(mount_list, basedir) != NOERR) {
		write_status(gettext("Unable to setup boot block"), NULL);
		exit_to_sh();
	}
	
	/* copy status file to /var/sadm */
	close_status_file();
	sprintf(path,"cp /tmp/install_log %s/var/sadm/install_data/install_log",
								basedir);
	system(path);

	/* wait for newfs's and fsck's to complete */
	for(;system("ps -e | egrep newfs > /dev/null") == 0; sleep(30)) ;
	for(;system("ps -e | egrep fsck > /dev/null") == 0; sleep(30)) ;

	/* cleanup memory and mount pts */
	if (cleanup == 0) 
		unmount_all(mount_list, basedir);
	else
		cleanup_mounts(mount_list, basedir);
	free_mount_list(mount_list);

	fclose(restart_fp);

	return(NOERR);
}
