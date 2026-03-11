/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)paste.c	1.11	92/07/14 SMI"	/* SVr4.0 1.4	*/
#
/*	(-s option: serial concatenation like old (127's) paste command */
# include <stdio.h>	/* make :  cc paste.c  */
# include <locale.h>
# include <widec.h>
# include <stdlib.h>
# define MAXOPNF 12  	/* maximal no. of open files (not with -s option) */
# define MAXLINE 512  	/* maximal line length */
#define	RUB  '\177'

main(argc, argv)
int argc;
char ** argv;
{
	int i, j, k, eofcount, nfiles, maxline, glue;
	int delcount = 1;
	int onefile  = 0;
	register int c;
	wchar_t del[MAXLINE];
	wchar_t outbuf[MAXLINE], l, t;
	register wchar_t *p;
	FILE *inptr[MAXOPNF];


	(void) setlocale(LC_ALL, "");

#if !defined(TEXT_DOMAIN)	/* Should be defined by cc -D */
#define	TEXT_DOMAIN "SYS_TEST"	/* Use this only if it weren't */
#endif
	(void) textdomain(TEXT_DOMAIN);
	del[0] = '\t';
	maxline = MAXLINE -2;
	while (argc > 1 && argv[1][0] == '-' && (c = argv[1][1]) != '\0'){
		switch (c) {
			case 's' :  onefile++;
				c = argv[1][2];
				argv[1]++;
				break;
			case 'd' :
				if (argv[1][2]) {
					delcount = move(argv[1]+2, del);
				} else if (argc > 2) {
					argc--;
					argv++;
					delcount = move(argv[1], del);
				} else {
					delcount = 0;
				}
				if (delcount < 1) {
					diag("paste: no delimiters\n", NULL);
				}
				break;
			default :
				diag(
	"Usage: paste [-s] [-d<delimiterstring>] file1 file2 ...\n", NULL);
				break;
		}
		--argc;
		++argv;
	} /* end options */
	--argc;

	if (! onefile) {	/* not -s option: parallel line merging */
		for (i = 0; argc >0 && i < MAXOPNF; i++) {
			if (argv[i + 1][0] == '-') {
				inptr[i] = stdin;
			} else inptr[i] = fopen(argv[i + 1], "r");
			if (inptr[i] == NULL) {
				diag("paste: cannot open %s\n", argv[i + 1]);
			}
		argc--;
		}
		if (argc > 0)
			diag("paste: too many files- limit %d\n", MAXOPNF);
		nfiles = i;

		do {
			p = &outbuf[0];
			eofcount = 0;
			j = k = 0;
			for (i = 0; i < nfiles; i++) {
				while ((c = fgetwc(inptr[i])) != '\n' &&
					c != EOF)
					{
					if (++j <= maxline) *p++ = c;
					else {
					diag("paste: line too long\n", NULL);
					}
				}
				if ((l = del[k]) != RUB) *p++ = l;
				k = (k + 1) % delcount;
				if (c == EOF) eofcount++;
			}
			if (l != RUB) *--p = '\n'; else  *p = '\n';
			*++p = 0;
			if (eofcount < nfiles)
				printf("%ws", outbuf);
		}while (eofcount < nfiles);

	} else { /* -s option: serial file pasting (old 127 paste command) */
		for (i = 1; i <= argc; i++) {
			p = &outbuf[0];
			glue = 0;
			j = 0;
			k = 0;
			t = 0;
			if (argv[i][0] == '-') {
				inptr[0] = stdin;
			} else inptr[0] = fopen(argv[i], "r");
			if (inptr[0] == NULL) {
				diag("paste: cannot open %s\n", argv[i]);
			}

			while ((c = fgetwc(inptr[0])) != EOF)   {
				if (j >= maxline) {
					t = *--p;
					*++p = 0;
					printf("%ws", outbuf);
					p = &outbuf[0];
					j = 0;
				}
				if (glue) {
					glue = 0;
					l = del[k];
					if (l != RUB) {
						*p++ = l;
						t = l;
						j++;
					}
					k = (k + 1) % delcount;
				}
				if (c != '\n') {
					*p++ = c;
					t = c;
					j++;
				} else glue++;
			}
			if (t != '\n') {
				*p++ = '\n';
				j++;
			}
			if (j > 0) {
				*p = 0;
				printf("%ws", outbuf);
			}
		}
	}
	exit(0);
	/* NOTREACHED */
}

diag(s, arg)
char *s, *arg;
{
	fprintf(stderr, gettext(s), arg);
	exit(1);
}

move(from, to)
char *from;
wchar_t	*to;
{
	int i, n;
	wchar_t wc;

	i = 0;
	while (*from) {
		n = mbtowc(&wc, from, MB_CUR_MAX);
		if (n <= 0)
			return (0); /* invalid character as a delimiter */
		from += n;
		if (wc != L'\\') *to++ = wc;
		else {
			n = mbtowc(&wc, from, MB_CUR_MAX);
			if (n <= 0)
				return (0);
			from += n;
			switch (wc) {
				case L'0' : *to++ = RUB;
						break;
				case L't' : *to++ = L'\t';
						break;
				case L'n' : *to++ = L'\n';
						break;
				default  : *to++ = wc;
						break;
			}
		}
		i++;
	}
	return (i);
}
