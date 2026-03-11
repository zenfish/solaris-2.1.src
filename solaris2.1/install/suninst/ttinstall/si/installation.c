#ident "@(#)installation.c 1.12 92/03/30"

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
#include <sys/utsname.h>
#include <sys/mntent.h>
#include <sys/procset.h>

#include "suninstall.h"

/*
 * Local Variable Declarations
 */
extern ClientFS cfs[];	/* global only because of xview */

/*
 * pre_suninstall_stuff
 *
 * This is a little ditty of a program to do a few things before any tools
 * are invoked.
 *
 * 1. It cleans up any possible data files left over from the last
 *    invocation, in case you had to kill off the last suninstall. It does a
 *    pretty good job at cleaning up after itself also with si_cleanup();
 * 2. It makes any directories which it may need along the way and other
 *    programs may need for datafiles.
 * 3. It sets up the display like it should.
 *
 * Return Value :
 * 	1 : if there was an error 
 * 	0 : if there was NO error 
 */
int
pre_suninstall_stuff()
{
	/* make sure the /var/sadm dir exists */
	if (si_mkdir(SI_DATA_LOC))
		return(-1);

	/* make the sw data directory in /tmp/init_install_data */
	if (si_mkdir(SI_SW_TMP_DATA))
		return(-1);
	
	/* make a tmp mount pt directory in /tmp */
	if (si_mkdir(SI_TMP_MNT_PATH))
		return(-1);
	return(0);
}


/*
 * si_installation()
 *
 * This is the big puppy, the you've waited for.  It does the actually work
 * behind installing a system.  By the time this function is entered several
 * checks have been made to validate the system.
 *
 * It is up to the individual programs to make sure that the data files are
 * valid enough to install a systems, suninstall should not know all that
 * info.   All that is done here is a datafile existence check.  
 *
 * The basic flow is the following :
 * 	1. set umask for creation of files
 *	2. set the INST_MNT_PT environment variable to the location of the
 * 	   mounted filesystem
 * 	2. initialize disks (newfs and/or fsck all partitions)
 * 	3. mount partitions in order to prepare for software install
 * 	4. set up /var/sadm to be on the real root filesystem, so that we
 * 	   don't have to copy 1.6 megs of pkg database info from /tmp/root
 * 	   to the real filesystem at the end.
 *
 * Return Value :
 * 	1 : non fatal error (go back to notifier control
 * 	0 : no errors
 *     -1 : fatal error	
 */
int
si_installation()
{
	char	tmp[MAXPATHLEN + 50];
	
	/* set mask for all file creations */
	umask(SI_UMASK);
	
	/*
	 * Put mount pt for filesystems in the environment
	 * This is needed for the back end software tool
	 */
	sprintf(tmp, "%s=%s", SI_INST_MNT_DIR, SI_MOUNT_DIR);
	if (putenv(tmp) != 0) {
		si_log(SI_E_PUTENV, tmp, strerror(errno));
		si_exit();
	}
	
	/* Label the disks */ 
	if (label_disks() == 0) {
		si_log(SI_E_LABEL);
		si_exit();
	}

	/* let's newfs and fsck partitions */ 
	if (si_init_disks()) {
		si_log(SI_E_DISK_INIT);
		si_exit();
	}

	/* Newfs/fsck the disks */ 
	if (newfs_disks() == 0) {
		si_log(SI_E_DISK_INIT);
		si_exit();
	}

	if (si_mount_disks(disk_head)) {
		si_log(SI_E_MOUNT_DISK);
		si_exit();
	}
	
	/* set up for sw install */
	if (pre_sw_install_setup()) {
		si_log(SI_E_PRE_INST_SETUP);
		si_exit();
	}
	
	/* call software install tool */
	if (perform_install()) {
		si_log(SI_E_CMD_FAILED);
		si_exit();
	}
	
	/* call cleanup for install */
	if (post_installation_cleanup()) {
		si_log(SI_E_POST_INSTALL);
		si_exit();
	}

	return(0);

}


/*
 * pre_sw_install_setup()
 *
 * This function does all the setup necessary (after filesystem have been
 * mounted)  to allow the software install back end to actually install the
 * software. Specifically it does the following :
 * 
 * 	1. set up /var/sadm to be on the real root filesystem, so that we
 * 	   don't have to copy 1.6 megs of pkg database info from /tmp/root
 *   	   to the real filesystem at the end.
 * 
 * Return Value :
 * 	0 : no error
 * 	-1: error occurred
 */
static int
pre_sw_install_setup()
{
	char path[MAXPATHLEN];
	char path2[MAXPATHLEN];
	char cmd[2 * MAXPATHLEN];
	
	
	/* prepend the SI_MOUNT_DIR */
	sprintf(path, "%s%s", SI_MOUNT_DIR, SI_DATA_LOC);
	
	/* all perms are taken care of */
	if (si_make_mount_pt(path) != 0)
		return(-1);
	
	/*
	 * copy the /var/sadm in /tmp to the real filesystem, using find
	 * and cpio
	 */
	sprintf(cmd, "cd %s%s; find . -depth -print | cpio -pudm %s",
		SI_WRITABLE_ROOT, SI_DATA_LOC, path);
	
	if (si_system(cmd) != 0) {
		return(-1);
	}
	
	/*
	 * move the old /tmp data location area to new name for failed
	 * installation sake we must remember to re-move it before the final
	 * copy.
	 */
	sprintf(cmd, "%s%s", SI_WRITABLE_ROOT, SI_DATA_LOC);
	sprintf(path2, "%s%s", SI_WRITABLE_ROOT, SI_DATA_LOC_BACKUP);
	
	if (rename(cmd, path2)) {
		si_log(SI_E_RENAME, cmd, path2, strerror(errno));
		return(-1);
	}
	
	/*
	 * now that the old /tmp data location area has been removed, create
	 * a symlink from the old /tmp/root location to the new on on the
	 * real filesystem.
	 */
	sprintf(cmd, "%s%s", SI_WRITABLE_ROOT, SI_DATA_LOC);
	if (symlink(path, cmd)) {
		si_log(SI_E_LINK, cmd, path, strerror(errno));
		return(-1);
	}
	
	/* all seemed to go ok */
	return(0);
}

