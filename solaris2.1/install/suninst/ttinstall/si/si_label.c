#ident "@(#)si_label.c 1.2 92/03/06"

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
#include <unistd.h>
#include <stdio.h>

#define SI_MAIN

#include "suninstall.h"
#include "disk.h"



/*
 * This file holds the routines for labeling disks.
 */

/*
 * local functions
 */
static int si_label_it(disk_t *disk_p);
static int si_write_cmd_file(disk_t *disk_p);

/*
 * si_label_disk
 *
 * This is the driver function for labeling disks, it labels the disk
 * pointed to by disk_p.
 *
 * This function will relabel all partitions that are NOT marked preserved,
 * or partitions which did not change positions (same start cyl and same #
 * of blocks in the cyl group).
 *
 * Return Value :
 * 		non zero: error
 * 		0	: succeeded
 */
int
si_label_disk(disk_t *disk_p)
{
	if (si_write_cmd_file(disk_p))
		return(-1);
	
	if (si_label_it(disk_p))
		return(-1);
	
	return(0);
}

/*
 * si_write_cmd_file()
 *
 * This function writes a command file for format for the disk pointed to by
 * disk_p.  This function does not use the framework.
 *
 * The format command file for changing partitions in 5.0 include the
 * following commands :
 * 	1. "/usr/sbin/format -d <disk_name> -f <cmdfile> -l <logfile>"
 * 		a. -d disk_name (long or short form)
 * 		b. -l logfile   (to store output of format)
 *		c. -f cmdfile   (this is the file we are building)
 *
 *	2. command file commands
 *		a. partition	(go into partition mode
 *		b. part #	(partition #)
 *		c. id tag	(we leave blank to take default)
 *		d. permissions	(we leave blank to take default)
 *		e. starting cylinder 3
 *		f. partition size (blocks, cyls or meg) (we use blocks)
 *		g. quit		(partition menu)
 *		h. label	(label the disk)
 *		i. quit		(quit format itself)
 *
 * Return Value :
 *	0 : no error
 *	-1: error
 *		
 */
static int
si_write_cmd_file(disk_t *disk_p)
{
	char	filename[MAXPATHLEN];
	FILE	*fp;
	int	part_count;

	sprintf(filename, "%s.%s", SI_FORMAT_CMDFILE, disk_p->name);

	fp = fopen(filename, "w");

	if (fp == (FILE *)NULL) {
		si_log(SI_E_OPEN, filename, strerror(errno));
		return(-1);
	}

	/*
	 * put into partition mode
	 */
	fputs("partition\n", fp);

	/* for each partition on each disk */
	for (part_count = 0; part_count < NUMPARTS; part_count++) {

		/* if we arent' using it, skip it */
		if (!is_valid_partition(disk_p, part_count, SI_SLICIBLE))
			continue;

		/* skip preserved partitions */
		if (disk_p->partitions[part_count].preserved)
			continue;

		/*
		 * partition #, id #
		 */
		fprintf(fp, "%d\n\n\n%d\n%db\n", part_count,
			disk_p->partitions[part_count].map_buf.dkl_cylno,
			disk_p->partitions[part_count].map_buf.dkl_nblk);

	}

	fprintf(fp, "quit\nlabel\nquit\n");

	fclose(fp);
	return(0);
}


static int
si_label_it(disk_t *disk_p)
{
	char	cmd[3 * MAXPATHLEN + 30];

	sprintf(cmd, SI_FORMAT_CMD, disk_p->name,
		SI_FORMAT_CMDFILE, disk_p->name,
		SI_FORMAT_LOGFILE, disk_p->name);
		
	if (si_system(cmd)) {
		si_log(SI_E_LABEL, disk_p->name);
		return(-1);
	}

	/*
	 * if the label succeeded, don't bother keeping the log file.
	 */
	sprintf(cmd, "%s.%s", SI_FORMAT_LOGFILE, disk_p->name);
	unlink(cmd);	/* forget failure here */

	return(0);

}

