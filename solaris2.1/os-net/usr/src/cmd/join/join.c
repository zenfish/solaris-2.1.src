/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)join.c	1.9	92/09/08 SMI"	/* SVr4.0 1.5	*/

/*	join F1 F2 on stuff */

#include	<stdio.h>
#include	<locale.h>
#include	<stdlib.h>
#include	<widec.h>
#undef BUFSIZ
#define BUFSIZ 4096
#define	F1 0
#define	F2 1
#define	NFLD	20	/* max field per line */
#define	comp() cmp(ppi[F1][j1], ppi[F2][j2])
#define	putfield(string) if (*string == NULL) (void) fputs(null, stdout); \
			else (void) fputws(string, stdout)

FILE *f[2];
wchar_t buf[2][BUFSIZ];	/* input lines */
wchar_t *ppi[2][NFLD];	/* pointers to fields in lines */
int	j1	= 1;	/* join of this field of file 1 */
int	j2	= 1;	/* join of this field of file 2 */
int	olist[2*NFLD];	/* output these fields */
int	olistf[2*NFLD];	/* from these files */
int	no;	/* number of entries in olist */
wchar_t	sep1	= L' ';	/* default field separator */
wchar_t	sep2	= L'\t';
char*	null	= "";
int	aflg	= 0;

main(argc, argv)
char *argv[];
{
	int i;
	int n1, n2;
	long top2, bot2;
	long ftell();
	int	cmpresult;

	(void) setlocale(LC_ALL, "");
#if !defined(TEXT_DOMAIN)	/* Should be defined by cc -D */
#define	TEXT_DOMAIN "SYS_TEST"	/* Use this only if it weren't */
#endif

	(void) textdomain(TEXT_DOMAIN);

	while (argc > 1 && argv[1][0] == '-') {
		if (argv[1][1] == '\0')
			break;
		switch (argv[1][1]) {
		case 'a':
			switch (argv[1][2]) {
			case '1':
				aflg |= 1;
				break;
			case '2':
				aflg |= 2;
				break;
			default:
				aflg |= 3;
			}
			break;
		case 'e':
			null = argv[2];
			argv++;
			argc--;
			break;
		case 't':
			mbtowc(&sep1, &argv[1][2], MB_CUR_MAX);
			sep2 = sep1;
			break;
		case 'o':
			for (no = 0; no < 2*NFLD; no++) {
				if (argv[2][0] == '1' && argv[2][1] == '.') {
					olistf[no] = F1;
					olist[no] = atoi(&argv[2][2]);
				} else if (argv[2][0] == '2' &&
						argv[2][1] == '.') {
					olist[no] = atoi(&argv[2][2]);
					olistf[no] = F2;
				} else
					break;
				argc--;
				argv++;
			}
			break;
		case 'j':
			if (argv[1][2] == '1')
				j1 = atoi(argv[2]);
			else if (argv[1][2] == '2')
				j2 = atoi(argv[2]);
			else
				j1 = j2 = atoi(argv[2]);
			argc--;
			argv++;
			break;
		}
		argc--;
		argv++;
	}
	for (i = 0; i < no; i++)
		olist[i]--;	/* 0 origin */
	if (argc != 3)
		error(
	"usage: join [-an] [-e s] [-jn m] [-tc] [-o list] file1 file2");
	j1--;
	j2--;	/* everyone else believes in 0 origin */
	if (argv[1][0] == '-')
		f[F1] = stdin;
	else if ((f[F1] = fopen(argv[1], "r")) == NULL)
		error("can't open %s", argv[1]);
	if ((f[F2] = fopen(argv[2], "r")) == NULL)
		error("can't open %s", argv[2]);

#define	get1() n1=input(F1)
#define	get2() n2=input(F2)
	get1();
	bot2 = ftell(f[F2]);
	get2();
	while (n1>0 && n2>0 || aflg!=0 && n1+n2>0) {
		cmpresult = comp();
		if (n1>0 && n2>0 && cmpresult>0 || n1==0) {
			if (aflg&2) output(0, n2);
			bot2 = ftell(f[F2]);
			get2();
		} else if (n1>0 && n2>0 && cmpresult<0 || n2==0) {
			if (aflg&1) output(n1, 0);
			get1();
		} else /* (n1>0 && n2>0 && cmpresult==0) */ {
			while (n2>0 && comp()==0) {
				output(n1, n2);
				top2 = ftell(f[F2]);
				get2();
			}
			(void) fseek(f[F2], bot2, SEEK_SET);
			get2();
			get1();
			for (;;) {
				cmpresult = comp();
				if (n1>0 && n2>0 && cmpresult==0) {
					output(n1, n2);
					get2();
				} else if (n1>0 && n2>0 && cmpresult<0 ||
						n2==0) {
					(void) fseek(f[F2], bot2, SEEK_SET);
					get2();
					get1();
				} else {
			/* (n1>0 && n2>0 && cmpresult>0 || n1==0 */
					(void) fseek(f[F2], top2, SEEK_SET);
					bot2 = top2;
					get2();
					break;
				}
			}
		}
	}
	return (0);
}

input(n)		/* get input line and split into fields */
{
	register int i, c;
	wchar_t *bp;
	wchar_t **pp;

	bp = buf[n];
	pp = ppi[n];
	if (fgetws(bp, BUFSIZ, f[n]) == NULL)
		return (0);
	i = 0;
	do {
		i++;
		if (sep1 == L' ')	/* strip multiples */
			while ((c = *bp) == sep1 || c == sep2)
				bp++;	/* skip blanks */
		*pp++ = bp;	/* record beginning */
		while ((c = *bp) != sep1 && c != L'\n' &&
				c != sep2 && c != L'\0')
			bp++;
		*bp++ = L'\0';	/* mark end by overwriting blank */
			/* fails badly if string doesn't have \n at end */
	} while (c != L'\n' && c != L'\0');

	*pp = 0;
	return (i);
}

output(on1, on2)	/* print items from olist */
int on1, on2;
{
	int i;

	if (no <= 0) {	/* default case */
		if (on1)
			putfield(ppi[F1][j1]);
		else
			putfield(ppi[F2][j2]);
		for (i = 0; i < on1; i++)
			if (i != j1) {
				(void) putwchar(sep1);
				putfield(ppi[F1][i]);
			}
		for (i = 0; i < on2; i++)
			if (i != j2) {
				(void) putwchar(sep1);
				putfield(ppi[F2][i]);
			}
		(void) putwchar(L'\n');
	} else {
		for (i = 0; i < no; i++) {
			if (olistf[i]==F1 && on1<=olist[i] ||
				olistf[i]==F2 && on2<=olist[i])
				(void) fputs(null, stdout);
			else
				putfield(ppi[olistf[i]][olist[i]]);
			if (i < no - 1)
				(void) printf("%wc", sep1);
			else
				(void) putwchar(L'\n');
		}
	}
}

/*VARARGS*/
error(s1, s2, s3, s4, s5)
char *s1;
{

	(void) fprintf(stderr, "join: ");
	(void) fprintf(stderr, gettext(s1), s2, s3, s4, s5);

	(void) fprintf(stderr, "\n");
	exit(1);
}

cmp(s1, s2)
wchar_t *s1, *s2;
{
	if (s1 == NULL) {
		if (s2 == NULL)
			return (0);
		else
			return (-1);
	} else if (s2 == NULL)
		return (1);
	return (wscoll(s1, s2));
}
