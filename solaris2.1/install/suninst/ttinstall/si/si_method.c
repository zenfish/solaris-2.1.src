#ident "@(#)si_method.c 1.8 92/03/25"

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
#include <stdlib.h>
#include <signal.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/procset.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include <sys/mntent.h>

#include <string.h>
#include <netdb.h>
#include <unistd.h>
#include <sys/param.h>

#include "suninstall.h"


/*
 * si_get_usr_pathnames
 *
 * This function test mounts the /usr, /usr/kvm, and optional pathnames found 
 * in the Clientfs structure.
 *
 * Return Value :
 *	!0 : if one of the paths is invalid
 *	0  : if both of the paths are valid
 */
int
si_get_usr_pathnames(ClientFS cfs[])
{
	char	from_path[MAXPATHLEN];
	char	to_path[MAXPATHLEN];
	char	cmd[MAXPATHLEN * 2 + 16];

	/*
	 * Let's test mount the paths
	 */

	/* usr path */
	sprintf(from_path, "%s:%s", cfs[CLIENT_USR].hostname, 
						cfs[CLIENT_USR].export_path);
	sprintf(to_path, "%s", SI_TMP_MNT_PATH);
	if (si_mount_part(from_path, to_path, MNTTYPE_NFS))
		return(-1);

	/* kvm path */
	sprintf(from_path, "%s:%s", cfs[CLIENT_KVM].hostname, 
						cfs[CLIENT_KVM].export_path);
	sprintf(to_path, "%s/kvm", SI_TMP_MNT_PATH);

	if (si_mount_part(from_path, to_path, MNTTYPE_NFS)) {
		/*
		 * kvm failed to mount, so unmount /usr and return error
		 */
		
		sprintf(cmd, "%s %s", SI_UMOUNT, SI_TMP_MNT_PATH);
		/* who cares if umount fails */
		si_system(cmd);
		return(-2);
	}

	/* Both required fs's mounted, so everything should be ok */
	sprintf(cmd, "%s %s", SI_UMOUNT, to_path);
	si_system(cmd);

	sprintf(cmd, "%s %s", SI_UMOUNT, SI_TMP_MNT_PATH);
	si_system(cmd);
	
	
	/* Test mount first optional file system */
	if(cfs[CLIENT_OPT1].mnt_pt[0] != '\0') {
		sprintf(from_path, "%s:%s", cfs[CLIENT_OPT1].hostname, 
						cfs[CLIENT_OPT1].export_path);
		sprintf(to_path, "%s", SI_TMP_MNT_PATH);
		if (si_mount_part(from_path, to_path, MNTTYPE_NFS))
			return(-3);
		sprintf(cmd, "%s %s", SI_UMOUNT, to_path);
		si_system(cmd);
	}

	/* Test mount second optional file system */
	if(cfs[CLIENT_OPT2].mnt_pt[0] != '\0') {
		sprintf(from_path, "%s:%s", cfs[CLIENT_OPT2].hostname, 
						cfs[CLIENT_OPT2].export_path);
		sprintf(to_path, "%s", SI_TMP_MNT_PATH);
		if (si_mount_part(from_path, to_path, MNTTYPE_NFS))
			return(-4);
		sprintf(cmd, "%s %s", SI_UMOUNT, to_path);
		si_system(cmd);
	}

	return(0);
}


