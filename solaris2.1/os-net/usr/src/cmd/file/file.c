/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)file.c	1.14	92/08/05 SMI"	/* SVr4.0 1.17.1.15	*/

/*	Copyright (c) 1987, 1988 Microsoft Corporation	*/
/*	  All Rights Reserved	*/

/*	This Module contains Proprietary Information of Microsoft  */
/*	Corporation and should be treated as Confidential.	   */

#include	<ctype.h>
#include	<unistd.h>
#include	<fcntl.h>
#include	<signal.h>
#include	<stdio.h>
#include	<libelf.h>
#include        <stdlib.h>
#include        <limits.h>
#include        <locale.h>
#include	<wctype.h>
#include	<sys/param.h>
#include	<sys/types.h>
#include	<sys/mkdev.h>
#include	<sys/stat.h>
#include        <sys/elf.h>
#include        <sys/procfs.h>

/*
**	Types
*/

#define	BYTE	0
#define	SHORT	2
#define	LONG	4
#define	STR	8

/*
**	Opcodes
*/

#define	EQ	0
#define	GT	1
#define	LT	2
#define	STRC	3	/* string compare */
#define	ANY	4
#define AND	5
#define NSET	6	/* True if bit is not set */
#define	SUB	64	/* or'ed in, SUBstitution string, 
			 * for example %ld, %s, %lo 
			 * mask: with bit 6 on, used to locate print formats 
			 */
/*
**	Misc
*/

#define BUFSZ	128
#define	FBSZ	512
#define	reg	register

/* Assembly language comment char */
#ifdef pdp11
#define ASCOMCHAR '/'
#else
#define ASCOMCHAR '#'
#endif
/*
**	Structure of magic file entry
*/

struct	entry	{
	char	e_level;	/* 0 or 1 */
	long	e_off;		/* in bytes */
	char	e_type;		/* BYTE, SHORT, LONG, STR */
	char	e_opcode;	/* EQ, GT, LT, ANY, AND, NSET */
	union	{
		long	num;
		char	*str;
	}	e_value;
	char	*e_str;
};

typedef	struct entry	Entry;

char	fbuf[FBSZ];
char	*mfile = "/etc/magic";
						/* Fortran */
char	*fort[] = {
	"function","subroutine","common","dimension","block","integer",
	"real","data","double",0};
char	*asc[] = {
	"sys","mov","tst","clr","jmp",0};
						/* C Language */
char	*c[] = {
	"int","char","float","double","short","long","unsigned","register",
	"static","struct","extern", 0};
						/* Assembly Language */
char	*as[] = {
	"globl","byte","even","text","data","bss","comm",0};
char	*strchr();
char	*strcpy();

/* start for MB env */
wchar_t wchar;
int     length;
int     IS_ascii;
int     Max;
/* end for MB env */
int     i = 0;
int	fbsz;
int	ifd;
int	tret;
int	hflg = 0;
void	exit();
extern int stat(), lstat();
extern int errno;
extern char *sys_errlist[];
Elf	*elf;

#define	prf(x)	printf("%s:%s", x, strlen(x)>6 ? "\t" : "\t\t");

