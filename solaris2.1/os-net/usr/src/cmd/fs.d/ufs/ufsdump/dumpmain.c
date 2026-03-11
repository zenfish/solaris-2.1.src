/*
 * Copyright (c) 1980 Regents of the University of California.
 * All rights reserved.  The Berkeley software License Agreement
 * specifies the terms and conditions for redistribution.
 */

#ident	"@(#)dumpmain.c	1.48	92/07/25 SMI" /* from UCB 5.5 10/21/86 */

#include "dump.h"
#ifndef USG
#include <sys/label.h>
#include <sys/audit.h>
#endif

int	notify = 0;		/* notify operator flag */
int	blockswritten = 0;	/* number of blocks written on current tape */
int	tapeno = 0;		/* current tape number */
int	density = 0;		/* density in bytes/0.1" */
int	tenthsperirg;		/* inter-record-gap in 0.1"'s */
int	ntrec = 0;		/* # tape blocks in each tape record */
int	cartridge = 0;		/* assume non-cartridge tape */
int	tracks;			/* # tracks on a cartridge tape */
int	diskette = 0;		/* assume not dumping to a diskette */
int	printsize;		/* just print the estimated size of the dump */
char	*host;
char	*mb();

void	audit_args();

main(argc, argv)
	int	argc;
	char	*argv[];
{
	char		*arg;
	int		bflag = 0, i, error = 0;
	float		fetapes = 0.0;
	register	struct	fstab	*dt;
	char		buf[MAXBSIZE];

#ifndef USG
	/*
	 * Put out an audit message to reflect the parameters passed
	 */
	audit_args(AU_ADMIN, argc, argv);
#endif
	time(&(spcl.c_date));

	tsize = 0;	/* no default size, detect EOT dynamically */
	if (arg = strrchr(argv[0], '/'))
		arg++;
	else
		arg = argv[0];
	if (*arg == 'r')
		tape = RTAPE;
	else
		tape = TAPE;
	disk = NULL;
	increm = NINCREM;
	if (TP_BSIZE / DEV_BSIZE == 0 || TP_BSIZE % DEV_BSIZE != 0) {
		msg("TP_BSIZE must be a multiple of DEV_BSIZE\n");
		dumpabort();
	}
	incno = '9';
	uflag = 0;
	arg = "u";
	if (argc > 1) {
		argv++;
		argc--;
		arg = *argv;
		if (*arg == '-')
			argc++;
	}
	while(*arg)
	switch (*arg++) {
	case 'w':
		lastdump('w');		/* tell us only what has to be done */
		exit(0);
		break;
	case 'W':			/* what to do */
		lastdump('W');		/* tell us the current state of what has been done */
		exit(0);		/* do nothing else */
		break;

	case 'f':			/* output file */
		if (argc > 1) {
			argv++;
			argc--;
			tape = *argv;
		}
		break;

	case 'd':			/* density, in bits per inch */
		if (argc > 1) {
			argv++;
			argc--;
			density = atoi(*argv) / 10;
			if (density <= 0) {
				msg("Density must be a positive integer\n");
				dumpabort();
			}
		}
		break;

	case 's':			/* tape size, feet */
		if (argc > 1) {
			argv++;
			argc--;
			tsize = atol(*argv);
			if (tsize < 0) {
				msg("Tape size must be a non-negative integer\n");
				dumpabort();
			}
		}
		break;

	case 't':			/* tracks */
		if (argc > 1) {
			argv++;
			argc--;
			tracks = atol(*argv);
		}
		break;

	case 'b':			/* blocks per tape write */
		if (argc > 1) {
			argv++;
			argc--;
			bflag++;
			ntrec = atol(*argv);
			if (ntrec <= 0 || (ntrec&1)) {
				msg("Block size must be a positive, even integer\n");
				dumpabort();
			}
			ntrec /= 2;
		}
		break;

	case 'c':			/* Tape is cart. not 9-track */
	case 'C':			/* 'C' to be consistent with 'D' */
		cartridge++;
		break;

	case '0':			/* dump level */
	case '1':
	case '2':
	case '3':
	case '4':
	case '5':
	case '6':
	case '7':
	case '8':
	case '9':
		incno = arg[-1];
		break;

	case 'u':			/* update /etc/dumpdates */
		uflag++;
		break;

	case 'n':			/* notify operators */
		notify++;
		break;

	case 'a':			/* create archive file */
		archive = 1;
		if (argc > 1) {
			argv++;
			argc--;
			archivefile = *argv;
		}
		break;

	case 'v':
		verify++;
		doingverify++;
		break;

	case 'D':
		diskette++;
		break;

	case 'l':
		autoload++;
		/* FALL THROUGH */

	case 'o':
		offline++;
		break;

	case 'S':
		printsize++;
		break;

	default:
		fprintf(stderr, "dump: bad key '%c%'\n", arg[-1]);
		Exit(X_ABORT);
	}
	if (argc > 1) {
		argv++;
		argc--;
		disk = *argv;
	}
	if (strcmp(tape, "-") == 0) {
		pipeout++;
		tape = "standard output";
	}
	if (disk == NULL) {
#ifdef USG
		fprintf(stderr,
	"Usage: ufsdump [0123456789fustdWwnDCcbavloS [argument]] filesystem\n");
#else
		fprintf(stderr,
	"Usage: dump [0123456789fustdWwnDCcbavloS [argument]] filesystem\n");
#endif
		Exit(X_ABORT);
	}
	if (cartridge && diskette) {
		error = 1;
		fprintf(stderr,
			"dump: cannot select both cartridge and diskette\n");
	}
	if (density && diskette) {
		error = 1;
		fprintf(stderr,
			"dump: cannot select density of diskette\n");
	}
	if (tracks && diskette) {
		error = 1;
		fprintf(stderr,
			"dump: cannot select number of tracks of diskette\n");
	}
	if (error) {
		Exit(X_ABORT);
	}

	/*
	 * Determine how to default tape size and density
	 *
	 *         	density				tape size
	 * 9-track	1600 bpi (160 bytes/.1")	2300 ft.
	 * 9-track	6250 bpi (625 bytes/.1")	2300 ft.
	 *
	 * Most Sun-2's came with 4 track (20MB) cartridge tape drives,
	 * while most other machines (Sun-3's and non-Sun's) come with
	 * 9 track (45MB) cartridge tape drives.  Some Sun-2's came with
	 * 9 track drives, but there is no way for the software to detect
	 * which drive type is installed.  Sigh...  We make the gross
	 * assumption that #ifdef mc68010 will test for a Sun-2.
	 *
 	 * cartridge	8000 bpi (100 bytes/.1")	425 * tracks ft.
	 */
	if (density == 0)
		density = cartridge ? 100 : 625;
	if (tracks == 0)
		tracks = 9;
	if (!bflag) {
		if (cartridge)
			ntrec = CARTRIDGETREC;
		else if (density >= 625)
			ntrec = HIGHDENSITYTREC;
		else
			ntrec = NTREC;
	}
	if (diskette) {
		/* if not already set, set diskette to default */
		if (strcmp(tape, TAPE) == 0)
			tape = DISKETTE;
		if (tsize == 0)
			tsize = DISKETTE_DSIZE / DEV_BSIZE / 2;
		tsize -= tsize % ntrec +  2 * ntrec;
	} else {
		tsize *= 12L*10L;
		if (cartridge)
			tsize *= tracks;
	}
	if (strchr(tape, ':')) {
		if (diskette) {
			fprintf(stderr,
				"dump: cannot do remote dump to diskette\n");
			Exit(X_ABORT);
		}
		host = tape;
		tape = strchr(host, ':');
		*tape++ = 0;
		if (rmthost() == 0)
			exit(X_ABORT);
	}
	setuid(getuid());	/* rmthost() is the only reason to be setuid */
	if (signal(SIGHUP, sighup) == SIG_IGN)
		signal(SIGHUP, SIG_IGN);
	if (signal(SIGTRAP, sigtrap) == SIG_IGN)
		signal(SIGTRAP, SIG_IGN);
	if (signal(SIGFPE, sigfpe) == SIG_IGN)
		signal(SIGFPE, SIG_IGN);
	if (signal(SIGBUS, sigbus) == SIG_IGN)
		signal(SIGBUS, SIG_IGN);
	if (signal(SIGSEGV, sigsegv) == SIG_IGN)
		signal(SIGSEGV, SIG_IGN);
	if (signal(SIGTERM, sigterm) == SIG_IGN)
		signal(SIGTERM, SIG_IGN);


	if (signal(SIGINT, interrupt) == SIG_IGN)
		signal(SIGINT, SIG_IGN);

	set_operators();	/* /etc/group snarfed */
	getfstab();		/* /etc/fstab snarfed */

	/*
	 *	disk can be either the full special file name,
	 *	the suffix of the special file name,
	 *	the special name missing the leading '/',
	 *	the file system name with or without the leading '/'.
	 */
	dt = fstabsearch(disk);
	if (dt != 0) {
		disk = rawname(dt->fs_spec);
		strncpy(spcl.c_dev, dt->fs_spec, NAMELEN);
		strncpy(spcl.c_filesys, dt->fs_file, NAMELEN);
	} else {
		strncpy(spcl.c_dev, disk, NAMELEN);
#ifdef PARTIAL
		/* check for partial filesystem dump */
		partial_check();
		dt = fstabsearch(disk);
		if (dt != 0) {
			disk = rawname(dt->fs_spec);
			strncpy(spcl.c_filesys,
				"a partial file system", NAMELEN);
		}
		else
#endif /* PARTIAL */
		strncpy(spcl.c_filesys, "an unlisted file system", NAMELEN);
	}
	strcpy(spcl.c_label, "none");
	gethostname(spcl.c_host, NAMELEN);
	spcl.c_level = incno - '0';
	getitime();		/* /etc/dumpdates snarfed */

	if (!printsize) {
		msg("Date of this level %c dump: %s\n", incno,
			prdate(spcl.c_date));
		msg("Date of last level %c dump: %s\n",
			lastincno, prdate(spcl.c_ddate));
		msg("Dumping %s ", disk);
		if (dt != 0)
			msgtail("(%s) ", dt->fs_file);
		msgtail("to %s", tape);
		if (host)
			msgtail(" on host %s", host);
		msgtail("\n");
	}

	fi = open(disk, 0);
	if (fi < 0) {
		msg("Cannot open %s\n", disk);
		Exit(X_ABORT);
	}
	esize = 0;
	sblock = (struct fs *)buf;
	sync();
	bread(SBLOCK, (char *)sblock, (long)SBSIZE);
	if (sblock->fs_magic != FS_MAGIC) {
		msg("bad sblock magic number\n");
		dumpabort();
	}
	msiz = roundup(howmany(sblock->fs_ipg * sblock->fs_ncg, NBBY),
		TP_BSIZE);
	clrmap = (char *)calloc(msiz, sizeof (char));
	dirmap = (char *)calloc(msiz, sizeof (char));
	nodmap = (char *)calloc(msiz, sizeof (char));

	/*
	 * Read cylinder group inode-used bitmaps to avoid reading clear inodes.
	 */
	{
		register char *clrp = clrmap;
		struct cg *cgp =
		    (struct cg *)calloc((u_int)sblock->fs_cgsize, 1);

		for (i = 0; i < sblock->fs_ncg; i++) {
			bread(fsbtodb(sblock, cgtod(sblock, i)),
			    (char *)cgp, sblock->fs_cgsize);
			bcopy(cg_inosused(cgp), clrp,
			    (u_int)sblock->fs_ipg / NBBY);
			clrp += sblock->fs_ipg / NBBY;
		}
		free((char *)cgp);
		for (i = 0; clrp > clrmap; i <<= NBBY) {
			i |= *--clrp & ((1<<NBBY) - 1);
			*clrp = i >> 1;
		}
	}

	if (!printsize)
		msg("mapping (Pass I) [regular files]\n");

#ifdef PARTIAL
	if (partial_mark(argc, argv))
#endif /* PARTIAL */
	{
		pass(mark, clrmap);		/* mark updates esize */
		/*
		 * Restore gets very upset if the root is not dumped,
		 * so ensure that it always is dumped.
		 */
		BIS(UFSROOTINO, nodmap);
	}

	do {
		if (!printsize)
			msg("mapping (Pass II) [directories]\n");
		nadded = 0;
		pass(add, dirmap);
	} while(nadded);

	bmapest(clrmap);
	bmapest(nodmap);

	if (diskette) {
		/* estimate number of floppies */
		if (tsize != 0)
			fetapes = (float)(esize + ntrec) / tsize;
	} else if (cartridge) {
		/*
		 * Estimate number of tapes, assuming streaming stops at
		 * the end of each block written, and not in mid-block.
		 * Assume no erroneous blocks; this can be compensated for
		 * with an artificially low tape size.
		 */
		tenthsperirg = 16;	/* actually 15.48, says Archive */
		if (tsize != 0)
			fetapes =
			(	  esize		/* blocks */
				* TP_BSIZE	/* bytes/block */
				* (1.0/density)	/* 0.1" / byte */
			  +
				  esize		/* blocks */
				* (1.0/ntrec)	/* streaming-stops per block */
				* tenthsperirg	/* 0.1" / streaming-stop */
			) * (1.0 / tsize );	/* tape / 0.1" */
	} else {
		/* Estimate number of tapes, for old fashioned 9-track tape */
#ifdef sun
		/* sun has long irg's */
		tenthsperirg = (density == 625) ? 6 : 12;
#else
		tenthsperirg = (density == 625) ? 5 : 8;
#endif
		if (tsize != 0)
			fetapes =
			(	  esize		/* blocks */
				* TP_BSIZE	/* bytes / block */
				* (1.0/density)	/* 0.1" / byte */
			  +
				  esize		/* blocks */
				* (1.0/ntrec)	/* IRG's / block */
				* tenthsperirg	/* 0.1" / IRG */
			) * (1.0 / tsize );	/* tape / 0.1" */
	}

	etapes = fetapes;	/* truncating assignment */
	etapes++;
	/* count the nodemap on each additional tape */
	for (i = 1; i < etapes; i++)
		bmapest(nodmap);
	esize += etapes + ntrec; /* headers + ntrec trailer blocks */

	/*
	 * If all we wanted was the size estimate,
	 * just print it out and exit.
	 */
	if (printsize) {
		printf("%d\n", esize * TP_BSIZE);
		exit(0);
	}

	msg("estimated %ld blocks (%s)", esize*2, mb(esize));
	if (tsize != 0)
		msgtail(" on %3.2f %s(s).\n", fetapes,
		    diskette ? "diskette" : "tape");
	else
		msgtail("\n");

	alloctape();			/* Allocate tape buffer */

	otape(1);			/* bitmap is the first to tape write */
	telapsed = 0;
	(void)time(&tstart_writing);
	bitmap(clrmap, TS_CLRI);

	if (!doingverify)
		msg("dumping (Pass III) [directories]\n");
 	pass(dirdump, dirmap);

	if (!doingverify)
		msg("dumping (Pass IV) [regular files]\n");
	pass(dump, nodmap);

	spcl.c_type = TS_END;
	for (i = 0; i < ntrec; i++)
		spclrec();

	putitime();
	if (verify && !doingverify) {
		trewind(0);	/* rewind, but don't take it offline */
		msg("Finished writing last dump volume\n");
		Exit(X_VERIFY);
	}
	trewind(offline);	/* rewind, possibly taking tape offline */
	msg("%ld blocks (%s) on %d volume%s\n",
	    spcl.c_tapea*2, mb(spcl.c_tapea), spcl.c_volume,
	    spcl.c_volume > 1 ? "s" : "");
	msg("DUMP IS DONE\n");
	broadcast("DUMP IS DONE!\7\7\n");
	if (archive)
		msg("Archiving dump to %s\n", archivefile);
	Exit(X_FINOK);
	/* NOTREACHED */
}

