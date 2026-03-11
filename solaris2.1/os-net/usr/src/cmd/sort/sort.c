/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*	Portions Copyright (c) 1988, 1991, Sun Microsystems, Inc	*/
/*	All Rights Reserved.						*/

#ident	"@(#)sort.c	1.14	92/08/10 SMI"	/* SVr4.0 1.22	*/

#include <stdio.h>
#include <ctype.h>
#include <signal.h>
#include <time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <values.h>
#include <stdlib.h>
#include <limits.h>
#include <locale.h>
#include <widec.h>
#include <wctype.h>

#define	N	16
#define	C	20
#define NF	10
#define MTHRESH	 8 /* threshhold for doing median of 3 qksort selection */
#define TREEZ	32 /* no less than N and best if power of 2 */

/*
 * Memory administration
 *
 * Using a lot of memory is great when sorting a lot of data.
 * Using a megabyte to sort the output of `who' loses big.
 * MAXMEM, MINMEM and DEFMEM define the absolute maximum,
 * minimum and default memory requirements.  Administrators
 * can override any or all of these via defines at compile time.
 * Users can override the amount allocated (within the limits
 * of MAXMEM and MINMEM) on the command line.
 *
 * For PDP-11s, memory is limited by the maximum unsigned number, 2^16-1.
 * Administrators can override this too.
 * Arguments to core getting routines must be unsigned.
 * Unsigned long not supported on 11s.
 */

#ifndef	MAXMEM
#ifdef pdp11
#define	MAXMEM ((1L << 16)-1)
#define	MAXUNSIGNED ((1L << 16)-1)
#else 
#define	MAXMEM	1048576	/* Megabyte maximum */
#endif
#endif

#ifndef	MINMEM
#define	MINMEM	  16384	/* 16K minimum */
#endif

#ifndef	DEFMEM
#define	DEFMEM	  32768	/* Same as old sort */
#endif


#define ASC 	0
#define NUM	1
#define MON	2


#define	blank(c) (iswspace(c)&&((c)!=L'\n'))
/*#define	blank(c) ((c)==' ' || (c)=='\t')*/

FILE	*os;
char	*dirtry = NULL;
char	*file1;
char	*file;
char	*filep;
int	nfiles;
int	*lspace;
int	*maxbrk;
unsigned tryfor;
long longtryfor;
unsigned alloc;
char bufin[BUFSIZ], bufout[BUFSIZ];	/* Use setbuf's to avoid malloc calls.
					** malloc seems to get heartburn
					** when brk returns storage.
					*/
int	maxrec;
int 	mflg;
int	nway;
int	cflg;
int	uflg;
char	*outfil;
int	unsafeout;	/*kludge to assure -m -o works*/
wchar_t	tabchar;
int 	eargc;
char	**eargv;
struct btree {
	wchar_t	*rp;
	int	rn;
	int	recsz;
	int	allocflag;
} tree[TREEZ], *treep[TREEZ];
long	wasfirst = 0, notfirst = 0;
int	bonus;

struct	field {
	wchar_t (*code)(wchar_t); /* WAS: unsigned char *code; */
	int (*ignore)(wchar_t); /* WAS: unsigned char *ignore; */
	int fcmp;
	int rflg;
	int bflg[2];
	int m[2];
	int n[2];
}	*fields;

/* Function prototypes... */
int	cmp(wchar_t *, wchar_t *), cmpa(wchar_t *, wchar_t *);
int	(*compare)(wchar_t *, wchar_t *) = cmpa;
wchar_t	*eol(wchar_t *);
wchar_t *skip(wchar_t *, struct field *, int);
int	zero(wchar_t), nonprint(wchar_t), dict(wchar_t);
wchar_t	fold(wchar_t), nofold(wchar_t);
void	cline(wchar_t *, wchar_t *);
int	xrline(FILE *, struct btree *);
int	yrline(FILE *, int);
void	wline(wchar_t *);
void	disorder(char *, wchar_t *), cant(char *);

void	diag1(const char *, int);
void	diag2(const char *, const char *, int);
void	warning();
void	usage();

void	term(void);
void	initree(void);
int	cmpsave(int);
void	field(char *, int);
int	number(char **);
char	*setfil(int);

struct field proto = {
	nofold,
	zero,
	ASC,
	1,
	0,0,
	0,-1,
	0,0
};
int	nfields = 0;
int 	error = 1;

int	not_c;	/* flag showing if LC_COLLATE is not C locale */
int	modflg = 0;	/* if -d, -i or -f is set */
int	collsize = 0;
wchar_t	*collb1, *collb2;

wchar_t *months[12];
wchar_t	decpnt;	/* Decimal point. */

struct	tm	ct = {
	0, 0, 1, 0, 86, 0, 0};
extern int errno;