main(argc, argv)
int  argc;
char **argv;
{
	reg	char	*p;
	reg	int	ch;
	reg	FILE	*fl;
	reg	int	cflg = 0, eflg = 0, fflg = 0;
	auto	char	ap[BUFSZ];
	extern	int	optind;
	extern	char	*optarg;

	(void)setlocale(LC_ALL, "");
#if !defined(TEXT_DOMAIN)	/* Should be defined by cc -D */
#define TEXT_DOMAIN "SYS_TEST"	/* Use this only if it weren't */
#endif
	(void) textdomain(TEXT_DOMAIN);

	while((ch = getopt(argc, argv, "chf:m:")) != EOF)
	switch(ch) {
	case 'c':
		cflg++;
		break;

	case 'f':
		fflg++;
		if ((fl = fopen(optarg, "r")) == NULL) {
			fprintf(stderr, 
				gettext("cannot open %s\n"), optarg);
			goto use;
		}
		break;

	case 'm':
		mfile = optarg;
		break;

	case 'h':
		hflg++;
		break;

	case '?':
		eflg++;
		break;
	}
	if(!cflg && !fflg && (eflg || optind == argc)) {
use:
		fprintf(stderr,
		 gettext("usage: file [-c] [-h] [-f ffile] [-m mfile] file...\n"));
		exit(2);
	}
	if(mkmtab(mfile, cflg) == -1)
		exit(2);
	if(cflg) {
		prtmtab();
		exit(0);
	}
	for(; fflg || optind < argc; optind += !fflg) {
		reg	int	l;

		if(fflg) {
			if((p = fgets(ap, BUFSZ, fl)) == NULL) {
				fflg = 0;
				optind--;
				continue;
			}
			l = strlen(p);
			if(l > 0)
				p[l - 1] = '\0';
		} else
			p = argv[optind];
		prf(p);				/* print "file_name:<tab>" */

		tret=type(p);
		if(ifd)
			close(ifd);
	}
	if (tret != 0) {
		exit(tret);
	}
	return (0);
}

