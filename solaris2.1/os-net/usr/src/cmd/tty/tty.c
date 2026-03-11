/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)tty.c	1.7	92/07/14 SMI"	/* SVr4.0 1.3	*/

/*
** Type tty name
*/

#include	<stdio.h>
#include	<locale.h>
#include	<sys/stermio.h>

char	*ttyname();

extern int	optind;
int		lflg;
int		sflg;

main(argc, argv)
char **argv;
{
	register char *p;
	register int	i;

	(void) setlocale(LC_ALL,"");
#if !defined(TEXT_DOMAIN)
#define TEXT_DOMAIN "SYS_TEST"
#endif
	(void) textdomain(TEXT_DOMAIN);
	while((i = getopt(argc, argv, "ls")) != EOF)
		switch(i) {
		case 'l':
			lflg = 1;
			break;
		case 's':
			sflg = 1;
			break;
		case '?':
			printf(gettext("Usage: tty [-l] [-s]\n"));
			exit(2);
		}
	p = ttyname(0);
	if(!sflg)
		printf("%s\n", (p? p: gettext("not a tty")));
	if(lflg) {
		if((i = ioctl(0, STWLINE, 0)) == -1)
			printf(gettext("not on an active synchronous line\n"));
		else
			printf(gettext("synchronous line %d\n"), i);
	}
	exit(p? 0: 1);
}
