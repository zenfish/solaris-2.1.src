/*
 * delete USERNAME=username HOMEDIR=homedir HOMESERVER=servername domain
 *
 * Administrative method to perform a delete of a user account
 */

#include <stdio.h>
#include <sys/param.h>
#include "adm_fw.h"
#include "cl_user.h"
#include "cl_zns.h"


int
main(argc, argv)
	int argc;
	char *argv[];
{
	Adm_iohandle *inhandle, *outhandle;
	int err;
	Adm_errstack *errbuf;
	Adm_err *errptr;
	Adm_arg *argp;
	int use_etc = FALSE;
	int use_nis = FALSE;
	int uid, gid;
	char *username;
	char *homedir;
	char *domain, *system;
	char *homeserver;

	/* Parse params from command line */

	/* Get the login name */

	if (adm_args_geti(LOGINNAME, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_seto(CLUSR_MISSARGS, CLUSR_MISSARGS_TXT,
				CLUSR_DEL, LOGINNAME);
		exit(ADM_FAILCLEAN);
	}
	username = argp->valuep;

	/* Get the name of the home directory */

	if (adm_args_geti(HOMEDIR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_seto(CLUSR_MISSARGS, CLUSR_MISSARGS_TXT,
				CLUSR_DEL, HOMEDIR);
		exit(ADM_FAILCLEAN);
	}
	homedir = argp->valuep;

	/* Get the name of the home directory server */

	if (adm_args_geti(HOMESERVER, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_seto(CLUSR_MISSARGS, CLUSR_MISSARGS_TXT,
				CLUSR_DEL, HOMESERVER);
		exit(ADM_FAILCLEAN);
	}
	homeserver = argp->valuep;

	/*
	 * First, we want to figure out if we are working with an NIS domain,
	 * a ZNS domain, or the /etc files. The only guaranteed way to figure
	 * out if the specified where is a domain or a host is to ping the
	 * system and if that is successful, then it's a host. If it's not
	 * successful, then it might be down, or it might be a domain name.
	 * Next we can try listing the contents of the domain and if that
	 * works, then we are probably working with a zns directory.
	 *
	 * However, for now, we'll make the administrator specify lists of
	 * systems separate from lists of domains.
	 */

	if (adm_args_geti(DOMAIN, ADM_STRING, &argp) != ADM_SUCCESS) {
		domain = (char *) NULL;
	} else {
		domain = argp->valuep;
		use_nis = TRUE;
	}

	if (adm_args_geti(SYSTEM, ADM_STRING, &argp) != ADM_SUCCESS) {
		system = (char *) NULL;
	} else {
		system = argp->valuep;
		use_etc = TRUE;
	}

	/*
	 * user must specify either one or the other or both, if neither
	 * was specified, this is an error because we can't decide for
	 * the user to default to the local host versus the local domain
	 * (Or can we??)
	 */

	if ((use_nis == FALSE) && (use_etc == FALSE)) {
		adm_err_seto(CLUSR_MISSLOCATION, CLUSR_MISSLOCATION_TXT, 
				CLUSR_DEL);
		exit(ADM_FAILCLEAN);
	}

	if (use_nis) {
		/*
		 * First we delete this entry from the zns table
		 */

		/*
		 * build argument list for zns method deleleentry
		 */
		inhandle = adm_args_newh();
		adm_args_seta(inhandle, TABLENAME, ADM_STRING, strlen(PASSWORD), PASSWORD);
		adm_args_seta(inhandle, DOMAINNAME, ADM_STRING, strlen(domain), domain);
		adm_args_seta(inhandle, COLVALUE, ADM_STRING, strlen(username), username);
		adm_args_seta(inhandle, COLNAME, ADM_STRING, strlen(LOGINNAME), LOGINNAME);

		err = adm_perf_method(ZNS_CLASS, ZNS_DELENT, ADM_LOCALHOST, NULL,
			inhandle, &outhandle, &errbuf, ADM_ENDOPTS);

		if (err != ADM_SUCCESS) {
			adm_err_seto(CLUSR_EXMETHOD_FAIL, CLUSR_EXMETHOD_FAIL_TXT,
					CLUSR_DEL, ZNS_DELENT, ZNS_CLASS);
			exit(ADM_FAILCLEAN);
		}
	}		/* end of NIS methods */
	else {		/* /etc files methods */

		/* void for now */
	}
	adm_args_freeh(inhandle);	/* free input handle */
	adm_args_freeh(outhandle);	/* free output handle */
	adm_err_freeh(errbuf);		/* free errbuf handle */

	/*
	 * Invoke method for removing the user's home directory.
	 */

	inhandle = adm_args_newh();
	adm_args_seta(inhandle, HOMEDIR, ADM_STRING, strlen(homedir), homedir);

	err = adm_perf_method(USR_CLASS, USR_METH_DELHD, homeserver, NULL,
		inhandle, &outhandle, &errbuf, ADM_ENDOPTS);

	adm_args_freeh(inhandle);	/* free input handle */
	adm_args_freeh(outhandle);	/* free output handle */

	if (err != ADM_SUCCESS) {
		adm_err_seto(CLUSR_EXMETHOD_FAIL, CLUSR_EXMETHOD_FAIL_TXT,
				CLUSR_DEL, CLUSR_DELHD, USR_CLASS);
		adm_err_top(errbuf);
		adm_err_next(errbuf, errptr);
		adm_err_forward(errptr);
		adm_err_freeh(errbuf);
		exit(ADM_FAILCLEAN);
	}
	adm_err_freeh(errbuf);		/* free errbuf handle */
	exit(ADM_SUCCESS);

}
