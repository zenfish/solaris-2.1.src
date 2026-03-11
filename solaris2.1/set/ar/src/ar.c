/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)ar.c	6.13 of 23 Apr 1992"
#ident	"@(#)ar:common/ar.c	1.5"
/* ar: UNIX Archive Maintainer */


#include <stdio.h>
#include <sys/param.h>
#include <ar.h>
#include <errno.h>
#include "rel_common.h"

#ifndef	UID_NOBODY
#define UID_NOBODY	60001
#endif

#ifndef GID_NOBODY
#define GID_NOBODY	60001
#endif

#ifdef __STDC__
#include <stdlib.h>
#else
char *malloc();
char *calloc();
char *realloc();
#endif

#include "libelf.h"

#include <signal.h>
#include <sys/stat.h>
#include <errno.h>
#include <string.h>
#include <fcntl.h>
#include "sgs.h"

#ifdef BROWSER
#include "sbfocus_enter.h"
#endif

#ifdef __STDC__
#include <time.h>
#include <locale.h>
#endif

#define	SUID	04000
#define	SGID	02000
#define	ROWN	0400
#define	WOWN	0200
#define	XOWN	0100
#define	RGRP	040
#define	WGRP	020
#define	XGRP	010
#define	ROTH	04
#define	WOTH	02
#define	XOTH	01
#define	STXT	01000

#define FLAG(ch)	(flg[ch - 'a'])
#define CHUNK		500
#define SYMCHUNK	1000
#define SNAME		16
#define ROUNDUP(x)	(((x) + 1) & ~1)

#define LONGDIRNAME	"//              "
#define SYMDIRNAME	"/               "	/* symbol directory filename */
#define FORMAT		"%-16s%-12ld%-6u%-6u%-8o%-10ld%-2s"
#define DATESIZE	60	 /*  sizeof (struct ar_hdr)  */

static	struct stat	stbuf;

static	char	ptr_index[SNAME];	/* holds the string that corresponds */
					/* to the filename's index in table  */

#ifdef BROWSER
extern  Sbld_rec   sb_data = {0,0};	/* holds information needed */
                                      /* by sbfocus_symbol and sbfocus_close */
#endif

typedef struct arfile ARFILE;

struct arfile
{
	char	ar_name[SNAME];		/* info from archive member header */
	long	ar_date;
	int	ar_uid;
	int	ar_gid;
	unsigned long	ar_mode;
	long	ar_size;
	char    *longname;
	char    *rawname;
	long	offset;
	char	*pathname;
	char	*contents;
	ARFILE	*next;
};

static long	nsyms, *symlist;
static long	sym_tab_size, long_tab_size;
static long	*sym_ptr;
static long	*nextsym = NULL;
static int	syms_left = 0;


static ARFILE	*listhead, *listend;

static FILE	*outfile;
static int	fd;		/* opened archive file descriptor */

static Elf	*elf, *arf;

static char	flg[26];	/* a-z option flags */
static char	**namv;		/* start of file names in argv arguments */
static char	*arnam;		/* archive file name from command line */
static char	*ponam;		/* positioning file name for a,b,i options */
static char	*gfile;		/* file name returned by match() */
static char	*str_base,	/* start of string table for names */
		*str_top;	/* pointer to next available location */

static char	*str_base1,
		*str_top1;
static	int	longnames = 0;	/* of of member files with names > 16 chars */

static int	signum[] = {SIGHUP, SIGINT, SIGQUIT, 0};
static int	namc;		/* count of file names in namv */
static int	modified;
static int	Vflag=0;

static	int	m1[] = { 1, ROWN, 'r', '-' };
static	int	m2[] = { 1, WOWN, 'w', '-' };
static	int	m3[] = { 2, SUID, 's', XOWN, 'x', '-' };
static	int	m4[] = { 1, RGRP, 'r', '-' };
static	int	m5[] = { 1, WGRP, 'w', '-' };
static	int	m6[] = { 2, SGID, 's', XGRP, 'x', '-' };
static	int	m7[] = { 1, ROTH, 'r', '-' };
static	int	m8[] = { 1, WOTH, 'w', '-' };
static	int	m9[] = { 2, STXT, 't', XOTH, 'x', '-' };

static	int	*m[] = { m1, m2, m3, m4, m5, m6, m7, m8, m9};

static	int	notfound(),	qcmd(),
		rcmd(),		dcmd(),		xcmd(),
		pcmd(),		mcmd(),		tcmd();

static	void	setcom(),	usage(),	sigexit(),	
		cleanup(),	movefil(),	 mesg(),		
		ar_select(),	mksymtab(),	getaf(),
		savename(),	writefile(),	search_sym_tab(),
		sputl(),	writesymtab(),	mklong_tab();

static	char	*trim(),	*match(),	*trimslash();

static	ARFILE	*getfile(),	*newfile();

static	FILE	*stats();
static  int	(*comfun)();	/* ptr to key operation: [rdxtpmq]cmd */

extern	char	*tempnam(),	*ctime();
extern	long	time(), lseek();
extern	void	exit(),		free();
extern  int	creat(),	write(),	close(),
		access(),	unlink(),	stat(),
		read();

#ifdef BROWSER
extern  void    sbfocus_symbol();
extern  void    sbfocus_close();
static  void    sbrowser_search_stab();
#endif