main(argc, argv)
char **argv;
{
	register a;
	char *arg;
	struct field *p, *q;
	int i, nf;
	long ulimit();
	char *sbrk();
	int	oldmaxrec;
	unsigned int maxalloc, newalloc;
	int	incr;

	/*
	 * close any file descriptors that may have been
	 * left open -- we may need them all
	 *
	 * the above comment is from the original sort.
	 *
	 * Because sort depends on libmapmalloc which opens
	 * a file descriptor, #3, for /dev/zero,
	 * "for" statement is moved to the position before setlocale()
	 * so that it won't close /dev/zero.
	 *
	 * Perhaps it is not necessary to close these file descriptors.
	 */
	for (i = 4; i < 4 + N; i++)
		(void) close(i);

	(void)setlocale(LC_ALL, "");
#if !defined(TEXT_DOMAIN)	/* Should be defined by cc -D */
#define TEXT_DOMAIN "SYS_TEST"	/* Use this only if it weren't */
#endif
	(void) textdomain(TEXT_DOMAIN);
	not_c = strcmp("C", setlocale(LC_COLLATE, NULL));


	fields = (struct field *)malloc(NF*sizeof(struct field));
	nf = NF;
	fields[nfields]=proto;
	initree();
	eargv = argv;
	tryfor = DEFMEM;
	initdecpnt();
	while (--argc > 0) {
		if(**++argv == '-') {
			arg = *argv;
			switch(*++arg) {
			case '\0':
				if(arg[-1] == '-')
					eargv[eargc++] = "-";
				break;

			case 'o':
				if (*(arg+1) != '\0')
					outfil = arg + 1;
				else
				if(--argc > 0)
					outfil = *++argv;
				else {
					fprintf(stderr, gettext(
					"sort: can't identify output file\n"));
					exit(1);
				}
				break;

			case 'T':
				if (--argc > 0)
					dirtry = *argv;
				break;

			default:
				field(++*argv, nfields>0);
				break;
			}
		} else if (**argv == '+') {
			if(++nfields >= nf) {
				if((fields = (struct field *)
				realloc(fields, (nf + NF) *
				sizeof (struct field))) == NULL) {
					fprintf(stderr,
					gettext("sort: too many keys\n"));
					exit(1);
				}
				nf += NF;
			}
			fields[nfields]=proto;
			field(++*argv, 0);
		} else
			eargv[eargc++] = *argv;
	}
	q = &fields[0];
	for(a=1; a<=nfields; a++) {
		p = &fields[a];
		if(p->code != proto.code) continue;
		if(p->ignore != proto.ignore) continue;
		if(p->fcmp != proto.fcmp) continue;
		if(p->rflg != proto.rflg) continue;
		if(p->bflg[0] != proto.bflg[0]) continue;
		if(p->bflg[1] != proto.bflg[1]) continue;
		p->code = q->code;
		p->ignore = q->ignore;
		p->fcmp = q->fcmp;
		p->rflg = q->rflg;
		p->bflg[0] = p->bflg[1] = q->bflg[0];
	}
	if(eargc == 0)
		eargv[eargc++] = "-";
	if(cflg && eargc>1) {
		fprintf(stderr, gettext("sort: can check only 1 file\n"));
		exit(1);
	}

	safeoutfil();

	lspace = (int *) sbrk(0);
	maxbrk = (int *) ulimit(3,0L);
	if (!mflg && !cflg)
		if ((alloc=grow_core(tryfor,(unsigned) 0)) == 0) {
			fprintf(stderr, gettext(
				"sort: allocation error before sort\n"));
			exit(1);
		}

	a = -1;
	if ((filep = tempnam(dirtry,"stm")) == NULL) {
		fprintf(stderr, gettext(
			"sort: allocation error on temp name\n"));
		exit(1);
	}
	/* add the suffix "aa", used to keep count of files	*/
	file1 = (char *) malloc(strlen(filep) + 3); /* 3 = strlen("aa") + 1 */
	strcpy(file1,filep);
	strcat(file1,"aa");
	free(filep);

	/* set filep to point to beginning of suffix	*/
	filep = file1;
	while (*filep)
		filep++;
	filep -= 2;
	file = file1;
	a=creat(file, 0600);

	if(a < 0) {
		diag1(gettext("sort: can't locate temp: "), errno);
		exit(1);
	}
	(void) close(a);
	(void) unlink(file);
	if (sigset(SIGHUP, SIG_IGN) != SIG_IGN)
		(void) sigset(SIGHUP, (void (*)(int))term);
	if (sigset(SIGINT, SIG_IGN) != SIG_IGN)
		(void) sigset(SIGINT, (void (*)(int))term);
	(void) sigset(SIGPIPE, (void (*)(int))term);
	if (sigset(SIGTERM, SIG_IGN) != SIG_IGN)
		(void) sigset(SIGTERM, (void (*)(int))term);
	nfiles = eargc;

	if (cflg) {
		checksort();
		exit(0);
	}
	/* only executed when -c is not used */
	maxrec = 0;
	if(!mflg) {
		if (not_c && modflg) {
#define	INIT_COLL_LEN	128
			collsize = INIT_COLL_LEN;
			collb1 = (wchar_t *)
				malloc(collsize * sizeof(wchar_t) * 2);
		}		

		sort();
		if (ferror(stdin))
			rderror(NULL);
		(void) fclose(stdin);
	}

	if (maxrec == 0) { /* sorting phase is skipped */
#define	INIT_MAXREC	256
		maxrec = INIT_MAXREC;
		if (not_c && modflg) {
		/* collbuf is not allocated because sorting phase is skipped */
		/* otherwise collbuf is allocated */
		/* If LC_COLLATE == C, no collation buffers are needed */
			collb1 = (wchar_t *) malloc(maxrec *
					sizeof (wchar_t) * 2);
			collb2 = collb1 + maxrec;
		}
	}	
	alloc = (N + 1) * (maxrec * sizeof (wchar_t)) + N * BUFSIZ;
	maxalloc = (maxbrk - lspace) * sizeof(int *);
	for (nway = N; nway >= 2; --nway) {
		if (alloc < maxalloc)
			break;
		alloc -= maxrec * sizeof(wchar_t) + BUFSIZ;
	}
	if (nway < 2 || brk((char *)lspace + alloc) != 0) {
		fprintf(stderr, gettext(
			"sort: allocation error before merge\n"));
		term();
	}


	wasfirst = notfirst = 0;
	oldmaxrec = maxrec;
	a = mflg ? 0 : eargc;
	if ((i = nfiles - a) > nway) {	/* Do leftovers early */
		if ((i %= (nway - 1)) == 0)
			i = nway - 1;
		if (i != 1)  {
			newfile();
			setbuf(os, bufout);
			merge(a, a+i);
			a += i;
		}
	}
	for(; a+nway<nfiles || unsafeout&&a<eargc; a=i) {
		i = a+nway;
		if(i>=nfiles)
			i = nfiles;
		newfile();
		setbuf(os, bufout);
		if (oldmaxrec < maxrec) {
			newalloc = (nway + 1) * maxrec * sizeof (wchar_t);
			if (newalloc <= maxalloc) {
				alloc = newalloc;
				brk((char *) lspace + alloc);
			}
			oldmaxrec = maxrec;
		}
		merge(a, i);
	}
	if(a != nfiles) {
		oldfile();
		setbuf(os, bufout);
		if (oldmaxrec < maxrec) {
			newalloc = (nway + 1) * maxrec * sizeof (wchar_t);
			if (newalloc <= maxalloc) {
				alloc = newalloc;
				brk((char *) lspace + alloc);
			}
			oldmaxrec = maxrec;
		}
		merge(a, nfiles);
	}
	error = 0;
	term();
	/*NOTREACHED*/
}

