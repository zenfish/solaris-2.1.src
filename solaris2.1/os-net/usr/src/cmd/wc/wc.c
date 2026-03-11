/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)wc.c	1.10	92/09/15 SMI"	/* SVr4.0 1.5.1.3	*/
/*
**	wc -- word and line count
*/

#include	<stdio.h>
#include	<limits.h>
#include	<locale.h>
#include	<wctype.h>

#undef BUFSIZ
#define BUFSIZ	4096
unsigned char	b[BUFSIZ];

FILE *fptr = stdin;
long	wordct;
long	twordct;
long	linect;
long	tlinect;
long	charct;
long	tcharct;
long	real_charct;
long	real_tcharct;

eucwidth_t width;

main(argc,argv)
char **argv;
{
	register unsigned char *p1, *p2;
	register unsigned int c;
	int	i, token;
	int	status = 0;
	char	*wd;
	int     wid[4];
	int     size, wsize;
	wchar_t wc;
	unsigned char	mb[MB_LEN_MAX];
	unsigned char	*mbp;


	(void)setlocale(LC_ALL, "");
	getwidth(&width);

	wid[0] = 1;
	wid[1] = width._eucw1;
	wid[2] = width._eucw2 + 1;
	wid[3] = width._eucw3 + 1;

	wd = "lwc";
	if(argc > 1 && *argv[1] == '-') {
		wd = ++argv[1];
		argc--;
		argv++;
	}

	i = 1;
	do {
		if(argc>1 && (fptr=fopen(argv[i], "r")) == NULL) {
			fprintf(stderr, "wc: cannot open %s\n", argv[i]);
			status = 2;
			continue;
		}
		p1 = p2 = b;
		linect = 0;
		wordct = 0;
		charct = 0;
		real_charct = 0;
		token = 0;
		for(;;) {
			if(p1 >= p2) {
				p1 = b;
				c = fread(p1, 1, BUFSIZ, fptr);
				if(c <= 0)
					break;
				charct += c;
				p2 = p1+c;
			}
			c = *p1++;
			real_charct++;
			if ( ISASCII(c)) {
				if (' '<c&&c<0177) {
					if(!token) {
						wordct++;
						token++;
					}
					continue;
				}
				if(c=='\n') {
					linect++;
				}
				else if(c!=' '&&c!='\t')
					continue;
				token = 0;
				continue;
			} else {
				mbp = mb;
				*mbp++ = c;
				size = wsize = wid[csetno(c)];
				while ( --size ) {
					if(p1 >= p2) {
						p1 = b;
						c = fread(p1, 1, BUFSIZ, fptr);
						if(c <= 0)
							goto printwc;
						charct += c;
						p2 = p1+c;
					}
					*mbp++= *p1++;
				}
				if ((mbtowc(&wc, mb, wsize) > 0) && iswspace(wc)) {
					token = 0;
					continue;
				}
				if (!token ) {
					wordct++;
					token++;
				}
			}

		}
		/* print lines, words, chars */
printwc:
		wcp(wd, charct, wordct, linect, real_charct);
		if(argc>1) {
			printf(" %s\n", argv[i]);
		}
		else
			printf("\n");
		fclose(fptr);
		tlinect += linect;
		twordct += wordct;
		tcharct += charct;
		real_tcharct += real_charct;
	} while(++i<argc);
	if(argc > 2) {
		wcp(wd, tcharct, twordct, tlinect, real_tcharct);
		printf(" total\n");
	}
	exit(status);
}

wcp(wd, charct, wordct, linect, real_charct)
char *wd;
long charct; long wordct; long linect; long real_charct;
{
	register char *wdp=wd;

	while(*wdp) {
	switch(*wdp++) {
		case 'l':
			printf(" %7ld", linect);
			break;

		case 'w':
			printf(" %7ld", wordct);
			break;

		case 'c':
			printf(" %7ld", charct);
			break;

		case 'C':
			printf(" %7ld", real_charct);
			break;

		default:
			fprintf(stderr, "usage: wc [-cClw] [name ...]\n");
			exit(2);
		}
	}
}
