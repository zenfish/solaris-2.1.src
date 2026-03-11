/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)setup_local_printer.c	1.9	92/10/13 SMI"

/*
 * setup_local_printer
 *
 * This method sets up a system for a locally connected printer.
 * This setup includes everything that needs to be done for
 * locally connecting a printer, including downloading fonts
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


#define METHOD_NAME PRT_SETUP_LOCAL_PRINTER_MTHD


int
main(int argc, char *argv[])
{
	Adm_data *inargs;
	Adm_arg *argp;
	int err;
	char workbuf[PRT_MAXSTRLEN];
	char *ttydevice, *printername;
	char *printertype, *portname;
	char *file_contents;
	char *description, *default_printer;
	char *banner_setup;
	char *fault_notification;
	char *user_allow_list;
	char myhostname[SYS_NMLN];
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
		    METHOD_NAME,
		    printername, myhostname);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	/* Get the serial line to which this printer is connected */

	if (adm_args_geti(PRT_PORT_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    PRT_CODE_AND_MSG(PRT_ERR_MISSARGS),
		    METHOD_NAME, PRT_PORT_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	portname = argp->valuep;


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
		default_printer = PRT_DEF_PRINTER_NO;
	} else {
		default_printer = argp->valuep;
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
		fault_notification = PRT_FAULT_WRITE;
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
	 * First, make sure all the filters are downloaded:
	 */


	err = setup_postscript_filters(METHOD_NAME);

	if (err != ADM_SUCCESS) {
		/* error already reported in do_filters() */
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}


	/*
	 * Next, make lp the owner of "portname" and change
	 * the permissions.
	 */

	sprintf(workbuf, "%s %s %s", PRT_CHOWN, PRT_LP, portname);

	err = do_system(workbuf, METHOD_NAME);

	if (err != ADM_SUCCESS) {
		/* error already reported in do_system() */
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	sprintf(workbuf, "%s %s %s", PRT_CHMOD, PRT_PORT_ACLS, portname);

	err = do_system(workbuf, METHOD_NAME);

	if (err != ADM_SUCCESS) {
		/* error already reported in do_system() */
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}


	/*
	 * Now, configure the printer:
	 *	lpadmin -p <printername> -v <portname> -T <printertype>
	 *	  -I <file_contents> [-i <interfaceprog>]
	 *	accept <printername>
	 *	enable <printername>
	 *	if default_printer lpadmin -d <printername>
	 *	if description lpadmin -p <printername> -D <description>
	 */
	

	/* lpadmin -p <printername> -v <portname> */

	/*
	 * :special case for NeWSprint printer:
	 * If this is a NeWSprint printer, then specify printer_type
	 * as PS and add an option to explicitly specify their 
	 * interface program rather than just defaulting to
	 * /etc/lp/model/standard.
	 */
	if (strcmp(printertype, PRT_DEF_PRINTER_TYPE_NEWSPRINT) == 0) {
		sprintf(workbuf, "%s -p %s -v %s -T %s -I %s -i %s",
				PRT_LPADMIN, printername, portname,
				PRT_DEF_PRINTER_TYPE_PS,
				strlen(file_contents) ? file_contents : "\"\"",
				PRT_INTERFACE_NEWSPRINT);
	} else /* not a NeWSprint printer */ {
		sprintf(workbuf, "%s -p %s -v %s -T %s -I %s",
				PRT_LPADMIN, printername, portname,
				printertype,
				strlen(file_contents) ? file_contents : "\"\"");
	}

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

	/*
	 * Now do some miscellaneous work:
	 *
	 * First, allow users to print with out a banner page,
	 * if this parm was set.
	 *
	 * LP subsystem default is to always print out a banner page.
	 */

	if (strcmp(banner_setup, PRT_BANNER_NOT_REQUIRED) == 0) {
		sprintf(workbuf, "%s -p %s -o nobanner", PRT_LPADMIN, printername);

		err = do_system(workbuf, METHOD_NAME);

		if (err != ADM_SUCCESS) {
			/* error already reported in do_system() */
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}

	}


	/*
	 * Second, set up for how fault notification will be
	 * handled.
	 *
	 * LP subsystem default is to write to root's login console
	 */

	sprintf(workbuf, "%s -p %s -A %s", PRT_LPADMIN,
		printername, fault_notification);

	err = do_system(workbuf, METHOD_NAME);

	if (err != ADM_SUCCESS) {
		/* error already reported in do_system() */
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}


	/*
	 * Third, setup up allow lists
	 *
	 * (LP subsystem default is to have no allow list and
	 *  an empty deny list)
	 */

	if (strlen(user_allow_list) != 0) {
		sprintf(workbuf, "%s -p %s -u allow:%s",
			PRT_LPADMIN, printername, user_allow_list);

		err = do_system(workbuf, METHOD_NAME);

		if (err != ADM_SUCCESS) {
			/* error already reported in do_system() */
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}


















































	}

	exit(ADM_SUCCESS);
}
