/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/* 	Portions Copyright(c) 1988, Sun Microsystems Inc.	*/
/*	All Rights Reserved					*/

#ident	"@(#)od.c	1.9	92/07/14 SMI"	/* SVr4.0 1.11.1.4	*/
/*
 * od -- octal (also hex, decimal, and character) dump
 */

#include <euc.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <locale.h>
#include <stdlib.h>
#include <limits.h>
#include <getwidth.h>
#include <wctype.h>

#define BSIZE	512	/* standard buffer size */
#define YES	1
#define NO	0
#define DBUFSIZE 16

struct dfmt {
	char	df_option;	/* command line option */
	int	df_field;	/* # of chars in a field */
	int	df_size;	/* # of bytes displayed in a field */
	int	df_radix;	/* conversion radix */
} *conv_vec[32];

/* The names of the structures are chosen for the options action
 *	e.g. u_s_oct - unsigned octal
 *	     u_l_hex - unsigned long hex
*/

struct dfmt	u_s_oct	= {'o',  6, sizeof (short),	 8};
struct dfmt	u_s_dec	= {'d',  5, sizeof (short),	10};
struct dfmt	s_s_dec	= {'s',  6, sizeof (short),	10};
struct dfmt	u_s_hex	= {'x',  4, sizeof (short),	16};
struct dfmt	byte	= {'b',  3, sizeof (char),	 8};
struct dfmt	cchar	= {'c',  3, sizeof (char),	 8};
struct dfmt	eucchar	= {'C',  3, sizeof (char),	 8};
struct dfmt	u_l_oct	= {'O', 11, sizeof (long),	 8};
struct dfmt	u_l_dec	= {'D', 10, sizeof (long),	10};
struct dfmt	s_l_dec	= {'S', 11, sizeof (long),	10};
struct dfmt	u_l_hex	= {'X',  8, sizeof (long),	16};
struct dfmt	flt	= {'f', 14, sizeof (float),	10};
struct dfmt	dble	= {'F', 21, sizeof (double),	10};

char	usage[] = "usage: od [-bcCdDfFoOsSvxX] [file] [[+]offset[.][b]]";
char	word[DBUFSIZE];
char	lastword[DBUFSIZE];
char	nextword[DBUFSIZE];
int	n_n;
int	next_exist;
int	line_size;
int	curr_point;
int	base =	010;
int	max;
long	addr;
eucwidth_t	wp;

main(argc, argv)
int argc;
char **argv;
{
	register char *p;
	register n, f, same;
	struct dfmt *d;
	struct dfmt **cv = conv_vec;
	int showall = NO;

	(void)setlocale(LC_ALL, "");
#if !defined(TEXT_DOMAIN)	/* Should be defined by cc -D */
#define TEXT_DOMAIN "SYS_TEST"	/* Use this only if it weren't */
#endif
	(void) textdomain(TEXT_DOMAIN);
	getwidth(&wp);

#ifdef STANDALONE
	if (argv[0][0] == '\0')
		argc = getargv("od", &argv, 0);
#endif

	argv++;
	f = 0;
	if(argc > 1) {
		p = *argv;
		if(*p == '-') {
			while(*++p != '\0') {
				switch(*p) {
				case 'o':
					d = &u_s_oct;
					break;
				case 'd':
					d = &u_s_dec;
					break;
				case 's':

					d = &s_s_dec;
					break;
				case 'x':
				case 'h':
					d = &u_s_hex;
					break;
				case 'c':
					d = &cchar;
					break;
				case 'C':
					d = &eucchar;
					break;
				case 'b':
					d = &byte;
					break;
				case 'D':
					d = &u_l_dec;
					break;
				case 'f':
					d = &flt;
					break;
				case 'F':
					d = &dble;
					break;
				case 'O':
					d = &u_l_oct;
					break;
				case 'S':
					d = &s_l_dec;
					break;
				case 'X':
					d = &u_l_hex;
					break;
				case 'v':
					showall = YES;
					continue;
				default :
					printf(gettext(
					 "od: bad flag -%c\n"), *p);
					puts(gettext(usage));
					exit (1);
				}
				*(cv++) = d;
			}
			argc--;
			argv++;
		}
	}
	if (cv == conv_vec) {
		*(cv++) = &u_s_oct;
	}

	*cv = (struct dfmt *)0; 

	/* Calucate max number chars in line */
	max = 0;
	for (cv = conv_vec; d = *cv; cv++) {
		f = (d->df_field +1) * (DBUFSIZE / d->df_size);
		if (f > max)
			max = f;
	}

	if(argc > 1)
	if(**argv != '+') {
		if (freopen(*argv, "r", stdin) == NULL) {
			fprintf(stderr, 
				gettext("od: cannot open %s\n"), *argv);
			exit(2);
		}
		argv++;
		argc--;
	}
	if(argc > 1)
		offset(*argv);

	same = -1;
	for ( ; ; addr += n) {
		if (next_exist == 1) {
			next_exist = 0;
			for (f=0; f<DBUFSIZE; f++)
				word[f] = nextword[f];
			for (f=0; f<DBUFSIZE; f++)
				nextword[f] = 0;
			n = n_n;
		} else if (next_exist == 0)
			n = fread(word, 1, sizeof(word), stdin);
		else
			n = 0;
		if (n <= 0)
			break;
		if (same>=0 && !showall) {
			for (f=0; f<DBUFSIZE; f++)
				if (lastword[f] != word[f])
					goto notsame;
			if (same==0) {
				printf("*\n");
				same = 1;
			}
			continue;
		}
	notsame:
		line(addr, word, (n+sizeof(word[0])-1)/sizeof(word[0]));
		same = 0;
		for (f=0; f<DBUFSIZE; f++)
			lastword[f] = word[f];
		for (f=0; f<DBUFSIZE; f++)
			word[f] = 0;
	}
	putn(addr, base, 7);
	putchar('\n');
	exit(0);
}

