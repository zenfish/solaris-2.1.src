/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)modify_print_client.c	1.5	92/07/25 SMI"

/*
 * modify_print_client
 *
 * This method modifies an existing configuration for a print client.
 */

#include <admin/adm_fw.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <string.h>
#include "cl_printer_parms.h"
#include "cl_printer_errs.h"
#include "cl_printer_impl.h"
#include <libintl.h>


#define METHOD_NAME PRT_MODIFY_PRINT_CLIENT_MTHD

int
main(int argc, char *argv[])
{
	Adm_data *inargs;
	Adm_arg *argp;
	int err;
	char workbuf[PRT_MAXSTRLEN];
	char *ttydevice, *printername;
	char *file_contents;
	char *printertype;
	char *description, *default_printer;
	char *def_printer;
	char *enable_printer, *accept_requests;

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


	/* Get the printer type, default can be postscript "PS" */

	if (adm_args_geti(PRT_PRINTER_TYPE_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		printertype = "";
	} else {
		printertype = argp->valuep;
	}


	/* Get the file contents, default can be postscript "PS" */

	if (adm_args_geti(PRT_FILE_CONTENTS_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		file_contents = NULL;
	} else {
		file_contents = argp->valuep;
	}


	/* Get the any description for this printer, default is empty string */

	if (adm_args_geti(PRT_DESCRIPTION_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		description = "";
	} else {
		description = argp->valuep;
	}


	/*
	 * Get the parameter indicating whether or not to
	 * make this printer the default printer for this system
	 * (default is to not make it the default printer)
	 */

	if (adm_args_geti(PRT_DEFAULT_PRINTER_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		default_printer = "";
	} else {
		default_printer = argp->valuep;
	}

	/*
	 * Get whether to enable this printer
	 */

	if (adm_args_geti(PRT_ENABLE_PRINTER_PAR, ADM_STRING, &argp) == ADM_SUCCESS) {
		enable_printer = argp->valuep;
	} else {
		enable_printer = "";
	}

	/*
	 * Get whether to accept requests
	 */

	if (adm_args_geti(PRT_ACCEPT_REQUESTS_PAR, ADM_STRING, &argp) == ADM_SUCCESS) {
		accept_requests = argp->valuep;
	} else {
		accept_requests = "";
	}
	 
	/*
	 * Now that we have all the parameters, we can begin to
	 * do some real work.
	 */

	/*
	 * Before we play with the configuration, we should
	 * disable the printer and reject any more requests
	 * until we are done changing the configuration
	 */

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


	/*
	 * Now, re-configure the printer:
	 *	if printertype lpadmin -p <printername> -T <printertype>
	 *	if filecontents lpadmin -p <printername> -I <file_contents>
	 *	accept <printername>
	 *	enable <printername>
	 *	if default_printer lpadmin -d <printername>
	 *	if description lpadmin -p <printername> -D <description>
	 */
	
	if (strlen(printertype) != 0) {
		/*
		 * a new printertype...tell LP
		 */
		sprintf(workbuf, "%s -p %s -T %s", PRT_LPADMIN, printername, printertype);

		err = do_system(workbuf, METHOD_NAME);
		if (err != ADM_SUCCESS) {
			/* error already reported in do_system() */
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}
	}

	if (file_contents) {
		/*
		 * new file contents specified
		 */
		sprintf(workbuf, "%s -p %s -I %s", PRT_LPADMIN, printername,
		    strlen(file_contents) ? file_contents : "\"\"");

		err = do_system(workbuf, METHOD_NAME);
		if (err != ADM_SUCCESS) {
			/* error already reported in do_system() */
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}
	}


	/* if accept_requests accept <printername> */
	
	if (strlen(accept_requests) != 0) {
		if (strcmp(accept_requests, PRT_ACCEPT_REQUESTS_YES) == 0) {
			sprintf(workbuf, "accept %s", printername);

			err = system(workbuf);
			if (err != ADM_SUCCESS) {
				adm_err_setf(ADM_NOCATS,
				    PRT_CODE_AND_MSG(PRT_ERR_SYSTEM_CMD_FAILED_NO_ERR),
				    METHOD_NAME, workbuf);
				adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
				exit(ADM_FAILURE);
			}
		}
	}


	/* if enable_printer enable <printername> */

	if (strlen(enable_printer) != 0) {
		if (strcmp(enable_printer, PRT_ENABLE_PRINTER_YES) == 0) {
			sprintf(workbuf, "enable %s", printername);

			err = system(workbuf);
			if (err != ADM_SUCCESS) {
				adm_err_setf(ADM_NOCATS,
				    PRT_CODE_AND_MSG(PRT_ERR_SYSTEM_CMD_FAILED),
				    METHOD_NAME, workbuf);
				adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
				exit(ADM_FAILURE);
			}
		}
	}


	/* if default_printer lpadmin -d <printername> */

	if (strlen(default_printer) != 0) {
		if (strcmp(default_printer, PRT_DEF_PRINTER_YES) == 0) {
			sprintf(workbuf, "%s -d %s", PRT_LPADMIN, printername);
			err = do_system(workbuf, METHOD_NAME);
			if (err != ADM_SUCCESS) {
				/* error already reported in do_system() */
				adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
				exit(ADM_FAILURE);
			}
		} else {
			err = get_default_printer(&def_printer, METHOD_NAME);
			if (err == PRT_PRINTER_ERROR) {
				/* error already reported in do_system() */
				adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
				exit(ADM_FAILURE);
			}
			if (err == PRT_PRINTER_FOUND) {
				if (strcmp(def_printer, printername) == 0) {
					/*
					 * the system default printer was this
					 * printer, and now the user doesn't
					 * want it to be the system default anymore
					 * so just remove this one as the default
					 */
					sprintf(workbuf, "%s -d", PRT_LPADMIN);
					err = do_system(workbuf, METHOD_NAME);
					if (err != ADM_SUCCESS) {
						/* error already reported in do_system() */
						adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
						exit(ADM_FAILURE);
					}
				}
			}
		}
	}


	/* if description lpadmin -p <printername> -D <description> */

	if (strcmp(description, "") != 0) {
		sprintf(workbuf, "%s -p %s -D \"%s\"", PRT_LPADMIN,
			printername, description);

		err = do_system(workbuf, METHOD_NAME);

		if (err != ADM_SUCCESS) {
			/* error already reported in do_system() */
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}
	}
	exit(ADM_SUCCESS);
}