main(argc, argv)
	int argc;
	char **argv;
{
	register int i;
	register char *cp;
	int argv_len=0;

	for (i = 0; signum[i]; i++)
		if (signal(signum[i], SIG_IGN) != SIG_IGN)
			(void) signal(signum[i], sigexit);

	if (argc < 2)
		usage();

	cp = argv[1];
	argv_len = strlen(argv[1]);

	if (*cp == '-')	/* skip a '-', make ar more like other commands */
		cp++;
	for (; *cp;) {
		switch (*cp)
		{
		case 'v': /* verbose */
		case 'u': /* update: change archive dependent on file dates */
		case 'a': /* position after named archive member file */
		case 'b': /* position before named archive member file */
		case 'c': /* supress messages */
		case 'i': /* position before named archive member: same as b */
		case 's': /* force symbol table regeneration */
			flg[*cp - 'a']++;
			cp++;
			continue;
		case 'r':
			/* key operation:
			 * replace or add files to the archive
			 */
			setcom(rcmd);
			flg[*cp - 'a']++;
			cp++;
			continue;
		case 'd':
			/* key operation:
			 * delete files from the archive
			 */
			setcom(dcmd);
			flg[*cp - 'a']++;
			cp++;
			continue;
		case 'x':
			/* key operation:
			 * extract files from the archive
			 */
			setcom(xcmd);
			flg[*cp - 'a']++;
			cp++;
			continue;
		case 't':
			/* key operation:
			 * print table of contents
			 */
			setcom(tcmd);
			flg[*cp - 'a']++;
			cp++;
			continue;
		case 'p':
			/* key operation:
			 * print files in the archive
			 */
			setcom(pcmd);
			flg[*cp - 'a']++;
			cp++;
			continue;
		case 'm':
			/* key operation:
			 * move files to end of the archive
			 * or as indicated by position flag
			 */
			setcom(mcmd);
			flg[*cp - 'a']++;
			cp++;
			continue;
		case 'q':
			/* key operation:
			 * quickly append files to end of the archive
			 */
			setcom(qcmd);
			flg[*cp - 'a']++;
			cp++;
			continue;
		case 'V':
			/* print version information.
			 * adjust command line access accounting 
			 */
			(void) fprintf(stdout, "%sar: %s %s\n"
				,SGS, CPL_PKG, CPL_REL);
			if (argv_len <= 2 && argc-Vflag > 2) {
				argv_len = strlen(argv[2+Vflag]);
				cp = argv[2+Vflag];
				if ( *cp == '-')
					cp++;
				Vflag++;	/* how many -V options */
				}
			else
				usage();
			continue;
		default:
			(void) fprintf(stderr, "%sar: bad option `%c'\n"
				,SGS, *cp);
			usage();
		}
	}
	
	if (argc - Vflag < 3)
		usage();

	if (FLAG('i'))
		FLAG('b')++;
	if (FLAG('a') || FLAG('b')) {
		ponam = trim(argv[2+Vflag]);
		argv++;
		argc--;
		if (argc-Vflag < 3)
			usage();
	}

	arnam = argv[2+Vflag];
	namv = argv + 3 + Vflag;
	namc = argc - (3 + Vflag);

	if (comfun == 0) {
		if ( !( FLAG('d') || FLAG('r') || FLAG('q') || FLAG('t')
				|| FLAG('p') || FLAG('m') || FLAG('x') ) )
		{
			(void) fprintf(stderr,
				"%sar: one of [drqtpmx] must be specified\n"
				,SGS);
			exit(1);
		}
	}

	modified = FLAG('s');
	getaf(); 

	if ( (fd == -1) && (FLAG('d') || FLAG('t') || FLAG('p')
			|| FLAG('m') || FLAG('x') || 
				(FLAG('r') && (FLAG('a') || FLAG('i') || 
				FLAG('b') ) ) )   ) 
	{
		(void) fprintf(stderr,"%sar: archive, %s, not found\n"
			,SGS, arnam);
		exit(1);
	}

	(*comfun)();
#ifdef BROWSER
	sb_data.fd = NULL;
	sb_data.failed = 0;
#endif
	if (modified)	/* make archive symbol table */
		writefile();
	(void) close(fd);
#ifdef BROWSER
	sbfocus_close(&sb_data);
#endif
	return(notfound());
}

/* Set the function to be called to do the key operation.
 * Check that only one key is indicated.
 */
static void
setcom(fun)
	int (*fun)();
{
	if (comfun != 0) {
		(void) fprintf(stderr, "%sar: only one of [drqtpmx] allowed\n"
			,SGS);
		exit(1);
	}
	comfun = fun;
}

static	int
rcmd()
{
	register FILE *f;
	register ARFILE *fileptr;
	register ARFILE	*abifile = NULL;
	register ARFILE	*backptr = NULL;
	ARFILE	*endptr;
	ARFILE	*moved_files;
	ARFILE  *prev_entry, *new_listhead, *new_listend; 
	int	deleted;

	new_listhead  = NULL;
	new_listend   = NULL;
	prev_entry    = NULL;

	for ( fileptr = getfile(); fileptr; fileptr = getfile()) {
		deleted = 0;
		if ( !abifile && ponam && strcmp(fileptr->longname,ponam) == 0)
			abifile = fileptr;
		else if ( !abifile )
			backptr = fileptr;

		if (namc == 0 || match(fileptr->longname) != NULL ) {
			f = stats( gfile );	/* gfile is set by match */
			if (f == NULL) {
				if (namc)
					(void) fprintf(stderr,
						"%sar: cannot open %s\n"
						,SGS, gfile);
				mesg('c', gfile);
			}
			else {
			    if (FLAG('u') && stbuf.st_mtime <= fileptr->ar_date)
			    {
				(void) fclose(f);
				continue;
			    }
			    mesg('r', fileptr->longname);
			    movefil( fileptr );
			    free( fileptr->contents );
			    if ((fileptr->contents
				= (char *)malloc(ROUNDUP( stbuf.st_size )))
			        == NULL)
			    {
				(void) fprintf( stderr, 
				"%sar: cannot malloc space\n",SGS);
				exit(1);
			    }
			    if (fread(fileptr->contents,sizeof(char),
						stbuf.st_size,f)
				!= stbuf.st_size)
			    {
				(void)fprintf( stderr,"%sar: cannot read %s\n",
						SGS,fileptr->longname);
				exit(1);
			    }
			    if ( fileptr->pathname != NULL)
				free(fileptr->pathname);
			    if ((fileptr->pathname
				= (char*)malloc(strlen(gfile) * sizeof(char*)))
				== NULL)
			    {
				(void) fprintf( stderr, 
					"%sar: cannot malloc space\n",SGS);
				exit(1);
			    }

			    (void) strcpy(fileptr->pathname, gfile);
			    fileptr->offset = 0;
			    (void) fclose(f);

			    if (ponam && (abifile != fileptr)) {
				deleted = 1;
				/* remove from archive list */
			    	if (prev_entry != NULL)
				    prev_entry->next = NULL;
				else
				    listhead = NULL;
			    	    listend = prev_entry;

				/* add to moved list */
				if (new_listhead == NULL)
				    new_listhead = fileptr;
			    	else
				    new_listend->next = fileptr;
			    	new_listend = fileptr;
			    }
			    modified++;
			}
		}
		else
			mesg( 'c', fileptr->longname);

		if (deleted)
		    	deleted = 0;
		else
			prev_entry = fileptr;
	}

	endptr = listend;
	cleanup();
	if (ponam && endptr && 
		((moved_files = endptr->next) || new_listhead))
	{
		if (!abifile) {
			(void) fprintf( stderr, 
			"%sar: posname, %s, not found\n",SGS, ponam);
			exit(2);
		}
		endptr->next = NULL;

		/* link new/moved files into archive entry list... 
		 * 1: prepend newlist to moved/appended list
		 */
		if (new_listhead) {
		    if (!moved_files)
			listend = new_listend;

		    new_listend->next = moved_files;
		    moved_files = new_listhead;
		}
		/* 2: insert at appropriate position... */
		if (FLAG('b'))
			abifile = backptr;

		if (abifile) {
			listend->next = abifile->next;
			abifile->next = moved_files;
		}
		else {
			listend->next = listhead;
			listhead = moved_files;
		}
		listend = endptr;
	}
	else if (ponam && !abifile)
		(void) fprintf(stderr, 
			"%sar: posname, %s, not found\n",SGS,ponam );
	return(0);
}

