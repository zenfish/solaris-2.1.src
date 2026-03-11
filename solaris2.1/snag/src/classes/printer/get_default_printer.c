/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)get_default_printer.c	1.4	92/08/28 SMI"

#include <stdlib.h>
#include <stdio.h>
#include <admin/adm_fw.h>
#include "cl_printer_parms.h"
#include "cl_printer_errs.h"
#include "cl_printer_impl.h"
#include <libintl.h>


#define	METHOD_NAME PRT_GET_DEFAULT_PRINTER_MTHD

/*
 * This subroutine obtains the default printername, if any
 */
int
main(int argc, char *argv[])
{
	char msgbuf[PRT_MAXSTRLEN];
	FILE *result_desc;
	char *savelangenv;
	int err;
	char *tmpstr;
	char *tmpptr;
	int len;

	adm_init();

	/* check our environment before proceeding */
	check_lp_daemons(METHOD_NAME);

	/*
	 * Get the default printer for this system:
	 */

	savelangenv = getenv("LANG");
	putenv("LANG=C");

	result_desc = popen(PRT_LPSTAT_VIEW_DEFAULT, "r");

	/* set LANG environment variable back to what it was */
	sprintf(msgbuf, "LANG=%s", savelangenv);
	putenv(msgbuf);

	if (result_desc == NULL) {
		adm_err_setf(ADM_NOCATS,
		    PRT_CODE_AND_MSG(PRT_ERR_PIPE_FAILED),
		    METHOD_NAME, PRT_LPSTAT_VIEW_DEFAULT);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit (PRT_PRINTER_ERROR);
	}

	tmpstr = fgets(msgbuf, PRT_MAXSTRLEN, result_desc);
	if (strstr(msgbuf, PRT_VIEW_DEFAULT)) {
		tmpstr = strchr(msgbuf, ':');
		tmpptr = tmpstr+2;
		adm_args_set(PRT_DEFAULT_PRINTER_NAME_PAR, ADM_STRING,
			(strlen(tmpptr)-1), tmpptr);
	} else {
		adm_args_set(PRT_DEFAULT_PRINTER_NAME_PAR, ADM_STRING,
			strlen(PRT_DEFAULT_PRINTER_NAME_NONE),
			PRT_DEFAULT_PRINTER_NAME_NONE);
	}

	exit(ADM_SUCCESS);
}


