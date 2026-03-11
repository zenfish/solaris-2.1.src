/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)modify_printer.c	1.7	92/08/28 SMI"

/*
 * modify_printer
 *
 * This method is the starting point for modifying printer configurations.
 * It is the overall method that calls the submethods
 * for either modifying configurations of locally connected printers
 * or modifying configurations of print clients.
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


#define METHOD_NAME PRT_MODIFY_PRINTER_MTHD

int
main(int argc, char *argv[])
{
	Adm_data *inargs, *outargs;
	Adm_arg *argp;
	Adm_error *errbuf;
	int err;
	char *printerhost;
	char *printername;
	char *printertype, *portname;
	char *file_contents;
	char *description, *default_printer;
	char *desc;
	char *num_restart;
	char *banner_setup;
	char *fault_notification;
	char *user_allow_list;
	char *printerclient;
	char *modify_host, *method_for_modify;
	char *domainname, *nis_register;
	char *accept_requests, *enable_printer;
	int do_nis = FALSE;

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

	/* Get the name of the system to which this printer is attached */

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
		printerclient = "";
	} else {
		printerclient = argp->valuep;
	}


	/* Get the serial line to which this printer is connected */

	if (adm_args_geti(PRT_PORT_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		portname = "";
	} else {
		portname = argp->valuep;
	}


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


	/* Get any description for this printer, default is empty string */

	if (adm_args_geti(PRT_DESCRIPTION_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		description = "";
	} else {
		description = argp->valuep;
	}


	/*
	 * Get the parameter indicating whether or not to
	 * make this printer the default printer for this system
	 */

	if (adm_args_geti(PRT_DEFAULT_PRINTER_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		default_printer = "";
	} else {
		default_printer = argp->valuep;
	}

	/*
	 * Get the parameter indicating whether or not to
	 * allow users to print without a banner page
	 */

	if (adm_args_geti(PRT_BANNER_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		banner_setup = "";
	} else {
		banner_setup = argp->valuep;
	}

	/*
	 * Get the parameter indicating what the default
	 * fault notification should be.
	 */

	if (adm_args_geti(PRT_FAULT_NOTIFICATION_PAR,
		ADM_STRING, &argp) != ADM_SUCCESS) {
		fault_notification = "";
	} else {
		fault_notification = argp->valuep;
	}

	/*
	 * Get the parameter listing which users, if any,
	 * are allowed to use this new printer.
	 */

	if (adm_args_geti(PRT_ALLOW_USERS_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		user_allow_list = "";
	} else {
		user_allow_list = argp->valuep;
	}

	/*
	 * Get whether to change registration in NIS+ domain
	 */

	if (adm_args_geti(PRT_REGISTER_WITH_NISPLUS_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		nis_register = "";
	} else {
		nis_register = argp->valuep;
	}

	/*
	 * Get NIS+ domain
	 */

	if (adm_args_geti(PRT_DOMAIN_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		domainname = "";
	} else {
		domainname = argp->valuep;
	}

	/*
	 * Get whether to enable this printer
	 */

	if (adm_args_geti(PRT_ENABLE_PRINTER_PAR, ADM_STRING, &argp) == ADM_SUCCESS) {
		enable_printer = argp->valuep;
	} else {
		/*
		 * For now, make the default to always enable...do this
		 * until the UI is hooked up to the methods, otherwise
		 * the printer never gets re-enabled during the modify:
		enable_printer = "";
		 */
		enable_printer = PRT_ENABLE_PRINTER_YES;
	}

	/*
	 * Get whether to accept requests
	 */

	if (adm_args_geti(PRT_ACCEPT_REQUESTS_PAR, ADM_STRING, &argp) == ADM_SUCCESS) {
		accept_requests = argp->valuep;
	} else {
		/*
		 * For now, make the default to always accept...do this
		 * until the UI is hooked up to the methods, otherwise
		 * the printer never gets re-accept during the modify:
		accept_requests = "";
		 */
		accept_requests = PRT_ACCEPT_REQUESTS_YES;
	}



	/*
	 * Build argument list
	 */

	inargs = adm_args_newh();
	adm_args_puta(inargs, PRT_PRINTER_NAME_PAR, ADM_STRING,
		strlen(printername), printername);
	if (strlen(printertype) != 0) {
		adm_args_puta(inargs, PRT_PRINTER_TYPE_PAR, ADM_STRING,
			strlen(printertype), printertype);
	}
	if (strlen(portname) != 0) {
		adm_args_puta(inargs, PRT_PORT_PAR, ADM_STRING,
			strlen(portname), portname);
	}
	if (file_contents) {
		adm_args_puta(inargs, PRT_FILE_CONTENTS_PAR, ADM_STRING,
			strlen(file_contents), file_contents);
	}
	if (strlen(description) != 0) {
		adm_args_puta(inargs, PRT_DESCRIPTION_PAR, ADM_STRING,
			strlen(description), description);
	}
	if (strlen(default_printer) != 0) {
		adm_args_puta(inargs, PRT_DEFAULT_PRINTER_PAR, ADM_STRING,
			strlen(default_printer), default_printer);
	}
	if (strlen(banner_setup) != 0) {
		adm_args_puta(inargs, PRT_BANNER_PAR, ADM_STRING,
			strlen(banner_setup), banner_setup);
	}
	if (strlen(fault_notification) != 0) {
		adm_args_puta(inargs, PRT_FAULT_NOTIFICATION_PAR, ADM_STRING,
			strlen(fault_notification), fault_notification);
	}
	if (strlen(user_allow_list) != 0) {
		adm_args_puta(inargs, PRT_ALLOW_USERS_PAR, ADM_STRING,
			strlen(user_allow_list), user_allow_list);
	}
	if (strlen(enable_printer) != 0) {
		adm_args_puta(inargs, PRT_ENABLE_PRINTER_PAR, ADM_STRING,
			strlen(enable_printer), enable_printer);
	}
	if (strlen(accept_requests) != 0) {
		adm_args_puta(inargs, PRT_ACCEPT_REQUESTS_PAR, ADM_STRING,
			strlen(accept_requests), accept_requests);
	}

	/*
	 * if the printer client and printer server are the same system
	 * or the printer client name was not provided, then the printer
	 * is locally connected...call method for modify local, else
	 * call method for modify print client.
	 */
	if ((strcmp(printerclient, printerhost) == 0) ||
		strcmp(printerclient, "") == 0) {
		method_for_modify = PRT_MODIFY_LOCAL_PRINTER_MTHD;
		modify_host = printerhost;
		do_nis = TRUE;
	} else {
		method_for_modify = PRT_MODIFY_PRINT_CLIENT_MTHD;
		modify_host = printerclient;
		do_nis = FALSE;
	}
	err = adm_perf_method(method_for_modify, inargs,
		&outargs, &errbuf,
		ADM_CLASS, PRT_CLASS,
		ADM_HOST, modify_host,
		ADM_ENDOPTS);

	if (err != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    PRT_ERR_IN_MTHD_ON_HOST,
		    PRINTER_MSGS(PRT_ERR_IN_MTHD_ON_HOST),
		    METHOD_NAME,
		    method_for_modify, modify_host,
		    errbuf->message);
		exit(ADM_FAILURE);
	}
	adm_args_freeh(outargs);
	adm_err_freeh(errbuf);          /* free errbuf handle */
	 

	/*
	 * Second, modify NIS+ entry, if required
	 */
	if ((strcmp(domainname, "") == NULL) ||
		(do_nis == FALSE)) {
		/*
		 * if no domainname provided or
		 * if this configuration is a client configuration
		 * then just exit
		 */
		exit (ADM_SUCCESS);
	}

	/*
	 * now that we are here, a domainnname was provided
	 * so we need to figure out what to change, if anything
	 *
	 * The possibilities are:
	 *	- just change the description in the table
	 *	- remove the printer from the table
	 *	- add the printer to the table
	 *
	 * First, just retrieve the entry...
	 */
	err = get_entry(domainname, printername, printerhost, &desc);
	if (err == ADM_SUCCESS) {
		if (strcmp(nis_register, PRT_REGISTER_NO) == 0) {
			/*
			 * DO NOT REGISTER was specified and this
			 * printer currently is registered, so
			 * remove it from NIS+:
			 */
			err = delete_entry(domainname, printername, printerhost);
			if (err != PRT_SUCCESS) {
				if (err == PRT_NO_MEMORY) {
					adm_err_setf(ADM_NOCATS,
					    PRT_CODE_AND_MSG(PRT_ERR_NOMEMORY),
					    METHOD_NAME,
					    PRT_NIS_TABLE_NAME);
				} else {
					adm_err_setf(ADM_NOCATS,
					    PRT_CODE_AND_MSG(PRT_ERR_NIS_DELETE_FAILED),
					    METHOD_NAME, printername,
					    domainname, nis_sperrno(err));
				}
				adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
				exit(ADM_FAILURE);
			} else {
				exit(ADM_SUCCESS);
			}
		} else {
			/*
			 * it was not the registration flag:
			 * Maybe the description field changed,
			 * see if they are the same, if not
			 * do the modify...if they are, just exit
			 * because we are done
			 */
			if (strcmp(description, desc) == 0) {
				exit(ADM_SUCCESS);
			} else {
				err = modify_entry(domainname, printername,
					printerhost, description);
				if (err != ADM_SUCCESS) {
					if (err == PRT_NO_MEMORY) {
						adm_err_setf(ADM_NOCATS,
						    PRT_CODE_AND_MSG(PRT_ERR_NOMEMORY),
						    METHOD_NAME,
						    PRT_NIS_TABLE_NAME);
					} else {
						adm_err_setf(ADM_NOCATS,
						    PRT_CODE_AND_MSG(PRT_ERR_NIS_MODIFY_FAILED),
						    METHOD_NAME, printername,
						    domainname, nis_sperrno(err));
					}
					adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
					exit(ADM_FAILURE);
				} else {
					exit(ADM_SUCCESS);
				}
			}
		}
	}

	/*
	 * getting this far means that retrieving the printer entry
	 * from the NIS+ printer table failed. This could be either
	 * because the printer table does not exist, or because
	 * this printer is really not in the table (or something else
 	 * in NIS+ broke...) 
	 * In any case, if *DO NOT REGISTER* was specified, we will
	 * just ignore everything and exit. If *DO REGISTER* was
	 * specified, we will do more evaluating:
	 */
	if (strcmp(nis_register, PRT_REGISTER_NO) == 0) {
		exit(ADM_SUCCESS);
	}

	/*
	 * ok, user specified register, and we received back
	 * an NIS+ error: report error and exit
	 */
	if (err != NIS_NOTFOUND) {
		if (err == PRT_NO_MEMORY) {
			adm_err_setf(ADM_NOCATS,
			    PRT_CODE_AND_MSG(PRT_ERR_NOMEMORY),
			    METHOD_NAME,
			    PRT_NIS_TABLE_NAME);
		} else {
			adm_err_setf(ADM_NOCATS,
			    PRT_CODE_AND_MSG(PRT_ERR_NIS_GET_FAILED),
			    METHOD_NAME, printername,
			    domainname, nis_sperrno(err));
		}
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		exit(ADM_FAILURE);
	}

	/*
	 * error was NotFound, and we want to register this
	 * printer, this exactly emulates the new add...so do that
	 */

	err = do_nis_register(domainname, printername,
			printerhost, description,
			METHOD_NAME);
	if (err != ADM_SUCCESS) {
		exit(ADM_FAILURE);
	}

	exit(ADM_SUCCESS);
}