static	int
dcmd()
{
	register ARFILE	*fptr;
	register ARFILE *backptr = NULL;

	for( fptr = getfile(); fptr; fptr = getfile()) {
		if (match( fptr->longname) != NULL) {
			mesg('d', fptr->longname);
			if (backptr == NULL)
				listhead = NULL;
			else {
				backptr->next = NULL;
				listend = backptr;
			}
			modified = 1;
		}
		else {
			mesg('c', fptr->longname);
			backptr = fptr;
		}
	}
	return(0);
}

static	int
xcmd()
{
	register int f;
	register ARFILE *next;
	int	rawname = 0;

	for( next = getfile(); next; next = getfile()) {

	    if ((strcmp(next->longname, "") == 0) &&
	        (strcmp(next->rawname, "") !=0))
	         rawname = 1;

	    if (namc == 0 || match( next->longname) != NULL || 
	        match( next->rawname) != NULL) {
		 if (rawname)
			f = creat( next->rawname, (mode_t)next->ar_mode & 0777);
		 else
			f = creat( next->longname, (mode_t)next->ar_mode & 0777);
		 if (f < 0) {
		    	if (rawname) {
		    		(void) fprintf(stderr ,
					"%sar: %s: cannot create file\n" ,
					SGS,next->rawname);
		    		mesg('c', next->rawname);
			}
		    	else {
		    		(void) fprintf(stderr ,
					"%sar: %s: cannot create file\n" ,
					SGS,next->longname);
		    		mesg('c', next->longname);
			}
		}
		else {
			if (rawname) {
		    		mesg( 'x', next->rawname);
		    		if ( write(f,next->contents,(unsigned)
					next->ar_size ) != next->ar_size) {
					(void) fprintf( stderr ,
						"%sar: %s: cannot write\n" ,
						SGS,next->rawname);
					exit(1);
		    		}
			}
			else {
		    		mesg( 'x', next->longname);
		    		if ( write(f,next->contents,(unsigned)
					next->ar_size ) != next->ar_size) {
					(void) fprintf( stderr ,
						"%sar: %s: cannot write\n" ,
						SGS,next->longname);
					exit(1);
		    		}
			}
		    	(void) close(f);
		}
	    }
	    rawname = 0;
	} /* for */
	return(0);
}

static	int
pcmd()
{
	register ARFILE	*next;

	for( next = getfile(); next; next = getfile()) {
		if (namc == 0 || match( next->longname) != NULL) {
		    if (FLAG('v')) {
			(void) fprintf(stdout, "\n<%s>\n\n", next->longname);
			(void) fflush(stdout);
		    }
		    (void)fwrite(next->contents,sizeof(char)
			,next->ar_size,stdout);
		}
	}
	return(0);
}

static	int
mcmd()
{
	register ARFILE	*fileptr;
	register ARFILE	*abifile = NULL;
	register ARFILE	*tmphead = NULL;
	register ARFILE	*tmpend = NULL;
	ARFILE	*backptr1 = NULL;
	ARFILE	*backptr2 = NULL;

	for( fileptr = getfile(); fileptr; fileptr = getfile() ) {
		if (match( fileptr->longname) != NULL) {
			mesg( 'm', fileptr->longname);
			if ( tmphead )
				tmpend->next = fileptr;
			else
				tmphead = fileptr;
			tmpend = fileptr;

			if (backptr1) {
				listend = backptr1;
				listend->next = NULL;
			}
			else
				listhead = NULL;
			continue;
		}
		mesg( 'c', fileptr->longname);
		backptr1 = fileptr;
		if ( ponam && !abifile )
		{
			if ( strcmp( fileptr->longname, ponam ) == 0)
				abifile = fileptr;
			else
				backptr2 = fileptr;
		}
	}

	if ( !tmphead )
		return(1);

	if ( !ponam )
		listend->next = tmphead;
	else {
		if ( !abifile ) {
			(void) fprintf( stderr, 
			"%sar: posname, %s, not found\n",SGS, ponam );
			exit(2);
		}
		if (FLAG('b'))
			abifile = backptr2;

		if (abifile) {
			tmpend->next = abifile->next;
			abifile->next = tmphead;
		}
		else {
			tmphead->next = listhead;
			listhead = tmphead;
		}
	}
	modified++;
	return(0);
}