type(file)
char	*file;
{
	int	j,nl;
	int	cc;
	char	ch;
	char	buf[BUFSIZ];
	struct	stat	mbuf;
	int	(*statf)() = hflg ? lstat : stat;
	int	i = 0;

	ifd = -1;
	if ((*statf)(file, &mbuf) < 0) {
		if (statf == lstat || lstat(file, &mbuf) < 0) {
			printf(gettext("cannot open: %s\n"), 
				sys_errlist[errno]);
			return(1);
		}
	}
	switch (mbuf.st_mode & S_IFMT) {
	case S_IFCHR:
		printf(gettext("character"));
		goto spcl;

	case S_IFDIR:
		printf(gettext("directory\n"));
		return(0);

	case S_IFIFO:
		printf(gettext("fifo\n"));
		return(0);

 	case S_IFNAM:
			switch (mbuf.st_rdev) {
			case S_INSEM:
       	                 	printf(gettext("Xenix semaphore\n"));
       	                 	return(0);
			case S_INSHD:
       	                 	printf(gettext("Xenix shared memory handle\n"));
       	                 	return(0);
			default:
       	              	   	printf(gettext("unknown Xenix name special file\n"));
       	               	  	return(0);
			}

	case S_IFLNK:
		if ((cc = readlink(file, buf, BUFSIZ)) < 0) {
			printf(gettext("readlink error: %s\n"), 
				sys_errlist[errno]);
			return(1);
		}
		buf[cc] = '\0';
		printf(gettext("symbolic link to %s\n"),buf);
		return(0); 

	case S_IFBLK:
		printf(gettext("block"));
					/* major and minor, see sys/mkdev.h */
spcl:
		printf(gettext(" special (%d/%d)\n"), 
		  major(mbuf.st_rdev), minor(mbuf.st_rdev));
		return(0);
	}

	if (elf_version(EV_CURRENT) == EV_NONE) {
		printf(gettext("libelf is out of date\n"));
		return(1);
	}

	ifd = open(file, O_RDONLY);
	if(ifd < 0) {
		printf(gettext("cannot open: %s\n"), sys_errlist[errno]);
		return(1);
	}

	if ((fbsz = read(ifd, fbuf, FBSZ)) == -1) {
		printf(gettext("cannot read: %s\n"), sys_errlist[errno]);
		return(1);
	}
	if(fbsz == 0) {
		printf(gettext("empty file\n"));
		goto out;
	}
	if(sccs()) {	/* look for "1hddddd" where d is a digit */
		printf("sccs \n");
		goto out;
	}
	if (fbuf[0] == '#' && fbuf[1] == '!' && shellscript(fbuf+2, &mbuf))
		return;

	switch(ckmtab(fbuf,fbsz,0)){ /* ChecK against Magic Table entries */
		case -1:             /* Error */
			exit(2);
		case 0:              /* Not magic */
			break;
		default:             /* Switch is magic index */

			/*  
			 * ckmtab recognizes file type,
			 * check if it is PostScript.
			 * if not, check if elf or a.out
			 */
        		if (fbuf[0] == '%' && fbuf[1] == '!') {
				putchar('\n');
                		goto out;
			} else {

			/*
		 	 * Check that the file is executable (dynamic
			 * objects must be executable to be exec'ed,
			 * shared objects need not be, but by convention
			 * should be executable).
		 	 */
				elf_or_aout(ifd);
				putchar('\n');
				goto out;
			}
	}
	if(ccom() == 0)
		goto notc;
	while(fbuf[i] == '#') {
		j = i;
		while(fbuf[i++] != '\n') {
			if(i - j > 255) {
				printf(gettext("data\n")); 
				goto out;
			}
			if(i >= fbsz)
				goto notc;
		}
		if(ccom() == 0)
			goto notc;
	}
check:
	if(lookup(c) == 1) {
		while((ch = fbuf[i++]) != ';' && ch != '{')
			if(i >= fbsz)
				goto notc;
		printf(gettext("c program text"));
		goto outa;
	}
	nl = 0;
	while(fbuf[i] != '(') {
		if(fbuf[i] <= 0)
			goto notas;
		if(fbuf[i] == ';'){
			i++; 
			goto check; 
		}
		if(fbuf[i++] == '\n')
			if(nl++ > 6)goto notc;
		if(i >= fbsz)goto notc;
	}
	while(fbuf[i] != ')') {
		if(fbuf[i++] == '\n')
			if(nl++ > 6)
				goto notc;
		if(i >= fbsz)
			goto notc;
	}
	while(fbuf[i] != '{') {
		if(fbuf[i++] == '\n')
			if(nl++ > 6)
				goto notc;
		if(i >= fbsz)
			goto notc;
	}
	printf(gettext("c program text"));
	goto outa;
notc:
	i = 0;
	while(fbuf[i] == 'c' || fbuf[i] == '#') {
		while(fbuf[i++] != '\n')
			if(i >= fbsz)
				goto notfort;
	}
	if(lookup(fort) == 1){
		printf(gettext("fortran program text"));
		goto outa;
	}
notfort:
	i = 0;
	if(ascom() == 0)
		goto notas;
	j = i-1;
	if(fbuf[i] == '.') {
		i++;
		if(lookup(as) == 1){
			printf(gettext("assembler program text")); 
			goto outa;
		}
		else if(j != -1 && fbuf[j] == '\n' && isalpha(fbuf[j+2])){
			printf(gettext("[nt]roff, tbl, or eqn input text"));
			goto outa;
		}
	}
	while(lookup(asc) == 0) {
		if(ascom() == 0)
			goto notas;
		while(fbuf[i] != '\n' && fbuf[i++] != ':')
			if(i >= fbsz)
				goto notas;
		while(fbuf[i] == '\n' || fbuf[i] == ' ' || fbuf[i] == '\t')
			if(i++ >= fbsz)
				goto notas;
		j = i - 1;
		if(fbuf[i] == '.'){
			i++;
			if(lookup(as) == 1) {
				printf(gettext("assembler program text")); 
				goto outa; 
			}
			else if(fbuf[j] == '\n' && isalpha(fbuf[j+2])) {
				printf(gettext("[nt]roff, tbl, or eqn input text"));
				goto outa;
			}
		}
	}
	printf(gettext("assembler program text"));
	goto outa;
notas:
	/* start modification for multibyte env */	
	IS_ascii = 1;
        if (fbsz < FBSZ)
                Max = fbsz;
        else
                Max = FBSZ - MB_LEN_MAX; /* prevent cut of wchar read */
        /* end modification for multibyte env */

	for(i=0; i < Max; )
		if(fbuf[i]&0200) {
			IS_ascii = 0;
			if (fbuf[0]=='\100' && fbuf[1]=='\357') {
				printf(gettext("troff output\n"));
				goto out;
			}
		/* start modification for multibyte env */
			if ((length=mbtowc(&wchar, &fbuf[i],MB_LEN_MAX)) <= 0
			    || !iswprint(wchar)){
				printf(gettext("data\n")); 
				goto out; 
			}
			i += length;
		}
		else
			i++;
	i = fbsz;
		/* end modification for multibyte env */
	if (mbuf.st_mode&(S_IXUSR|S_IXGRP|S_IXOTH))
		printf(gettext("commands text"));
	else if(english(fbuf, fbsz))
		printf(gettext("English text"));
	else if(IS_ascii)
		printf(gettext("ascii text"));
	else 
		printf(gettext("text")); /* for multibyte env */
outa:
	/* 
	 * This code is to make sure that no MB char is cut in half
	 * while still being used.
	 */
	fbsz = (fbsz < FBSZ ? fbsz : fbsz - MB_CUR_MAX + 1);
	while(i < fbsz){
		if (isascii(fbuf[i])){
			i++;
			continue;
		}
		else {
			if ((length=mbtowc(&wchar, &fbuf[i],MB_LEN_MAX)) <= 0
		        	|| !iswprint(wchar)){
			printf(gettext(" with garbage\n"));
			goto out;
			}
			i = i + length;
		}
	}
	printf("\n");
out:
	return(0);
}

