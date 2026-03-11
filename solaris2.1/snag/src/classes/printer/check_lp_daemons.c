#ident "@(#)daemons.c 1.12 92/05/27 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */


#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <time.h>
#include <regexpr.h>
#include <admin/adm_fw.h>
#include "cl_printer_errs.h"


static char *processes[2048];
static int output_lines = 0;
static time_t last_updated = 0;

static void
deallocate_process_names()
{
	int i;

	if(output_lines = 0) 
		return;

	for (i = 0; i < output_lines; ++i)
		free(processes[i]);
	output_lines = 0;
	last_updated = 0;
	return;
}

static int
load_process_names()
{
	FILE * output;
	char workbuffer[1024];
	int i;
	time_t now = time(NULL);

	if ((now - last_updated) > 10) {
		deallocate_process_names();

		output = popen("ps -ef", "r");
		if (output == NULL)
			return(errno);
		while(fgets(workbuffer, 1023, output) != NULL) {
			workbuffer[1024] = '\0';
			processes[output_lines++] = strdup(workbuffer);
		}
		pclose(output);
		last_updated = time(NULL);
	}

	return 0;
}

int
check_one_daemon(char *daemon, int *pid)
{
	char * processptr;
	int i;
	int err;
	int len;
	char * regexpr = NULL;
	char pidstring[64];
	int pidint;

	/* 
	 * Check to see if daemon passed as input is running
	 */

#ifdef DEBUG
fflush(stdout);
printf("checking for daemon %s\n", daemon);
fflush(stdout);
#endif DEBUG

	err = load_process_names();
	if (err != 0)
		return(err);

	for(i = 0; i < output_lines; ++i) {
		processptr = processes[i];
#ifdef DEBUG
printf("now scanning line #%d which contains\"%s\"\n", i, processptr);
fflush(stdout);
#endif
	
	/*
	 * We look for a match of the process name to
	 * what gets passed in. If we find a match,
	 * we save the pid and exit with proper status.
	 */

		if (strstr(processptr, daemon)) {
#ifdef DEBUG
fflush(stdout);
printf("\"%s\" matches \"%s\"\n",
    daemon, processptr);
fflush(stdout);
#endif
			if (pid != NULL) {
#ifdef DEBUG
printf("value of pid is 0x%08lx\n", pid);
fflush(stdout);
#endif
				regexpr = compile("[ \t]\\([0-9][0-9]*\\)[ \t]", NULL, NULL);
				if (regexpr == NULL)
					return(errno);
				err = step(processptr, regexpr);
				if (err != 0)
					return(ESRCH);
				len = braelist[0] - braslist[0];
#ifdef DEBUG
printf("calculated length of pid is %d\n", len);
fflush(stdout);
#endif
				strncpy(pidstring, braslist[0], len);
				pidstring[len] = '\0';
#ifdef DEBUG
printf("pid string is \"%s\"\n", pidstring);
fflush(stdout);
#endif
				*pid = atoi(pidstring);
#ifdef DEBUG
printf("returning pid of desired process as %d\n", *pid);
fflush(stdout);
#endif
				free(regexpr);
#ifdef DEBUG
printf("just freed compiled regexpr\n");
fflush(stdout);
#endif
			}
			return 0;
		}
	}
	return (-1);
}

int
check_lp_daemons(char * method_name)
{
	int err;
	char daemon_name[1024];

	strcpy(daemon_name, "lpsched");
	err = check_one_daemon(daemon_name, NULL);
#ifdef DEBUG
printf("check_one_damon(\"%s\", NULL) returned err = %d, errno = %d\n",
	daemon_name, err, errno);
fflush(stdout);
#endif
	if (err < 0) {
		adm_err_setf(ADM_NOCATS,
		    PRT_CODE_AND_MSG(PRT_ERR_NO_DAEMON),
		    method_name, daemon_name);
		exit(ADM_FAILURE);
	} else if (err > 0) {
		adm_err_setf(ADM_NOCATS,
		    PRT_CODE_AND_MSG(PRT_ERR_ERR_DAEMON),
		    method_name, daemon_name, strerror(err));
		exit(ADM_FAILURE);
	}

	return(0);
}
