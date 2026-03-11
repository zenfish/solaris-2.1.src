/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)printer_utils.c	1.7	92/08/27 SMI"

#include <sys/types.h>
#include <sys/stat.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <dirent.h>
#include <sys/dirent.h>
#include <admin/adm_fw.h>
#include "cl_printer_parms.h"
#include "cl_printer_errs.h"
#include "cl_printer_impl.h"
#include <libintl.h>


int
verify_unique_printer_name(char *printername, char *method_name)
{
	char msgbuf[PRT_MAXSTRLEN];
	FILE *result_desc;
	char *savelangenv;
	int err;
	char *tmpstr;


	/*
	 * set the local for executing this command
	 * to "c", which is the developer's default.
	 * That we, we can interpret the strings
	 * coming back exactly with what is in
	 * the c code, and we don't have to worry
	 * about language problems. We need to save
	 * off the original LANG environment, first.
	 */
        savelangenv = getenv("LANG");
        putenv("LANG=C");
 
	sprintf(msgbuf, PRT_LPSTAT_LIST_NODESC);
	result_desc = popen(msgbuf, "r");
 
	/* set LANG environment variable back to what it was */
	sprintf(msgbuf, "LANG=%s", savelangenv);
	tmpstr = strdup(msgbuf);
	putenv(tmpstr);
 
	if (result_desc == NULL) {
		adm_err_setf(ADM_NOCATS,
		    PRT_CODE_AND_MSG(PRT_ERR_PIPE_FAILED),
		    method_name, PRT_LPSTAT_LIST_NODESC);
		return (PRT_PRINTER_ERROR);
	}

	while (err = fgets(msgbuf, PRT_MAXSTRLEN, result_desc) != 0) {

		if (strstr(msgbuf, PRT_LISTING_PRINTER)) {
			/*
			 * we've found a printer
			 */
			tmpstr = strchr(msgbuf, ' ');
			tmpstr = strtok(tmpstr+1, " ");
			if (strcmp(printername, tmpstr) == 0) {
				return (PRT_PRINTER_FOUND);
			} else {
				continue;
			}
		}
	}

	pclose(result_desc);
	return (PRT_PRINTER_NOT_FOUND);
}


/*
 * This subroutine obtains the default printer
 * name, if any
 */
int
get_default_printer(char **printer, char *method_name)
{
	char msgbuf[PRT_MAXSTRLEN];
	FILE *result_desc;
	char *savelangenv;
	int err;
	char *tmpstr;
	char *tmpptr;
	int len;


        /*
         * Get the default printer for this system:
         */

        savelangenv = getenv("LANG");
        putenv("LANG=C");

        result_desc = popen(PRT_LPSTAT_VIEW_DEFAULT, "r");

        /* set LANG environment variable back to what it was */
        sprintf(msgbuf, "LANG=%s", savelangenv);
	tmpstr = strdup(msgbuf);
        putenv(tmpstr);

        if (result_desc == NULL) {
		adm_err_setf(ADM_NOCATS,
		    PRT_CODE_AND_MSG(PRT_ERR_PIPE_FAILED),
		    method_name, PRT_LPSTAT_VIEW_DEFAULT);
                return (PRT_PRINTER_ERROR);
        }

        tmpstr = fgets(msgbuf, PRT_MAXSTRLEN, result_desc);
        if (strstr(msgbuf, PRT_VIEW_DEFAULT)) {
                tmpstr = strchr(msgbuf, ':');
                tmpptr = tmpstr+2;
		len = strlen(tmpptr);
		*printer = malloc(len);
		strncpy(*printer, tmpptr, len-1);	/* ignore newline */
	} else {
		return (PRT_PRINTER_NOT_FOUND);
	}

	pclose(result_desc);
	return (PRT_PRINTER_FOUND);
}




/*
 * do_list_devices - subroutine to list the devices available
 * for connecting printers
 */

