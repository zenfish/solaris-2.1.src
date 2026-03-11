/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)cut.c	1.10	92/07/14 SMI"	/* SVr4.0 1.11	*/
#
/* cut : cut and paste columns of a table (projection of a relation) */
/* Release 1.5; handles single backspaces as produced by nroff    */
# include <stdio.h>	/* make: cc cut.c */
# include <ctype.h>
# include <locale.h>
# include <wctype.h>
# include <stdlib.h>

# define NFIELDS 1024	/* max no of fields or resulting line length */

int strcmp(), atoi();

void	bfunc();
void	bnfunc();
void	cfunc();
void	ffunc();

const char	*err1 = "invalid multibyte character";
const char	*err2 = "line too long";

wchar_t wdel = '\t';
int	dellen;
int	supflag = 0;
int	sel[NFIELDS];
FILE	*inptr;

main(argc, argv)
int	argc;
char	**argv;
{
	extern int	optind;
	extern char	*optarg;
	static char	usage[] = "Usage: cut \
-c list | -f list [-s] [-d char] | -b list [-n] [file ..]";
	static char	cflist[] = "bad list for c/f option";
	int	c;
	char	*p, *list;
	int	num, j, r, s;
	int	bflag, nflag, cflag, fflag, filenr;
	void	(*funcp)();

	bflag = nflag = cflag = fflag = r = num = s = 0;

	(void) setlocale(LC_ALL, "");

#if !defined(TEXT_DOMAIN)		/* Should be defined by cc -D */
	#define TEXT_DOMAIN "SYS_TEST"  /* Use this only if it weren't. */
#endif
	(void) textdomain(TEXT_DOMAIN);

	while ((c = getopt(argc, argv, "b:c:d:f:ns")) != EOF)
		switch (c) {
			case 'b':
				if (fflag || cflag)
					diag(usage);
				bflag++;
				list = optarg;
				break;
			case 'c':
				if (fflag || bflag)
					diag(usage);
				cflag++;
				list = optarg;
				break;
			case 'd':
				dellen=mbtowc(&wdel, optarg, MB_CUR_MAX);
				if (dellen==-1) {
					diag("no delimiter");
				} else if (dellen!=strlen(optarg))
					diag("no delimiter");
				break;
			case 'f':
				if (bflag || cflag)
					diag(usage);
				fflag++;
				list = optarg;
				break;
			case 'n':
				nflag++;
				break;
			case 's':
				supflag++;
				break;
			case '?':
				diag(usage);
		}

	argv = &argv[optind];
	argc -= optind;

	/* you must use one and only one option -b, -c, or -f */
	if (!(cflag || fflag || bflag))
		diag(usage);

	do {
		p = list;
		switch (*p) {
			case '-':
				if (r)
					diag(cflist);
				r = 1;
				if (num == 0)
					s = 1;
				else {
					s = num;
					num = 0;
				}
				break;
			case '\0':
			case ',':
				if (num >= NFIELDS)
					diag(cflist);
				if (r) {
					if (num == 0)
						num = NFIELDS - 1;
					if (num < s)
						diag(cflist);
					for (j = s; j <= num; j++)
						sel[j] = 1;
				} else
					sel[num] = (num > 0 ? 1 : 0);
				s = num = r = 0;
				if (*p == '\0')
					continue;
				break;
			default:
				if (!isdigit(*p))
					diag(cflist);
				num = atoi(p);
				while (isdigit(*list))
					list++;
				continue;
		}
		list++;
	}while (*p != '\0');

	if (cflag) {
		funcp = cfunc;
	} else if (bflag) {
		if (nflag)
			funcp = bnfunc;
		else
			funcp = bfunc;
	} else { /* fflag */
		funcp = ffunc;
		}

	for (j=0; j < NFIELDS && !sel[j]; j++);
	if (j >= NFIELDS)
		diag("no fields");

	filenr = 0;
	do {	/* for all input files */
		if (argc == 0 || strcmp(argv[filenr], "-") == 0)
			inptr = stdin;
		else
			if ((inptr = fopen(argv[filenr], "r")) == NULL) {
				fprintf(stderr,
				gettext("cut: WARNING: cannot open %s\n"),
					argv[filenr]);
				continue;
			}
		(*funcp)();
		fclose(inptr);
	} while (++filenr < argc);
	exit(0);
}

/* called when -c is used */
/* print out those characters selected */

