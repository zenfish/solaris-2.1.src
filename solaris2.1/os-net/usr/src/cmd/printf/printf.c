/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)printf.c	1.7	92/07/14 SMI"	/* SVr4.0 1.2	*/

#include <stdio.h>
#include <locale.h>

extern	char *strccpy();
extern  char *malloc();

main(argc, argv)
int	argc;
char	**argv;
{
	char	*fmt;

	(void) setlocale(LC_ALL, "");

#if !defined(TEXT_DOMAIN)
#define TEXT_DOMAIN "SYS_TEST"
#endif
	(void) textdomain(TEXT_DOMAIN);

	if (argc == 1) {
		fprintf(stderr, gettext("Usage: printf format [[[arg1] arg2] ... argn]\n"));
		exit(1);
	}

	if ((fmt = malloc(strlen(argv[1] + 1))) == (char *)NULL) {
		fprintf(stderr, gettext("malloc failed\n"));
		exit(1);
	}

	strccpy(fmt, argv[1]);

	printf(fmt, argv[2], argv[3], argv[4],  argv[5],
			argv[6], argv[7], argv[8], argv[9],
			argv[10], argv[11], argv[12], argv[13],
			argv[14], argv[15], argv[16], argv[17],
			argv[18], argv[19], argv[20]);
	
	exit(0);
}
