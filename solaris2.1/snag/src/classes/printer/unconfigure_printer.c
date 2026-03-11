/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)unconfigure_printer.c	1.4	92/06/09 SMI"

/*
 * remove_printer
 *
 * This method removes a printer configuration from the local system.
 * This method can be called remotely from a user interface.
 */

#include <admin/adm_fw.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <string.h>
#include "cl_printer_parms.h"
#include "cl_printer_errs.h"
#include "cl_printer_impl.h"
#include <libintl.h>


#define METHOD_NAME PRT_REMOVE_PRINTER_MTHD

int
main(int argc, char *argv[])
{
	Adm_data *inargs;
	Adm_arg *argp;
	int err;
	char workbuf[PRT_MAXSTRLEN];
	char *printername;
	char *remote_host = "";
	char *device_name = "";

	/* Give the framework a hook: */
	adm_init();

	/* Parse params from command line */

	/* Get the name of this printer */

	if (adm_args_geti(PRT_PRINTER_NAME_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    PRT_CODE_AND_MSG(PRT_ERR_MISSARGS),
		    METHOD_NAME, PRT_PRINTER_NAME_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	printername = argp->valuep;

	/*
	 * Now that we have all the parameters, we can begin to
	 * do some real work.
	 *
	 */

	/*
	 * first, we need to find out if this printer is locally
	 * connected or remotely connected. And we need to 	
	 * let the calling method (remove_printer) know as well.
	 */

	err = get_host_or_device_name(printername,
		&remote_host, &device_name, METHOD_NAME);
	if (err != 0) {
		/* error already reported */
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	if (strcmp(remote_host, "") == NULL) {
		/*
		 * this printer is locally connected
		 */
		adm_args_set(PRT_LOCALLY_CONNECTED_PAR, ADM_STRING,
			strlen(PRT_LOCALLY_CONNECTED_TRUE),
			PRT_LOCALLY_CONNECTED_TRUE);
	} else {
		/*
		 * printer remotely connected
		 */
		adm_args_set(PRT_LOCALLY_CONNECTED_PAR, ADM_STRING,
			strlen(PRT_LOCALLY_CONNECTED_FALSE),
			PRT_LOCALLY_CONNECTED_FALSE);
	}

	/* disable <printername> */
	sprintf(workbuf, "disable %s", printername);

	err = system(workbuf);

	if (err != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    PRT_CODE_AND_MSG(PRT_ERR_SYSTEM_CMD_FAILED),
		    METHOD_NAME, workbuf);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	/* reject <printername> */
	sprintf(workbuf, "reject %s", printername);

	err = system(workbuf);

	if (err != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    PRT_CODE_AND_MSG(PRT_ERR_SYSTEM_CMD_FAILED_NO_ERR),
		    METHOD_NAME, workbuf);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	/* lpadmin -x <printername> */
	sprintf(workbuf, "%s -x %s", PRT_LPADMIN, printername);

	err = do_system(workbuf, METHOD_NAME);

	if (err != ADM_SUCCESS) {
		/* error already reported in do_system() */
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	/*
	 * for locally connected printers, set the owner
	 * of the port back to root
	 */
	if (strcmp(remote_host, "") == NULL) {
		sprintf(workbuf, "%s root %s", PRT_CHOWN, device_name);
		err = do_system(workbuf, METHOD_NAME);
		if (err != ADM_SUCCESS) {
			/* error already reported in do_system() */
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}

		sprintf(workbuf, "%s %s %s", PRT_CHMOD,
			PRT_PORT_ACLS_ORIG, device_name);
		err = do_system(workbuf, METHOD_NAME);
		if (err != ADM_SUCCESS) {
			/* error already reported in do_system() */
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}
	}

	exit(ADM_SUCCESS);
}