line(a, w, n)
long a;
char w[];
int n;
{
	register i, f;
	register struct dfmt *c;
	register struct dfmt **cv = conv_vec;

	line_size = n;
	curr_point = 0;
	f = 1;
	while (c = *cv++) {
		if(f) {
			putn(a, base, 7);
			f = 0;
		} else
			putchar('\t');

		i = 0;
		while (i<n) {
			i += putx(w+i, c);
			curr_point = i;
		}
		putchar('\n');
	}
}

putx(n, c)
char n[];
struct dfmt *c;
{
	register ret = 0;
	
	switch(c->df_option) {
	case 'o':
	case 'd':
	case 'x':
		{
			unsigned short *sn = (unsigned short *)n;
			pre(c->df_field, c->df_size);
			putn((long)*sn, c->df_radix, c->df_field);
			ret = c->df_size;
			break;
		}
	case 's':
		{
			unsigned short *sn = (unsigned short *)n;
			putchar(' ');
			if(*sn > 32767){pre(c->df_field, c->df_size);
				putchar('-'); *sn = (~(*sn) + 1) & 0177777;}
			else pre(c->df_field-1, c->df_size);
			putn((long)*sn, c->df_radix, c->df_field-1);
			ret = c->df_size;
			break;
		}
	case 'c':
		pre(c->df_field, c->df_size);
		cput(*n);
		ret = c->df_size;
		break;
	case 'C':
		pre(c->df_field, c->df_size);
		Cput(n);
		ret = c->df_size;
		break;
	case '*':
		pre(c->df_field, c->df_size);
		aster();
		ret = c->df_size;
		break;
	case 'b':
		pre(c->df_field, c->df_size);
		putn((long)(*n)&0377, c->df_radix, c->df_field);
		ret = c->df_size;
		break;
	case 'D':
	case 'O':
	case 'X':
		pre(c->df_field, c->df_size);
		{
			unsigned long *ln = (unsigned long *)n;
			putn((long)*ln, c->df_radix, c->df_field);
			ret = c->df_size;
			break;
		}
	case 'f':
		pre(c->df_field, c->df_size);
		{
			float *fn = (float *)n;
			printf("%14.7e",*fn);
			ret = c->df_size;
			break;
		}
	case 'F':
		pre(c->df_field, c->df_size);
		{
			double *dn = (double *)n;
			printf("%21.14e",*dn);
			ret = c->df_size;
			break;
		}
	case 'S':
		{
			unsigned long *ln = (unsigned long *)n;
			if(*ln > 2147483647){pre(c->df_field, c->df_size);
				putchar('-'); *ln = (~(*ln)+1) & 037777777777;}
			else pre(c->df_field-1, c->df_size);
			putn((long)*ln, c->df_radix, c->df_field-1);
			ret = c->df_size;
			break;
		}
	}
	return(ret);
}