elf_or_aout(ifd)
int	ifd;
{
	Elf *	elf;

	/*
	 * Get the files elf descriptor and process it as an elf or
	 * a.out (4.x) file.
	 */

	elf = elf_begin(ifd, ELF_C_READ, (Elf *)0);
	switch (elf_kind(elf)) {
		case ELF_K_AR :
			(void) printf(gettext("\
, not a dynamic executable or shared object\n"));
			break;
		case ELF_K_COFF:
			(void) printf(gettext("\
, unsupported or unknown file type\n"));
			break;
		case ELF_K_ELF:
			elf_check(ifd, elf); 
			break;
		default:
			/*
			 * This is either an unknown file or an aout format
			 * At this time, we don't print dynamic/stripped
			 * info. on a.out or non-Elf binaries.
			 */
			break;
		}
		(void) elf_end(elf);
}

static int
elf_check(int ifd, Elf * elf)
{
        Elf32_Ehdr *    ehdr;
        Elf32_Phdr *    phdr;
	Elf32_Shdr *	shdr;
        int             dynamic, stripped, cnt;

	/*
	 * verify information in file header
	 */
	if ((ehdr = elf32_getehdr(elf)) == (Elf32_Ehdr *)0) {
		(void) fprintf(stderr, gettext("can't read ELF header\n"));
		return (1);
	}

	if (core()) 	/* check for core file */
		return(0);

	/*
	 * check type
	 */
	if ((ehdr->e_type != ET_EXEC) && (ehdr->e_type != ET_DYN))
		return (1);
 
	/*
	 * read program header and check for dynamic section
	 */
	if ((phdr = elf32_getphdr(elf)) == (Elf32_Phdr *)0) {
		(void) fprintf(stderr, gettext("can't read program header\n"));
		return (1);
	}
 
	for (dynamic = 0, cnt = 0; cnt < (int)ehdr->e_phnum; cnt++) {
		if (phdr->p_type == PT_DYNAMIC) {
			dynamic = 1;
			break;
		}
		phdr = (Elf32_Phdr *)((unsigned long)phdr + ehdr->e_phentsize);
	}
	if (dynamic) 
		printf(gettext(", dynamically linked"));
	else
		printf(gettext(", statically linked"));
	
	is_stripped(ifd);
}

/*	is_stripped prints information on whether the executable has not been 
	stripped. */
