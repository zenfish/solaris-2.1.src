/*
 * user_add USERNAME=username FULLNAME=fullname UID=uid GID=gid HOMEDIR=homedir
 *	  INITPROGRAM=initial_program HOMESERVER=servername
 *
 * Administrative method to perform a user add
 */

#include <stdio.h>
#include <sys/param.h>
#include "adm_fw.h"
#include "cl_user.h"
#include "cl_zns.h"



check_uid_nis(owner, domain)
char *owner, *domain;
{
	Adm_iohandle *inhandle, *outhandle;
	int err;
	Adm_errstack *errbuf;
	Adm_err *errp;
	Adm_arg *argp;

	/*
	 * build argument list for zns method searchtable
	 */
	inhandle = adm_args_newh();
	adm_args_seta(inhandle, TABLENAME, ADM_STRING, strlen(PASSWORD), PASSWORD);
	adm_args_seta(inhandle, DOMAINNAME, ADM_STRING, strlen(domain), domain);
	adm_args_seta(inhandle, COLNAME, ADM_STRING, strlen(UID), UID);
	adm_args_seta(inhandle, COLVALUE, ADM_STRING, strlen(owner), owner);

	err = adm_perf_method(ZNS_CLASS, ZNS_SEARCHTBL, ADM_LOCALHOST,
			NULL, inhandle, &outhandle, &errbuf, ADM_ENDOPTS);

	adm_args_freeh(inhandle);
	adm_args_freeh(outhandle);

	if (err != ADM_SUCCESS) {
	/*
	 * The method did not execute successfully. Need to determine
	 * if it failed because there was no entry with that value:
	 */
		adm_err_top(errbuf);
		adm_err_next(errbuf, &errp);
		if (errp->info.code != CLZNS_SRCH_FAIL) {
			adm_err_seto(CLUSR_EXMETHOD_FAIL, CLUSR_EXMETHOD_FAIL_TXT,
					CLUSR_ADD, ZNS_SEARCHTBL, ZNS_CLASS);
			adm_err_forward(errp);
			adm_err_freeh(errbuf);
			return(CLUSR_METHODFAIL);
		} else {
			adm_err_freeh(errbuf);
			return(CLUSR_SUCCESS);
		}
	}

	adm_err_freeh(errbuf);
	adm_err_seto(CLUSR_UID_EXISTS, CLUSR_UID_EXISTS_TXT,
			CLUSR_ADD, owner);
	return(CLUSR_UID_NONUNIQUE);
}

check_logname_nis(logname, domain)
char *logname, *domain;
{
	Adm_iohandle *inhandle, *outhandle;
	int err;
	Adm_errstack *errbuf;
	Adm_err *errp;
	Adm_arg *argp;

	/*
	 * build argument list for zns method searchtable
	 */
	inhandle = adm_args_newh();
	adm_args_seta(inhandle, TABLENAME, ADM_STRING, strlen(PASSWORD), PASSWORD);
	adm_args_seta(inhandle, DOMAINNAME, ADM_STRING, strlen(domain), domain);
	adm_args_seta(inhandle, COLNAME, ADM_STRING, strlen(LOGINNAME), LOGINNAME);
	adm_args_seta(inhandle, COLVALUE, ADM_STRING, strlen(logname), logname);

	err = adm_perf_method(ZNS_CLASS, ZNS_SEARCHTBL, ADM_LOCALHOST,
			NULL, inhandle, &outhandle, &errbuf, ADM_ENDOPTS);

	adm_args_freeh(inhandle);
	adm_args_freeh(outhandle);

	if (err != ADM_SUCCESS) {
	/*
	 * The method did not execute successfully. Need to determine
	 * if it failed because there was no entries with that value:
	 */
		adm_err_top(errbuf);
		adm_err_next(errbuf, &errp);
		if (errp->info.code != CLZNS_SRCH_FAIL) {
			adm_err_seto(CLUSR_EXMETHOD_FAIL, CLUSR_EXMETHOD_FAIL_TXT,
					CLUSR_ADD, ZNS_SEARCHTBL, ZNS_CLASS);
			adm_err_forward(errp);
			adm_err_freeh(errbuf);
			return(CLUSR_METHODFAIL);
		} else {
			adm_err_freeh(errbuf);
			return(CLUSR_SUCCESS);
		}
	}

	adm_err_freeh(errbuf);
	adm_err_seto(CLUSR_LOGNAME_EXISTS, CLUSR_LOGNAME_EXISTS_TXT,
			CLUSR_ADD, logname);
	return(CLUSR_LOGNAME_NONUNIQUE);
}



