/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)configure_s5_print_client.c	1.9	92/07/08 SMI"

/*
 * configure_s5_print_client
 *
 * This method sets up a system to use a remote printer
 * connected to a sunos 5.0 system.
 */

#include <admin/adm_fw.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include <string.h>
#include "cl_printer_parms.h"
#include "cl_printer_errs.h"
#include "cl_printer_impl.h"
#include <libintl.h>


#define METHOD_NAME PRT_CONFIGURE_S5_PRINT_CLIENT_MTHD

int
main(int argc, char *argv[])
{
	Adm_data *inargs, *outargs;
	Adm_arg *argp;
	Adm_error *errbuf;
	int err;
	char workbuf[PRT_MAXSTRLEN];
	char *printername;
	char *printerhost;
	char *default_printer;
	char *printer_type, *file_contents;
	char *description;
	char myhostname[SYS_NMLN];
	int outtype;
	char *num_restarts;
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

	err = verify_unique_printer_name(printername, METHOD_NAME);

	if (err == PRT_PRINTER_ERROR) {
		/* error already reported, just quit */
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	if (err == PRT_PRINTER_FOUND) {
		/*
		 * Printer already exists... give error:
		 * Get local host name first...
		 */
		sysinfo(SI_HOSTNAME, myhostname, sizeof(myhostname));
		adm_err_setf(ADM_NOCATS,
		    PRT_CODE_AND_MSG(PRT_ERR_NON_UNIQUE),
		    printername, myhostname);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}


	/* Get the name of the system hosting this printer */

	if (adm_args_geti(PRT_PRINTER_HOST_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    PRT_CODE_AND_MSG(PRT_ERR_MISSARGS),
		    METHOD_NAME, PRT_PRINTER_HOST_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	printerhost = argp->valuep;


	/*
	 * Get the parameter indicating whether or not to
	 * make this printer the default printer for this system
	 * (default is to not make it the default printer)
	 */

	if (adm_args_geti(PRT_DEFAULT_PRINTER_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		default_printer = PRT_DEF_PRINTER_NO;
	} else {
		default_printer = argp->valuep;
	}


	/*
	 * Get any description for this printer
	 */

	if (adm_args_geti(PRT_DESCRIPTION_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		description = "";
	} else {
		description = argp->valuep;
	}


	/*
	 * Get the number of times to restart the tcp port monitor
	 */

	if (adm_args_geti(PRT_RESTART_ATTEMPTS_PAR, ADM_STRING, &argp) == ADM_SUCCESS) {
		num_restarts = argp->valuep;
	} else {
		num_restarts = PRT_DEF_RESTART_ATTEMPTS;
	}


	/*
	 * Get whether to enable this printer
	 */

	if (adm_args_geti(PRT_ENABLE_PRINTER_PAR, ADM_STRING, &argp) == ADM_SUCCESS) {
		enable_printer = argp->valuep;
	} else {
		enable_printer = PRT_ENABLE_PRINTER_YES;
	}

	/*
	 * Get whether to accept requests
	 */

	if (adm_args_geti(PRT_ACCEPT_REQUESTS_PAR, ADM_STRING, &argp) == ADM_SUCCESS) {
		accept_requests = argp->valuep;
	} else {
		accept_requests = PRT_ACCEPT_REQUESTS_YES;
	}

	 
	/*
	 * Now that we have all the parameters, we can begin to
	 * do some real work.
	 *
	 */


	/*
	 * First, setup the tcp port monitor and listen services.
	 * We do this first so that if the system crashes, we won't
	 * leave this print configuration in an inconsistent state.
	 *
	 * This used to be a
	 * separate method, but because it will not be called
	 * specifically anymore, we can just call it as a subroutine
	 */

	err = setup_network_access(num_restarts, METHOD_NAME);
	if (err != ADM_SUCCESS) {
		switch (err) {
		case PRT_L0_CREATE_FAILED:
			adm_err_setf(ADM_NOCATS,
			    PRT_CODE_AND_MSG(PRT_ERR_CREATE_L0_FAILED),
			    METHOD_NAME, workbuf);
			break;
		case PRT_SAC_LIST_FAILED:
			adm_err_setf(ADM_NOCATS,
			    PRT_CODE_AND_MSG(PRT_ERR_SAC_LIST_FAILED),
			    METHOD_NAME, workbuf);
			break;
		case PRT_TCP_PM_CREATE_FAILED:
			adm_err_setf(ADM_NOCATS,
			    PRT_CODE_AND_MSG(PRT_ERR_TCP_PM_CREATE_FAILED),
			    METHOD_NAME, workbuf);
			break;
		case PRT_PM_LIST_FAILED:
			adm_err_setf(ADM_NOCATS,
			    PRT_CODE_AND_MSG(PRT_ERR_PM_LIST_FAILED),
			    METHOD_NAME, workbuf);
			break;
		case PRT_LS5_CREATE_FAILED:
			adm_err_setf(ADM_NOCATS,
			    PRT_CODE_AND_MSG(PRT_ERR_LS5_CREATE_FAILED),
			    METHOD_NAME, workbuf);
			break;
		case PRT_LPSYSTEM_FAILED:
			adm_err_setf(ADM_NOCATS,
			    PRT_CODE_AND_MSG(PRT_ERR_LPSYSTEM_FAILED),
			    METHOD_NAME, workbuf);
			break;
		case PRT_LBSD_CREATE_FAILED:
			adm_err_setf(ADM_NOCATS,
			    PRT_CODE_AND_MSG(PRT_ERR_LBSD_CREATE_FAILED),
			    METHOD_NAME, workbuf);
			break;
		}
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	/*
	 * Always use unknown and simple
	 */
	printer_type = PRT_DEF_PRINTER_TYPE_UNKNOWN;
	file_contents = PRT_DEF_FILE_CONTENTS_ANY;

	/*
	 * just in case, setup up any postscript filters.
	 */

	err = setup_postscript_filters(METHOD_NAME);
	if (err != ADM_SUCCESS) {
		/* error already reported in do_filters() */
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	/*
	 * Next: Configure the printer:
	 *	lpsystem <printerhost>
	 *	lpadmin -p <printername> -s <printerhost>
	 *	accept <printername>
	 *	enable <printername>
	 *	if default_printer lpadmin -d <printername>
	 */
	

	/* lpsystem <printerhost> */
	sprintf(workbuf, "%s %s", PRT_LPSYSTEM, printerhost);

	err = system(workbuf);

	if (err != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    PRT_CODE_AND_MSG(PRT_ERR_SYSTEM_CMD_FAILED_NO_ERR),
		    METHOD_NAME, workbuf);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	/* lpadmin -p <printername> -s <printerhost> -T printer_type -I file_contents */
	sprintf(workbuf, "%s -p %s -s %s -T %s -I %s", PRT_LPADMIN,
			printername, printerhost, printer_type, file_contents);

	err = do_system(workbuf, METHOD_NAME);

	if (err != ADM_SUCCESS) {
		/* error already reported in do_system() */
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}


	/* if accept_requests accept <printername> */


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


	/* if enable_printer enable <printername> */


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


	/* if default_printer lpadmin -d <printername> */

	if (strcmp(default_printer, PRT_DEF_PRINTER_YES) == 0) {
		sprintf(workbuf, "%s -d %s", PRT_LPADMIN, printername);

		err = do_system(workbuf, METHOD_NAME);

		if (err != ADM_SUCCESS) {
			/* error already reported in do_system() */
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}
	}

	/* if a description was provided, configure it: */

	if (strlen(description) != 0) {
		sprintf(workbuf, "%s -p %s -D \"%s\"",
			PRT_LPADMIN, printername, description);

		err = do_system(workbuf, METHOD_NAME);

		if (err != ADM_SUCCESS) {
			/* error already reported in do_system() */
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}
	}
	exit(ADM_SUCCESS);
}