sort()
{
	register wchar_t *cp;
	register wchar_t **lp;
	FILE *iop;
	wchar_t *keep, *ekeep, **mp, **lmp, **ep;
	int n;
	int done, i, first;
	char *f;

	/*
	** Records are read in from the front of the buffer area.
	** Pointers to the records are allocated from the back of the buffer.
	** If a partially read record exhausts the buffer, it is saved and
	** then copied to the start of the buffer for processing with the
	** next coreload.
	*/
	first = 1;
	done = 0;
	keep = 0;
	i = 0;
	ep = (wchar_t **) (((char *) lspace) + alloc);
	if ((f=setfil(i++)) == NULL) /* open first file */
		iop = stdin;
	else if ((iop=fopen(f,"r")) == NULL)
		cant(f);
	setbuf(iop,bufin);
	do {
		lp = ep - 1;
		cp = (wchar_t *) lspace;
		*lp-- = cp;
		if (keep != 0) /* move record from previous coreload */
			for(; keep < ekeep; *cp++ = *keep++);
#ifndef pdp11
		while ((wchar_t *)lp - cp > 1) {
			if (fgetws(cp, (wchar_t *)lp - cp, iop) == NULL)
#else /* warning: pdp11 code hasn't been EUC-ized and won't get compiled. */
		while ((char *)lp > cp + 1 ) {
			n = (char *)lp -cp;
			if(n < 0)
				n = MAXINT;
			if (fgetws(cp,n,iop) == NULL)
#endif
				n = 0;
			else
				n = wslen(cp);
			if (n == 0) {
				if (ferror(iop))
					rderror(f);

				if (keep != 0 )
					/* The kept record was at
					   the EOF.  Let the code
					   below handle it.       */;
				else
				if (i < eargc) {
					(void) fclose(iop);
					if ((f=setfil(i++)) == NULL)
						iop = stdin;
					else if ((iop=fopen(f,"r")) == NULL )
						cant(f);
					setbuf(iop,bufin);
					continue;
				}
				else {
					done++;
					break;
				}
			}
			cp += n - 1;
			if ( *cp == L'\n') {
				cp += 2;
				if ( cp - *(lp+1) > maxrec ) {
					maxrec = cp - *(lp+1);
					if (collsize != 0 &&
					collsize < maxrec) {
						free(collb1);
		/* the special malloc from libmapmalloc.so always succeed */
						collsize = maxrec +
							INIT_COLL_LEN;
						collb1 = (wchar_t *) 
							malloc(collsize *
							sizeof (wchar_t) * 2);
					}
				}
				*lp-- = cp;
				keep = 0;
			} else if ( cp + 2 < (wchar_t *) lp ) {
				/* the last record of the input */
				/* file is missing a NEWLINE    */
				if (f == NULL)
					warning();
				else
					fprintf(stderr, gettext(
	"sort: warning: missing NEWLINE added at end of input file %s\n"), f);
				*++cp = L'\n';
				*++cp = 0;
				*lp-- = ++cp;
				keep = 0;
			} else {  /* the buffer is full */
				keep = *(lp+1);
				ekeep = ++cp;
			}

#ifdef pdp11
			if ((wchar_t *)lp <= cp + 2 && first == 1) {
#else
			if ((wchar_t *)lp - cp <= 2 && first == 1) {
#endif
				/* full buffer */
				tryfor = alloc;
				tryfor = grow_core(tryfor,alloc);
				if (tryfor == 0)
					/* could not grow */
					first = 0;
				else { /* move pointers */
					lmp = ep + 
					   (tryfor/sizeof(wchar_t **) - 1);
					for ( mp = ep - 1; mp > lp;)
						*lmp-- = *mp--;
					ep += tryfor/sizeof(wchar_t **);
					lp += tryfor/sizeof(wchar_t **);
					alloc += tryfor;
				}
			}
		}
		if (keep != 0 && *(lp+1) == (wchar_t *) lspace) {
			fprintf(stderr, gettext(
				"sort: fatal: record too large\n"));
			term();
		}
		first = 0;
		lp += 2;
		if (done == 0 || nfiles != eargc)
			newfile();
		else
			oldfile();
		setbuf(os, bufout);
		collb2 = collb1 + collsize;
		msort(lp, ep);
		if (ferror(os))
			wterror(gettext("sort: write error while sorting: "));
		(void) fclose(os);
	} while (done == 0);
}


msort(wchar_t **a, wchar_t **b)
{
	register struct btree **tp;
	register int i, j, n;
	wchar_t *save;
	int	blkcnt[TREEZ];
	wchar_t	**blkcur[TREEZ];

	i = (b - a);
	if (i < 1)
		return;
	else if (i == 1) {
		wline(*a);
		return;
	}
	else if (i >= TREEZ)
		n = TREEZ; /* number of blocks of records */
	else n = i;

	/* break into n sorted subgroups of approximately equal size */
	tp = &(treep[0]);
	j = 0;
	do {
		(*tp++)->rn = j;
		b = a + (blkcnt[j] = i / n);
		qksort(a, b);
		blkcur[j] = a = b;
		i -= blkcnt[j++];
	} while (--n > 0);
	n = j;

	/* make a sorted binary tree using the first record in each group */
	for (i = 0; i < n;) {
		(*--tp)->rp = *(--blkcur[--j]);
		insert(tp, ++i);
	}
	wasfirst = notfirst = 0;
	bonus = cmpsave(n);


	j = uflg;
	tp = &(treep[0]);
	while (n > 0)  {
		wline((*tp)->rp);
		if (j) save = (*tp)->rp;

		/* Get another record and insert.  Bypass repeats if uflg */

		do {
			i = (*tp)->rn;
			if (j) while((blkcnt[i] > 1) &&
					(**(blkcur[i]-1) == '\0')) {
				--blkcnt[i];
				--blkcur[i];
			}
			if (--blkcnt[i] > 0) {
				(*tp)->rp = *(--blkcur[i]);
				insert(tp, n);
			} else {
				if (--n <= 0) break;
				bonus = cmpsave(n);
				tp++;
			}
		} while (j && (*compare)((*tp)->rp, save) == 0);
	}
}


/* Insert the element at tp[0] into its proper place in the array of size n */
/* Pretty much Algorith B from 6.2.1 of Knuth, Sorting and Searching */
/* Special case for data that appears to be in correct order */

insert(tp, n)
struct btree **tp;
int n;
{
    register struct btree **lop, **hip, **midp;
    register int c;
    struct btree *hold;

    midp = lop = tp;
    hip = lop++ + (n - 1);
    if ((wasfirst > notfirst) && (n > 2) &&
	((*compare)((*tp)->rp, (*lop)->rp) >= 0)) {
	wasfirst += bonus;
	return;
    }
    while ((c = hip - lop) >= 0) { /* leave midp at the one tp is in front of */
	midp = lop + c / 2;
	if ((c = (*compare)((*tp)->rp, (*midp)->rp)) == 0) break; /* match */
	if (c < 0) lop = ++midp;   /* c < 0 => tp > midp */
	else       hip = midp - 1; /* c > 0 => tp < midp */
    }
    c = midp - tp;
    if (--c > 0) { /* number of moves to get tp just before midp */
	hip = tp;
	lop = hip++;
	hold = *lop;
	do *lop++ = *hip++; while (--c > 0);
	*lop = hold;
	notfirst++;
    } else wasfirst += bonus;
}



wchar_t	*save;
int	save_alloc;
merge(a, b)
{
	FILE *tfile[N];
	wchar_t	*buffer;
	register int nf;		/* number of merge files */
	register struct btree **tp;
	register int i, j;
	char	*f;
	char	*iobuf;
	struct btree	*bptr;
/* 
 * Memory allocation policy:
 *
 *	lspace == buffer ---->  +START OF HEAP------------------+
 *	tfile[0] (FILE *)	| IO buffer for file 0		|
 *	tfile[1] (FILE *)	| IO buffer for file 1		|
 *	  ...			.				.
 *	tfile[i] (FILE *) uses->| IO buffer (BUFSIZE bytes)	|
 *	  ...			.				.
 *	tfile[N-1] (FILE *)	|				|
 *	  		save -->|-------------------------------|
 *		                |<maxrec> characters for temp?  |
 *				|-------------------------------|
 *				|<maxrec> characters for file 0	|
 *				|<maxrec> characters for file 1	|
 *	treep[0]		.                              	.
 *	treep[1]		.				.
 *	  ...	       /------->|<maxrec> characters for file i	|
 *	treep[i].rp --/		.				.
 *	        .rn == i (?)	.				.
 *	  ...			.				.
 *	treep[N-1]		|-------------------------------|
 *
 */

	iobuf = (char *) lspace;
	save = (wchar_t *) ((char *) lspace + nway * BUFSIZ);
	save_alloc = 0;
	buffer = save + maxrec;
	tp = &(treep[0]);
	for (nf=0, i=a; i < b; i++)  {
		f = setfil(i);
		if (f == 0)
			tfile[nf] = stdin;
		else if ((tfile[nf] = fopen(f, "r")) == NULL)
			cant(f);
		bptr = *tp;
		bptr->rn = nf;
		bptr->recsz = maxrec;
		if ((char *) (buffer + maxrec) > ((char *) lspace + alloc)) {
				if (bptr->allocflag)
					free(bptr->rp);
				bptr->rp = (wchar_t *)	malloc
						(maxrec * sizeof (wchar_t));
				bptr->allocflag = 1;
		} else {
			if (bptr->allocflag)
				free(bptr->rp);
			bptr->rp = buffer;
			bptr->allocflag = 0;
		}
		buffer += maxrec;
		setbuf(tfile[nf], iobuf);
		iobuf += BUFSIZ;
		if (xrline(tfile[nf], (*tp))==0) {
			nf++;
			tp++;
		} else {
			if(ferror(tfile[nf]))
				rderror(f);
			(void) fclose(tfile[nf]);
		}
	}


	/* make a sorted btree from the first record of each file */
	for (--tp, i = 1; i++ < nf;) insert(--tp, i);

	bonus = cmpsave(nf);
	tp = &(treep[0]);
	j = uflg;
	while (nf > 0) {
		wline((*tp)->rp);
		if (j) cline(save, (*tp)->rp);

		/* Get another record and insert.  Bypass repeats if uflg */

		do {
			i = (*tp)->rn;
			if (xrline(tfile[i], (*tp))) {
				if (ferror(tfile[i]))
					rderror(setfil(i+a));
				(void) fclose(tfile[i]);
				if (--nf <= 0) break;
				++tp;
				bonus = cmpsave(nf);
			} else insert(tp, nf);
		} while (j && (*compare)((*tp)->rp, save) == 0 );
	}


	for (i=a; i < b; i++) {
		if (i >= eargc)
			(void) unlink(setfil(i));
	}
	if (ferror(os))
		wterror(gettext("sort: write error while merging: "));
	(void) fclose(os);
}

void
cline(wchar_t *tp, wchar_t *fp)
{
	while ((*tp++ = *fp++) != L'\0');
}

int
xrline(FILE *iop, struct btree *btp)
{
	register int n;
	int 	sz = btp->recsz;
	wchar_t	*s = btp->rp;
	int	y;


	if (fgetws(s, sz, iop) == NULL)
		n = 0;
	else
		n = wslen(s);
	if ( n == 0 )
		return(1);
	if (*(s+n-1) == L'\n')
		return(0);
	else if (n < sz - 1) {
		warning();
		s += n - 1;
		*++s = L'\n';
		*++s = L'\0';
		return(0);
	} else {
#define	INC_MAXREC 128
		sz += INC_MAXREC;
		if (btp->allocflag) {
			btp->rp = (wchar_t *)
				realloc(btp->rp, sz * sizeof (wchar_t));
		} else {
			btp->rp = (wchar_t *) malloc(sz * sizeof (wchar_t));
			wscpy(btp->rp, s);
			btp->allocflag = 1;
		}
		s = btp->rp + n;
		for (;;) {
			if (fgetws(s, INC_MAXREC + 1, iop) == NULL)
				n = 0;
			else
				n = wslen(s);
			if (n == 0) {
				y = 1;
				break;
			}
			if (*(s + n - 1) == L'\n') {
				y = 0;
				break;
			} else if (n < INC_MAXREC) {
				warning();
				s += n - 1;
				*++s = L'\n';
				*++s = L'\0';
				y = 0;
				break;
			} else {
				sz += INC_MAXREC;
				btp->rp = (wchar_t *)
					realloc(btp->rp, sz * sizeof (wchar_t));
				s = btp->rp + sz - INC_MAXREC - 1;
				if (btp->rp == NULL) {
				/*
				 * it is impossible in this special malloc
				 * which is from libmapmalloc
				 */
					fprintf(stderr, gettext(
						"out of memory\n"));
					term();
				}
			}
		}
		if (maxrec < (sz - (INC_MAXREC - n))) {
			maxrec = sz - (INC_MAXREC - n);
			if (not_c && modflg) {
				free(collb1);
				collb1 = (wchar_t *) malloc
					(maxrec * sizeof (wchar_t) * 2);
				collb2 = collb1 + maxrec;
			}
			if (uflg) { /* expand save */
				s = save;
				save = (wchar_t *)
					malloc(maxrec * sizeof (wchar_t));
				wscpy(save, s);
				if (save_alloc != 0)
					free(s);
				save_alloc = 1;
			}
		}
		btp->recsz = sz;
		return (y);
	}
}


wchar_t *lines[2];
int	outbound = 0;

int
yrline(FILE *iop, int i)
{
	register int n;
	wchar_t	*s, *t;
	int	sz;
	int	x, y;

	s = lines[i];
	if (fgetws(s, maxrec, iop) == NULL )
		n = 0;
	else
		n = wslen(s);
	if (n == 0)
		return(1);
	if (*(s + n -1) == L'\n')
		return(0);
	else if (n < maxrec - 1) {
		warning();
		s += n - 1;
		*++s = L'\n';
		*++s = L'\0';
		return(0);
	} else {
		t = (wchar_t *) malloc(maxrec * sizeof (wchar_t));
		wscpy(t, lines[1-i]); /* save the other line */

		if (lines[i] != (wchar_t *) lspace) { /* move around lines[i] */
			wscpy((wchar_t *) lspace, lines[i]);
			s = lines[i] = (wchar_t *) lspace;
		}
		for (sz = INC_MAXREC + 1, s += n;;) {
			maxrec += INC_MAXREC;
			alloc += INC_MAXREC * sizeof (wchar_t) * 2;
			if (brk((char *) lspace + alloc) != 0) {
				fprintf(stderr, gettext(
					"sort: fatal: line too long\n"));
				term();
			}
			if (fgetws(s, sz, iop) == NULL)
				n = 0;
			else
				n = wslen(s);
			if (n == 0) {
				y = 1;
				break;
			}
			s += n - 1;
			if (*s == L'\n') {
				y = 0;
				break;
			} else if (n < sz - 1) {
				warning();
				*++s = L'\n';
				*++s = '\0';
				y = 0;
				break;
			} else {
				s++;
			}
		}
		lines[1-i] = (wchar_t *) lspace + maxrec;
		wscpy(lines[1-i], t); /* restore */
		free(t);
		if (not_c && modflg) {
			free(collb1);
			collb1 = (wchar_t *)
				malloc(maxrec * 2 * sizeof (wchar_t));
			collb2 = collb1 + maxrec;
		}
		return (y);
	}
}

void
wline(wchar_t *s)
{
	(void) fputws(s,os);
	if(ferror(os))
		wterror(gettext("sort: write error while sorting: "));

}

checksort()
{
	char *f; /* Temp file name. */
	register int i, j, r;
	register FILE *iop;

	f = setfil(0);
	if (f == 0)
		iop = stdin;
	else if ((iop = fopen(f, "r")) == NULL)
		cant(f);

	setbuf(iop, bufin);

	maxrec = INIT_MAXREC;
	alloc = maxrec * 2 * sizeof (wchar_t);
	if (alloc > (maxbrk - lspace) * sizeof (int *)) {
		maxrec = (maxbrk - lspace) / 2;
		alloc = maxrec * 2 * sizeof (int *);
	}
	brk((char *) lspace + alloc);

	lines[0] = (wchar_t *) lspace;
	lines[1] = (wchar_t *) lspace + maxrec;

	if (not_c && modflg) {
		collb1 = (wchar_t *) malloc(maxrec * 2 * sizeof (wchar_t));
		collb2 = collb1 + maxrec;
	}

	if (yrline(iop, 0)) {
		if (ferror(iop)) {
			rderror(f);
		}
		(void) fclose(iop);
		exit(0);
	}
	i = 0;   j = 1;
	while (!yrline(iop, j))  {
		r = (*compare)(lines[i], lines[j]);
		if (r < 0)
			disorder(gettext("sort: disorder: %ws\n"),
				lines[j]);
		if (r == 0 && uflg)
			disorder(gettext("sort: non-unique: %ws\n"),
				lines[j]);
		r = i;  i = j; j = r;
	}
	if (ferror(iop))
		rderror(f);
	(void) fclose(iop);
}


void
disorder(char *format, wchar_t *t)
{
	register wchar_t *u;
	for (u=t; *u!=L'\n';u++) ;
	*u = 0;
	fprintf(stderr, format, t);
	term();
}

newfile()
{
	register char *f;

	f = setfil(nfiles);
	if((os=fopen(f, "w")) == NULL) {
		diag2(gettext("sort: can't create %s: "), f, errno);
		term();
	}
	nfiles++;
}

char *
setfil(i)
register int i;
{
	if(i < eargc)
		if(eargv[i][0] == '-' && eargv[i][1] == '\0')
			return(0);
		else
			return(eargv[i]);
	i -= eargc;
	filep[0] = i/26 + 'a';
	filep[1] = i%26 + 'a';
	return(file);
}

oldfile()
{
	if(outfil) {
		if((os=fopen(outfil, "w")) == NULL) {
			diag2(gettext("sort: can't create %s: "),
				outfil, errno);
			term();
		}
	} else
		os = stdout;
}

safeoutfil()
{
	register int i;
	struct stat ostat, istat;

	if(!mflg||outfil==0)
		return;
	if(stat(outfil, &ostat)==-1)
		return;
	if ((i = eargc - N) < 0) i = 0;	/*-N is suff., not nec. */
	for (; i < eargc; i++) {
		if(stat(eargv[i], &istat)==-1)
			continue;
		if(ostat.st_dev==istat.st_dev&&
		   ostat.st_ino==istat.st_ino)
			unsafeout++;
	}
}

void
cant(char *f)
{
	diag2(gettext("sort: can't open %s: "), f, errno);
	term();
}


void
diag1(const char *format, int errcode)
{
	extern int sys_nerr;

	fprintf(stderr, format);
	if (errcode <= 0 || errcode > sys_nerr)
		fprintf(stderr, gettext("Error %d\n"), errcode);
	else
		fprintf(stderr, "%s\n", strerror(errcode));
}


void
diag2(const char *format, const char *file, int errcode)
{
	extern int sys_nerr;

	fprintf(stderr, format, file);
	if (errcode <= 0 || errcode > sys_nerr)
		fprintf(stderr, gettext("Error %d\n"), errcode);
	else
		fprintf(stderr, "%s\n", strerror(errcode));
}

void
term()
{
	register i;

	if(nfiles == eargc)
		nfiles++;
	for(i=eargc; i<=nfiles; i++) {	/*<= in case of interrupt*/
		(void) unlink(setfil(i));	/*with nfiles not updated*/
	}
	exit(error);
}

int
getsign(wchar_t *pa, wchar_t *la)
{
	int	i = 1;

	if (pa == la)
		return (0);
	if (*pa == L'-') {
		i = -1;
		pa++;
	}
	while (pa < la && iswdigit(*pa)) {
		if (*pa != L'0')
			return (i);
		pa++;
	}
	if (*pa != decpnt)	/* i is 0 */
		return (0);
	pa++;
	while (pa < la && iswdigit(*pa)) {
		if (*pa != L'0')
			return (i);
		pa++;
	}
	return (0);
}

int
cmp(wchar_t *i, wchar_t *j)
{
	wchar_t *pa, *pb;
	int (*ignore)(wchar_t);
	int sa;
	int sb;
	wchar_t (*code)(wchar_t);
	int a, b;
	int k;
	wchar_t *la, *lb;
	wchar_t *ipa, *ipb, *jpa, *jpb;
	struct field *fp;
	wchar_t	*p1, wa, wb;
	int	ret;

	for(k = nfields>0; k<=nfields; k++) {
		fp = &fields[k];
		pa = i;
		pb = j;
		if(k) {
			la = skip(pa, fp, 1);
			pa = skip(pa, fp, 0);
			lb = skip(pb, fp, 1);
			pb = skip(pb, fp, 0);
		} else {
			la = eol(pa);
			lb = eol(pb);
		}
		if(fp->fcmp==NUM) {
			sa = sb = fp->rflg;
			while (iswspace(*pa) && pa < la)
				pa++;
			while (iswspace(*pb) && pb < lb)
				pb++;
			if (pa == la) { /* i is 0 */
				if (b = getsign(pb, lb))
					return (sb * b);
				continue;
			} else if (pb == lb) { /* i is 0 */
				if (a = getsign(pa, la))
					return ((-sa) * a);
				continue;
			}
			if (*pa == '-') {
				pa++;
				sa = -sa;
			}
			if (*pb == '-') {
				pb++;
				sb = -sb;
			}
			for (ipa = pa; ipa<la && iswdigit(*ipa); ipa++);
			for (ipb = pb; ipb<lb && iswdigit(*ipb); ipb++);
			jpa = ipa;
			jpb = ipb;
			a = 0;
			if (sa==sb)
				while(ipa > pa && ipb > pb)
					if(b = *--ipb - *--ipa)
						a = b;
			while (ipa > pa)
				if(*--ipa != L'0')
					return (-sa);
			while (ipb > pb)
				if(*--ipb != L'0')
					return (sb);
			if (a)
				return (a*sa);
			if(*(pa=jpa) == decpnt)
				pa++;
			if (*(pb=jpb) == decpnt)
				pb++;
			if (sa==sb)
				while (pa<la && iswdigit(*pa)
				   && pb<lb && iswdigit(*pb))
					if(a = *pb++ - *pa++)
						return (a*sa);
			while (pa<la && iswdigit(*pa))
				if (*pa++ != L'0')
					return (-sa);
			while (pb<lb && iswdigit(*pb))
				if (*pb++ != L'0')
					return (sb);
			continue;
		} else if (fp->fcmp==MON)  {
			sa = fp->rflg*(month(pb)-month(pa));
			if (sa)
				return (sa);
			else
				continue;
		}
		code = fp->code;
		ignore = fp->ignore;

		if (!not_c)
			goto loop;

		if (modflg) {
			for (p1 = collb1; pa < la && *pa != L'\n'; pa++) {
				if ((*ignore)(*pa))
					continue;
				*p1++ = (*code)(*pa);
			}
			*p1 = L'\0';
			for (p1 = collb2; pb < lb && *pb != L'\n'; pb++) {
				if ((*ignore)(*pb))
					continue;
				*p1++ = (*code)(*pb);
			}
			*p1 = L'\0';
			ret = wscoll(collb1, collb2);
		} else {	/* no transformation is needed */
			wa = *la;
			*la = L'\0';
			wb = *lb;
			*lb = L'\0';
			ret = wscoll(pa, pb);
			*la = wa;
			*lb = wb;
		}
		if (ret > 0)
			return (- fp->rflg);
		else if (ret < 0)
			return (fp->rflg);
		else
			continue;

loop:		/* executed only when LC_COLLATE == C */
		while ((*ignore)(*pa) && *pa)
			pa++;
		while ((*ignore)(*pb) && *pb)
			pb++;
		if (pa>=la || *pa==L'\n')
			if (pb<lb && *pb!=L'\n')
				return (fp->rflg);
			else continue;
		if (pb>=lb || *pb==L'\n')
			return(-fp->rflg);
		if ((sa = (*code)(*pb++)-(*code)(*pa++)) == 0)
			goto loop;
		return (sa*fp->rflg);
	}
	if (uflg)
		return (0);
	return (cmpa(i, j));
}

int
cmpa(wchar_t *pa, wchar_t *pb)
{
	int	result;

	result=wscoll(pa, pb);

	if( result==0 ) return (0);
	else if( result>0 ) return (-fields[0].rflg);
	else return (fields[0].rflg);
}

wchar_t *
skip(wchar_t *p, struct field *fp, int j)
{
	register i;
	wchar_t tbc;

	if( (i=fp->m[j]) < 0)
		return(eol(p));
	if (tbc = tabchar)
		while (--i >= 0) {
			while(*p != tbc)
				if(*p != L'\n')
					p++;
				else goto ret;
			if (i > 0 || j == 0)
				p++;
		}
	else	while (--i >= 0) {
			while (blank(*p))
				p++;
			while (!blank(*p))
				if(*p != L'\n')
					p++;
				else goto ret;
		}
	if (fp->bflg[j]) {
		if (j == 1 && fp->m[j] > 0)
			p++;
		while (blank(*p))
			p++;
	}
	i = fp->n[j];
	while ((i-- > 0) && (*p != L'\n'))
		p++;
ret:
	return (p);
}

wchar_t *
eol(wchar_t *p)
{
	while (*p != L'\n') p++;
	return (p);
}


void
initree()
{
	register struct btree **tpp, *tp;
	register int i;

	for (tp = &(tree[0]), tpp = &(treep[0]), i = TREEZ; --i >= 0;)
	    *tpp++ = tp++;
}

int
cmpsave(int n)
{
	register int award;

	if (n < 2) return (0);
	for (n++, award = 0; (n >>= 1) > 0; award++);
	return (award);
}

void
field(char *s, int k)
/* 
 * Fill field[nfields] for the current command argument s.
 * k is non-zero iff this is the default and only field so far.
 */
{
	register struct field *p;
	register d;
	register i;

	p = &fields[nfields];
	d = 0;
	for (; *s!=0; s++) {
		switch (*s) {
		case '\0':
			return;

		case 'b':
			p->bflg[k]++;
			break;

		case 'd':
			p->ignore = dict;
			modflg = 1;
			break;

		case 'f':
			p->code = fold;
			modflg = 1;
			break;

		case 'i':
			p->ignore = nonprint;
			modflg = 1;
			break;

		case 'c':
			cflg = 1;
			continue;

		case 'm':
			mflg = 1;
			continue;

		case 'M':
			month_init();
			p->fcmp = MON;
			p->bflg[0]++;
			break;

		case 'n':
			p->fcmp = NUM;
			p->bflg[0]++;
			break;

		case 't':
			i=mbtowc(&tabchar, s+1, MB_CUR_MAX);
			if (i>0) s+=i;
			continue;

		case 'r':
			p->rflg = -1;
			continue;

		case 'u':
			uflg = 1;
			continue;

		case 'y':
			if ( *++s )
				if (isdigit(*s))
#ifdef pdp11
					{
					longtryfor = ((long) number(&s)) * 1024L;
					if(longtryfor > MAXUNSIGNED) tryfor = (unsigned) MAXUNSIGNED;
					else tryfor = (unsigned) longtryfor;
					}
#else
					tryfor = number(&s) * 1024;
#endif
				else {
					usage();
					exit(1);
				}
			else {
				--s;
				tryfor = MAXMEM;
			}
			continue;

		case 'z':	/* depricated by use of libmapmalloc */
#if 0
			/* we don't want NOISE */
			fprintf(stderr, gettext(
			"sort: warning: -z is no longer supported. "
			"sort automatically allocates buffers large enough "
				"to hold the longest lines.\n"));
#endif
			return;

		case '.':
			if(p->m[k] == -1)	/* -m.n with m missing */
				p->m[k] = 0;
			d = &fields[0].n[0]-&fields[0].m[0];
			if (*++s == 0) {
				--s;
				p->m[k+d] = 0;
				continue;
			}

		default:
			if (isdigit(*s))
				p->m[k+d] = number(&s);
			else {
				usage();
				exit(1);
			}
		}
		compare = cmp;
	}
}

int
number(char **ppa)
/* 
 * Parse an integer at *ppa of a command argument, advance ppa past
 * the number, return the integer value.
 */
{
	register int n;
	register char *pa;

	pa = *ppa;
	n = 0;
	while (isdigit(*pa)) {
		n = n*10 + *pa - '0';
		*ppa = pa++;
	}
	return (n);
}

#define qsexc(p,q) t= *p;*p= *q;*q=t
#define qstexc(p,q,r) t= *p;*p= *r;*r= *q;*q=t

qksort(wchar_t **a, wchar_t **l)
{
	register wchar_t **i, **j;
	register wchar_t **lp, **hp;
	wchar_t **k;
	int c, delta;
	wchar_t *t;
	unsigned n;


start:
	if((n=l-a) <= 1)
		return;

	n /= 2;
	if (n >= MTHRESH) {
		lp = a + n;
		i = lp - 1;
		j = lp + 1;
		delta = 0;
		c = (*compare)(*lp, *i);
		if (c < 0) --delta;
		else if (c > 0) ++delta;
		c = (*compare)(*lp, *j);
		if (c < 0) --delta;
		else if (c > 0) ++delta;
		if ((delta /= 2) && (c = (*compare)(*i, *j)))
		    if (c > 0) n -= delta;
		    else       n += delta;
	}
	hp = lp = a+n;
	i = a;
	j = l-1;


	for(;;) {
		if(i < lp) {
			if((c = (*compare)(*i, *lp)) == 0) {
				--lp;
				qsexc(i, lp);
				continue;
			}
			if(c < 0) {
				++i;
				continue;
			}
		}

loop:
		if(j > hp) {
			if((c = (*compare)(*hp, *j)) == 0) {
				++hp;
				qsexc(hp, j);
				goto loop;
			}
			if(c > 0) {
				if(i == lp) {
					++hp;
					qstexc(i, hp, j);
					i = ++lp;
					goto loop;
				}
				qsexc(i, j);
				--j;
				++i;
				continue;
			}
			--j;
			goto loop;
		}


		if(i == lp) {
			if(uflg)
				for(k=lp; k<hp;) **k++ = 0;
			if(lp-a >= l-hp) {
				qksort(hp+1, l);
				l = lp;
			} else {
				qksort(a, lp);
				a = hp+1;
			}
			goto start;
		}


		--lp;
		qstexc(j, lp, i);
		j = --hp;
	}
}


month_init()
{
#define	MAX_MON_LEN	20	/* Max. # of chars of month names. */
	char	time_buf[MAX_MON_LEN*MB_LEN_MAX];
	wchar_t	time_wbuf[MAX_MON_LEN];
	int	i;

	for (i=0; i<12; i++){
		ct.tm_mon = i;
		ascftime(time_buf, "%b", &ct);
		mbstowcs(time_wbuf, time_buf, MAX_MON_LEN);
		months[i]=wsdup(time_wbuf);
	}
}


month(s)
wchar_t *s;
{
	register wchar_t *t, *u;
	register i;

	for (i=0; i<12; i++) {
		for (t=s, u=months[i]; fold(*t++)==fold(*u++); )
			if (*u==0)
				return (i);
	}
	return (-1);
}

rderror(s)
char *s;
{
	if (s == 0)
		diag1(gettext("sort: read error on stdin: "), errno);
	else
		diag2(gettext("sort: read error on %s: "), s, errno);
	term();
}

wterror(format)
char *format;
{
	/* gettext has already been applied to format when wterror is invoked */
	diag1(format, errno);
	term();
}

grow_core(size,cursize)
	unsigned size, cursize;
{
	unsigned newsize;
	/*The variable below and its associated code was written so this would work on */
	/*pdp11s.  It works on the vax & 3b20 also. */
	u_long longnewsize;

	longnewsize = (u_long) size + (u_long) cursize;
	if (longnewsize < MINMEM)
		longnewsize = MINMEM;
	else
	if (longnewsize > MAXMEM)
		longnewsize = MAXMEM;
	newsize = (unsigned) longnewsize;
	for (; ((char *)lspace+newsize) <= (char *)lspace; newsize >>= 1);
	if (longnewsize > (u_long) (maxbrk - lspace) * (u_long) sizeof(int *))
		newsize = (maxbrk - lspace) * sizeof(int *);
	if (newsize <= cursize)
		return(0);
	if ( brk((char *) lspace + newsize) != 0)
		return(0);
	return(newsize - cursize);
}

/* One of the three functions is used as an "ignore" function. */
int	zero(wchar_t w){ return (0); }
int	nonprint(wchar_t w){ return (!iswprint(w)); }
int	dict(wchar_t w){ return (!(iswalnum(w)||iswspace(w))); }

/* Either function is used as "code" function. */
wchar_t	fold(wchar_t w){ return (iswlower(w)?towupper(w):w); }
wchar_t nofold(wchar_t w){ return (w); }

initdecpnt()
/* Load the decimal point for this locale. */
{
	char *mbdp=localeconv()->decimal_point;
	if(mbtowc(&decpnt, mbdp, MB_CUR_MAX)<1) decpnt=L'.';
}

void warning()
{
	fprintf(stderr, gettext(
		"sort: warning: missing NEWLINE added at EOF\n"));
}

void usage()
{
	fprintf(stderr, gettext(
		"sort: invalid use of command line options\n"));
}

/*
 *  Use private copy of fputws which doesn't call fflush
 *  on every invocation, as the libw version does.  When libw fputws 
 *  is fixed, remove this private copy.
 */
int
fputws(const wchar_t *ptr, FILE *iop)
{
	register wchar_t *ptr0 = (wchar_t *)ptr;

	for ( ; *ptr; ptr++) { /* putwc till NULL */
		if (putwc(*ptr, iop) == EOF)
			return (EOF);
	}
	return (ptr - ptr0);
}

