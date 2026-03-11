/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)view_printer.c	1.10	92/10/13 SMI"

/*
 * view_printer
 *
 * This method returns all the relevant information about
 * the printer provided as input.
 *
 */

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/utsname.h>
#include <sys/systeminfo.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <admin/adm_fw.h>
#include "cl_printer_parms.h"
#include "cl_printer_errs.h"
#include "cl_printer_impl.h"
#include <libintl.h>


#define METHOD_NAME PRT_VIEW_PRINTER_MTHD



int
main(int argc, char *argv[])
{
	Adm_data *inargs, *outargs;
	Adm_arg *argp;
	Adm_error *errbuf;
	int err, len;
	FILE *result_desc;
	char workbuf[PRT_MAXSTRLEN];
	char msgbuf[PRT_MAXSTRLEN];
	char *tmpstr;
	char *savelangenv;
	char *view_arg, *printer_name, *printer_host;
	char *remote_host = "";
	char *printername;
	char *device_name = "";
	int remote_host_flag = FALSE;
	char *domainname;
	char localhostname[SYS_NMLN];
	char *description;
	char *temp_type = NULL;
	char *temp_interface = NULL;

	/* Give the framework a hook: */
	adm_init();

	/* check our environment before proceeding */
	check_lp_daemons(METHOD_NAME);

	/*
	 * get the name of the system on which we are running
	 * in case we find out that the printer we are listing
	 * is locally connected
	 */
	sysinfo(SI_HOSTNAME, localhostname, sizeof(localhostname));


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
	adm_args_set(PRT_PRINTER_NAME_PAR, ADM_STRING,
		strlen(printername), printername);

	/* get the (optional) NIS+ domain name */
	if (adm_args_geti(PRT_DOMAIN_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		domainname = "";
	} else {
		domainname = argp->valuep;
	}

	/* Done parsing parameters, go on to *real* work */

	/*
	 * we need to fork and exec lpstat without letting
	 * its return strings be translated so that we
	 * can parse the stuff being returned. To do this,
	 * we need to save our LANG environment variable,
	 * set it to "C", exec lpstat, return LANG to what
	 * it was set to and parse the output.
	 */
	savelangenv = getenv("LANG");
	putenv("LANG=C");

	sprintf(workbuf, "%s %s", PRT_LPSTAT_VIEW, printername);
	result_desc = popen(workbuf, "r");

	/* set LANG environment variable back to what it was */
	sprintf(workbuf, "LANG=%s", savelangenv);
	putenv(workbuf);

	if (result_desc == NULL) {
		adm_err_setf(ADM_NOCATS,
		    PRT_CODE_AND_MSG(PRT_ERR_PIPE_FAILED),
		    METHOD_NAME, PRT_LPSTAT_VIEW);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	while (fgets(msgbuf, PRT_MAXSTRLEN, result_desc) != 0) {

		if ((strstr(msgbuf, PRT_LISTING_PRINTER)) &&
			(strstr(msgbuf, PRT_LISTING_DESCRIPTION) == 0)) {
			/*
			 * we've found a printer
			 *
			 * Now we need to figure out if this is locally
			 * or remotely connected.
			 * For remotely connected printers, we
			 * go into the printer's configuration file
			 * and read out the "remote = " line
			 */

			err = get_host_or_device_name(printername,
				&remote_host, &device_name, METHOD_NAME);
			if (err != 0) {
				/* error already reported */
				adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
				exit(ADM_FAILURE);
			}
			if ((remote_host != NULL)
			    && ((tmpstr = strchr(remote_host, '\n')) != NULL)) {
				*tmpstr = '\0';
			}
			if ((device_name != NULL)
			    && ((tmpstr = strchr(device_name, '\n')) != NULL)) {
				*tmpstr = '\0';
			}
			if (strcmp(remote_host, "") != NULL) {
				/*
				 * XXXXXX
				 * found a remote host, fgets includes the
				 * \n char, so don't let the framework
				 * return it...
				 * XXXXXX
				 */
				adm_args_set(PRT_PRINTER_HOST_PAR, ADM_STRING,
					strlen(remote_host), remote_host);
				remote_host_flag = TRUE;	/* set flag */
			} else {
				adm_args_set(PRT_PORT_PAR, ADM_STRING,
					strlen(device_name), device_name);
				adm_args_set(PRT_PRINTER_HOST_PAR, ADM_STRING,
					strlen(localhostname), localhostname);
			}
			if (strstr(msgbuf, PRT_VIEW_ENABLED) != 0) {
				adm_args_set(PRT_ENABLE_PRINTER_PAR, ADM_STRING,
					strlen(PRT_ENABLE_PRINTER_YES),
					PRT_ENABLE_PRINTER_YES);
			} else {
				adm_args_set(PRT_ENABLE_PRINTER_PAR, ADM_STRING,
					strlen(PRT_ENABLE_PRINTER_NO),
					PRT_ENABLE_PRINTER_NO);
			}
			continue;
		}

		if (strstr(msgbuf, PRT_LISTING_DESCRIPTION)) {
			/*
			 * we've found a description for that printer
			 */
			tmpstr = strchr(msgbuf, ' ');
			view_arg = strdup(tmpstr+1);
			if ((tmpstr = strchr(view_arg, '\n')) != NULL) {
				*tmpstr = '\0';
			};
			adm_args_set(PRT_DESCRIPTION_PAR, ADM_STRING,
				strlen(view_arg), view_arg);
			continue;
		}

		if (strstr(msgbuf, PRT_VIEW_PRINTER_TYPE)) {
			/*
			 * we've found the printer type
			 */
			tmpstr = strchr(msgbuf, ' ');
			tmpstr = strchr(tmpstr+1, ' ');
			view_arg = strdup(tmpstr+1);
			if ((tmpstr = strchr(view_arg, '\n')) != NULL) {
				*tmpstr = '\0';
			};
			temp_type = strdup(view_arg);
			continue;
		}

		if (strstr(msgbuf, PRT_VIEW_PRINTER_INTERFACE)) {
			/*
			 * we've found the interface
			 */
			tmpstr = strchr(msgbuf, ' ');
			view_arg = strdup(tmpstr+1);
			if ((tmpstr = strchr(view_arg, '\n')) != NULL) {
				*tmpstr = '\0';
			};
			temp_interface = strdup(view_arg);
			continue;
		}

		if (strstr(msgbuf, PRT_VIEW_CONTENT_TYPE)) {
			/*
			 * we've found the file contents type
			 */
			tmpstr = strchr(msgbuf, ' ');
			tmpstr = strchr(tmpstr+1, ' ');
			if (tmpstr != NULL) {
				view_arg = strdup(tmpstr+1);
				if ((tmpstr = strchr(view_arg, '\n')) != NULL) {
					*tmpstr = '\0';
				};
			} else {
				view_arg = "";
			}
			adm_args_set(PRT_FILE_CONTENTS_PAR, ADM_STRING,
				strlen(view_arg), view_arg);
			continue;
		}

		if (strstr(msgbuf, PRT_VIEW_USERS) && (remote_host_flag == FALSE)) {
			/*
			 * we've found the list of allowed users
			 * read the next line to get the list:
			 */
			tmpstr = fgets(msgbuf, PRT_MAXSTRLEN, result_desc);
			if (strstr(tmpstr, PRT_VIEW_USERS_ALL) != 0) {
				tmpstr = strchr(msgbuf, '(');
				view_arg = tmpstr+1;
				adm_args_set(PRT_ALLOW_USERS_PAR, ADM_STRING,
					(strlen(view_arg)-2), view_arg);
			} else {
				/*
				 * we have a list of users, so need to
				 * read the file and concatenate them
				 * onto one line for sending back one
				 * parameter
				 */
				err = do_user_list(printername, METHOD_NAME);
				if (err != ADM_SUCCESS) {
					exit(ADM_FAILURE);
				}
			}
			continue;
		}

		if (strstr(msgbuf, PRT_VIEW_BANNER) && (remote_host_flag == FALSE)) {
			/*
			 * we've found whether or not a banner must be printed
			 */
			tmpstr = strchr(msgbuf, ' ');
			view_arg = tmpstr+1;
			if (strncmp(view_arg, PRT_BANNER_NOT_REQUIRED, 3) == 0) {
				adm_args_set(PRT_BANNER_PAR, ADM_STRING,
					strlen(PRT_BANNER_NOT_REQUIRED),
					PRT_BANNER_NOT_REQUIRED);
			} else {
				adm_args_set(PRT_BANNER_PAR, ADM_STRING,
					strlen(PRT_DEF_BANNER_ALWAYS),
					PRT_DEF_BANNER_ALWAYS);
			}
			continue;
		}

		if (strstr(msgbuf, PRT_VIEW_FAULT_NOT) && (remote_host_flag == FALSE)) {
			/*
			 * we've found what to do when printer faults
			 */
			if (strstr(msgbuf, PRT_FAULT_MAIL)) {
				adm_args_set(PRT_FAULT_NOTIFICATION_PAR, ADM_STRING,
					strlen(PRT_FAULT_MAIL), PRT_FAULT_MAIL);
				continue;
			}
			if (strstr(msgbuf, PRT_FAULT_WRITE)) {
				adm_args_set(PRT_FAULT_NOTIFICATION_PAR, ADM_STRING,
					strlen(PRT_FAULT_WRITE), PRT_FAULT_WRITE);
				continue;
			}
			adm_args_set(PRT_FAULT_NOTIFICATION_PAR, ADM_STRING,
				strlen(PRT_FAULT_NONE), PRT_FAULT_NONE);
			continue;
		}
	}

	pclose(result_desc);

	if ((temp_type
	     && (strcmp(temp_type, PRT_DEF_PRINTER_TYPE_PS) == 0))
	    && (temp_interface
	     && (strcmp(temp_interface, PRT_INTERFACE_NEWSPRINT) == 0))) {
		adm_args_set(PRT_PRINTER_TYPE_PAR, ADM_STRING,
		    strlen(PRT_DEF_PRINTER_TYPE_NEWSPRINT),
		    PRT_DEF_PRINTER_TYPE_NEWSPRINT);
	} else if (temp_type) {
		adm_args_set(PRT_PRINTER_TYPE_PAR, ADM_STRING,
		    strlen(temp_type), temp_type);
	}

	if (temp_type) {
		free(temp_type);
		temp_type = NULL;
	}
	if (temp_interface) {
		free(temp_interface);
		temp_interface = NULL;
	}

	err = get_default_printer(&printer_name, METHOD_NAME);

	if (err == PRT_PRINTER_ERROR) {
		/* error already reported */
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	if (err == PRT_PRINTER_NOT_FOUND) {
		adm_args_set(PRT_DEFAULT_PRINTER_PAR, ADM_STRING,
			strlen(PRT_DEF_PRINTER_NO), PRT_DEF_PRINTER_NO);
	} else {
		if (strcmp(printer_name, printername) == 0) {
			adm_args_set(PRT_DEFAULT_PRINTER_PAR, ADM_STRING,
				strlen(PRT_DEF_PRINTER_YES), PRT_DEF_PRINTER_YES);
		} else {
			adm_args_set(PRT_DEFAULT_PRINTER_PAR, ADM_STRING,
				strlen(PRT_DEF_PRINTER_NO), PRT_DEF_PRINTER_NO);
		}
	}

	if (!remote_host_flag) {
		if (strcmp(domainname, "") == NULL) {
			/* no domain, then not registered! */
			adm_args_set(PRT_REGISTER_WITH_NISPLUS_PAR, ADM_STRING,
				strlen(PRT_REGISTER_NO), PRT_REGISTER_NO);
		} else {
			err = get_entry(domainname, printername,
				localhostname, &description);
			if (err == PRT_SUCCESS) {
				adm_args_set(PRT_REGISTER_WITH_NISPLUS_PAR, ADM_STRING,
					strlen(PRT_REGISTER_YES), PRT_REGISTER_YES);
			} else {
				adm_args_set(PRT_REGISTER_WITH_NISPLUS_PAR, ADM_STRING,
					strlen(PRT_REGISTER_NO), PRT_REGISTER_NO);
			}
		}
		/*
		 * for locally connected printers, we need
		 * to return a list of alternate devices
		 * that are available so that the ui can display
		 * them to the user
		 */
		err = do_list_devices(METHOD_NAME);
	} else {
		adm_args_set(PRT_REGISTER_WITH_NISPLUS_PAR, ADM_STRING,
			strlen(PRT_PARM_NOT_APPLICABLE), PRT_PARM_NOT_APPLICABLE);
		adm_args_set(PRT_ALLOW_USERS_PAR, ADM_STRING,
			strlen(PRT_PARM_NOT_APPLICABLE), PRT_PARM_NOT_APPLICABLE);
		adm_args_set(PRT_BANNER_PAR, ADM_STRING,
			strlen(PRT_PARM_NOT_APPLICABLE), PRT_PARM_NOT_APPLICABLE);
		adm_args_set(PRT_PORT_PAR, ADM_STRING,
			strlen(PRT_PARM_NOT_APPLICABLE), PRT_PARM_NOT_APPLICABLE);
		adm_args_set(PRT_FAULT_NOTIFICATION_PAR, ADM_STRING,
			strlen(PRT_PARM_NOT_APPLICABLE), PRT_PARM_NOT_APPLICABLE);
	}


	/*
	 * last, we need to figure out if this printer has
	 * rejected requests or not.
	 * We do this with the -a option to lpstat.
	 * but that gives back all printers, so we need
	 * to find the one we are viewing.
	 */

	savelangenv = getenv("LANG");
	putenv("LANG=C");
	result_desc = popen(PRT_LPSTAT_ACCEPT, "r");

	/* set LANG environment variable back to what it was */
	sprintf(workbuf, "LANG=%s", savelangenv);
	putenv(workbuf);

	if (result_desc == NULL) {
		adm_err_setf(ADM_NOCATS,
			PRT_CODE_AND_MSG(PRT_ERR_PIPE_FAILED),
			METHOD_NAME, PRT_LPSTAT_ACCEPT);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	while (fgets(msgbuf, PRT_MAXSTRLEN, result_desc) != 0) {
		if (strstr(msgbuf, printername) != 0) {
			/* found our printer */
			if (strstr(msgbuf, PRT_VIEW_REJECTED) != 0) {
				adm_args_set(PRT_ACCEPT_REQUESTS_PAR,
					ADM_STRING,
					strlen(PRT_ACCEPT_REQUESTS_NO),
					PRT_ACCEPT_REQUESTS_NO);
			} else {
				adm_args_set(PRT_ACCEPT_REQUESTS_PAR,
					ADM_STRING,
					strlen(PRT_ACCEPT_REQUESTS_YES),
					PRT_ACCEPT_REQUESTS_YES);
			}
		}
	}
	pclose(result_desc);

	exit(ADM_SUCCESS);
}
