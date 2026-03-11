#ident "@(#)pwdcmd.c	1.5 92/02/02 SunSoft"

/*
 * Print out a time/date/location stamp for Make logging
 */

/*
 *	Copyright 1992 Sun Microsystems
 */


#include <stdio.h>

#include <sys/param.h>

#include <sys/types.h>
#include <sys/time.h>
#include <unistd.h>
#include <string.h>

#define TIMESIZE 80

int
main(argc, argv)
int argc;
char **argv;
{
	char       pwd[MAXPATHLEN];
	char 	  *pwdp;
	char       relpath[MAXPATHLEN];
	int	   dirs = 0;
	char	   timestamp[TIMESIZE];
	time_t	   T;
	struct tm *TM;

        if (getcwd(pwd, MAXPATHLEN-1) == NULL) {
		perror("getcwd():");
		exit(2);
	}
	pwdp = pwd;

	if (argc > 1) {	/* need to append a subdir */
		*relpath = '\0';
		if (argv[1] && *argv[1]) {
			if (argv[1][0] != '/') {
				strcat(relpath, "/");
			}
			strcat(relpath, argv[1]);

			for(pwdp = relpath; *pwdp; pwdp++) {
				if (*pwdp == '/') {
					dirs++;
				}
			}
			strcat(pwd, relpath);
		}
	}
	pwdp = pwd;
	if (argc > 2) {	/* need to prune the pathname */
		*relpath = '\0';
		if (strcmp(argv[2], ".") == 0) {
			dirs++;
		} else {
			if ((argv[2][0]) != '/') {
				strcat(relpath, "/");
			}
			strcat(relpath, argv[2]);
			if ((argv[2][strlen(argv[2])-1]) != '/') {
				strcat(relpath, "/");
			}
			for (pwdp = relpath; *pwdp; pwdp++) {
				if (*pwdp == '/') {
					dirs++;
				}
			}
		}
		for (pwdp = &pwd[strlen(pwd) - 1]; (pwdp != pwd) && dirs; pwdp--) {
			if (*pwdp == '/') {
				dirs--;
			}
		}
		pwdp += 2;
	}

	(void)time(&T);
	TM  = localtime(&T);
	(void)strftime(timestamp, TIMESIZE, "%T %D", TM);

	(void)printf("====[ %-48s %s ]====\n", pwdp, timestamp);

	return 0;
}