/*
 * post_installation_cleanup()
 *
 * This function does all the work necessary for rebooting the system to
 * come up in multi-user mode. What is does :
 * 	1. copies SI_WRITABLE_ROOT to the real filesystem
 * 	2. copies the status files to the new filesystem
 *	3. makes proper vfstab for initial boot.
 *	4. set's up boot block and /dev/root files.
 * 
 * Return Value :
 * 	0 : no error
 * 	-1: error occurred
 */
int
post_installation_cleanup()
{
	char path[MAXPATHLEN];
	char cmd[3 * MAXPATHLEN];

	/*
	 * remove the old left over data directory /tmp/root/var/sadm-
	 */
	sprintf(cmd, "rm -rf %s%s", SI_WRITABLE_ROOT, SI_DATA_LOC_BACKUP);
	
	if (si_system(cmd) != 0) {
		si_exit();
	}
	
	/*
	 * unlink the symlink /tmp/root/var/sadm, so the cpio won't see it.
	 */
	sprintf(path, "%s%s", SI_WRITABLE_ROOT, SI_DATA_LOC);
	
#ifdef DEBUG
	si_log("unlink %s\n", path);
#endif	
	
	if (unlink(path)) {
		si_log(SI_E_UNLINK, path);
		si_exit();
	}
	
	/*
	 * set up the vfstab (copy proper one into /tmp/root/etc/vfstab)
	 */
	if (setup_vfstab((ClientFS*)cfs)) {
		si_log(SI_E_SETUP_VFSTAB);
		si_exit();
	}
	/*
	 * copy /tmp/root to the real filesystem, using find and cpio
	 */
	sprintf(cmd, "cd %s; find . -depth ! -name passwd -print | \
			cpio -pudm %s", SI_WRITABLE_ROOT, SI_MOUNT_DIR);
		
	if (si_system(cmd) != 0) {
		si_log(SI_E_COPYBACK);
		si_exit();
	}
	
	/*
	 * Save the data from the ife program to have when the system boots
	 * up.  Copy the SI_SW_SAVE_DATA to the real filesystem, using find
	 * and cpio (in /tmp/init_install_data to /a/var/sadm/init_install_data)
	 */
	sprintf(path, "%s%s", SI_MOUNT_DIR, SI_SW_KEEP_DATA);
	
	if (si_mkdir(path))
		si_exit();
	
	sprintf(cmd, "cd %s; find . -depth -print | cpio -pudm %s",
		SI_SW_SAVE_DATA, path);
	
	if (si_system(cmd) != 0) {
		si_exit();
	}
	

	/*
	 * Now, to handle devfs.  We have a brand new /dev and /devices
	 * tree. We need to reconfigure on the reboot for the drivers  that
	 * were installed, but let's duplicate /dev and /devices to minimize
	 * the reconfiguration.
	 */
	if (FILE_EXISTS(SI_LOCAL_DEV_DIR)) {
		sprintf(path, "%s%s", SI_MOUNT_DIR, SI_DEST_DEV_DIR);
		
		if (si_mkdir(path))
			si_exit();
		
		sprintf(cmd, "cd %s; find . -depth -print | cpio -pudm %s",
			SI_LOCAL_DEV_DIR, path);
		
		if (si_system(cmd) != 0) {
			si_exit();
		}
	}

	/*
	 * now that all the other data was copied over, let's copy over the
	 * /devices directories.
	 */
	if (FILE_EXISTS(SI_LOCAL_DEVICES_DIR)) {
		sprintf(path, "%s%s", SI_MOUNT_DIR, SI_DEST_DEVICES_DIR);
		
		if (si_mkdir(path))
			si_exit();
		
		sprintf(cmd, "cd %s; find . -depth -print | cpio -pudm %s",
			SI_LOCAL_DEVICES_DIR, path);
		
		if (si_system(cmd) != 0) {
			si_exit();
		}
	}


	/* Add Create /reconfigure to force reconfigure on reboot */
	si_system(SI_TOUCH_RECONFIG);

	/*
	 * Let's just make dandy sure /tmp exits on the real filesystem,
	 * just in case the pkgs forgot, and tmpfs will mount normally.
	 */
	sprintf(path, "%s/tmp", SI_MOUNT_DIR);
	
	if (si_make_mount_pt(path))
		si_exit();

	/*
	 * set up boot block and various mounted fs's.
	 */
	if (setup_bootblock()) {
		si_log(SI_E_SETUP_BOOTBLK);
		si_exit();
	}
	
	/* cleanup memory and mount pts */
	si_cleanup();
	
	/* all done, cleanup and return to the exit menu */
	return(0);
}


/*
 * si_cleanup
 *
 * This function cleans up all the memory and mount for suninstall :
 *
 *	1. unmounts all filesystems in reverse alphabetical order
 *	2. frees up mount_list memory
 *	
 */
void
si_cleanup()
{
	si_unmount_all();
	si_free_mount_list();
}

