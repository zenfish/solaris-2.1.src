#ident "@(#)suninstall.h 1.9 92/03/30"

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

#ifndef _SUNINSTALL_H
#define	_SUNINSTALL_H

#define NUMPARTS 8	/* # of partitions per disk */


#include <unistd.h>
#include "si_strings.h"
#include "filesys.h"
#include "disk.h"

/*
 * simulate some handy dandy ucb functions
 */
#define bzero(a, b)	memset((a), 0, (b))

/*
 * Validate partitions option
 */
#define	SI_MOUNTABLE	0
#define SI_SLICIBLE	1

/*
 * Environment variable for mounting disks/CD-ROM's and filesystems
 */
#define SI_INST_MNT_DIR		"INST_MNT_DIR"
#define SI_MOUNT_DIR		"/a"
#define SI_WRITABLE_ROOT	"/tmp/root"
#define SI_ROOT_STRING		"/"
#define SI_TMP_MNT_PATH		"/tmp/si_tmp_mnt_pt"
#define SI_DEST_DEV_DIR		"/dev"
#define SI_DEST_DEVICES_DIR	"/devices"
#define SI_LOCAL_DEV_DIR	"/dev"
#define SI_LOCAL_DEVICES_DIR	"/devices"

/*
 * Macros
 */
#define SI_SWAP_PART_NAME	"swap"
#define SI_ADD_SWAP_CMD		"/usr/sbin/swap -a "

#define SI_INSTALLBOOT		"/usr/sbin/installboot"
#define SI_UFS_BOOT_BLOCK	"/usr/lib/fs/ufs/bootblk"
#define SI_TOUCH_RECONFIG	"/usr/bin/touch /a/reconfigure"

#define SI_MOUNT_PT_MODE 	0775
#define SI_UMASK	 	~SI_MOUNT_PT_MODE
#define SI_MOUNT_PT_OWNER	"root"
#define SI_MOUNT_PT_GROUP	"sys"

#define SI_TMP_NAME		"/tmp"
#define SI_TMP_MODE		01777
#define SI_TMP_OWNER		"sys"
#define SI_TMP_GROUP		"sys"

/*
 * Tool names of suninstall objects and location
 */
#define SI_DATA_LOC		"/var/sadm"
#define SI_DATA_LOC_BACKUP	"/var/sadm-"
#define SI_DATA_LOC_MODE	0755

#define SI_SW_TMP_DATA		"/tmp/init_install_data"
#define SI_SW_SAVE_DATA		"/tmp/init_install_data"
#define SI_SW_KEEP_DATA		"/var/sadm/init_install_data"

/*
 * System #defines
 */
#define SI_BLK_DISK	"/dev/dsk"
#define SI_CHR_DISK	"/dev/rdsk"

#define SI_NEWFS	"/usr/sbin/newfs"
#define SI_FSCK		"/usr/sbin/fsck"
#define SI_MOUNT	"/usr/sbin/mount"
#define SI_NFS_MOUNT	"/usr/sbin/mount -o retry=0"
#define SI_UMOUNT	"/usr/sbin/umount"

/*
 * Macro functions
 */
#define si_mkdir(a)	si_make_mount_pt(a)
#define FILE_EXISTS(a)	(access(a, F_OK) == 0) 

/*
 * Typedefs
 */
typedef struct {
	char	mount_pt[MAXPATHLEN];
	char	part_name[MAXPATHLEN];
	char	fs_type[64];
} mount_list_t;


/*
 * Install Type definitions (xview dependent)
 */
typedef enum {SI_STANDALONE = 0, SI_SERVER = 1, SI_DATALESS = 2} Install_type_t;
extern Install_type_t	install_type;	/* type of host in the enums above */



/*
 * Global window variables declarations and macros
 */

/*
 * Function declarations
 */
extern int pre_sw_install_setup();
extern int pre_suninstall_stuff();
extern int si_installation();
extern int post_installation_cleanup();
extern void si_cleanup();
extern int si_make_mount_pt(const char *path);
extern int si_init_disks();
extern int is_valid_partition(struct disk *disk_p, int part_count);
extern int setup_bootblock();
extern int si_get_usr_pathnames(ClientFS cfs[]);
extern int si_mount_part(const char *device, const char *mnt_pt, const char *fstype);
extern int si_mount_disks(struct disk *disk_head);
extern int setup_vfstab(ClientFS cfs[]);
extern mount_list_t *find_mnt_pt(const char *mnt_pt);
extern void si_unmount_all();
extern void si_log(char *fmt, ...);
extern int si_system(const char *cmd);
extern void si_free_mount_list();

/*
 * Global variables
 */
extern struct disk *disk_head;	/* pointer to top of disk list */
extern int total_active_partitions;

#endif /* _SUNINSTALL_H */
