#ident "@(#)si_dir.c 1.2 92/01/30"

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

/*
 * This file handles all the directory manipulation for suninstall.
 */

#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/param.h>
#include <pwd.h>

#include "suninstall.h"

/*
 * mkdir_path()
 * 
 * make all the directories in the path, setting the modes, owners and
 * groups along the way.  It is a recursive function.
 *
 * Returns -1 on error, 0 otherwise
 */
static int
mkdir_path(const char *pathname, mode_t mode, uid_t uid, gid_t gid)
{
	int err;
	char *slash;

	if (mkdir(pathname, mode) == 0) {
		if (chown(pathname, uid, gid) == -1) {
			return(-1);
		}
		return (0);
	}

	if (errno != ENOENT)
		return (errno);

	slash = strrchr(pathname, '/');
	if (slash == NULL)
		return (-1);
	*slash = '\0';
	err = mkdir_path(pathname, mode, uid, gid);
	*slash = '/';
	if (err)
		return (err);
	return (mkdir(pathname, SI_MOUNT_PT_MODE));
}


/*
 * si_make_mount_pt
 *
 * This function makes mount points for suninstall to mount on.
 *
 * It will assume the permissions for all mount pts will be :
 * 	1. mode  : SI_DIR_PERMS (0775)
 * 	2. owner : root
 * 	3. group : sys
 *
 * Exception : if SI_TMP_NAME (/tmp) is a mount pt, the following will be used :
 * 	1. mode  : SI_TMP_PART_PERMS (01777)
 * 	2. owner : sys
 * 	3. group : sys
 *
 * Exception : if SI_DATA_LOC (/var/sadm) is a mount pt, the following
 *  will be used :
 * 	1. mode  : SI_DATA_LOC_MODE (0755)
 * 	2. owner : root
 * 	3. group : sys
 *
 * Return Value :
 * 	0  : success
 * 	-1 : error occured
 */
int
si_make_mount_pt(const char *path)
{
	char 	*base_mnt_pt;
	int 	err;
	char 	*owner;
	char 	*group;
	mode_t	mode;
	
	/*
	 * If there was a mount pt prepended, get set base_mnt_pt to
	 * point to the base point, excluding the prepended mnt pt
	 * This is so directory compares work without the mount pt.
	 */
	if (!strncmp(path, SI_MOUNT_DIR, strlen(SI_MOUNT_DIR)))
		base_mnt_pt = (char *)(path + strlen(SI_MOUNT_DIR));
	else
		base_mnt_pt = (char *)path;
	
	/* generic modes, owners and groups */
	mode  = SI_MOUNT_PT_MODE;
	owner = SI_MOUNT_PT_OWNER;
	group = SI_MOUNT_PT_GROUP;

	
	/* make the dir, but who cares if it existed. */
	err = mkdir_path(path, mode, (getpwnam(owner))->pw_uid,
			 (getpwnam(group))->pw_gid);
	if (err && (err != EROFS) &&  (err != EEXIST)) {
		si_log(SI_E_MAKEDIR, path);
		return (-1);
	}

	/* special case some unique mount pts */
	if (strcmp(SI_TMP_NAME, base_mnt_pt) == 0) {
		mode  = SI_TMP_MODE;
		owner = SI_TMP_OWNER;
		group = SI_TMP_GROUP;
	} else if (strcmp(SI_DATA_LOC, base_mnt_pt) == 0) {
		mode  = SI_DATA_LOC_MODE;
		owner = SI_MOUNT_PT_OWNER;
		group = SI_MOUNT_PT_GROUP;
	} else {
		/* we're set and don't have to do any more */
		return(0);
	}


	if (chmod(path, mode) == -1) {
		si_log("chmod failed on %s : %s\n", path, strerror(errno));
		return(-1);
	}

	/* mode was set in mkdir_path() */
	if (chown(path, (getpwnam(owner))->pw_uid,
		  (getpwnam(group))->pw_gid) == -1) {
		si_log("chown failed on %s: %s\n", path, strerror(errno));
		return(-1);
	}
	return(0);
		
}
