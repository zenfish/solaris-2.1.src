/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)sleep.c	1.8	92/07/14 SMI"	/* SVr4.0 1.3	*/
/*
**	sleep -- suspend execution for an interval
**
**		sleep time
*/

#include	<stdio.h>
#include	<locale.h>

main(argc, argv)
char **argv;
{
	int	c, n;
	char	*s;

	n = 0;
	(void) setlocale(LC_ALL,"");
#if !defined(TEXT_DOMAIN)	/* Should be defined by cc -D */
#define TEXT_DOMAIN "SYS_TEST"	/* Use this only if it weren't */
#endif
	(void) textdomain(TEXT_DOMAIN);
	if(argc < 2) {
		fprintf(stderr, gettext("usage: sleep time\n"));
		exit(2);
	}
	s = argv[1];
	while(c = *s++) {
		if(c<'0' || c>'9') {
			fprintf(stderr, 
				gettext("sleep: bad character in argument\n"));
			exit(2);
		}
		n = n*10 + c - '0';
	}
	sleep(n);
	exit(0);
}