int
main(argc, argv)
	int argc;
	char *argv[];
{
	Adm_iohandle *inhandle, *outhandle;
	int err;
	Adm_errstack *errbuf;
	Adm_err *errp;
	Adm_arg *argp;
	int use_etc = FALSE;
	int use_nis = FALSE;
	int uid, gid;
	char *username, *fullname, *owner;
	char *group, *homedir, *password;
	char *program, *domain, *system;
	char *homeserver;
	char *entry;
	char *ken;

	/* Parse params from command line */

	/* Get the new login name */

	if (adm_args_geti(LOGINNAME, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_seto(CLUSR_MISSARGS, CLUSR_MISSARGS_TXT,
				CLUSR_ADD, LOGINNAME);
		exit(ADM_FAILCLEAN);
	}
	username = argp->valuep;


	/* Get the new full name */

	if (adm_args_geti(FULLNAME, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_seto(CLUSR_MISSARGS, CLUSR_MISSARGS_TXT,
				CLUSR_ADD, FULLNAME);
		exit(ADM_FAILCLEAN);
	}
	fullname = argp->valuep;

	/* Get the new uid */

	if (adm_args_geti(UID, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_seto(CLUSR_MISSARGS, CLUSR_MISSARGS_TXT,
				CLUSR_ADD, UID);
		exit(ADM_FAILCLEAN);
	}
	owner = argp->valuep;
	uid = atoi(owner);
	if ((uid < 10) || (uid > 60000)) {
		adm_err_seto(CLUSR_BADARG, CLUSR_BADARG_TXT, CLUSR_ADD, UID);
		exit(ADM_FAILCLEAN);
	}

	/* Get the new gid */

	if (adm_args_geti(GID, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_seto(CLUSR_MISSARGS, CLUSR_MISSARGS_TXT,
				CLUSR_ADD, GID);
		exit(ADM_FAILCLEAN);
	}
	group = argp->valuep;
	gid = atoi(group);
	if ((gid < 10) || (gid > 60000)) {
		adm_err_seto(CLUSR_BADARG, CLUSR_BADARG_TXT, CLUSR_ADD, GID);
		exit(ADM_FAILCLEAN);
	}

	/* Get the new name of the home directory */

	if (adm_args_geti(HOMEDIR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_seto(CLUSR_MISSARGS, CLUSR_MISSARGS_TXT,
				CLUSR_ADD, HOMEDIR);
		exit(ADM_FAILCLEAN);
	}
	homedir = argp->valuep;

	/* Get the name of the home directory server */

	if (adm_args_geti(HOMESERVER, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_seto(CLUSR_MISSARGS, CLUSR_MISSARGS_TXT,
				CLUSR_ADD, HOMESERVER);
		exit(ADM_FAILCLEAN);
	}
	homeserver = argp->valuep;

	/* Get the new password */

	if (adm_args_geti(PASSWORD, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_seto(CLUSR_MISSARGS, CLUSR_MISSARGS_TXT,
				CLUSR_ADD, PASSWORD);
		exit(ADM_FAILCLEAN);
	}
	password = argp->valuep;

	/* Get the name of the initial program to run */

	if (adm_args_geti(INITPROG, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_seto(CLUSR_MISSARGS, CLUSR_MISSARGS_TXT,
				CLUSR_ADD, INITPROG);
		exit(ADM_FAILCLEAN);
	}
	program = argp->valuep;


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
				CLUSR_ADD);
		exit(ADM_FAILCLEAN);
	}

	/*
	 * The first real work we want to do in this method is determine
	 * whether or not this uid is already in use. If it is, we don't
	 * want to allow its reuse without the administrator knowing
	 * about it. To do this, we'll search the password table/file
	 * for an entry with this value in the UID field/column.
	 * If that's ok, we also want to search the password table/file
	 * for the username chosen to make sure that doesn't exist.
	 * If both are ok, then we want to add the new entry to the
	 * password table/file.
	 */

	if (use_nis) {		/* for zns, do searchtable method */
		err = check_uid_nis(owner, domain);	
		if (err != CLUSR_SUCCESS) {
			exit(ADM_FAILCLEAN);	/* error already reported in routine */
		}
		err = check_logname_nis(username, domain);
		if (err != CLUSR_SUCCESS) {	/* error already reported in routine */
			exit(ADM_FAILCLEAN);
		}

		/*
		 * Now we are ready to actually add the new entry
		 * to the zns table.
		 *
		 * assume the table separator is ':'
		 */
		if ((entry = (char *) malloc(MAXENTRYVAL)) == (char *) NULL) {
			adm_err_seto(CLUSR_NOMEMORY, CLUSR_NOMEMORY_TXT);
			exit(ADM_FAILCLEAN);
		}

		strcpy(entry, username);
		strcat(entry, ":");
		strcat(entry, password);
		strcat(entry, ":");
		strcat(entry, owner);
		strcat(entry, ":");
		strcat(entry, group);
		strcat(entry, ":");
		strcat(entry, fullname);
		strcat(entry, ":");
		strcat(entry, homedir);
		strcat(entry, ":");
		strcat(entry, program);

		/*
		 * build argument list for zns method searchtable
		 */
		inhandle = adm_args_newh();
		adm_args_seta(inhandle, TABLENAME, ADM_STRING, strlen(PASSWORD), PASSWORD);
		adm_args_seta(inhandle, DOMAINNAME, ADM_STRING, strlen(domain), domain);
		adm_args_seta(inhandle, OWNERNAME, ADM_STRING, strlen(ROOTOWNER), ROOTOWNER);
		adm_args_seta(inhandle, GROUPNAME, ADM_STRING, strlen(ROOTGROUP), ROOTGROUP);
		adm_args_seta(inhandle, COLVALUE, ADM_STRING, strlen(entry), entry);

		err = adm_perf_method(ZNS_CLASS, ZNS_ADDENTRY, ADM_LOCALHOST, NULL,
			inhandle, &outhandle, &errbuf, ADM_ENDOPTS);

		if (err != ADM_SUCCESS) {
			adm_err_seto(CLUSR_EXMETHOD_FAIL, CLUSR_EXMETHOD_FAIL_TXT,
					CLUSR_ADD, ZNS_CLASS, ZNS_ADDENTRY);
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
	 * Invoke method for creating the user's home directory.
	 * We may want to check to see if this directory already exists first,
	 * but if it does, the method will detect this and return an error
	 */

	inhandle = adm_args_newh();
	adm_args_seta(inhandle, HOMEDIR, ADM_STRING, strlen(homedir), homedir);
	adm_args_seta(inhandle, UID, ADM_STRING, strlen(owner), owner);
	adm_args_seta(inhandle, GID, ADM_STRING, strlen(group), group);


	if ((err = adm_perf_method(USR_CLASS, USR_METH_HOMEDIR, homeserver, NULL,
		inhandle, &outhandle, &errbuf, ADM_ENDOPTS)) != ADM_SUCCESS) {
		adm_err_seto(CLUSR_EXMETHOD_FAIL, CLUSR_EXMETHOD_FAIL_TXT,
				CLUSR_ADD, CLUSR_HOMEDIR, USR_CLASS);
		adm_args_freeh(inhandle);	/* free input handle */
		adm_args_freeh(outhandle);	/* free output handle */
		adm_err_freeh(errbuf);		/* free errbuf handle */
		exit(ADM_FAILCLEAN);
	}


	/*
	 * Invoke method for copying the template files over to this new home
	 * directory.
	 * The input to the template files method is the same as the input
	 * to the create home directory method, so we'll reuse the input
	 * handle as is, and just do the method call.
	 */

	if ((err = adm_perf_method(USR_CLASS, USR_METH_FILES, homeserver, NULL,
		inhandle, &outhandle, &errbuf, ADM_ENDOPTS)) != ADM_SUCCESS) {
		adm_err_seto(CLUSR_EXMETHOD_FAIL, CLUSR_EXMETHOD_FAIL_TXT,
				CLUSR_ADD, CLUSR_FILE, USR_CLASS);
		adm_args_freeh(inhandle);	/* free input handle */
		adm_args_freeh(outhandle);	/* free output handle */
		adm_err_freeh(errbuf);		/* free errbuf handle */
		exit(ADM_FAILCLEAN);
	}

	adm_args_freeh(inhandle);	/* free input handle */
	adm_args_freeh(outhandle);	/* free output handle */
	adm_err_freeh(errbuf);		/* free errbuf handle */

	exit(ADM_SUCCESS);

}