int
do_list_devices(char *method_name)
{
	DIR *dirptr;
	dirent_t *direntptr;
	char *retptr;
	char workbuf[PRT_MAXSTRLEN];
	int numports = 0;
	struct stat stat_buf;
	int err;

	dirptr = opendir(PRT_SERIAL_PORT_DIRECTORY);
	if (dirptr == (DIR *) NULL) {
		return (PRT_DIR_OPEN_FAILED);
	}

	while ((direntptr = readdir(dirptr)) != NULL) {
		if ((strcmp(direntptr->d_name, CURRENT_DIRECTORY) == 0) ||
			(strcmp(direntptr->d_name, PARENT_DIRECTORY) == 0)) {
			/*
			 * For purposes of returning only those devices
			 * listed in /dev/term, ignore directory
			 * entries for "." and ".."
			 */
			continue;
		}
		numports++;
	}

	rewinddir(dirptr);

	retptr = malloc((numports+2)*PRT_DEV_PATH_LEN);
	if (retptr == (char *) NULL) {
		return (PRT_MALLOC_FAILED);
	}
	strcpy(retptr, "");

	while ((direntptr = readdir(dirptr)) != NULL) {
		if ((strcmp(direntptr->d_name, CURRENT_DIRECTORY) == 0) ||
			(strcmp(direntptr->d_name, PARENT_DIRECTORY) == 0)) {
			/*
			 * For purposes of returning only those devices
			 * listed in /dev/term, ignore directory
			 * entries for "." and ".."
			 */
			continue;
		}
		sprintf(workbuf, PRT_SERIAL_PORT_DIRECTORY"/%s,", direntptr->d_name);
		strcat(retptr, workbuf);
	}
	closedir(dirptr);

	dirptr = opendir(PRT_DEVICE_DIRECTORY);
	if (dirptr == (DIR *) NULL) {
		return (PRT_DIR_OPEN_FAILED);
	}

	if ((err = stat("/dev/lpvi", &stat_buf)) == 0) {
		strcat(retptr, "/dev/lpvi");
		strcat(retptr, ",");
	}

	if ((err = stat("/dev/bpp", &stat_buf)) == 0) {
		strcat(retptr, "/dev/bpp");
		strcat(retptr, ",");
	}

	adm_args_set(PRT_ALTERNATE_PORTS_PAR, ADM_STRING,
		strlen(retptr)-1, retptr);

	closedir(dirptr);

	return (ADM_SUCCESS);
}



int
do_user_list(char *printername, char *method_name)
{
	FILE *fp;
	char tmpstr[PRT_MAXSTRLEN];
	char *argptr, *nexttmp;
	int char_amount = 0;
	int current_amount = 0;
	int num_of_allocs = 1;


	sprintf(tmpstr, "%s/%s/users.allow", PRT_PRINTER_PATH, printername);
	if ((fp = fopen(tmpstr, "r")) == NULL) {
		return (PRT_OPEN_USERS_FAILED);
	}

	if ((argptr = malloc(PRT_MAXSTRLEN)) == 0) {
		return (PRT_MALLOC_FAILED);
	}
	*argptr = '\0';

	while (fgets(tmpstr, sizeof(tmpstr), fp) != NULL) {
		char_amount = strlen(tmpstr);
		if (char_amount+current_amount >= num_of_allocs) {
			num_of_allocs++;
			if ((nexttmp = realloc(argptr, PRT_MAXSTRLEN*num_of_allocs)) == 0) {
				return (PRT_MALLOC_FAILED);
			}
			argptr = nexttmp;
		}
		current_amount += char_amount;
		strncat(argptr, tmpstr, strlen(tmpstr)-1);
		strcat(argptr, ",");
	}
	adm_args_set(PRT_ALLOW_USERS_PAR, ADM_STRING, (strlen(argptr)-1), argptr);

	fclose(fp);
	return (ADM_SUCCESS);
}


/*
 * This subroutine determines if the given printername
 * is connected to the local system (on which this method
 * is running) or a remote system.
 * It does this using lpstat -s
 */
int
get_host_or_device_name(	char *printername,
				char **hostname,
				char **devname,
				char *method_name)
{
	char msgbuf[PRT_MAXSTRLEN];
	FILE *result_desc;
	char *savelangenv;
	int err;
	char *tmpstr;
	char *strptr;
        

	savelangenv = getenv("LANG");
        putenv("LANG=C");
 
	sprintf(msgbuf, PRT_LPSTAT_LIST_DEVS);
	result_desc = popen(msgbuf, "r");

 
	/* set LANG environment variable back to what it was */
	sprintf(msgbuf, "LANG=%s", savelangenv);
	tmpstr = strdup(msgbuf);
	putenv(tmpstr);
 
	if (result_desc == NULL) {
		adm_err_setf(ADM_NOCATS, 
			PRT_CODE_AND_MSG(PRT_ERR_PIPE_FAILED),
			method_name, PRT_LPSTAT_LIST_DEVS);
		return (PRT_PRINTER_ERROR);

















	}

	while (err = fgets(msgbuf, PRT_MAXSTRLEN, result_desc) != 0) {

		if (strstr(msgbuf, printername)) {
			/*
			 * we've found the printer in question
			 */
			if (strstr(msgbuf, PRT_REMOTE_KEYWORD)) {
				/*
				 * it is a remote printer
				 */
				strptr = strchr(msgbuf, ':');
				*hostname = strdup(strptr+2);
				break;
			} else {
				if (strstr(msgbuf, PRT_LOCAL_KEYWORD)) {
					/*
					 * it is locally connected
					 */	
					strptr = strchr(msgbuf, ':');
					*devname = strdup(strptr+2);
					break;
				} else {
					continue;
				}
			}
		}
	}

	pclose(result_desc);
	return (PRT_SUCCESS);
}

