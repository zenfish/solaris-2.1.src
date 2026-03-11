/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)tee.c	1.10	92/07/14 SMI"	/* SVr4.0 1.6	*/

/*
 * tee - pipe fitting
 */

#include <stdlib.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <locale.h>

#define	min(a, b)	((a)>(b) ? (b) : (a))

void stash(int);

char in[PIPE_BUF];
int ofiles = 0;
int ispipe = 0;		/* output goes to pipe or special file */
int openf[20] = { 1 };
const char *usage = "usage: tee [ -i ] [ -a ] [file ] ...\n";

main(int argc, char **argv)
{
	register int w, c;
	int aflag = 0;
	struct stat buf;
	extern int optind;


	(void) setlocale(LC_ALL, "");
	(void) textdomain("SYS_TEST");

	while ((c = getopt(argc, argv, "ai")) != EOF) {
		switch (c) {
			case 'a':
				aflag++;
				break;
			case 'i':
				signal(SIGINT, SIG_IGN);
				break;
			case '?':
				fprintf(stderr, gettext(usage));
				exit(1);
		}
	}
	argc -= optind;
	argv = &argv[optind];

	fstat(1, &buf);
	if (S_ISFIFO(buf.st_mode) || S_ISCHR(buf.st_mode))
		ispipe++;

	openf[ofiles++] = 1;
	while (argc-- > 0) {
		openf[ofiles] = open(argv[0],
		    O_WRONLY|O_CREAT|(aflag ? O_APPEND:O_TRUNC), 0666);
		if (openf[ofiles] < 0) {
			fprintf(stderr,
			    gettext("tee: cannot open %s\n"), argv[0]);
		} else {
			if (fstat(openf[ofiles], &buf) >= 0) {
				if (S_ISCHR(buf.st_mode))
					ispipe++;
				ofiles++;
			} else {
				fprintf(stderr,
				    gettext("tee: cannot stat %s\n"),
				    argv[0]);
			}
		}
		argv++;
	}

	while ((w = read(0, in, PIPE_BUF)) > 0)
		stash(w);
	if (w < 0) {
		fprintf(stderr, gettext("tee: read error on input\n"));
		exit(1);
	}
	return (0);
}

void
stash(int nbytes)
{
	register int k, i, chunk, nb;

	chunk = ispipe ? PIPE_BUF : nbytes;
	for (i = 0; i < nbytes; i += chunk) {
		nb = min(chunk, nbytes - i);
		for (k = 0; k < ofiles; k++)
			write(openf[k], in+i, nb);
	}
}