static	int
tcmd()
{
	register ARFILE	*next;
	register int	**mp;
#ifdef __STDC__
	char   buf[DATESIZE];
#else
	register char	*cp;
#endif

	for( next = getfile(); next; next = getfile() ) {
		if (namc == 0 || match( next->longname) != NULL 
		    || match( next->rawname) != NULL) {
			if (FLAG('v')) {
				for (mp = &m[0]; mp < &m[9];)
					ar_select(*mp++, next->ar_mode);

				(void) fprintf(stdout, "%6d/%6d", next->ar_uid 
					,next->ar_gid);
				(void) fprintf(stdout, "%7ld", next->ar_size);
#ifdef __STDC__
				(void)setlocale(LC_TIME, "");
				if ( (strftime(buf,DATESIZE,"%b %d %H:%M %Y"
					,localtime( &(next->ar_date) )) )
				    == 0 ) 
				{
				    (void) fprintf(stderr
			,"%sar: don't have enough space to store the date\n"
			,SGS);
				    exit(1);
				}
				(void) fprintf(stdout, " %s ", buf);	
#else
				cp = ctime( &(next->ar_date));
				(void) fprintf(stdout," %-12.12s %-4.4s ",
						cp+4, cp + 20);
#endif
			}
			if ((strcmp(next->longname, "") == 0) &&
			    (strcmp(next->rawname, "") !=0))
				(void) fprintf(stdout, "%s\n", trim(next->rawname));
			else
				(void) fprintf(stdout, "%s\n", trim(next->longname));
		}
	} /* for */
	return(0);
}

static	int
qcmd()
{
	register ARFILE *fptr;

	if (FLAG('a') || FLAG('b')) {
		(void) fprintf(stderr, "%sar: abi not allowed with q\n",SGS);
		exit(1);
	}
	for ( fptr = getfile(); fptr; fptr = getfile())
		;
	cleanup();
	return(0);
}

static void
getaf()
{
	Elf_Cmd cmd;

	if (elf_version(EV_CURRENT) == EV_NONE) {
		(void) fprintf(stderr, "%sar: libelf.a out of date\n",SGS);
		exit(1);
	}

	if ( (fd  = open(arnam, O_RDONLY)) == -1) {
		return; /* archive does not exist yet, may have to create one*/
	}
	
	cmd = ELF_C_READ;
	arf = elf_begin(fd, cmd, (Elf *)0);

	if (elf_kind(arf) != ELF_K_AR){
		(void) fprintf(stderr, "%sar: %s not in archive format\n"
			,SGS, arnam);
		if (FLAG('a') || FLAG('b'))
		    (void) fprintf(stderr
		    ,"%sar: %s taken as mandatory 'posname' with keys 'abi'\n"
		    ,SGS,ponam);
		exit(1);
	}
	
}

static	ARFILE *
getfile()
{
	Elf_Arhdr *mem_header;
	register ARFILE	*file;
	char	*tmp_rawname, *file_rawname;
	int	len;
	if ( fd == -1 )
		return( NULL ); /* the archive doesn't exist */

	if ( (elf = elf_begin(fd, ELF_C_READ, arf) ) == 0 )
		return( NULL );  /* the archive is empty or have hit the end */

 	if ( ( mem_header = elf_getarhdr(elf) ) == NULL) {
		(void) fprintf( stderr, 
			"%sar: %s: malformed archive (at %ld)\n",
			SGS, arnam, elf_getbase(elf) );
		exit(1);
        }

	/* zip past special members like the symbol and string table members */
	
	while ( strncmp(mem_header->ar_name,"/",1) == 0 ||
		strncmp(mem_header->ar_name,"//",2) == 0 ) 
	{
		(void) elf_next(elf);
		(void) elf_end(elf);
		if ((elf = elf_begin(fd, ELF_C_READ, arf)) == 0)
			return( NULL );
			/* the archive is empty or have hit the end */
		if ( (mem_header = elf_getarhdr(elf) ) == NULL) {
			(void) fprintf( stderr, 
				"%sar: %s: malformed archive (at %ld)\n"
				,SGS, arnam, elf_getbase(elf) );
			exit(0);
		}
	}

	file = newfile();
	(void) strncpy( file->ar_name, mem_header->ar_name, SNAME );

	if ((file->longname
	    = (char *)malloc( strlen(mem_header->ar_name) * sizeof(char *) ))
	    == NULL)
	{
		(void) fprintf( stderr, "%sar: cannot malloc space\n",SGS);
		exit(1);
	}
	(void) strcpy( file->longname, mem_header->ar_name);
	if ((file->rawname
	    = (char *)malloc( strlen(mem_header->ar_rawname) * sizeof(char *) ))
	    == NULL)
	{
		(void) fprintf( stderr, "%sar: cannot malloc space\n",SGS);
		exit(1);
	}
	tmp_rawname = mem_header->ar_rawname;
	file_rawname = file->rawname;
	while (!isspace(*tmp_rawname) && ((*file_rawname = *tmp_rawname) 
	       != '\0')) {
		file_rawname++;
		tmp_rawname++;
	}
	if (!(*tmp_rawname == '\0'))
		*file_rawname = '\0';
	file->ar_date = mem_header->ar_date;
	file->ar_uid  = mem_header->ar_uid;
	file->ar_gid  = mem_header->ar_gid;
	file->ar_mode = (unsigned long) mem_header->ar_mode;
	file->ar_size = mem_header->ar_size;
	file->offset = elf_getbase(elf); 

	/* reverse logic */
	if ( !(FLAG('t') && !FLAG('s')) ) {
		if ((file->contents
		    = (char *)malloc( ROUNDUP( file->ar_size )))
		    == NULL)
		{
			(void) fprintf( stderr, "%sar: cannot malloc space\n"
				,SGS);
			exit(1);
		}

		if ( lseek(fd, file->offset, 0) != file->offset ) {
			(void) fprintf( stderr, "%sar: cannot lseek\n",SGS);
			exit(1);
		}

		if ( read(fd,file->contents,(unsigned)ROUNDUP(file->ar_size ))
		    == -1)
		{
			(void) fprintf( stderr, 
				"%sar: %s: cannot read\n",SGS, arnam);
			exit(1);
		}
	}
	(void) elf_next(elf);
	(void) elf_end(elf);
	return (file);
}

static	ARFILE *
newfile()
{
	static ARFILE	*buffer =  NULL;
	static int	count = 0;
	register ARFILE	*fileptr;

	if (count == 0) {
		if ((buffer = (ARFILE *) calloc( CHUNK, sizeof( ARFILE )))
		    == NULL)
		{
			(void) fprintf( stderr, "%sar: cannot calloc space\n"
				,SGS);
			exit(1);
		}
		count = CHUNK;
	}
	count--;
	fileptr = buffer++;

	if (listhead)
		listend->next = fileptr;
	else
		listhead = fileptr;
	listend = fileptr;
	return( fileptr );
}

