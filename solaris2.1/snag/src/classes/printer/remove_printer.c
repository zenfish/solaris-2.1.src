/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)remove_printer.c	1.5	92/08/28 SMI"

/*
 * remove_printer
 *
 * This method removes a printer configuration from a system.
 * This method also updates any NIS+ databases.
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
	Adm_data *inargs, *outargs;
	Adm_arg *argp;
	Adm_error *errbuf;
	int err;
	char workbuf[PRT_MAXSTRLEN];
	char *printername;
	char *targethost;
	char *domain;
	char *connection;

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

	/* Get the name of the host on which this printer is to be removed */

	if (adm_args_geti(PRT_PRINTER_HOST_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    PRT_CODE_AND_MSG(PRT_ERR_MISSARGS),
		    METHOD_NAME, PRT_PRINTER_HOST_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	targethost = argp->valuep;

	/* Get the name of the domain for NIS+ */

	if (adm_args_geti(PRT_DOMAIN_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		domain = "";	/* don't do anything */
	} else {
		domain = argp->valuep;
	}

	/*
	 * Now that we have all the parameters, we can begin to
	 * do some real work.
	 *
	 */

	/*
	 * Build argument list
	 */

	inargs = adm_args_newh();
	adm_args_puta(inargs, PRT_PRINTER_NAME_PAR, ADM_STRING,
		strlen(printername), printername);
	/*
	 * Call submethod that actually removes this configuration
	 */
	err = adm_perf_method(PRT_UNCONFIGURE_PRINTER_MTHD, inargs,
		&outargs, &errbuf,
		ADM_CLASS, PRT_CLASS,
		ADM_HOST, targethost,
		ADM_ENDOPTS);

	if (err != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    PRT_ERR_IN_MTHD_ON_HOST,
		    PRINTER_MSGS(PRT_ERR_IN_MTHD_ON_HOST),
		    METHOD_NAME,
		    PRT_UNCONFIGURE_PRINTER_MTHD, targethost,
		    errbuf->message);
		exit(ADM_FAILURE);
	}
	adm_err_freeh(errbuf);          /* free errbuf handle */
	adm_args_freeh(inargs);

	adm_args_reset(outargs);
	adm_args_geta(outargs, PRT_LOCALLY_CONNECTED_PAR, ADM_STRING, &argp);
	connection = strdup(argp->valuep);
	adm_args_freeh(outargs);
	 
	/*
	 * Second, do something with NIS+
	 */
	if ((strcmp(connection, PRT_LOCALLY_CONNECTED_TRUE) == NULL)  &&
		(strcmp(domain, "") != NULL)) {
		/*
		 * this printer was locally connected, we
		 * need to remove it from the NIS+ database,
		 * if a domain was provided.
		 */
		err = delete_entry(domain, printername, targethost);
		/*
		 * ignore errors on delete
		 */
	}

	exit(ADM_SUCCESS);
}
