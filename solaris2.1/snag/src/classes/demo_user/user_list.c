
/*
 * This method issues the request to list out the users in a domain or /etc file
 *
 * Input includes only a list of systems, or a list of NIS domains.
 */

#include "adm_fw.h"
#include "cl_zns.h"
#include "cl_user.h"


main(argc, argv)
u_int argc;
char *argv[];
{
	Adm_iohandle *inhandle, *outhandle;
	int err;
	Adm_errstack *errbuf;
	Adm_err *errp;
	Adm_arg *argp;
	char *domain;
	char *system;
	int use_nis = FALSE;
	int use_etc = FALSE;


	/* parse parameters from command line */

	/* Get the name of the domain */

	if(adm_args_geti(DOMAINNAME, ADM_STRING, &argp) != ADM_SUCCESS) {
		domain = (char *) NULL;
	} else {
		domain = argp->valuep;
		use_nis = TRUE;
	}

	/* Get the name of the list of systems */

	if(adm_args_geti(SYSTEM, ADM_STRING, &argp) != ADM_SUCCESS) {
		system = (char *) NULL;
	} else {
		system = argp->valuep;
		use_etc = TRUE;
	}

	/*
	 * user must specify either one or the other or both. If neither
	 * was specified, this is an error because we can`t decide for the
	 * user to default to the local host versus the local domain.
	 * (or can we)?
	 */

	if ((use_nis == FALSE) && (use_etc == FALSE)) {
		adm_err_seto(CLUSR_MISSLOCATION, CLUSR_MISSLOCATION_TXT,
				CLUSR_LIST);
		exit(ADM_FAILCLEAN);
	}

	if (use_nis == TRUE) {
		inhandle = adm_args_newh();
		adm_args_seta(inhandle, TABLENAME, ADM_STRING, strlen(PASSWORD), PASSWORD);
		adm_args_seta(inhandle, DOMAINNAME, ADM_STRING, strlen(domain), domain);

		err = adm_perf_method(ZNS_CLASS, ZNS_LISTTBL, ADM_LOCALHOST,
					NULL, inhandle, &outhandle, &errbuf, ADM_ENDOPTS);

		if (err != ADM_SUCCESS) {
			adm_args_freeh(inhandle);
			adm_args_freeh(outhandle);
			adm_err_freeh(errbuf);
			adm_err_seto(CLUSR_EXMETHOD_FAIL, CLUSR_EXMETHOD_FAIL_TXT,
					CLUSR_LIST, ZNS_LISTTBL, ZNS_CLASS);
			exit(ADM_FAILCLEAN);
		}
		/*
		 * Now need to return the output values we received from the
		 * zns method to our requestor.
		 */

		if (adm_args_htype(outhandle) != ADM_FORMATTED) {
			adm_args_freeh(inhandle);
			adm_args_freeh(outhandle);
			adm_err_freeh(errbuf);
			adm_err_seto(CLUSR_BAD_OUTPUT, CLUSR_BAD_OUTPUT_TXT,
					CLUSR_LIST, ZNS_LISTTBL);
			exit(ADM_FAILCLEAN);
		}
	} else {	/* do the same thing for /etc/passwd files: */
		/* void for now */
	}

	/*
	 * output handling is the same regardless of whether we invoked
	 * a zns method or a /etc method
	 */

	adm_args_reset(outhandle);	/* start at the beginning */
	while (1) {
		if (adm_args_nexta(outhandle, ADM_STRING, &argp) == ADM_ENDOFROW) {
			adm_args_markr();
			if (adm_args_nextr(outhandle) == ADM_ENDOFTABLE)
				break;
			else
				continue;
		}
		adm_args_seto(argp->name, argp->type, argp->length, argp->valuep);
	}

	adm_args_freeh(inhandle);
	adm_args_freeh(outhandle);
	adm_err_freeh(errbuf);

	return(ADM_SUCCESS);
}