void cfunc()
{
	int i;
	wchar_t	wbuf[NFIELDS];
	int	*selptr;

	while (fgetws(wbuf, NFIELDS, inptr) != NULL) {
		selptr = &sel[1];
		for (i=0; wbuf[i]; i++, selptr++)
			if (*selptr)	/* this character is selected */
				putwchar(wbuf[i]);

	/*
	 * when we read a line from a file, we do not discard the newline
	 * at the end of string.  So if wbuf[i-1] is not equal to L'\n'
	 * then this line has more than NFIELD - 1 characters (L'\n' included)
	 * or the file ends without newline
	 * In either case, an error message is printed.
	 */
		if (wbuf[i-1] != '\n')
			diag(err2);

	/*
	 * if newline is not printed in the for-loop,
	 * i.e. newline is not selected, we should print it out
	 */
		if (selptr[-1] == 0)
			printf("\n");
	}
}

void bfunc() /* called when -b is used but -n is not */
{
	int	i;
	char	buf[NFIELDS];
	int	*selptr;


	while (fgets(buf, NFIELDS, inptr) != NULL) {
		selptr = &sel[1];
		for (i=0; buf[i]; i++, selptr++)
			if (*selptr)
				putchar(buf[i]);

	/*
	 * when we read a line from a file, we do not discard the newline
	 * at the end of string.  So if in[i-1] is not equal to '\n'
	 * then this line has more than NFIELDS - 1 bytes ('\n' included)
	 * or the file ends without newline
	 * In either case, an error message is printed.
	 */
		if (buf[i-1] != '\n')
			diag(err2);

	/*
	 * if newline is not printed in the for-loop,
	 * i.e. newline is not selected, we should print it out
	 */
		if (selptr[-1] == 0)
			printf("\n");
	}
}

/*
 * used by bnfunc
 * it scans sel[] starting from position pos
 * to get the next sequence of 1's
 * and adjust low and high
 * it returns -1 if such sequence doesn't exist
 */
int set_high_low(sel, pos, high, low)
int	sel[];
int	pos;
int	*high, *low;
{
	int	i;

	for (i=pos; i < NFIELDS; i++)
		if (sel[i]) {
			*low = i;
			break;
		}
	if (i == NFIELDS)
		return (-1);
	for (i++; i < NFIELDS; i++)
		if (sel[i] == 0) {
			*high = i - 1;
			return (0);
		}
	*high = NFIELDS - 1;
	return (0);
}


void bnfunc() /* called when -b -n is used */
{
	int	i;
	wchar_t	w;
	int	wlen;
	int	pos;
	int	low, high;
	char	bufin[NFIELDS];
	char	*buf;

	while (fgets(bufin, NFIELDS, inptr) != NULL) {
		buf = bufin;
		pos = 1;
		set_high_low(sel, pos, &high, &low);
		while (1) {
			wlen = mbtowc(&w, buf, MB_CUR_MAX);
			if (wlen < 0)
				diag(err1);
			else if (wlen == 0)
				/* this line has more than NFIELDS bytes */
				diag(err2);
			else if (w=='\n')	/* end of line */
				break;
			pos += wlen;
			buf += wlen;
			if (pos <= low)
				/* this character is not selected */
				continue;

			if (high < pos - 1) {
				if (set_high_low(sel, pos, &high, &low) == -1)
					break;
		/*
		 * according to the spec,
		 * if high is not the last byte of a char
		 * high is decremented to select the last byte of the
		 * previous char.  So this char is not printed out.
		 */
				continue;
			}

			putwchar(w);

			if (pos < high)	/* only need to adjust low */
				low = pos;
			else
				if (set_high_low(sel, pos, &high, &low) == -1)
					break;
		}
		printf("\n");
	}
}



void ffunc()  /* called when -f is used */
{
	int i;
	wchar_t	wbuf[NFIELDS];
	wchar_t	*wptr1, *wptr2;
	int	sepcount;
	int	printcount;

	while (fgetws(wbuf, NFIELDS, inptr) != NULL) {
		sepcount = printcount = 0;
		for (wptr2 = wptr1 = wbuf, i = 1; *wptr1; wptr1++)
			if (*wptr1 == L'\n') {
				if (sepcount == 0) {
				/* no field separator in this line at all */
					if (supflag == 0) /* no suppression */
						printf("%ws", wbuf);
				} else {
					if (sel[i]) {
						if (printcount != 0)
							printf("%wc", wdel);
						printf("%ws", wptr2);
					} else
						printf("\n");
				}
				break;
			} else if (*wptr1 == wdel) {
				sepcount++;
				if (sel[i]) {
					if (printcount == 0)
						printcount++;
					else
						printf("%wc", wdel);
					*wptr1 = '\0';
					printf("%ws", wptr2);
				}
				wptr2 = wptr1+1;
				i++;
			}
		if (*wptr1 != '\n')
		/* this line has more than NFILEDS-1 characters */
			diag(err2);
	}
}


diag(s)
char	*s;
{
	fprintf(stderr, gettext("cut: ERROR: %s\n"), gettext(s));
	exit(2);
}
