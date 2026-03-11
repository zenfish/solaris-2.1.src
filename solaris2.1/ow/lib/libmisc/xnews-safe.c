/* @(#)xnews-safe.c 1.1 91/04/11 */

#include <stdio.h>
#include <pwd.h>

main(argc, argv)
int argc;
char *argv[];
{
	char **argvec;
	int i,j;
	char server[80];
	char owner[40];
	char *openwinhome;
	int  skip=0;
	struct passwd *pwent;
	extern struct passwd *getpwnam();
	extern uid_t getuid();
	extern char *calloc(), *malloc(), *getenv();

	argvec = calloc(argc, sizeof(char *));

	openwinhome = getenv("OPENWINHOME");
	if (!openwinhome) {
		printf("Cannot find server\n");
		exit(1);
	}
	sprintf(server,"%s/bin/xnews",openwinhome);
	argvec[0] = malloc(strlen(server));
	strcpy(argvec[0], server);
	j = 1;
	for (i=1; i<argc; i++) {
		if (strcmp(argv[i], "-owner") == 0) {
			strcpy(owner,argv[i+1]);
			skip=1;
		} 
		else if (!skip) {
				argvec[j] = malloc(strlen(argv[i]));
				strcpy(argvec[j], argv[i]);
				j++;
			}
		else
			skip = 0;
	}
	
/*
	for(i=0;i<j;i++)
		printf("%s ",argvec[i]);
	printf("\n");
*/
	execv(argvec[0], argvec); 
}
