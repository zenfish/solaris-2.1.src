/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident "@(#)adduser.c 1.1 92/04/24 SMI"

/*
 * Administrative method to perform a user add
 *
 * This method adds an entry to the appropriate database,
 * creates a home directory for a new user account, and
 * has initial files copied into the newly created homedir.
 *
 * This method actuall is the overall governing method that
 * just invokes a bunch of sub methods.
 *
 */

#include <admin/adm_fw.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <string.h>
#include "cl_user_parms.h"
#include "cl_user_errs.h"
#include "cl_user_impl.h"


#define METHOD_NAME USR_ADD_MTHD


check_uid_nis(owner, domain)
char *owner, *domain;
{
	Adm_data *inargs, *outargs;
	int err;
	Adm_errstack *errbuf;
	Adm_err *errp;
	Adm_arg *argp;

	/*
	 * build argument list for zns method searchtable
	 */
	inargs = adm_args_newh();
	adm_args_puta(inargs, TABLENAME, ADM_STRING, strlen(PASSWORD), PASSWORD);
	adm_args_puta(inargs, DOMAINNAME, ADM_STRING, strlen(domain), domain);
	adm_args_puta(inargs, COLNAME, ADM_STRING, strlen(UID), UID);
	adm_args_puta(inargs, COLVALUE, ADM_STRING, strlen(owner), owner);

	err = adm_perf_method(ZNS_CLASS, ZNS_SEARCHTBL, ADM_LOCALHOST,
			NULL, inargs, &outargs, &errbuf, ADM_ENDOPTS);

	adm_args_freeh(inargs);
	adm_args_freeh(outargs);

	if (err != ADM_SUCCESS) {
	/*
	 * The method did not execute successfully. Need to determine
	 * if it failed because there was no entry with that value:
	 */
		adm_err_top(errbuf);
		adm_err_next(errbuf, &errp);
		if (errp->info.code != CLZNS_SRCH_FAIL) {
			adm_err_setf(CLUSR_EXMETHOD_FAIL, CLUSR_EXMETHOD_FAIL_TXT,
					METHOD_NAME, ZNS_SEARCHTBL, ZNS_CLASS);
			adm_err_forward(errp);
			adm_err_freeh(errbuf);
			return(CLUSR_METHODFAIL);
		} else {
			adm_err_freeh(errbuf);
			return(CLUSR_SUCCESS);
		}
	}

	adm_err_freeh(errbuf);
	adm_err_setf(CLUSR_UID_EXISTS, CLUSR_UID_EXISTS_TXT,
			METHOD_NAME, owner);
	return(CLUSR_UID_NONUNIQUE);
}

check_logname_nis(logname, domain)
char *logname, *domain;
{
	Adm_data *inargs, *outargs;
	int err;
	Adm_err *errbuf;
	Adm_arg *argp;

	/*
	 * build argument list for zns method searchtable
	 */
	inargs = adm_args_newh();
	adm_args_puta(inargs, TABLENAME, ADM_STRING, strlen(PASSWORD), PASSWORD);
	adm_args_puta(inargs, DOMAINNAME, ADM_STRING, strlen(domain), domain);
	adm_args_puta(inargs, COLNAME, ADM_STRING, strlen(LOGINNAME), LOGINNAME);
	adm_args_puta(inargs, COLVALUE, ADM_STRING, strlen(logname), logname);

	err = adm_perf_method(ZNS_CLASS, ZNS_SEARCHTBL, ADM_LOCALHOST,
			NULL, inargs, &outargs, &errbuf, ADM_ENDOPTS);

	adm_args_freeh(inargs);
	adm_args_freeh(outargs);

	if (err != ADM_SUCCESS) {
	/*
	 * The method did not execute successfully. Need to determine
	 * if it failed because there was no entries with that value:
	 */
		adm_err_top(errbuf);
		adm_err_next(errbuf, &errp);
		if (errp->info.code != CLZNS_SRCH_FAIL) {
			adm_err_setf(CLUSR_EXMETHOD_FAIL, CLUSR_EXMETHOD_FAIL_TXT,
					METHOD_NAME, ZNS_SEARCHTBL, ZNS_CLASS);
			adm_err_forward(errp);
			adm_err_freeh(errbuf);
			return(CLUSR_METHODFAIL);
		} else {
			adm_err_freeh(errbuf);
			return(CLUSR_SUCCESS);
		}
	}

	adm_err_freeh(errbuf);
	adm_err_setf(CLUSR_LOGNAME_EXISTS, CLUSR_LOGNAME_EXISTS_TXT,
			METHOD_NAME, logname);
	return(CLUSR_LOGNAME_NONUNIQUE);
}