static void
usage()
{
	(void) fprintf(stderr, "usage: ar [-V] key[vcs] [posname] archive file [name] ...\n\t where key is one of the following: r[uabi], m[abi], d, q, t, p, x\n" );
	exit(1);
}

/*ARGSUSED0*/
static void
sigexit(i)
int i;
{
	if (outfile)
		(void) unlink( arnam );
	exit(100);
}

/* tells the user which of the listed files were not found in the archive */

static int
notfound()
{
	register int i, n;

	n = 0;
	for (i = 0; i < namc; i++)
		if (namv[i]) {
			(void) fprintf(stderr, 
				"%sar: %s not found\n",SGS, namv[i]);
			n++;
		}
	return (n);
}


/* puts the file which was in the list in the linked list */

static void
cleanup()
{
	register int i;
	register FILE	*f;
	register ARFILE	*fileptr;

	for (i = 0; i < namc; i++) {
		if (namv[i] == 0)
			continue;
		mesg('a', namv[i] );
		f = stats( namv[i] );
		if (f == NULL)
			(void) fprintf(stderr, 
				"%sar: %s cannot open\n",SGS,namv[i]);
		else {
			fileptr = newfile();
			/* if short name */
			(void) strcpy( fileptr->ar_name, trim( namv[i] ));

			if ( (fileptr->longname
			    = (char *)malloc(strlen(trim(namv[i]))
						* sizeof(char *)))
			    == NULL)
			{
                                (void)fprintf(stderr,"cannot malloc space\n");
				exit(1);
			}	

			(void) strcpy( fileptr->longname,  trim(namv[i]) );

			if ( (fileptr->pathname
			    = (char*)malloc(strlen(namv[i]) * sizeof(char *)))
			    == NULL)
			 {
                                (void)fprintf(stderr,"cannot malloc space\n");
				exit(1);
			}

			(void) strcpy( fileptr->pathname,  namv[i] );

			movefil( fileptr );
			if ( (fileptr->contents
			    = (char *)malloc( ROUNDUP( stbuf.st_size )))
			    == NULL)
			{
				(void)fprintf(stderr,"cannot malloc space\n");
				exit(1);
			}
			if ( fread(fileptr->contents,sizeof(char)
						,stbuf.st_size,f)
			    != stbuf.st_size )
			{
				(void) fprintf( stderr 
					,"%sar: %s: cannot read\n"
					,SGS,fileptr->longname);
				exit(1);
			} 
			(void) fclose(f);
			modified++;
			namv[i] = 0;
		}
	}
}

/*
* insert the file 'file' into the temporary file
*/

static void
movefil( fileptr )
	register ARFILE *fileptr;
{
	fileptr->ar_size = stbuf.st_size;
	fileptr->ar_date = stbuf.st_mtime;

	if ((unsigned short) stbuf.st_uid > 60000 )
		fileptr->ar_uid = UID_NOBODY;
	else
		fileptr->ar_uid = stbuf.st_uid;

	if ((unsigned short) stbuf.st_gid > 60000 )
		fileptr->ar_uid = GID_NOBODY;
	else
		fileptr->ar_gid = stbuf.st_gid;

	fileptr->ar_mode = stbuf.st_mode;
}

static FILE *
stats( file )
	register char *file;
{
	register FILE *f;

	f = fopen(file, "r");
	if (f == NULL)
		return(f);
	if (stat(file, &stbuf) < 0) {
		(void) fclose(f);
		return(NULL);
	}
	return (f);
}

static char *
match( file )
	register char	*file;
{
	register int i;

	for (i = 0; i < namc; i++) {
		if (namv[i] == 0)
			continue;
		if (strcmp(trim(namv[i]), file) == 0) {
			gfile = namv[i];
			file = namv[i];
			namv[i] = 0;
			return (file);
		}
	}
	return (NULL);
}

static void
mesg(c, file)
	int	c;
	char	*file;
{
	if (FLAG('v'))
		if (c != 'c' || FLAG('v') > 1)
			(void) fprintf(stdout, "%c - %s\n", c, file);
}

static char *
trimslash(s)
	char *s;
{
	static char buf[SNAME];

	(void)strncpy(buf, trim(s), SNAME - 2);
	buf[SNAME - 2] = '\0';
	return (strcat(buf, "/"));
}

static char *
trim(s)
	char *s;
{
	register char *p1, *p2;

	for (p1 = s; *p1; p1++)
		;
	while (p1 > s) {
		if (*--p1 != '/')
			break;
		*p1 = 0;
	}
	p2 = s;
	for (p1 = s; *p1; p1++)
		if (*p1 == '/')
			p2 = p1 + 1;
	return (p2);
}

static void
ar_select(pairp, mode)
	int	*pairp;
	unsigned long	mode;
{
	register int n, *ap;

	ap = pairp;
	n = *ap++;
	while (--n >= 0 && (mode & *ap++) == 0)
		ap++;
	(void) putchar(*ap);
}

