/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)do_system.c	1.2	92/06/09 SMI"

/*
 * do_system(). This subroutine executes the
 * system() syscall. And it attempts to do some
 * error diagnostics.
 *
 * Please note: this routine should only be used
 * in the event that under normal circumstances, the
 * command being executed does *not* return output.
 * If any output would normally be returned, this
 * routine should not be used.
 */

#include <sys/types.h>
#include <sys/stat.h>
#include <string.h>
#include <dirent.h>
#include <admin/adm_fw.h>
#include "cl_printer_errs.h"
#include <libintl.h>

#define MAXSTRLEN 256

int
do_system(char *syscmd, char *method)
{
	char workbuf[MAXSTRLEN];
	char msgbuffer[MAXSTRLEN];
	FILE *cmd_results;
	int reported = FALSE;

	sprintf(workbuf, "(%s) 2>&1", syscmd);
	if ((cmd_results = popen(workbuf, "r")) == NULL) { 
		adm_err_setf(ADM_NOCATS,
		    PRT_CODE_AND_MSG(PRT_ERR_PIPE_FAILED),
		    method, syscmd);
		return (ADM_FAILURE);
	}
	while (fgets(msgbuffer, sizeof(msgbuffer), cmd_results) != NULL) {
		if (!reported) {
			reported = TRUE;
			adm_err_setf(ADM_NOCATS,
			    PRT_CODE_AND_MSG(PRT_ERR_SYSTEM_CMD_FAILED),
			    method, syscmd, msgbuffer);
		}
	}
	if (reported) {
		return (ADM_FAILURE);
	} else {
		return (ADM_SUCCESS);
	}
}
