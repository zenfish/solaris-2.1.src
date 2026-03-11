/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)setup_print_client.c	1.7	92/08/28 SMI"

/*
 * setup_print_client
 *
 * This method is the top level method that will oversee the
 * configuration of a print client. It must call the worker method
 * on the client system to setup the client and then the worker
 * method on the server system to add the client to the Systems
 * database.
 */

#include <admin/adm_fw.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <string.h>
#include "cl_printer_parms.h"
#include "cl_printer_errs.h"
#include "cl_printer_impl.h"
#include <libintl.h>


#define METHOD_NAME PRT_SETUP_PRINT_CLIENT_MTHD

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
	char *printerclient;
	char *default_printer;
	char *bsd_server;
	char *method_for_clientsetup;
	char *description;
	char *enable_printer, *accept_requests;
	char *num_restart;

	/* Give the framework a hook: */
	adm_init();

	/* check our environment before proceeding */
	check_lp_daemons(METHOD_NAME);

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


	/* Get the name of the system hosting this printer */

	if (adm_args_geti(PRT_PRINTER_HOST_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    PRT_CODE_AND_MSG(PRT_ERR_MISSARGS),
		    METHOD_NAME, PRT_PRINTER_HOST_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	printerhost = argp->valuep;


	/* Get the name of the client system */

	if (adm_args_geti(PRT_PRINTER_CLIENT_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    PRT_CODE_AND_MSG(PRT_ERR_MISSARGS),
		    METHOD_NAME, PRT_PRINTER_CLIENT_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	printerclient = argp->valuep;

	if (strcmp(printerhost, printerclient) == 0) {
		/*
		 * If the host and client name are the same,
		 * we would be setting up to be a client of
		 * a locally connected printer which is
		 * the wrong thing to do, so flag this
		 * as an error.
		 */
		adm_err_setf(ADM_NOCATS,
		    PRT_CODE_AND_MSG(PRT_ERR_LOCAL_PRINTER),
		    METHOD_NAME, printerhost, printername, printername);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}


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
	 * Get the parameter indicating whether or not the
	 * print server is a bsd system.
	 * (default is an svr4 print server)
	 */

	if (adm_args_geti(PRT_BSD_SERVER_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		bsd_server = PRT_DEF_BSD_SERVER_NO;
	} else {
		bsd_server = argp->valuep;
	}


	/*
	 * Get the description, if any, for this printer
	 */

	if (adm_args_geti(PRT_DESCRIPTION_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		description = "";
	} else {
		description = argp->valuep;
	}


	/*
	 * Get the parameter instructing whether to enable the printer
	 */

	if (adm_args_geti(PRT_ENABLE_PRINTER_PAR, ADM_STRING, &argp) == ADM_SUCCESS) {
		enable_printer = argp->valuep;
	} else {
		enable_printer = PRT_ENABLE_PRINTER_YES;
	}


	/*
	 * Get the parameter instructing whether to accept requests
	 */

	if (adm_args_geti(PRT_ACCEPT_REQUESTS_PAR, ADM_STRING, &argp) == ADM_SUCCESS) {
		accept_requests = argp->valuep;
	} else {
		accept_requests = PRT_ACCEPT_REQUESTS_YES;
	}


	/*
	 * Get the parameter which tells us how many time the
	 * Service Access Facility should try to restart the
	 * tcp port monitor in case of failure
	 */

	if (adm_args_geti(PRT_RESTART_ATTEMPTS_PAR, ADM_STRING, &argp)
			!= ADM_SUCCESS) {
		num_restart = PRT_DEF_RESTARTS;
	} else {
		num_restart = argp->valuep;
	}


	/*
	 * Now that we have all the parameters, we can call our
	 * submethods.
	 *
	 * Build argument list
	 */

	inargs = adm_args_newh();
	adm_args_puta(inargs, PRT_PRINTER_NAME_PAR, ADM_STRING,
		strlen(printername), printername);
	adm_args_puta(inargs, PRT_DEFAULT_PRINTER_PAR, ADM_STRING,
		strlen(default_printer), default_printer);
	adm_args_puta(inargs, PRT_PRINTER_HOST_PAR, ADM_STRING,
		strlen(printerhost), printerhost);
	adm_args_puta(inargs, PRT_RESTART_ATTEMPTS_PAR, ADM_STRING,
		strlen(num_restart), num_restart);
	adm_args_puta(inargs, PRT_ENABLE_PRINTER_PAR, ADM_STRING,
		strlen(enable_printer), enable_printer);
	adm_args_puta(inargs, PRT_ACCEPT_REQUESTS_PAR, ADM_STRING,
		strlen(accept_requests), accept_requests);
	if (strlen(description) != 0) {
		adm_args_puta(inargs, PRT_DESCRIPTION_PAR, ADM_STRING,
			strlen(description), description);
	}

	/*
	 * First, do the client setup.
	 */

	if (strcmp(bsd_server, PRT_DEF_BSD_SERVER_YES) == 0) {
		method_for_clientsetup = PRT_CONFIGURE_BSD_PRINT_CLIENT_MTHD;
	} else {
		method_for_clientsetup = PRT_CONFIGURE_S5_PRINT_CLIENT_MTHD;
	}

	err = adm_perf_method(method_for_clientsetup, inargs,
		&outargs, &errbuf,
		ADM_CLASS, PRT_CLASS,
		ADM_HOST, printerclient,
		ADM_ENDOPTS);

	if (err != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    PRT_ERR_IN_MTHD_ON_HOST,
		    PRINTER_MSGS(PRT_ERR_IN_MTHD_ON_HOST),
		    METHOD_NAME,
		    method_for_clientsetup, printerclient,
		    errbuf->message);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	adm_args_freeh(outargs);
	adm_err_freeh(errbuf);          /* free errbuf handle */
	 

	/*
	 * Second, gain network access to the print server by identifying
	 * this system to the print server's /etc/lp/Systems file
	 * Do not do this if printer host is SunOS4.x...
	 */
	if (strcmp(bsd_server, PRT_DEF_BSD_SERVER_NO) == 0) {
		adm_args_puta(inargs, PRT_PRINTER_CLIENT_PAR, ADM_STRING,
			strlen(printerclient), printerclient);
		err = adm_perf_method(PRT_DO_LPSYSTEM_MTHD, inargs,
			&outargs, &errbuf,
			ADM_CLASS, PRT_CLASS,
			ADM_HOST, printerhost,
			ADM_ENDOPTS);

		if (err != ADM_SUCCESS) {
			if (errbuf->type == ADM_ERR_CLASS) {
				adm_err_setf(ADM_NOCATS,
				    PRT_ERR_IN_MTHD_ON_HOST,
				    PRINTER_MSGS(PRT_ERR_IN_MTHD_ON_HOST),
				    METHOD_NAME,
				    PRT_DO_LPSYSTEM_MTHD, printerhost,
				    errbuf->message);
				/* ignore for now!! */
			} else { /* framework error */
				adm_err_setf(ADM_NOCATS,
					PRT_CODE_AND_MSG(PRT_ERR_WITH_LPSYSTEM),
					METHOD_NAME,
					printername,
					printerhost,
					printerclient);
				adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
				exit(ADM_FAILURE);
			}
		}
		adm_args_freeh(outargs);
		adm_err_freeh(errbuf);          /* free errbuf handle */
	}

	exit(ADM_SUCCESS); 
}
