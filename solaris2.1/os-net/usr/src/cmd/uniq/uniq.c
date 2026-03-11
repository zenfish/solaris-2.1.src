/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)uniq.c	1.9	92/07/28 SMI"	/* SVr4.0 1.4	*/
/*
 * Deal with duplicated lines in a file
 */

#include <stdio.h>
#include <ctype.h> 
#include <locale.h>

#define SUPERSEDE 'c'
#define BLOCKSIZE 1000	/* How much line buffer to allocate at a time */

int	cflag = 0;
int	fields;
int	letters;
int	linec;
char	mode;
int	uniq;
char	*skip();
void	*malloc(), *realloc();

main(argc, argv)
int argc;
char *argv[];
{
	char	*b1 = NULL, *b2 = NULL;
	int	b1size = BLOCKSIZE, b2size = BLOCKSIZE;
	FILE *temp;
	(void) setlocale(LC_ALL,"");
#if !defined(TEXT_DOMAIN)
#define TEXT_DOMAIN "SYS_TEST"
#endif
	(void) textdomain(TEXT_DOMAIN);

	if ((b1 = malloc((unsigned) BLOCKSIZE)) == NULL || (b2 =
			malloc((unsigned) BLOCKSIZE)) == NULL)
		printe("out of memory");

	while(argc > 1) {
		if(*argv[1] == '-') {
			if (isdigit(argv[1][1]))
				fields = atoi(&argv[1][1]);
			else {
				mode = argv[1][1];
				if (mode == SUPERSEDE)
					cflag = 1;
			}
			argc--;
			argv++;
			continue;
		}
		if(*argv[1] == '+') {
			letters = atoi(&argv[1][1]);
			argc--;
			argv++;
			continue;
		}
		if ( (temp = fopen(argv[1], "r")) == NULL)
			printe("cannot open %s\n", argv[1]);
		else {  fclose(temp);
			freopen(argv[1], "r", stdin);
		     }
		break;
	}
	if(argc > 2 && freopen(argv[2], "w", stdout) == NULL)
		printe("cannot create %s\n", argv[2]);
	if (cflag)
		mode = SUPERSEDE;

	if(gline(&b1, &b1size))
		exit(0);
	for(;;) {
		linec++;
		if(gline(&b2, &b2size)) {
			pline(b1);
			exit(0);
		}
		if(!equal(b1, b2)) {
			pline(b1);
			linec = 0;
			do {
				linec++;
				if(gline(&b1, &b1size)) {
					pline(b2);
					exit(0);
				}
			} while(equal(b1, b2));
			pline(b2);
			linec = 0;
		}
	}
}

/*
 * Get an input line, dynamically growing the buffer as necessary.
 */
gline(buf, size)
char **buf;
int *size;
{
	register int	c, left = *size;
	register char	*input = *buf;

	while ((c = getchar()) != '\n')
	{
		if (c == EOF)
			return (1);

		*input++ = c;
		if (--left == 0)
		{
			*buf = realloc(*buf, *size + BLOCKSIZE);
			if (*buf == NULL)
				printe("out of memory");

			input = (*buf) + *size;
			left = BLOCKSIZE;
			*size += BLOCKSIZE;
		}
	} 

	*input = '\0';
	return (0);
}

pline(buf)
register char buf[];
{

	switch(mode) {

	case 'u':
		if(uniq) {
			uniq = 0;
			return;
		}
		break;

	case 'd':
		if(uniq) break;
		return;

	case 'c':
		printf("%4d ", linec);
	}
	uniq = 0;
	fputs(buf, stdout);
	putchar('\n');
}

equal(b1, b2)
register char b1[], b2[];
{
	register char c;

	b1 = skip(b1);
	b2 = skip(b2);
	while((c = *b1++) != 0)
		if(c != *b2++) return(0);
	if(*b2 != 0)
		return(0);
	uniq++;
	return(1);
}

char *
skip(s)
register char *s;
{
	register nf, nl;

	nf = nl = 0;
	while(nf++ < fields) {
		while(*s == ' ' || *s == '\t')
			s++;
		while( !(*s == ' ' || *s == '\t' || *s == 0) ) 
			s++;
	}
	while(nl++ < letters && *s != 0) 
			s++;
	return(s);
}

printe(p,s)
char *p,*s;
{
	fprintf(stderr, gettext(p), s);
	exit(1);
}