cput(c)
int c;
{
	c &= 0377;
	if(c >= 0200 && MB_CUR_MAX > 1)
		putn((long)c,8,3); /* Multi Envir. with Multi byte char */	
	else{
		if(isprint(c)) {
			printf("  ");
			putchar(c);
			return;
			}
		switch(c) {
		case '\0':
			printf(" \\0");
			break;
		case '\b':
			printf(" \\b");
			break;
		case '\f':
			printf(" \\f");
			break;
		case '\n':
			printf(" \\n");
			break;
		case '\r':
			printf(" \\r");
			break;
		case '\t':
			printf(" \\t");
			break;
		default:
			putn((long)c, 8, 3);
		}
	}
}

static int	reset_byte = 0;

Cput(cc)
char	*cc;
{
	static char	euc[MB_LEN_MAX];
	static wchar_t	pcode;
	register char	*s;
	register int	n;
	register int	c = *cc & 0377;
	char	*c_p = cc;
	int	other = 0;
	int	scr_size;	/* screen size */
	int	size;		/* memory size */

/* ASCII */
	if (ISASCII(c)) {
		cput(c);
		return;
/* 8bit data but not character */
	} else if (!isvalid(c, 0)) {
		cput(c);
		return;
/* 8bit data, seems to be 1st byte of a character */
	} else {
		euc[0] = c, c_p++, s = euc;
		size = ISSET2(c)? wp._eucw2+1: ISSET3(c)? wp._eucw3+1: wp._eucw1;
		scr_size = ISSET2(c)? wp._scrw2: ISSET3(c)? wp._scrw3: wp._scrw1;
	}
	for (n = 1; n < size; n++) {
		if ((curr_point + n) == line_size)
			if ((n_n = fread(nextword, 1, sizeof(nextword), stdin)) > 0) {
				next_exist = 1;
				c_p = nextword;
			} else {
				next_exist = -1;
				other++;
				break;
			}
		euc[n] = *(c_p++) & 0377;
		if (!isvalid(euc[n], n)) {
			other++;
			break;
		}
	}
	euc[size] = '\0';	
	if (!other) {
		n = mbtowc(&pcode, euc, sizeof(euc));
		if (n <=0 || !iswprint(pcode))
			other++;
	}
	if (other) {
		cput(c);
		return;
	}
	for (n = 3  - scr_size; n > 0; n--)
		putchar(' ');
	printf("%s", s);
	if (--size > 0) {
		reset_byte = size;
		eucchar.df_option = '*';
	}
}

#define MEUCPAD	"**"

aster()
{
	register int     n;

	for (n = 3 - (sizeof(MEUCPAD)-1); n > 0; n--)
		putchar(' ');
	printf("%s", MEUCPAD);
	reset_byte--;
	if (!reset_byte)
		eucchar.df_option = 'C';
} 

isvalid(c,f)
int	c;
int	f;
{
 
/* f=0 ... 1st byte, f=1 ... nth byte */
/* returns 1 for valid data, 0 for invalid data */
 
	if (ISASCII(c))
		return(0);
	else if (ISSET2(c))
		if ((!f) && wp._eucw2)
			return(1);
		else
			return(0);
	else if (ISSET3(c))
		if ((!f) && wp._eucw3)
			return(1);
		else
			return(0);
	else if ((c >= 0200 && c <= 0237) || (c==0240) || (c==0377))
		return(0);
	else
		return(1);
}

putn(n, b, c)
unsigned long n;
int b, c;
{
	register d;

	if(!c)
		return;
	putn(n/b, b, c-1);
	d = n%b;
	if (d > 9)
		putchar(d-10+'a');
	else
		putchar(d+'0');
}

pre(f,n)
int f, n;
{
	int i,m;

	m = (max/(DBUFSIZE/n)) - f;
	for(i=0; i<m; i++)
		putchar(' ');
}

offset(s)
register char *s;
{
	register char *p;
	long a;
	register int d;

	if (*s=='+')
		s++;
	if (*s=='x') {
		s++;
		base = 16;
	} else if (*s=='0' && s[1]=='x') {
		s += 2;
		base = 16;
	} else if (*s == '0')
		base = 8;
	p = s;
	while(*p) {
		if (*p++=='.')
			base = 10;
	}
	for (a=0; *s; s++) {
		d = *s;
		if(d>='0' && d<='9')
			a = a*base + d - '0';
		else if (d>='a' && d<='f' && base==16)
			a = a*base + d + 10 - 'a';
		else
			break;
	}
	if (*s == '.')
		s++;
	if(*s=='b' || *s=='B')
		a *= BSIZE;
	fseek(stdin, a, 0);
	addr = a;
}
