/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)do_lpsystem.c	1.2	92/06/09 SMI"

/*
 * do_lpsystem
 *
 * This method sets executes the lpsystem command
 * on a print server on behalf of a print client
 */

#include <admin/adm_fw.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <string.h>
#include "cl_printer_parms.h"
#include "cl_printer_errs.h"
#include "cl_printer_impl.h"
#include <libintl.h>


#define METHOD_NAME PRT_DO_LPSYSTEM_MTHD

int
main(int argc, char *argv[])
{
	Adm_data *inargs;
	Adm_arg *argp;
	int err;
	char workbuf[PRT_MAXSTRLEN];
	char *printclient;

	/* Give the framework a hook: */
	adm_init();

	/* Parse params from command line */

	/* Get the name of the client system wishing to access this print host */

	if (adm_args_geti(PRT_PRINTER_CLIENT_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    PRT_CODE_AND_MSG(PRT_ERR_MISSARGS),
		    METHOD_NAME, PRT_PRINTER_CLIENT_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	printclient = argp->valuep;


	/*
	 * Now that we have all the parameters, we can begin to
	 * do some real work.
	 *
	 */

	/*
	 * lpsystem <printclient>
	 */
	

	/* lpsystem <printclient> */
	sprintf(workbuf, "%s %s", PRT_LPSYSTEM, printclient);

	err = system(workbuf);

	if (err != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    PRT_CODE_AND_MSG(PRT_ERR_SYSTEM_CMD_FAILED_NO_ERR),
		    METHOD_NAME, workbuf);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	exit(ADM_SUCCESS);
}