void	sighup(){	msg("SIGHUP()  try rewriting\n"); sigAbort();}
void	sigtrap(){	msg("SIGTRAP()  try rewriting\n"); sigAbort();}
void	sigfpe(){	msg("SIGFPE()  try rewriting\n"); sigAbort();}
void	sigbus(){	msg("SIGBUS()  try rewriting\n"); sigAbort();}
void	sigsegv(){	msg("SIGSEGV()  ABORTING!\n"); abort();}
void	sigalrm(){	msg("SIGALRM()  try rewriting\n"); sigAbort();}
void	sigterm(){	msg("SIGTERM()  try rewriting\n"); sigAbort();}

sigAbort()
{
	if (pipeout) {
		msg("Unknown signal, cannot recover\n");
		dumpabort();
	}
	msg("Rewriting attempted as response to unknown signal.\n");
	fflush(stderr);
	fflush(stdout);
	close_rewind();
	exit(X_REWRITE);
}

char *
rawname(cp)
	char *cp;
{
	char *dp;
	extern char *getfullrawname();

	dp = getfullrawname(cp);
	if (*dp == '\0')
		return (0);

	return (dp);
}

static char *
mb(blks)
	long blks;
{
	static char buf[16];

	if (blks < 1024)
		sprintf(buf, "%ldKB", blks);
	else
		sprintf(buf, "%.2fMB", ((double)blks) / 1024.);
	return (buf);
}

#ifdef signal
void
(*nsignal(sig, act))()
	int sig;
	void (*act)();
{
	struct sigaction sa, osa;

	sa.sa_handler = act;
	sigemptyset(&sa.sa_mask);
	sa.sa_flags = SA_RESTART;
	if (sigaction(sig, &sa, &osa) < 0)
		return ((void (*)())-1);
	return (osa.sa_handler);
}
#endif
