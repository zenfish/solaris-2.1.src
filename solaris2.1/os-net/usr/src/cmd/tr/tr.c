/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)tr.c	1.8	92/07/14 SMI"	/* SVr4.0 1.4	*/
#include <stdio.h>
#include <locale.h>

/* tr - transliterate data stream */

#include <euc.h>
#include <getwidth.h>
#include <locale.h>
eucwidth_t	WW;

int dflag = 0;
int sflag = 0;
int cflag = 0;
int save = 0;
char code[256];
char squeez[256];
char vect[256];
struct string { int last, max, rep; char *p; } string1, string2;
FILE *input;

main(argc, argv)
char **argv;
{
	register i;
	int j;
	register c, d;
	char *compl;

	string1.last = string2.last = 0;
	string1.max = string2.max = 0;
	string1.rep = string2.rep = 0;
	string1.p = string2.p = "";

	if (--argc>0) {
		argv++;
		if (*argv[0]=='-'&&argv[0][1]!=0) {
			while (*++argv[0])
				switch (*argv[0]) {
				case 'c':
					cflag++;
					continue;
				case 'd':
					dflag++;
					continue;
				case 's':
					sflag++;
					continue;
				}
			argc--;
			argv++;
		}
	}

	setlocale (LC_ALL, "");
#if !defined(TEXT_DOMAIN)
#define	TEXT_DOMAIN "SYS_TEST"
#endif
	(void) textdomain(TEXT_DOMAIN);

	if (argc>0) string1.p = argv[0];
	if (argc>1) string2.p = argv[1];

	getwidth(&WW);
	if (WW._multibyte) {
		mtr(string1.p, string2.p);
		exit(0);
	}

	for (i=0; i<256; i++)
		code[i] = vect[i] = 0;
	if (cflag) {
		while (c = next(&string1))
			vect[c&0377] = 1;
		j = 0;
		for (i=1; i<256; i++)
			if (vect[i]==0) vect[j++] = i;
		vect[j] = 0;
		compl = vect;
	}
	for (i=0; i<256; i++)
		squeez[i] = 0;
	for (;;){
		if (cflag) c = *compl++;
		else c = next(&string1);
		if (c==0) break;
		d = next(&string2);
		if (d==0) d = c;
		code[c&0377] = d;
		squeez[d&0377] = 1;
	}
	while (d = next(&string2))
		squeez[d&0377] = 1;
	squeez[0] = 1;
	for (i=0; i<256; i++) {
		if (code[i]==0) code[i] = i;
		else if (dflag) code[i] = 0;
	}

	input = stdin;
	while ((c=getc(input)) != EOF) {
		if (c == 0) continue;
		if (c = code[c&0377]&0377)
			if (!sflag || c!=save || !squeez[c&0377])
				putchar(save = c);
	}
	exit(0);
}

next(s)
struct string *s;
{
	int a, b, c, n;
	int base;

	if (--s->rep > 0) return (s->last);
	if (s->last < s->max) return (++s->last);
	if (*s->p=='[') {
		nextc(s);
		s->last = a = nextc(s);
		s->max = 0;
		switch (nextc(s)) {
		case '-':
			b = nextc(s);
			if (b<a || *s->p++!=']')
				goto error;
			s->max = b;
			return (a);
		case '*':
			base = (*s->p=='0')?8:10;
			n = 0;
			while ((c = *s->p)>='0' && c<'0'+base) {
				n = base*n + c - '0';
				s->p++;
			}
			if (*s->p++!=']') goto error;
			if (n==0) n = 1000;
			s->rep = n;
			return (a);
		default:
		error:
			fprintf(stderr, "%s\n",
				gettext("Bad string"));
			exit(1);
		}
	}
	return (nextc(s));
}

nextc(s)
struct string *s;
{
	register c, i, n;

	c = *s->p++;
	if (c=='\\') {
		i = n = 0;
		while (i<3 && (c = *s->p)>='0' && c<='7') {
			n = n*8 + c - '0';
			i++;
			s->p++;
		}
		if (i>0) c = n;
		else c = *s->p++;
	}
	if (c==0) *--s->p = 0;
	return (c&0377);
}


#define	MAXC	256

struct mstring {
	long int ch[MAXC], rng[MAXC];
	int rep[MAXC], nch;
	} s1, s2;

char width[4], cset;

#define	CH(ss, i)	ss->ch[i]
#define	RNG(ss, i)	ss->rng[i]
#define	REP(ss, i)	ss->rep[i]
#define	NCH(ss)		ss->nch
#define	CODESET(c)	(ISASCII(c) ? 0 : (ISSET2(c) ? 2 : (ISSET3(c) ? 3 : 1)))

