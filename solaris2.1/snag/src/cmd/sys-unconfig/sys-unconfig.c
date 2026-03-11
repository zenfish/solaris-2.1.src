/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)sys-unconfig.c	1.7	92/06/10 SMI"

/*
 * sys-unconfig - utility to reverse the configuration process performed by 
 *	sysIDtool during boot time and shut the system down.
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/mnttab.h>
#include <errno.h>
#include <admin/adm_fw.h>
#include "cl_system_parms.h"

#define	MUST_BE_ROOT	"Only root is allowed to execute this program.\n"
#define	NOT_ON_DISKLESS	"This program may not be run on diskless or dataless clients.\n"
#define	NO_USR_ENTRY	"Unable to locate /usr entry in %s.\n"
#define	MTHD_ERROR	"The following error occurred in the method %s:\n%s\n"

#define	WARNING_MSG \
"\t\t\tWARNING\n\n\
This program will unconfigure your system.  It will cause the system\n\
to revert to a \"blank\" system - it will not have a name or know\n\
about other machines or networks.\n\n\
This program will also halt your system.\n\n\
Do you wish to continue (y/n) ? "

#define	HALT	"0"
#define	ROOT_UID	0

struct mnttab mpref = { NULL, "/usr", NULL, NULL };
main()
{
	Adm_data *in_handle_p, *out_handle_p;
	Adm_error *errbuf;
	Adm_arg *arg_p;
	char confirm[80];
	FILE *fp;
	struct mnttab mp;
	
	/*
	 * Make sure that only root executes this.
	 */
	if (geteuid() != ROOT_UID) {
		fprintf(stderr, MUST_BE_ROOT);
		exit(1);
	}

	/*
	 * Make sure that we're not on a diskless or dataless client.  While
	 * this program will work, the system won't be able to boot after this
	 * because it won't have the hosts entry for its /usr server.
	 */
	if ((fp = fopen(MNTTAB, "r")) == NULL) {
		perror("fopen");
		exit(1);
	}
	if (getmntany(fp, &mp, &mpref) != 0) {
		fprintf(stderr, NO_USR_ENTRY, MNTTAB);
		(void) fclose(fp);
		exit(1);
	}
	(void) fclose(fp);
	if (strcmp(mp.mnt_fstype, "ufs")) {
		fprintf(stderr, NOT_ON_DISKLESS);
		exit(1);
	}
	
	printf(WARNING_MSG);
	if ((gets(confirm) == NULL) ||
	    (strcmp(confirm, "y") && strcmp(confirm, "Y") &&
	    strcmp(confirm, "yes") && strcmp(confirm, "YES"))) {
		printf("Aborted\n");
		exit(0);
	}   
	
	in_handle_p=adm_args_newh();
        if (adm_perf_method(SYS_UNCONFIG_FILES_MTHD,
			    in_handle_p, &out_handle_p, &errbuf,
			    ADM_CLASS, SYS_CLASS, ADM_LOCAL_DISPATCH, B_TRUE,
			    ADM_ENDOPTS) != ADM_SUCCESS)
	{	
		fprintf(stderr, MTHD_ERROR, SYS_UNCONFIG_FILES_MTHD, 
		    errbuf->message);
		adm_args_freeh(out_handle_p);
		adm_err_freeh(errbuf);
		exit(1);
	}
	
	sync();	/* Ensure that the changes made above get written */

	adm_args_puta(in_handle_p, SYS_RUN_LEVEL_PAR, ADM_STRING,
		      strlen(HALT), HALT);
        if (adm_perf_method(SYS_SET_RUN_LEVEL_MTHD,
			    in_handle_p, &out_handle_p, &errbuf,
			    ADM_CLASS, SYS_CLASS, ADM_LOCAL_DISPATCH, B_TRUE,
			    ADM_ENDOPTS) != ADM_SUCCESS)
	{	
		fprintf(stderr, MTHD_ERROR, SYS_SET_RUN_LEVEL_MTHD, 
		    errbuf->message);
		adm_args_freeh(out_handle_p);
		adm_err_freeh(errbuf);
		exit(1);
	}
	
	adm_args_freeh(out_handle_p);
	adm_args_freeh(in_handle_p);

	pause();	/* We want to hang around until the system stops */
}