is_stripped(ifd)
int	ifd;
{
	Elf32_Ehdr      *ehdr;
	Elf32_Shdr      *shdr;
	int             i;
	int		flag;
 
	/*
		read the Elf Header structure at the top of the file
	*/
	if (lseek(ifd, 0, SEEK_SET) == -1)
		return (1);
 
	ehdr = (Elf32_Ehdr *) malloc (sizeof (Elf32_Ehdr));
	if (read (ifd, (char *) ehdr, sizeof (Elf32_Ehdr)) == -1)
		return (1);
 
	/*
		If the Symbol Table exists, the executable file has not
		been stripped.
	*/
	flag = 0;
	if (ehdr->e_shnum > 0) {
		if (lseek(ifd, ehdr->e_shoff, SEEK_SET) == -1)
			return (1);
 
		for (i = 1; i <= (int) ehdr->e_shnum; i++){
			shdr = (Elf32_Shdr *) malloc (sizeof (Elf32_Shdr));
			if (read(ifd, (char *) shdr, sizeof (Elf32_Shdr)) ==
-1)
				return (1);
 
			if (shdr->sh_type == SHT_SYMTAB) {
				flag = 1;
				break;
			}
		}

		if (flag)
			printf(gettext(", not stripped"));
		else
			printf(gettext(", stripped"));
	}
}


long
atolo(s)			/* determine read format and get e_value.num */
reg	char	*s;
{
	reg	char	*fmt = "%ld";
	auto	long	j = 0L;

	if(*s == '0') {
		s++;
		if(*s == 'x') {
			s++;
			fmt = "%lx";
		} else
			fmt = "%lo";
	}
	sscanf(s, fmt, &j);
	return(j);
}

lookup(tab)
reg	char **tab;
{
	reg	char	r;
	reg	int	k,j,l;

	while(fbuf[i] == ' ' || fbuf[i] == '\t' || fbuf[i] == '\n')
		i++;
	for(j=0; tab[j] != 0; j++) {
		l = 0;
		for(k=i; ((r=tab[j][l++]) == fbuf[k] && r != '\0');k++);
		if(r == '\0')
			if(fbuf[k] == ' ' || fbuf[k] == '\n' || fbuf[k] == '\t'
			    || fbuf[k] == '{' || fbuf[k] == '/') {
				i=k;
				return(1);
			}
	}
	return(0);
}

ccom()
{
	reg	char	cc;

	while((cc = fbuf[i]) == ' ' || cc == '\t' || cc == '\n')
		if(i++ >= fbsz)
			return(0);
	if(fbuf[i] == '/' && fbuf[i+1] == '*') {
		i += 2;
		while(fbuf[i] != '*' || fbuf[i+1] != '/') {
			if(fbuf[i] == '\\')
				i += 2;
			else
				i++;
			if(i >= fbsz)
				return(0);
		}
		if((i += 2) >= fbsz)
			return(0);
	}
	if(fbuf[i] == '\n')
		if(ccom() == 0)
			return(0);
	return(1);
}

ascom()
{
	while(fbuf[i] == ASCOMCHAR) {
		i++;
		while(fbuf[i++] != '\n')
			if(i >= fbsz)
				return(0);
		while(fbuf[i] == '\n')
			if(i++ >= fbsz)
				return(0);
	}
	return(1);
}

sccs() 
{				/* look for "1hddddd" where d is a digit */
	reg int j;

	if(fbuf[0] == 1 && fbuf[1] == 'h') {
		for(j=2; j<=6; j++) {
			if(isdigit(fbuf[j]))  
				continue;
			else  
				return(0);
		}
	} else {
		return(0);
	}
	return(1);
}