mtr(mstring1, mstring2)
char *mstring1, *mstring2;
{
	register long int c, j, k;
	register int i;
	long int save=0;

	width[0] = 1;
	width[1] = WW._eucw1;
	width[2] = WW._eucw2;
	width[3] = WW._eucw3;
	if (cflag) {
		sbuild(&s2, mstring1);
		csbuild(&s1, &s2);
	} else
		sbuild(&s1, mstring1);
	sbuild(&s2, mstring2);
	input = stdin;
	while ((c=getc(input)) != EOF) {
		if (c == 0) continue;
		switch (cset = CODESET(c)) {
		case 2:
		case 3:	c = width[cset] ? getc(input) : 0;
		case 1: c &= 0177;
			for (i=width[cset]; i-->1; )
				c = (c<<7)+(getc(input)&0177);
			c |= cset<<28;
		default:
			;
		}
		for (i=s1.nch; i-->0 && (c<s1.ch[i] || s1.ch[i]+s1.rng[i]<c); );
		if (i>=0) { /* c is specified in mstring1 */
			if (dflag) continue;
			j = c-s1.ch[i]+s1.rep[i];
			while (i-->0) j += s1.rep[i]+s1.rng[i];
			/* j is the character position of c in mstring1 */
			for (i=k=0; i<s2.nch; i++) {
				if ((k += s2.rep[i]+s2.rng[i]) >= j) {
					c = s2.ch[i]+s2.rng[i];
					if (s2.rng[i]) c -= k-j;
					if (!sflag || c!=save) goto put;
					else	goto next;
				}
			}
		}
		for (i=s2.nch; i-->0 && (c<s2.ch[i] || s2.ch[i]+s2.rng[i]<c); );
		if (i<0 || !sflag || c!=save) {
		put:
			save = c;
			switch (cset = c>>28) {
			case 0:	putchar(c);
				break;
			case 2:	putchar(SS2);
				goto multi_put;
			case 3: putchar(SS3);
			default:
			multi_put:
				for (i=width[cset]; i-->0; )
					putchar(c>>7*i&0177|0200);
			}
		}
	next:
		;
	}
}

sbuild(s, t)
struct mstring *s;
char *t;
{

	register int i;
	long int c;
	int base, n;
#define	PLACE(i, c) { CH(s, i)=getlc(c, &t); REP(s, i)=1; RNG(s, i)=0; }
	for (i=0; *t; i++) {
		if (i>MAXC) goto error;
		if (*t == '[') {
			*t++;
			c = nextbyte(&t);
			cset = CODESET(c);
			PLACE(i, c)
			switch (*t++) {
			case '-':
				c = nextbyte(&t);
				if (cset == CODESET(c)) {
					if ((RNG(s, i) =
						getlc(c, &t)-CH(s, i)) < 0)
						goto error;
				} else {
					cset = CODESET(c);
					i++;
					PLACE(i, c)
				}
				if (*t++!=']') goto error;
				break;
			case '*':
				base = (*t=='0')?8:10;
				n = 0;
				while ((c = *t)>='0' && c<'0'+base) {
					n = base*n + c - '0';
					t++;
				}
				if (*t++!=']') goto error;
				if (n==0) n = 300000000;
				REP(s, i) = n;
				break;
			default:
			error:
				write(2, gettext("Bad string\n"), 11);
				exit(1);
			}
		} else {
			c = nextbyte(&t);
			cset = CODESET(c);
			PLACE(i, c)
		}
	}
	NCH(s) = i;
}

csbuild(s, t)
struct mstring *s, *t;
{
	register int i, j;
	int k, nj;
	char link[MAXC], set[4];
	long int i_y, j_y, st;
#define	J	link[j]
	set[0] = 0; set[1] = 2; set[2] = 3; set[3] = 1;
	width[2]++;
	width[3]++;
	if (width[set[1]] > width[set[2]])
		{ i = set[1]; set[1] = set[2]; set[2] = i; }
	if (width[set[2]] > width[set[3]])
		{ i = set[2]; set[2] = set[3]; set[3] = i; }
	if (width[set[1]] > width[set[2]])
		{ i = set[1]; set[1] = set[2]; set[2] = i; }
	width[2]--;
	width[3]--;
	NCH(s) = 0;
	for (cset=0; cset<4; cset++) {
		for (nj=0, i=NCH(t); i-->0; ) {
			if (CH(t, i)>>28 != set[cset]) continue;
			for (j=0; j<nj && (j_y = CH(t, J)+RNG(t, J)) < CH(t, i);
								j++);
			if (j>=nj)
				link[nj++] = i;
			else if ((i_y = CH(t, i)+RNG(t, i)) < j_y) {
				if (CH(t, i) < CH(t, J)) {
					if (i_y < CH(t, J)-1) {
						for (k=nj++; k>j; k--)
							link[k] = link[k-1];
						link[j] = i;
					} else {
						RNG(t, J) = j_y-(CH(t, J)
							= CH(t, i));
					}
				}
			} else if (CH(t, i) <= CH(t, J))
				link[j] = i;
			else if (i_y > j_y)
				RNG(t, J) = i_y-CH(t, J);
		}
		/* "link" has the sorted order of CH for current code set. */
		for (st=(set[cset]<<28)+1, i=NCH(s), j=0; j<nj; j++) {
			if (st<CH(t, J)) {
				RNG(s, i) = CH(t, J)-1-(CH(s, i) = st);
				REP(s, i++) = 1;
			}
			st = CH(t, J)+RNG(t, J)+1;
		}
		for (k=width[set[cset]], j_y=0; k>0; k--)
			j_y = (j_y<<7)+0177;
		if ((j_y |= set[cset]<<28) >st) {
			RNG(s, i) = j_y-(CH(s, i) = st);
			REP(s, i++) = 1;
		}
		NCH(s) = i;
	}
}

getlc(c, t)
register long int c;
char **t;
{
	register int i;
	switch (cset) {
	case 0:	return (c);
	case 2:
	case 3:	c = nextbyte(t);
	default:
	case 1:	c &= 0177;
	}
	for (i=width[cset]; i>1; i--) c = (c<<7)+(nextbyte(t)&0177);
	return (c|cset<<28);
}

nextbyte(s)
register char **s;
{
	register c, i, n;
	c = *(*s)++;
	if (c=='\\') {
		i = n = 0;
		while (i<3 && (c = **s)>='0' && c<='7') {
			n = n*8 + c - '0';
			i++;
			(*s)++;
		}
		if (i>0) c = n;
		else c = *(*s)++;
	}
	if (c==0) *--(*s) = 0;
	return (c&0377);
}