static void
mksymtab()
{
	register ARFILE	*fptr;
	long	mem_offset = 0;

	Elf32_Ehdr *ehdr;
	Elf_Scn	*scn;
	Elf32_Shdr *shdr;
	int newfd;
	long  currentloc, computedloc, newloc;

	Elf_Data   *data;
	char       *sbshstr;
	char       *sbshstrtp;
	int        sbstabsect = -1;
	int        sbstabstrsect = -1;
	
	newfd = 0;
	for( fptr = listhead; fptr; fptr = fptr->next ) {

		/* determine if file is coming from the archive or not */
		if ( (fptr->offset > 0) && (fptr->pathname == NULL) ) {
			currentloc = lseek(fd, 0, 1);
			if (currentloc < 0)
				fprintf(stderr
					,"%sar: lseek(current) errno=%d\n"
					,SGS, errno);
			newloc = lseek(fd, fptr->offset - 60, 0);
			if (newloc < 0)
				fprintf(stderr
					,"%sar: lseek(f->offset) errno=%d\n"
					,SGS, errno);
			if ( newloc != fptr->offset-60 ) 
			{
				fprintf(stderr,"%sar: Problem seeking\n", SGS);
				fprintf(stderr
			,"%sar: currentloc %d intendedloc %d resultingloc %d\n"
			,SGS, currentloc, fptr->offset-60, newloc);
				fprintf(stderr
			,"%sar: ar_name '%s' longname '%s'\n",SGS
			,(fptr->ar_name) ? fptr->ar_name : ""
			,(fptr->longname) ? fptr->longname : "");
				exit(1);
			}
			if (elf_rand(arf, newloc) == 0)
			{
				(void)fprintf(stderr
	,"%sar: internal or system error; archive file has been scribbled\n"
	,SGS);
				exit(1);
			}
			if ((elf = elf_begin(fd, ELF_C_READ, arf)) == 0)
			{
				(void) fprintf(stderr
		,"%sar: archive is corrupted/possible end-of-archive\n", SGS);
				(void) fprintf(stderr
		,"%sar: can not find member'%s' at offset 0x%x\n", SGS
		,(fptr->ar_name)? fptr->ar_name : "???"
		,fptr->offset-60  );
				break;
			}
		}
		else if ( (fptr->offset == 0) && (fptr->pathname != NULL) )
		{
			if ( (newfd  = open(fptr->pathname, O_RDONLY)) == -1)
			{
				(void)fprintf(stderr,"%sar: cannot open %s\n"
					,SGS, fptr->pathname);
				exit(1);
			}

			if ((elf = elf_begin(newfd, ELF_C_READ, (Elf *)0)) == 0)
			{
				(void) fprintf(stderr
					,"%sar: cannot elf_begin()\n", SGS);
			}
			if (elf_kind(elf) == ELF_K_AR)
			{
				(void) fprintf(stderr
	,"%sar: %s is in archive format - embedded archives are not allowed\n"
	,SGS,fptr->pathname);
				exit(1);
			}
		}
		else
		{
			(void) fprintf(stderr
,"%sar: internal error - cannot tell whether file is included in archive or not\n"
,SGS);
			exit(1);
		}
		if ((ehdr = elf32_getehdr(elf)) != 0) {
			scn = elf_getscn(elf, ehdr->e_shstrndx);
			data = 0;
			data = elf_getdata(scn, data);
			if (data->d_size == 0) {
				(void)fprintf(stderr,
					      "ar: No data in section header table.\n");
				continue;
			}
			sbshstr = (char *)data->d_buf;

			/* loop through sections to find symbol table */
			scn = 0;
			while( (scn = elf_nextscn(elf,scn)) != 0) {
				shdr = elf32_getshdr(scn);
				if ( shdr->sh_type == SHT_SYMTAB)
				    search_sym_tab(elf,shdr,scn,mem_offset);
#ifdef BROWSER
				if (shdr->sh_name != 0) {
					sbshstrtp = (char *)((int)sbshstr + shdr->sh_name);
					if (strcmp(sbshstrtp, ".stab") == 0) {
						sbstabsect = elf_ndxscn(scn);
					} else if (strcmp(sbshstrtp, ".stabstr") == 0) {
						sbstabstrsect = elf_ndxscn(scn);
					}
				}
#endif
			}
#ifdef BROWSER
			if (sbstabsect != -1 || sbstabstrsect != -1) {
				(void)sbrowser_search_stab(newfd, 
							   ehdr, 
							   sbstabsect, 
							   sbstabstrsect);
				sbstabsect = -1;
				sbstabstrsect = -1;
			}
#endif
		}
		mem_offset += sizeof(struct ar_hdr) + ROUNDUP(fptr->ar_size);
		(void) elf_end(elf);
		if (newfd)
			(void) close(newfd);
			
	} /* for */
}

static void
writesymtab( tf )
	register FILE	*tf;
{
	long	offset;
	char	buf1[sizeof( struct ar_hdr ) + 1];
	char	buf11[sizeof( struct ar_hdr ) + 1];
	register char	*buf2, *bptr;
	int	i, j;
	long	*ptr;

	/*
	 * patch up archive pointers and write the symbol entries
	 */
	if ((str_top - str_base) & 01)	/* round up string table */
		*str_top++ = '\0';
	sym_tab_size = (nsyms +1) * 4 + sizeof(char) * (str_top -str_base);
	offset = (nsyms + 1) * 4 + sizeof(char) * (str_top - str_base)
		+ sizeof(struct ar_hdr) + SARMAG;

	(void) sprintf(buf1, FORMAT, SYMDIRNAME, time(0), (unsigned)0
		,(unsigned)0, (unsigned)0, (long)sym_tab_size, ARFMAG);

	if (longnames)
		offset += long_tab_size + sizeof(struct ar_hdr);
	
	if ( strlen(buf1) != sizeof(struct ar_hdr)) {
		(void) fprintf(stderr,	
			"%sar: internal header generation error\n",SGS);
		exit(1);
	}

	if ( (buf2 = (char *)malloc( 4 * (nsyms + 1))) == NULL) {
		(void) fprintf(stderr
 		    ,"%sar: cannot get space for number of symbols\n", SGS);
		(void) fprintf(stderr
 		    ,"%sar: diagnosis: ERRNO=%d\n", SGS, errno);
		exit(1);
	}
	sputl(nsyms, buf2);
	bptr = buf2 + 4;

	for (i = 0, j = SYMCHUNK, ptr = symlist; i < nsyms; i++, j--, ptr++) {
		if ( !j ) {
			j = SYMCHUNK;
			ptr = (long *) *ptr;
		}
		*ptr += offset;
		sputl( *ptr, bptr );
		bptr += 4;
	}
	(void) fwrite( buf1, 1, sizeof(struct ar_hdr), tf );
	(void) fwrite( buf2, 1, (nsyms  + 1) * 4, tf );
	(void) fwrite(str_base, 1,  sizeof(char) * (str_top - str_base), tf);
}

