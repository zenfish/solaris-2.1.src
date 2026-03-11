/*
 *	Copyright (c) 1989, 1991 Sun Microsystems, Inc.
 */

#ident "@(#)makedev.c	1.2	92/05/27 SMI"

/*
 *	Name:		MAKEDEV()
 *
 *	Description:	Call the MAKEDEV program to make the named devices
 *		in the dev directory of 'path'.  This routine handles the
 *		name space overlap between 'mt' and 'xt'.
 *              This routine also handles the fact that the sunfed box needs
 *              the device st8 to read QIC-24 but this device is made when
 *              a MAKEDEV is done for st0
 *		We also have support for remaking the mt or xt device if
 *		a scsi tape device has been made since the mt entry points
 *		to the SCSI tape.
 */

#include <stdio.h>
#include <string.h>
#include <sys/param.h>
#include "system_impl.h"

extern	char *		getwd();

struct {
	char *path;
	char *dev;
} hold_dev;

int
makedevs(char *path, char *dev)
{
	char		cmd[SYS_MAXLINELEN];	/* command buffer */
	char		cwd[MAXPATHLEN];	/* current working directory */
	char		dir[MAXPATHLEN];	/* path to dev directory */

	getcwd(&cwd);			/* save where we are */

	chdir(path);				/* goto to the right dir */
	/*
	 *	'mt' and 'xt' use the same special device names, and
	 *	we don't care about the return status from system()
	if (strncmp(dev, "mt", 2) == 0 || strncmp(dev, "xt", 2) == 0) {
		(void) system("rm -f *mt*");
		if (path == NULL) {
			hold_dev.path = path;
		} else {
			hold_dev.path = strdup(path);
		}
		hold_dev.dev  = strdup(dev);
	}
	 */

	/*
	 *      If the device is st8 we need to do a MAKEDEV on st0
	 *      to create st8
	 */
	if (strncmp(dev,"st8",3) == 0) {
		dev = "st0";
	}

	/*
	 *	Make the devices
	 */
	(void) sprintf(cmd, "./MAKEDEV %s", dev);

	system(cmd);

	chdir(cwd);

	/*
	 * if this devices was st0 and if there was a mt or xt device
	 * previously made we have to do it again
	 */
	if (strncmp(dev,"st0",3) == 0 && hold_dev.dev != NULL) {
		makedevs(hold_dev.path,hold_dev.dev);
	}
	return (0);

} /* end makedevs() */
