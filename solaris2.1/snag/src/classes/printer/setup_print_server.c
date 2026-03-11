/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)setup_print_server.c	1.5	92/08/28 SMI"

/*
 * setup_print_server
 *
 * This method sets a system for being a print server.
 * It is the overall method that calls the submethods
 * for configuring a local printer and adding the printer
 * to the NIS+ domain.
 */

#include <admin/adm_fw.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <string.h>
#include <rpcsvc/nis.h>
#include "cl_printer_parms.h"
#include "cl_printer_errs.h"
#include "cl_printer_impl.h"
#include <libintl.h>


#define METHOD_NAME PRT_SETUP_PRINT_SERVER_MTHD

int
main(int argc, char *argv[])
{
	Adm_data *inargs, *outargs;
	Adm_arg *argp;
	Adm_error *errbuf;
	int err;
	char *print_server_name;
	char *printername;
	char *printertype, *portname;
	char *file_contents;
	char *description, *default_printer;
	char *domainname;
	char *banner_setup;
	char *fault_notification;
	char *user_allow_list;
	char *nis_register;
	char *enable_printer, *accept_requests;

	/* Give the framework a hook: */
	adm_init();

	/* check our environment before proceeding */
	check_lp_daemons(METHOD_NAME);

	/* Parse params from command line */

	/* Get the serial line to which this printer is connected */

	if (adm_args_geti(PRT_PORT_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    PRT_CODE_AND_MSG(PRT_ERR_MISSARGS),
		    METHOD_NAME, PRT_PORT_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	portname = argp->valuep;


	/* Get the name of this printer */

	if (adm_args_geti(PRT_PRINTER_NAME_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    PRT_CODE_AND_MSG(PRT_ERR_MISSARGS),
		    METHOD_NAME, PRT_PRINTER_NAME_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	printername = argp->valuep;

	/* Get the name of the system to which this printer will be attached */

	if (adm_args_geti(PRT_PRINTER_HOST_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    PRT_CODE_AND_MSG(PRT_ERR_MISSARGS),
		    METHOD_NAME, PRT_PRINTER_HOST_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	print_server_name = argp->valuep;


	/* Get the printer type, default can be postscript "PS" */

	if (adm_args_geti(PRT_PRINTER_TYPE_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		printertype = PRT_DEF_PRINTER_TYPE_PS;
	} else {
		printertype = argp->valuep;
	}


	/* Get the file contents, default can be postscript "PS" */

	if (adm_args_geti(PRT_FILE_CONTENTS_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		file_contents = PRT_DEF_FILE_CONTENTS_PS;
	} else {
		file_contents = argp->valuep;
	}


	/* Get any description for this printer, default is empty string */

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
		default_printer = PRT_DEF_PRINTER_NO;
	} else {
		default_printer = argp->valuep;
	}

	/*
	 * Get the parameter indicating whether or not to
	 * register this new printer in an NIS+ domain.
	 */

	if (adm_args_geti(PRT_REGISTER_WITH_NISPLUS_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		nis_register = PRT_REGISTER_NO;
	} else {
		nis_register = argp->valuep;
	}


	/*
	 * Get the name of the NIS+ domain, if the admin
	 * wishes to register this printer with the domain
	 */

	if (strcmp(nis_register, PRT_REGISTER_YES) == 0) {
		if (adm_args_geti(PRT_DOMAIN_PAR, ADM_STRING, &argp)
			!= ADM_SUCCESS) {
			adm_err_setf(ADM_NOCATS,
			    PRT_CODE_AND_MSG(PRT_ERR_MISSARGS),
			    METHOD_NAME, PRT_DOMAIN_PAR);
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		} else {
			domainname = argp->valuep;
		}
	}

	/*
	 * Get the parameter indicating whether or not to
	 * allow users to print without a banner page
	 * (default is to always require a banner page)
	 * (this default is defined by the lp subsystem)
	 */

	if (adm_args_geti(PRT_BANNER_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		banner_setup = PRT_DEF_BANNER_ALWAYS;
	} else {
		banner_setup = argp->valuep;
	}

	/*
	 * Get the parameter indicating what the default
	 * fault notification should be.
	 */

	if (adm_args_geti(PRT_FAULT_NOTIFICATION_PAR,
		ADM_STRING, &argp) != ADM_SUCCESS) {
		fault_notification = PRT_DEF_PRINTER_NO;
	} else {
		fault_notification = argp->valuep;
	}

	/*
	 * Get the parameter listing which users, if any,
	 * are allowed to use this new printer.
	 */

	if (adm_args_geti(PRT_ALLOW_USERS_PAR, ADM_STRING, &argp) == ADM_SUCCESS) {
		user_allow_list = argp->valuep;
	} else {
		user_allow_list = "";
	}

	/*
	 * Get the parameter indicating whether to enable printer
	 */

	if (adm_args_geti(PRT_ENABLE_PRINTER_PAR,
		ADM_STRING, &argp) != ADM_SUCCESS) {
		enable_printer = PRT_ENABLE_PRINTER_YES;
	} else {
		enable_printer = argp->valuep;
	}

	/*
	 * Get the parameter indicating whether to accept requests
	 */

	if (adm_args_geti(PRT_ACCEPT_REQUESTS_PAR,
		ADM_STRING, &argp) != ADM_SUCCESS) {
		accept_requests = PRT_ACCEPT_REQUESTS_YES;
	} else {
		accept_requests = argp->valuep;
	}

	/*
	 * Build argument list
	 */

	inargs = adm_args_newh();
	adm_args_puta(inargs, PRT_PRINTER_NAME_PAR, ADM_STRING,
		strlen(printername), printername);
	adm_args_puta(inargs, PRT_PRINTER_TYPE_PAR, ADM_STRING,
		strlen(printertype), printertype);
	adm_args_puta(inargs, PRT_PORT_PAR, ADM_STRING,
		strlen(portname), portname);
	adm_args_puta(inargs, PRT_FILE_CONTENTS_PAR, ADM_STRING,
		strlen(file_contents), file_contents);
	adm_args_puta(inargs, PRT_DESCRIPTION_PAR, ADM_STRING,
		strlen(description), description);
	adm_args_puta(inargs, PRT_DEFAULT_PRINTER_PAR, ADM_STRING,
		strlen(default_printer), default_printer);
	adm_args_puta(inargs, PRT_BANNER_PAR, ADM_STRING,
		strlen(banner_setup), banner_setup);
	adm_args_puta(inargs, PRT_FAULT_NOTIFICATION_PAR, ADM_STRING,
		strlen(fault_notification), fault_notification);
	adm_args_puta(inargs, PRT_ALLOW_USERS_PAR, ADM_STRING,
		strlen(user_allow_list), user_allow_list);
	adm_args_puta(inargs, PRT_ENABLE_PRINTER_PAR, ADM_STRING,
		strlen(enable_printer), enable_printer);
	adm_args_puta(inargs, PRT_ACCEPT_REQUESTS_PAR, ADM_STRING,
		strlen(accept_requests), accept_requests);

	/*
	 * First, configure this printer locally.
	 */
	err = adm_perf_method(PRT_SETUP_LOCAL_PRINTER_MTHD, inargs,
		&outargs, &errbuf,
		ADM_CLASS, PRT_CLASS,
		ADM_HOST, print_server_name,
		ADM_ENDOPTS);

	if (err != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    PRT_ERR_IN_MTHD_ON_HOST,
		    PRINTER_MSGS(PRT_ERR_IN_MTHD_ON_HOST),
		    METHOD_NAME,
		    PRT_SETUP_LOCAL_PRINTER_MTHD, print_server_name,
		    errbuf->message);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	adm_args_freeh(outargs);
	adm_err_freeh(errbuf);          /* free errbuf handle */
	 

	/*
	 * Second, add this printer to the NIS+ domain, potentially
	 */
	if (strcmp(nis_register, PRT_REGISTER_YES) == 0) {
		err = do_nis_register(domainname, printername,
				print_server_name,
				description,
				METHOD_NAME);
		if (err != ADM_SUCCESS) {
			exit(ADM_FAILURE);
		}
	}

	exit(ADM_SUCCESS);
}
