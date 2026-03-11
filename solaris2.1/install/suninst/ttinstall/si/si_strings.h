#ident "@(#)si_strings.h 1.6 92/03/30"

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

#ifndef _SI_STRINGS_H
#define	_SI_STRINGS_H


#define SI_E_POST_INSTALL	"post_sw_install_setup failed\n"
#define SI_E_PUTENV		"putenv failed for %s : %s\n"
#define SI_E_DISK_INIT		"disk initialization failed\n"
#define SI_E_MOUNT_DISK		"mounting partitions failed\n"
#define SI_E_PRE_INST_SETUP	"pre_installation_setup failed \n"
#define SI_E_NEWFS		"si_newfs failed\n"
#define SI_E_FSCK		"si_fsck failed\n"
#define SI_E_RENAME		"rename of <%s> to <%s> failed : %s"
#define SI_E_LINK		"linking <%s> -> <%s> failed : %s\n"
#define SI_E_UNLINK		"unlink <%s> failed\n"
#define SI_E_SETUP_VFSTAB	"setup_vfstab() failed\n"
#define SI_E_SETUP_BOOTBLK	"setup_bootblock() failed\n"
#define SI_E_CMD_FAILED		"shell command failed failed '%s'\n"
#define SI_E_MAX_PARTS		"max partitions exceded : %d > %d\n"
#define SI_E_COPYBACK		"copy of system configuration information failed\n"

#define SI_E_MALLOC		"%s : malloc failed\n"
#define SI_E_OPEN		"<%s> open failed : %s\n"
#define SI_E_FIND_MOUNT_PT	"could not find <%s> mount pt\n"
#define SI_E_ADD_MOUNT_ENT	"add_mnt_ent failed for <%s>\n"
#define SI_E_MOUNT		"mount failed for partition <%s>\n"
#define SI_E_OPENDIR		"could not opendir %s : %s\n"
#define SI_E_MAKEDIR		"could not make directory %s\n"
#define SI_E_LABEL		"failed to label disk\n"
#define SI_E_SYS_INFO		"failed to get machine type:%s:, exiting...\n"

#define SI_NEWFS_MSG		"Creating the"
#define SI_FSCK_MSG		"Checking the"
#define SI_FS_MSG		"file system on device"
#endif /* _SI_STRINGS_H */
