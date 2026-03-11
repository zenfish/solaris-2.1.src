#ifndef lint
static  char sccsid[] = "@(#)set_date.c 1.4 92/05/27 SMI";
#endif

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#include <stdio.h>
#include <sys/types.h>
#include <sys/param.h>
#include <errno.h>
#include <stdlib.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"

#define METHOD_NAME	SET_DATE_MTHD
#define DATE_CMD	"date"

main()
{
	Adm_arg *argp;
	char *date;
	char command_line[1024];
	int status;

	adm_init();	/* give framework a hook */

	/*
	 * Get the date from the input arguments
	 */
	if (adm_args_geti(DATE_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, DATE_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	} else
		date = argp->valuep;

	sprintf(command_line, "%s %s", DATE_CMD, date);
	if ((status = system(command_line)) != 0) {
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	} else
		exit(ADM_SUCCESS);
}