static void
savename(symbol)
	char    *symbol;
{
	static int str_length = BUFSIZ * 5;
	register char *p, *s;
	register unsigned int i;
	int diff;

	diff = 0;
	if (str_base == (char *)0) {
		/* no space allocated yet */
		if ((str_base = (char *)malloc((unsigned)str_length))
		    == NULL)
		{
			(void) fprintf(stderr,
				"%sar: %s cannot get string table space\n",
				SGS, arnam);
			(void) fprintf(stderr,
				"%sar: diagnosis: ERRNO=%d\n", SGS, errno);
			exit(1);
		}
		str_top = str_base;
	}

	p = str_top;
	str_top += strlen(symbol) + 1;

	if (str_top > str_base + str_length) {
		char *old_base = str_base;

		str_length += BUFSIZ * 2;
		if ((str_base = (char*)realloc(str_base, str_length)) == NULL)
		{
			(void) fprintf(stderr
				,"%sar: %s cannot grow string table\n"
				,SGS,arnam);
				exit(1);
		}
		/*
		 * Re-adjust other pointers
		 */
		diff = str_base - old_base;
		p += diff;
	}
	for (i = 0, s = symbol;
		i < strlen(symbol) && *s != '\0'; i++)
	{
		*p++ = *s++;
	}
	*p++ = '\0';
	str_top = p;
}

static void
savelongname(fptr)
	ARFILE	*fptr;
{
	static int str_length = BUFSIZ * 5;
	register char *p, *s;
	register unsigned int i;
	int diff;
	static int bytes_used;
	int index;
	char	ptr_index1[SNAME-1];

	diff = 0;
	if (str_base1 == (char *)0) {
		/* no space allocated yet */
		if ((str_base1 = (char *)malloc((unsigned)str_length))
		    == NULL)
		{
			(void) fprintf(stderr
				,"%sar: %s cannot get string table space\n",
				SGS, arnam);
			(void) fprintf(stderr
				,"%sar: diagnosis: ERRNO=%d\n", SGS, errno);
			exit(1);
                }
                str_top1 = str_base1;
	}

	p = str_top1;
	str_top1 += strlen(fptr->longname) + 2;

	index = bytes_used;
	(void) sprintf(ptr_index1, "%d", index); /* holds digits */
	(void) sprintf(ptr_index, "%-16s", SYMDIRNAME);
	ptr_index[1] = '\0';
	(void) strcat(ptr_index,ptr_index1);
	(void) strcpy( fptr->ar_name, ptr_index);
	bytes_used += strlen(fptr->longname) + 2;

	if (str_top1 > str_base1 + str_length) {
		char *old_base = str_base1;

		str_length += BUFSIZ * 2;
		if ((str_base1 = (char *)realloc(str_base1, str_length))
		    == NULL)
		{
			(void) fprintf(stderr, 
				"%sar: %s cannot grow string table\n"
				,SGS,arnam);
			exit(1);
		}
		/*
		 * Re-adjust other pointers
		 */
		diff = str_base1 - old_base;
		p += diff;
	}
	for (i = 0, s = fptr->longname;
		i < strlen(fptr->longname) && *s != '\0'; i++)
	{
		*p++ = *s++;
	}
	*p++ = '/';
	*p++ = '\n';
	str_top1 = p;

	return;
}

static void
writefile()
{
	register ARFILE	*fptr;
	char		buf[ sizeof( struct ar_hdr ) + 1 ];
	char		buf11[sizeof( struct ar_hdr) + 1 ];
	register int 	i;
	int		new_archive;

	mklong_tab();
	mksymtab();

	for (i = 0; signum[i]; i++)
		/* started writing, cannot interrupt */
		(void) signal(signum[i], SIG_IGN);

	/* Is this a new archive? */
	if ( (access(arnam, 0) < 0)  && (errno == ENOENT)) {
	    new_archive = 1;
	    if ( !FLAG('c') ) {
		(void) fprintf( stderr, "%sar: creating %s\n", SGS, arnam );
	    }
	}
	else
	    new_archive = 0;

	if ((outfile = fopen( arnam, "w" )) == NULL) {
	    if (new_archive)
		(void)fprintf(stderr, "%sar: cannot create %s\n", SGS, arnam);
	    else
		(void)fprintf(stderr, "%sar: cannot write %s\n", SGS, arnam);
	    exit(1);
	}
	else if ( FLAG('v') )
	    (void) fprintf( stderr, "%sar: writing %s\n", SGS, arnam );

	(void) fwrite( ARMAG, sizeof(char), SARMAG, outfile );

	if ( nsyms )
		writesymtab( outfile ); 

	if (longnames) {
		(void)sprintf(buf11, FORMAT, LONGDIRNAME, time(0),
			(unsigned)0, (unsigned)0, (unsigned)0,
			(long)long_tab_size, ARFMAG);
		(void) fwrite(buf11, 1, sizeof(struct ar_hdr), outfile);
		(void) fwrite(str_base1, 1,
			sizeof(char) * (str_top1 - str_base1),outfile);
	}
	for ( fptr = listhead; fptr; fptr = fptr->next ) {
	   	if ( strlen(fptr->longname) <= (unsigned)SNAME-2)
			(void) sprintf( buf, FORMAT
			    ,trimslash( fptr->longname), fptr->ar_date
			    ,(unsigned)fptr->ar_uid, (unsigned)fptr->ar_gid
			    ,(unsigned)fptr->ar_mode, fptr->ar_size, ARFMAG );
	   	else
			(void) sprintf( buf, FORMAT, fptr->ar_name
			    ,fptr->ar_date, (unsigned)fptr->ar_uid
			    ,(unsigned)fptr->ar_gid, (unsigned)fptr->ar_mode
			    ,fptr->ar_size, ARFMAG );

		if (fptr->ar_size & 0x1)
			fptr->contents[ fptr->ar_size ] = '\n';

		(void) fwrite( buf, sizeof( struct ar_hdr ), 1, outfile );
		(void) fwrite( fptr->contents, ROUNDUP( fptr->ar_size ), 1,
			outfile );
	}
	if (ferror( outfile )) {
		(void) fprintf(stderr,"%sar: cannot write archive\n",SGS);
		(void) unlink( arnam );
		exit(2);
	}
	(void) fclose( outfile );
}

