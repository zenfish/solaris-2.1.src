/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)list_printers.c	1.5	92/08/28 SMI"

/*
 * list_printers
 *
 * This method lists out the printers configured on a system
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


#define METHOD_NAME PRT_LIST_PRINTERS_MTHD


/*
 * This subroutine determines if the given printername
 * is connected to the local system (on which this method
 * is running) or a remote system. Currently, it does this
 * using lpstat -s
 */
int
get_host_name(char *printername, char **hostname)
{
	char msgbuf[PRT_MAXSTRLEN];
	FILE *result_desc;
	char *savelangenv;
	static char *savedoutput[1024];
	static int linesofoutput = 0;
	static int saveisavail = 0;
	int currentindex;
	char * currentptr;
	int err;
	char *tmpstr;
	char *strptr;
	char *emptystr = "";


timestamp("entering get_host_name() to find host for", printername, TS_NOELAPSED);

	if (!saveisavail) {
		savelangenv = getenv("LANG");
		putenv("LANG=C");
 
timestamp("LANG manipulated", "", TS_NOELAPSED);

		sprintf(msgbuf, PRT_LPSTAT_LIST_DEVS);
		result_desc = popen(msgbuf, "r");

timestamp("back from popen of", msgbuf, TS_NOELAPSED);
 
		/* set LANG environment variable back to what it was */
		sprintf(msgbuf, "LANG=%s", savelangenv);
		tmpstr = strdup(msgbuf);
		putenv(tmpstr);
	 
		if (result_desc == NULL) {
			adm_err_setf(ADM_NOCATS,
				PRT_CODE_AND_MSG(PRT_ERR_PIPE_FAILED),
				METHOD_NAME, PRT_LPSTAT_LIST_DEVS);
			return (PRT_PRINTER_ERROR);
		}
		while (err = fgets(msgbuf, PRT_MAXSTRLEN, result_desc) != 0) {
			savedoutput[linesofoutput++] = strdup(msgbuf);
		}
			
		pclose(result_desc);

		++saveisavail;
	}

	for(currentindex = 0; currentindex < linesofoutput; ++currentindex) {
		currentptr = savedoutput[currentindex];
timestamp("processing next line of saved device output", currentptr, TS_NOELAPSED);
		if (strstr(currentptr, printername)) {
			/*
			 * we've found the printer in question
			 */
			if (strstr(currentptr, PRT_REMOTE_KEYWORD)) {
				/*
				 * it is a remote printer
				 */
				strptr = strchr(currentptr, ':');
				*hostname = strdup(strptr+2);
				break;
			} else {
				if (strstr(currentptr, PRT_LOCAL_KEYWORD)) {
					/*
					 * it is locally connected
					 */	
					*hostname = strdup(emptystr);
					break;
				} else {
					continue;
				}
			}
		}
	}

timestamp("found out answer, going to return value (nothing indicates local)", *hostname, TS_NOELAPSED);

	return (PRT_SUCCESS);
}

int
main(int argc, char *argv[])
{
	Adm_data *inargs, *outargs;
	Adm_arg *argp;
	Adm_error *errbuf;
	int err;
	FILE *result_desc;
	char workbuf[PRT_MAXSTRLEN];
	char msgbuf[PRT_MAXSTRLEN];
	char *tmpstr;
	char *savelangenv;
	char *description, *printer_name, *printer_host;
	char *remote_host = "";
	char localhostname[SYS_NMLN];

timestamp("entering list_printers", "", TS_NOELAPSED);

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


	/* Done parsing parameters, go on to *real* work */

	/*
	 * we need to fork and exec lpstat without letting
	 * its return strings be translated so that we
	 * can parse the stuff being returned. To do this,
	 * we need to save our LANG environment variable,
	 * set it to "C", exec lpstat, return LANG to what
	 * it was set to and parse the output.
	 */
timestamp("initialization done, input parameters parsed, etc.", "", TS_NOELAPSED);

	savelangenv = getenv("LANG");
	putenv("LANG=C");

timestamp("going to popen", PRT_LPSTAT_LIST, TS_NOELAPSED);

	result_desc = popen(PRT_LPSTAT_LIST, "r");

	/* set LANG environment variable back to what it was */
	sprintf(workbuf, "LANG=%s", savelangenv);
	putenv(workbuf);

	if (result_desc == NULL) {
		adm_err_setf(ADM_NOCATS,
		    PRT_CODE_AND_MSG(PRT_ERR_PIPE_FAILED),
		    METHOD_NAME, PRT_LPSTAT_LIST);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	while (err = fgets(msgbuf, PRT_MAXSTRLEN, result_desc) != 0) {
timestamp("processing next line of output", msgbuf, TS_NOELAPSED);
		if ((strstr(msgbuf, PRT_LISTING_PRINTER)) &&
			(strstr(msgbuf, PRT_LISTING_DESCRIPTION) == 0) &&
			(strstr(msgbuf, PRT_LISTING_BOGUS_PRT) == 0)) {
			/* we've found a printer */
			tmpstr = strchr(msgbuf, ' ');
			printer_name = strtok(tmpstr+1, " ");
			adm_args_set(PRT_PRINTER_NAME_PAR, ADM_STRING,
				strlen(printer_name), printer_name);
			/*
			 * Now we need to figure out if this is locally
			 * or remotely connected.
			 * For remotely connected printers, we
			 * go into the printer's configuration file
			 * and read out the "remote = " line
			 */

			err = get_host_name(printer_name, &remote_host);
			if (err != 0) {
				/* error already reported */
				adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
				exit(ADM_FAILURE);
			}
			if (strcmp(remote_host, "") == 0) {
				adm_args_set(PRT_PRINTER_HOST_PAR, ADM_STRING,
					strlen(localhostname), localhostname);
			} else {
				/*
				 * XXXXXX
				 * found a remote host, fgets includes the
				 * \n char, so don't let the framework
				 * return it...
				 * XXXXXX
				 */
				adm_args_set(PRT_PRINTER_HOST_PAR, ADM_STRING,
					(strlen(remote_host)-1), remote_host);
			}
			continue;
		}
		if (strstr(msgbuf, PRT_LISTING_DESCRIPTION)) {
			/* we've found a description for that printer */
			tmpstr = strchr(msgbuf, ' ');
			description = tmpstr+1;
			adm_args_set(PRT_DESCRIPTION_PAR, ADM_STRING,
				(strlen(description)-1), description);
			/*
			 * this code assumes that the description always
			 * follows the actual printer and precedes the next
			 * printer.
			 */
			adm_args_markr();
			continue;
		}
	}

	pclose(result_desc);

timestamp("all done, even pclose, now will exit", "", TS_ELAPSED);

	exit(ADM_SUCCESS);
}