english (bp, n)
char *bp;
int  n;
{
#	define NASC 128		/* number of ascii char ?? */
	reg	int	j, vow, freq, rare;
	reg	int	badpun = 0, punct = 0;
	auto	int	ct[NASC];

	if (n<50)
		return(0); /* no point in statistics on squibs */
	for(j=0; j<NASC; j++)
		ct[j]=0;
	for(j=0; j<n; j++)
	{
#ifdef __STDC__
		if (bp[j]<NASC)
#endif
    		 ct[bp[j]|040]++;
		switch (bp[j])
		{
		case '.': 
		case ',': 
		case ')': 
		case '%':
		case ';': 
		case ':': 
		case '?':
			punct++;
			if(j < n-1 && bp[j+1] != ' ' && bp[j+1] != '\n')
				badpun++;
		}
	}
	if (badpun*5 > punct)
		return(0);
	vow = ct['a'] + ct['e'] + ct['i'] + ct['o'] + ct['u'];
	freq = ct['e'] + ct['t'] + ct['a'] + ct['i'] + ct['o'] + ct['n'];
	rare = ct['v'] + ct['j'] + ct['k'] + ct['q'] + ct['x'] + ct['z'];
	if(2*ct[';'] > ct['e'])
		return(0);
	if((ct['>']+ct['<']+ct['/'])>ct['e'])
		return(0);	/* shell file test */
	return (vow*5 >= n-ct[' '] && freq >= 10*rare);
}

/*
 * If it's a core file, print out the name of the file that dumped core.
 */
core()
{
	register int inx;
	unsigned phsize;
	prpsinfo_t *pr;
	Elf32_Phdr *phdr;
	Elf32_Ehdr *ehdr;
	Elf32_Nhdr *nhdr;

	if ((ehdr = (Elf32_Ehdr *)fbuf) == (Elf32_Ehdr *)0)
		return(1);
	if (ehdr->e_type != ET_CORE)
		return (0);
	phsize = ehdr->e_phentsize * ehdr->e_phnum;
	phdr = (Elf32_Phdr *) malloc((size_t)phsize);
	(void) lseek(ifd, (off_t)ehdr->e_phoff, SEEK_SET);
	(void) read (ifd, phdr, phsize);
	for (inx = 0; inx < (int)ehdr->e_phnum; inx++) {
		if (phdr->p_type == PT_NOTE) {
			nhdr = (Elf32_Nhdr *) malloc(sizeof (Elf32_Nhdr));
			if (nhdr == (Elf32_Nhdr *)NULL) {
				fprintf(stderr, gettext("malloc: no memory\n"));
				exit(1);
			}
			(void) read (ifd, nhdr, sizeof (Elf32_Nhdr));
			/*
			 * Note: the ABI states that n_namesz
			 * must be rounded up to a 4 byte
			 * boundary.
			 */
			(void) lseek(ifd, ((off_t)phdr->p_offset +
			    sizeof (Elf32_Nhdr) +
			    ((nhdr->n_namesz + 0x03) & ~0x3)),
			    SEEK_SET);
			pr = (prpsinfo_t *) malloc(sizeof (prpsinfo_t));
			if (pr == (prpsinfo_t *)NULL) {
				fprintf(stderr, gettext("malloc: no memory\n"));
				exit(1);
			}
			read (ifd, pr, sizeof (prpsinfo_t));
			printf(gettext(", from '%s'"), pr->pr_fname);
			break;
		} else {
			phdr += ehdr->e_phentsize;
		}
	}
	return (1);
}

shellscript(buf, sb)
	char buf[];
	struct stat *sb;
{
	register char *tp;
	char *cp, *xp;

	cp = strchr(buf, '\n');
	if (cp == 0 || cp - fbuf > fbsz)
		return (0);
	for (tp = buf; tp != cp && isspace(*tp); tp++)
		if (!isascii(*tp))
			return (0);
	for (xp = tp; tp != cp && !isspace(*tp); tp++)
		if (!isascii(*tp))
			return (0);
	if (tp == xp)
		return (0);
	if (sb->st_mode & S_ISUID)
		printf("set-uid ");
	if (sb->st_mode & S_ISGID)
		printf("set-gid ");
	if (strncmp(xp, "/bin/sh", tp-xp) == 0)
		xp = "shell";
	else if (strncmp(xp, "/bin/csh", tp-xp) == 0)
		xp = "c-shell";
	else
		*tp = '\0';
	printf(gettext("executable %s script\n"), xp);
	return (1);
}