int
main(int argc, char *argv[])
{
	Adm_data *inargs, *outargs;
	int err;
	Adm_arg *argp;
	Adm_error *errbuf;
	char *username, *fullname, *owner;
	char *group, *homedir, *password;
	char *program, *domain, *system;
	char *homeserver;
	char *entry;

	/* Give the framework a hook: */
	adm_init();

	/* Parse params from command line */

	/* Get the new login name */

	if (adm_args_geti(USR_LOGINNAME_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS, USR_ERR_MISSARGS, USR_ERR_MISSARGS_TXT,
				METHOD_NAME, USR_LOGINNAME_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	username = argp->valuep;


	/* Get the new full name */

	if (adm_args_geti(USR_FULLNAME_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS, USR_ERR_MISSARGS, USR_ERR_MISSARGS_TXT,
				METHOD_NAME, USR_FULLNAME_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	fullname = argp->valuep;

	/* Get the new uid */

	if (adm_args_geti(USR_UID_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS, USR_ERR_MISSARGS, USR_ERR_MISSARGS_TXT,
				METHOD_NAME, USR_UID_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	owner = argp->valuep;
	uid = atoi(owner);
	if ((uid < 10) || (uid > 60000)) {
		adm_err_setf(ADM_NOCATS, USR_ERR_BADARG, USR_ERR_BADARG_TXT, METHOD_NAME, UID);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	/* Get the new gid */

	if (adm_args_geti(USR_GID_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS, USR_ERR_MISSARGS, USR_ERR_MISSARGS_TXT,
				METHOD_NAME, USR_GID_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	group = argp->valuep;
	gid = atoi(group);
	if ((gid < 10) || (gid > 60000)) {
		adm_err_setf(ADM_NOCATS, USR_ERR_BADARG, USR_ERR_BADARG_TXT, METHOD_NAME, GID);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	/* Get the new name of the home directory */

	if (adm_args_geti(USR_HOME_DIRECTORY_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS, USR_ERR_MISSARGS, USR_ERR_MISSARGS_TXT,
				METHOD_NAME, USR_HOME_DIRECTORY_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	homedir = argp->valuep;

	/* Get the name of the home directory server */

	if (adm_args_geti(USR_HOME_DIR_SERVER_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS, USR_ERR_MISSARGS, USR_ERR_MISSARGS_TXT,
				METHOD_NAME, USR_HOME_DIR_SERVER_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	homeserver = argp->valuep;

	/* Get the new password */

	if (adm_args_geti(USR_PASSWORD_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS, USR_ERR_MISSARGS, USR_ERR_MISSARGS_TXT,
				METHOD_NAME, USR_PASSWORD_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	password = argp->valuep;

	/* Get the name of the initial program to run */

	if (adm_args_geti(USR_INITIAL_PROGRAM_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS, USR_ERR_MISSARGS, USR_ERR_MISSARGS_TXT,
				METHOD_NAME, USR_INITIAL_PROGRAM_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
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
		adm_err_setf(USR_ERR_MISSLOCATION, USR_ERR_MISSLOCATION_TXT, 
				METHOD_NAME);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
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
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);	/* error already reported in routine */
		}
		err = check_logname_nis(username, domain);
		if (err != CLUSR_SUCCESS) {	/* error already reported in routine */
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}

		/*
		 * Now we are ready to actually add the new entry
		 * to the zns table.
		 *
		 * assume the table separator is ':'
		 */
		if ((entry = (char *) malloc(MAXENTRYVAL)) == (char *) NULL) {
			adm_err_setf(USR_ERR_NOMEMORY, USR_ERR_NOMEMORY_TXT);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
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
		inargs = adm_args_newh();
		adm_args_puta(inargs, TABLENAME, ADM_STRING, strlen(PASSWORD), PASSWORD);
		adm_args_puta(inargs, DOMAINNAME, ADM_STRING, strlen(domain), domain);
		adm_args_puta(inargs, OWNERNAME, ADM_STRING, strlen(ROOTOWNER), ROOTOWNER);
		adm_args_puta(inargs, GROUPNAME, ADM_STRING, strlen(ROOTGROUP), ROOTGROUP);
		adm_args_puta(inargs, COLVALUE, ADM_STRING, strlen(entry), entry);

		err = adm_perf_method(ZNS_CLASS, ZNS_ADDENTRY, ADM_LOCALHOST, NULL,
			inargs, &outargs, &errbuf, ADM_ENDOPTS);

		if (err != ADM_SUCCESS) {
			adm_err_setf(USR_ERR_IN_MTHD, USR_ERR_IN_MTHD_TXT,
					METHOD_NAME, ZNS_CLASS, ZNS_ADDENTRY);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}
	}		/* end of NIS methods */
	else {		/* /etc files methods */

		/* void for now */
	}
	adm_args_freeh(inargs);		/* free input handle */
	adm_args_freeh(outargs);	/* free output handle */
	adm_err_freeh(errbuf);		/* free errbuf handle */

	/*
	 * Invoke method for creating the user's home directory.
	 * We may want to check to see if this directory already exists first,
	 * but if it does, the method will detect this and return an error
	 */

	inargs = adm_args_newh();
	adm_args_puta(inargs, USR_HOME_DIRECTORY_PAR, ADM_STRING,
		strlen(homedir), homedir);
	adm_args_puta(inargs, USR_UID_PAR, ADM_STRING,
		strlen(owner), owner);
	adm_args_puta(inargs, USR_GID_PAR, ADM_STRING,
		strlen(group), group);


	err = adm_perf_method(USR_SETUP_HOMEDIR_MTHD,
			inargs, &outargs, &errbuf,
			ADM_CLASS, USR_CLASS,
			ADM_HOST, homeserver,
			ADM_ENDOPTS)

	if (err != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS, USR_ERR_IN_MTHD, USR_ERR_IN_MTHD_TXT,
				METHOD_NAME, USR_SETUP_HOMEDIR_MTHD,
				errbuf->message);
		adm_args_freeh(inargs);		/* free input handle */
		adm_args_freeh(outargs);	/* free output handle */
		adm_err_freeh(errbuf);		/* free errbuf handle */
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}


	/*
	 * Invoke method for copying the template files over to this new home
	 * directory.
	 * The input to the template files method is the same as the input
	 * to the create home directory method, so we'll reuse the input
	 * handle as is, and just do the method call.
	 */

	err = adm_perf_method(USR_SETUP_FILES_MTHD,
			inargs, &outargs, &errbuf,
			ADM_CLASS, USR_CLASS,
			ADM_HOST, homeserver,
			ADM_ENDOPTS)

	if (err != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS, USR_ERR_IN_MTHD, USR_ERR_IN_MTHD_TXT,
				METHOD_NAME, USR_SETUP_FILES_MTHD, errbuf->message);
		adm_args_freeh(inargs);		/* free input handle */
		adm_args_freeh(outargs);	/* free output handle */
		adm_err_freeh(errbuf);		/* free errbuf handle */
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	adm_args_freeh(inargs);		/* free input handle */
	adm_args_freeh(outargs);	/* free output handle */
	adm_err_freeh(errbuf);		/* free errbuf handle */

	exit(ADM_SUCCESS);

}