static void
mklong_tab()
{
	ARFILE  *fptr;
	for ( fptr = listhead; fptr; fptr = fptr->next ) {
		if ( strlen(fptr->longname) >= (unsigned)SNAME-1) {
			longnames++;
			savelongname(fptr);
			(void) strcpy( fptr->ar_name, ptr_index);
		}
	}
	if (longnames) {
		/* round up table that keeps the long filenames */
		if ((str_top1 - str_base1) & 01)
			*str_top1++ = '\0';
		long_tab_size = sizeof(char) * (str_top1 - str_base1);
	}
	return;
}

/* Put bytes in archive header in machine independent order.  */
static
void sputl(n,cp)
	long n;
	char *cp;
{
	*cp++ =n/(256*256*256);
	*cp++ =n/(256*256);
	*cp++ =n/(256);
	*cp++ =n&255;
}

#ifdef BROWSER
static 
void sbrowser_search_stab(fd,  ehdr, stabid, stabstrid)
        int        fd;
        Elf32_Ehdr *ehdr;
        int        stabid;
        int        stabstrid;
{
	Elf_Scn         *stab_scn;
	Elf_Scn         *stabstr_scn;
	Elf32_Shdr      *stab_sh;
	Elf32_Shdr      *stabstr_sh;
	Elf_Data        *data;
	struct nlist    *np;
	struct nlist    *stabtab;
	char            *cp;
	char            *p;
	char            *stabstrtab;
	char            *stabstroff;
	char		*symname;
	int             prevstabstrsz;
	int             nstab;

	/* use the .stab and stabstr section index to find the data buffer */
	if (stabid == -1) {
		(void)fprintf(stderr,
			      "ar: No data in stab table.\n");
		return;
	}
	stab_scn = elf_getscn(elf, (Elf32_Half)stabid);
	stab_sh = elf32_getshdr(stab_scn);
	nstab = stab_sh->sh_size / stab_sh->sh_entsize;
	if (stabstrid == -1) {
		(void)fprintf(stderr,
			      "ar: No data in stab string table.\n");
		return;
	}
	stabstr_scn = elf_getscn(elf, (Elf32_Half)stabstrid);
	stabstr_sh = elf32_getshdr(stabstr_scn);
	if (stabstr_sh->sh_size == 0) {
		(void)fprintf(stderr,
			      "ar: No data in stab string table.\n");
		return;
	}
	data = 0;
	data = elf_getdata(stabstr_scn, data);
	if (data->d_size == 0) {
		(void)fprintf(stderr,
			      "ar: No data in stab string table.\n");
		return;
	}
	stabstrtab = (char *)data->d_buf;
	data = 0;
	data = elf_getdata(stab_scn, data);
	if (data->d_size == 0) {
		(void)fprintf(stderr,
			      "ar: No data in stab table - size is 0\n");
		return;
	}
	stabtab = (struct nlist *)data->d_buf;
	stabstroff = stabstrtab;
	prevstabstrsz = 0;
	for (np = stabtab; np < &stabtab[nstab]; np++) {
		if (np->n_type == 0) {
			stabstroff += prevstabstrsz;
			prevstabstrsz = np->n_value;
		}
		symname = stabstroff + np->n_un.n_strx;
		if (np->n_type == 0x48) {
			sbfocus_symbol(&sb_data, arnam, "-a", symname);
		}
	}
}
#endif

static void
search_sym_tab(elf, shdr, scn, mem_offset)
	Elf *elf;
	Elf32_Shdr *shdr;
	Elf_Scn *scn;
	long mem_offset;
{
	Elf_Data 	*str_data, *sym_data; /* string table, symbol table */
	Elf_Scn  	*str_scn;
	Elf32_Shdr	*str_shdr;
	int 		no_of_symbols, counter;
	char 		*symname;
	Elf32_Sym 	*p;
	int 		symbol_bind;
	unsigned int 	index;

	str_scn = elf_getscn(elf,shdr->sh_link); /* index for string table */
	str_shdr = elf32_getshdr(str_scn); /* section header for string table */

	if (shdr->sh_entsize)
		no_of_symbols = shdr->sh_size/shdr->sh_entsize;
	else {
		(void) fprintf(stderr
			,"%sar: Symbol table entry size is 0!\n", SGS);
		exit(1);
	}

	/* This test must happen before testing the string table. */
	if (no_of_symbols == 1)
		return;		/* no symbols; 0th symbol is the non-symbol */

	if (str_shdr->sh_type != SHT_STRTAB) {
		(void) fprintf(stderr,
			"ar: No string table for symbol names\n");
		return;
	}
	str_data = 0;
	if ((str_data = elf_getdata(str_scn,str_data)) == 0 ) {
		(void) fprintf(stderr,"ar: No data in string table\n");
		return;
	}
	if ( str_data->d_size == 0) {
		(void) fprintf(stderr
			,"ar: No data in string table - size is 0\n");
		return;
	}
	sym_data = 0;
	if ((sym_data = elf_getdata(scn, sym_data)) == NULL) {
		(void) fprintf(stderr,
			"%sar: libelf error: %s\n",SGS, elf_errmsg(-1) );
		return;
	}

	p = (Elf32_Sym *)sym_data->d_buf;
	p++; /* the first symbol table entry must be skipped */

	for (counter = 1; counter<(no_of_symbols); counter++, p++) {
		symbol_bind = ELF32_ST_BIND(p->st_info);
		index = p->st_name;
		symname = (char *)(str_data->d_buf) + index;

		if ( ((symbol_bind == STB_GLOBAL) || (symbol_bind == STB_WEAK))
			&& ( p->st_shndx != SHN_UNDEF)  )
		{
			if ( !syms_left ) {
				sym_ptr = (long *)malloc( (SYMCHUNK+1)
							*sizeof(long) );
				syms_left = SYMCHUNK;
				if ( nextsym )
					*nextsym = (long) sym_ptr;
				else
					symlist = sym_ptr;
				nextsym = sym_ptr;
			}
			sym_ptr = nextsym;
			nextsym++;
			syms_left--;
			nsyms++;
			*sym_ptr = mem_offset;
			savename(symname); /* put name in the archiver's */
					   /* symbol table string table */
		}
	}
}
