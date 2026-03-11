#ifndef lint
static  char sccsid[] = "@(#)main.c 1.3 91/07/25 Copyr 1991 Sun Micro";
#endif

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#include <stdio.h>
#include <sys/param.h>
#include "rel_common.h"

extern char* getenv();
extern int find_run_directory(char *, char *, char *, char **, char *);

main(argc, argv)
	int			argc;
	char			*argv[];
{

	int i;
	char current_work_directory[MAXPATHLEN] = ".";
	char run_directory[MAXPATHLEN] = "";
	
	if (argc != 2) {
		(void) fprintf(stderr,"Usage %s <filename>\n",argv[0]);
		return 1;
	}
	

	if (find_run_directory(argv[1], current_work_directory, run_directory,
				 (char **) 0, getenv("PATH")) != 0)
	{
		(void) fprintf(stderr,"Error in finding %s\n",argv[1]);
		return 1;
	}

	/* Remove the trailing /. returned by find_run_directory */
	i = strlen(run_directory);	

	if ( run_directory[i-2] == '/' && run_directory[i-1] == '.')
		run_directory[i-2] = '\0';
	(void) fprintf(stdout,"%s\n",run_directory);
	return 0;


}
