/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)list_devices.c	1.6	92/08/28 SMI"

/*
 * list_devices - method to list the tty's found in /dev/term
 * and the parallel devices on a system
 */

#include <string.h>
#include <errno.h>
#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <dirent.h>
#include <sys/dirent.h>
#include <admin/adm_fw.h>
#include "cl_printer_parms.h"
#include "cl_printer_errs.h"
#include "cl_printer_impl.h"
#include <libintl.h>

#define METHOD_NAME	PRT_LIST_DEVICES_MTHD

int
main()
{
	DIR *dirptr;
	dirent_t *direntptr;
	char workbuf[PRT_MAXSTRLEN];
	int err;
	struct stat stat_buf;

	/* give the framework a hook: */
	adm_init();

	/* check our environment before proceeding */
	check_lp_daemons(METHOD_NAME);

	dirptr = opendir(PRT_SERIAL_PORT_DIRECTORY);
	if (dirptr == (DIR *) NULL) {
		adm_err_setf(ADM_NOCATS,
		    PRT_CODE_AND_MSG(PRT_ERR_DIR_OPEN_FAILED),
		    METHOD_NAME,
		    PRT_SERIAL_PORT_DIRECTORY, errno);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	while ((direntptr = readdir(dirptr)) != NULL) {
		if ((strcmp(direntptr->d_name, CURRENT_DIRECTORY) == 0) ||
			(strcmp(direntptr->d_name, PARENT_DIRECTORY) == 0)) {
			/*
			 * For purposes of returning only those devices
			 * listed in /dev/term, ignore directory
			 * entries for "." and ".."
			 */
			continue;
		}
		sprintf(workbuf, PRT_SERIAL_PORT_DIRECTORY"/%s", direntptr->d_name); 
		adm_args_set(PRT_PORT_PAR, ADM_STRING,
				strlen(workbuf), workbuf);
		adm_args_markr();
	}

	closedir(dirptr);

	dirptr = opendir(PRT_DEVICE_DIRECTORY);
	if (dirptr == (DIR *) NULL) {
		adm_err_setf(ADM_NOCATS,
		    PRT_CODE_AND_MSG(PRT_ERR_DIR_OPEN_FAILED),
		    METHOD_NAME,
		    PRT_DEVICE_DIRECTORY, errno);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	sprintf(workbuf, PRT_DEVICE_DIRECTORY"/%s", "lpvi");
	if ((err = stat(workbuf, &stat_buf)) == 0) {
		adm_args_set(PRT_PORT_PAR, ADM_STRING,
			strlen(workbuf), workbuf);
		adm_args_markr();
	}

	sprintf(workbuf, PRT_DEVICE_DIRECTORY"/%s", "bpp");
	if ((err = stat(workbuf, &stat_buf)) == 0) {
		adm_args_set(PRT_PORT_PAR, ADM_STRING,
			strlen(workbuf), workbuf);
		adm_args_markr();
	}

	closedir(dirptr);
	exit(ADM_SUCCESS);
}
