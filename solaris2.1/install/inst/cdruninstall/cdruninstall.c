/*      Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
        Sun considers its source code as an unpublished, proprietary
        trade secret, and it is available only under strict license
        provisions.  This copyright notice is placed here only to protect
        Sun in the event the source is deemed a published work.  Dissassembly,
        decompilation, or other means of reducing the object code to human
        readable form is prohibited by the license agreement under which
        this code is provided to the user or company in possession of this
        copy.

        RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the 
        Government is subject to restrictions as set forth in subparagraph 
        (c)(1)(ii) of the Rights in Technical Data and Computer Software 
        clause at DFARS 52.227-7013 and in similar clauses in the FAR and 
        NASA FAR Supplement.
 */

#ifndef lint
#ident "@(#)cdruninstall.c 1.2 92/04/03"
#endif

#include <stdio.h>
#include <sys/param.h>
#include <signal.h>
#include "cdruninstall.h"
#include "cd_strings.h"

main(argc, argv)
int argc;
char *argv[];
{

	extern void quit_install();
	extern char *strrchr();
	char command[COMMANDLEN];
	char newpath[MAXPATHLEN];
	char newpath1[MAXPATHLEN];
	int i;
	char *ptr;

	signal(SIGINT, quit_install);
	signal(SIGQUIT, quit_install);
	strcpy(command, "");
	for (i = 1; i < argc; i++) {
		strcat(command, argv[i]);
		strcat(command, " ");
	}
#ifdef DEBUG
	printf("Command is %s\n", command);
#endif DEBUG
	if (argc < 2) {
		fprintf(stderr, CDRUNINSTALL_USAGE);
		exit(1);
	}
		
	strcpy(newpath, argv[1]);
	ptr = strrchr(newpath, '/');

	if (ptr == NULL) {
		fprintf(stderr, CDRUNINSTALL_USAGE);
		exit(1);
	}
	i = ptr - newpath;

	newpath[i] = NULL;
	if( strlen(newpath) != 0)
		chdir(newpath);
#ifdef DEBUG
	getwd(newpath1);
	printf("Working directory is %s\n", newpath1);
#endif
	
	fprintf(stdout, "%s\n", CDRUNINSTALLSTART);
	fflush(stdout);
	system(command);
	quit_install();
}
void quit_install()
{
	char command[COMMANDLEN];
	while (1) {

		fprintf(stdout, "\n%s", CDRUNINSTALLDONE);
		fflush(stdout);
		fgets(command, COMMANDLEN, stdin);
		/* For the sake of simplicity, only check the first character */
		if (command[0] == CD_y || command[0] == CD_Y)
			break;
	}
	exit(0);

}
