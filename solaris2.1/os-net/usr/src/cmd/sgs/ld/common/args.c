/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)args.c	1.11	92/08/20 SMI"	/* SVR4.0 6.2/18.2 */

/*
 * Process command line options
 */

#include	<stdio.h>
#ifdef	__STDC__
#include	<unistd.h>
#include	<stdlib.h>
#endif
#include	<fcntl.h>
#include	<ctype.h>
#include	<string.h>
#include	"globals.h"
#include	"debug.h"

extern int	errno;

#ifndef	__STDC__
int		getopt();
void		exit();

extern char *	optarg;
extern int	optind;
extern int	opterr;
#endif

static CONST char	/* CSTYLED */
	* Options     = "abd:e:h:il:mo:rstu:z:B:D:F:GI:L:M:Q:R:VY:",
	* Errmsg_bade = "building a dynamic executable",
	* Errmsg_oain =	"option %s and %s are incompatible",
	* Errmsg_oamo =	"option %s appears more than once, "
			"last setting taken",
	* Errmsg_ohia =	"option %s has illegal argument `%s'";


static Setstate	dflag	= NOT_SET;		/* Flag saver for dmode */
static Boolean	Vflag	= FALSE;
static Boolean	files	= FALSE;
static char *	Mflag;
static Boolean	zseen	= FALSE;
static Boolean	YPflag	= FALSE;


/*
 * Prepend environment string as a series of options to the argv array.
 */
void
#ifdef	__STDC__
prepend_argv(char * ld_options, int * argcp, char *** argvp)
#else
prepend_argv(ld_options, argcp, argvp)
	char *	ld_options;		/* Getenv LD_OPTIONS string */
	int *	argcp;			/* Pointer to argc */
	char ***argvp;			/* Pointer to argv */
#endif
{
	int	nargc;			/* New argc */
	char **	nargv;			/* New argv */
	char *	arg, * string;
	int	count;

	/*
	 * Get rid of leading white space, and make sure the string has size.
	 */
	while (isspace(*ld_options))
		ld_options++;
	if (strlen(ld_options) == 0)
		return;

	nargc = 0;
	arg = string = ld_options;
	/*
	 * Walk the environment string counting any arguments that are
	 * separated by white space.
	 */
	while (*string != '\0') {
		if (isspace(*string)) {
			nargc++;
			while (isspace(*string))
				string++;
			arg = string;
		} else
			string++;
	}
	if (arg != string)
		nargc++;

	/*
	 * Allocate a new argv array big enough to hold the new options
	 * from the environment string and the old argv options.
	 */
	nargv = (char **)calloc(nargc + *argcp, sizeof (char *));

	/*
	 * Initialize first element of new argv array to be the first
	 * element of the old argv array (ie. calling programs name).
	 * Then add the new args obtained from the environment.
	 */
	nargv[0] = (*argvp)[0];
	nargc = 0;
	arg = string = ld_options;
	while (*string != '\0') {
		if (isspace(*string)) {
			nargc++;
			*string++ = '\0';
			nargv[nargc] = arg;
			while (isspace(*string))
				string++;
			arg = string;
		} else
			string++;
	}
	if (arg != string) {
		nargc++;
		nargv[nargc] = arg;
	}

	/*
	 * Now add the original argv array (skipping argv[0]) to the end of
	 * the new argv array, and overwrite the old argc and argv.
	 */
	for (count = 1; count < *argcp; count++) {
		nargc++;
		nargv[nargc] = (*argvp)[count];
	}
	*argcp = ++nargc;
	*argvp = nargv;
}

/*
 * print usage message to stderr - 2 modes, summary message only,
 * and full usage message
 */
static void
#ifdef	__STDC__
usage_mesg(Boolean detail)
#else
usage_mesg(detail)
	Boolean	detail;
#endif
{
	(void) fprintf(stderr, "usage: %sld [-%s] file(s) ...\n", Sgs, Options);

	if (detail == FALSE)
	    return;

	(void) fprintf(stderr,
	    "\t[-a] create absolute file\n");
	(void) fprintf(stderr,
	    "\t[-b] do not do special PIC relocations in a.out\n");
	(void) fprintf(stderr,
	    "\t[-d y|n] operate in dynamic|static mode\n");
	(void) fprintf(stderr,
	    "\t[-e sym] use sym as starting text location\n");
	(void) fprintf(stderr,
	    "\t[-h name] use name as internal shared object string\n");
	(void) fprintf(stderr,
	    "\t[-i] ignore LD_LIBRARY_PATH setting\n");
	(void) fprintf(stderr,
	    "\t[-l x] search for libx.so or libx.a\n");
	(void) fprintf(stderr,
	    "\t[-m] print memory map\n");
	(void) fprintf(stderr,
	    "\t[-o outfile] name output file outfile\n");
	(void) fprintf(stderr,
	    "\t[-r] create relocatable file\n");
	(void) fprintf(stderr,
	    "\t[-s] strip symbol and debugging information\n");
	(void) fprintf(stderr,
	    "\t[-t] do not warn of multiply defined symbols of different "
	    "sizes\n");
	(void) fprintf(stderr,
	    "\t[-u symname] create undefined symbol symname\n");
	(void) fprintf(stderr,
	    "\t[-z defs|nodefs] disallow|allow undefined symbols\n");
	(void) fprintf(stderr,
	    "\t[-z text] disallow output relocations against text\n");
	(void) fprintf(stderr,
	    "\t[-B dynamic|static] search for shared libraries|archives\n");
	(void) fprintf(stderr,
	    "\t[-B symbolic] bind external references to definitions when\n"
	    "\t    creating shared objects\n");
	(void) fprintf(stderr,
	    "\t[-D options] print diagnostic messages\n");
	(void) fprintf(stderr,
	    "\t[-F name] specify library for which this file is a filter\n");
	(void) fprintf(stderr,
	    "\t[-G] create shared object\n");
	(void) fprintf(stderr,
	    "\t[-I interp] use interp as path name of interpreter\n");
	(void) fprintf(stderr,
	    "\t[-L path] search for libraries in directory path\n");
	(void) fprintf(stderr,
	    "\t[-M mapfile] use processing directives contained in mapfile\n");
	(void) fprintf(stderr,
	    "\t[-Q y|n] do|do not place version information in output file\n");
	(void) fprintf(stderr,
	    "\t[-R path] specify a library search path to be used at run "
	    "time\n");
	(void) fprintf(stderr,
	    "\t[-V] print version information\n");
	(void) fprintf(stderr,
	    "\t[-YP,dirlist] use dirlist as default path when searching for\n"
	    "\t    libraries\n");
	return;
}

/*
 * Checks the command line option flags for consistency.
 */
void
#ifdef	__STDC__
check_flags(Ofl_desc * ofl, int argc)
#else
check_flags(ofl, argc)
	Ofl_desc *	ofl;	/* output file descriptor */
	int		argc;	/* the usual passed from main */
#endif
{
	if (YPflag && (ofl->ofl_Llibdir || ofl->ofl_Ulibdir))
		lderror(ERR_FATAL,
		    "option -YP and -Y%c may not be specified concurrently",
		    ofl->ofl_Llibdir ? 'L' : 'U');
	if (rflag && dmode) {
		if (dflag == SET_TRUE)
			lderror(ERR_FATAL, Errmsg_oain,
				(CONST char *) "-dy", (CONST char *) "-r");
		else
			dmode = FALSE;
	}

	if (dmode) {
		/*
		 * -Bdynamic on by default in dmode, setting is rechecked
		 * as input files are processed.
		 */
		Bflag_dynamic = TRUE;
		if (aflag) {
			lderror(ERR_FATAL, Errmsg_oain,
				(CONST char *) "-dy", (CONST char *) "-a");
		}
		if (!Gflag) {
			/*
			 * Dynamically linked executable.
			 */
			ofl->ofl_etype = ET_EXEC;

			if (znflag)
				zdflag = FALSE;
			else if (!zdflag)
				zdflag = TRUE;
			if (Bflag_symbolic) {
				lderror(ERR_FATAL, Errmsg_oain, (CONST char *)
					"-Bsymbolic", Errmsg_bade);
			}
			if (ofl->ofl_soname) {
				lderror(ERR_FATAL, Errmsg_oain, (CONST char *)
					"-h", Errmsg_bade);
			}
			if (ofl->ofl_filter) {
				lderror(ERR_FATAL, Errmsg_oain, (CONST char *)
					"-F", Errmsg_bade);
			}
		} else {
			/*
			 * Shared library.
			 */
			ofl->ofl_etype = ET_DYN;

			if (znflag)
				zdflag = FALSE;
		}
	} else {
		if (bflag) {
			lderror(ERR_FATAL, Errmsg_oain,
			    (CONST char *) "-dn", (CONST char *) "-b");
		}
		if (ofl->ofl_soname) {
			lderror(ERR_FATAL, Errmsg_oain,
			    (CONST char *) "-dn", (CONST char *) "-h");
		}
		if (ofl->ofl_filter) {
			lderror(ERR_FATAL, Errmsg_oain,
			    (CONST char *) "-dn", (CONST char *) "-F");
		}
		if (!zdflag && !rflag)
			zdflag = TRUE;
		if (ztflag) {
			lderror(ERR_FATAL, Errmsg_oain,
			    (CONST char *) "-dn", (CONST char *) "-ztext");
		}
		if (Bflag_dynamic)
			lderror(ERR_FATAL, Errmsg_oain,
			    (CONST char *) "-dn", (CONST char *) "-Bdynamic");
		if (Gflag)
			lderror(ERR_FATAL, Errmsg_oain,
			    (CONST char *) "-dn", (CONST char *) "-G");
		if (aflag && rflag)
			lderror(ERR_FATAL, Errmsg_oain,
			    (CONST char *) "-a", (CONST char *) "-r");

		/*
		 * aflag should be on by default, but is off by
		 * default if rflag is on.
		 */
		if (!aflag && !rflag)
			aflag = TRUE;
		if (rflag) {
			/*
			 * Relocatable object.
			 */
			ofl->ofl_etype = ET_REL;

			/*
			 * we can only strip the symbol table and string table
			 * if no output relocations will refer to them
			 */
			if (sflag) {
				lderror(ERR_WARNING,
					"option -r and -s both set; only "
					"debugging information stripped");
			}
			if (ofl->ofl_interp) {
				lderror(ERR_FATAL, Errmsg_oain,
				    (CONST char *) "-r", (CONST char *) "-I");
			}
		} else {
			/*
			 * Static executable.
			 */
			ofl->ofl_etype = ET_EXEC;
		}
	}
	if (!files) {
		if (Vflag && argc == 2)
			exit(EXIT_SUCCESS);
		else
			lderror(ERR_FATAL, "no files on input command line");
	}
	ecrit_setup();
	if (Mflag != NULL)
		map_parse(Mflag);
}

/*
 * Processes the command line flags.  The options recognized by ld are the
 * following (initialized in globals.c):
 *
 *	OPTION			MEANING
 *
 *	-a { -dn only } make the output file executable
 *
 *	-b { -dy only }	turn off special handling for PIC/non-PIC relocations
 *
 *	-dy		dynamic mode: build a dynamically linked executable or
 *			a shared object - build a dynamic structure in the
 *			output file and make that file's symbols available for
 *			run-time linking
 *
 *	-dn		static mode: build a statically linked executable or a
 *			relocatable object file
 *
 *	-e name		make name the new entry point in ELF_PHDR.p_entry
 *
 *	-F name		specify that this files symbol table is acting as a
 *			filter on the symbol table of the shared object name
 *
 *	-h name { -dy -G only }
 *			make name the output filename in the dynamic structure
 *
 *	-i		ignore any LD_LIBRARY_PATH setting.
 *
 *	-I name		make name the interpreter pathname writteninto the
 *			program execution header of the output file
 *
 *	-lx		search for libx.[so|a] using search directories
 *
 *	-m		generate a memory map and show multiply defined symbols
 *
 *	-o name		use name as the output filename
 *
 *	-r { -dn only }	retain relocation in the output file (ie. produce a
 *			relocatable object file
 *
 *	-R path		specify a library search path for use at run time.
 *
 *	-s		strip the debugging sections and their associated
 *			relocations from the output file
 *
 *	-t		turnoff warnings about multiply-defined symbols that
 *			are not the same size
 *
 *	-u name		make name an undefined entry in the ld symbol table
 *
 *	-z text { -dy only }
 *			issue a fatal error if any text relocations remain
 *
 *	-z defs		issue a fatal error if undefined symbols remain
 *		{ -dn }	forced on
 *		{ -dy -G }
 *			forced off
 *		{ -dy !-G }
 *			forced on
 *
 *	-z nodefs 	undefined symbols are allowable
 *		  { -dn }
 *			forced off
 *		  { -dy -G }
 *			forced on
 *		  { -dy !-G }
 *			forced off
 *
 *	-B static	in searching for libx, choose libx.a
 *
 *	-B dynamic { -dy only }
 *			in searching for libx, choose libx.so
 *
 *	-B symbolic { -dy -G }
 *			shared object symbol resolution flag ...
 *
 *	#ifdef	DEBUG
 *	-D sect,sect,...
 *			turn on debugging for each indicated section
 *	#endif
 *
 *	-G { -dy }	produce a shared object
 *
 *	-L path		prepend path to library search path
 *
 *	-M name		read a mapfile
 *
 *	-Q[y|n]		add|do not add ld version to comment section of output
 *			file
 *
 * 	-V		print ld version to stderr
 *
 *	-YL path	change LIBDIR to path
 *
 *	-YU path	change LLIBDIR to path
 *
 *
 * Pass 1 -- process_flags: collects all options and sets flags
 */
void
#ifdef	__STDC__
process_flags(Ofl_desc * ofl, int argc, char ** argv)
#else
process_flags(ofl, argc, argv)
	Ofl_desc *	ofl;	/* Output file descriptor */
	int		argc;	/* the usual passed in from main() */
	char **		argv;
#endif
{
	Error	error = 0;	/* Collect all argument errors before exit */
	int	c;		/* character returned by getopt */

	if (argc < 2) {
		usage_mesg(FALSE);
		exit(EXIT_FAILURE);
	}

getmore:
	while ((c = getopt(argc, argv, Options)) != -1) {
		DBG_CALL((DBG_ARGS_1, (optind - 1), c));

		switch (c) {

		case 'a':
			aflag = TRUE;
			break;

		case 'b':
			bflag = TRUE;
			break;

		case 'd':
			if (optarg[0] == 'n' && optarg[1] == '\0') {
				if (dflag != NOT_SET)
					lderror(ERR_WARNING, Errmsg_oamo,
					    (CONST char *) "-d");
				dmode = FALSE;
				dflag = SET_FALSE;

			} else if (optarg[0] == 'y' && optarg[1] == '\0') {
				if (dflag != NOT_SET)
					lderror(ERR_WARNING, Errmsg_oamo,
					    (CONST char *) "-d");
				dmode = TRUE;
				dflag = SET_TRUE;
			} else {
				lderror(ERR_FATAL, Errmsg_ohia,
					(CONST char *) "-d", optarg);
			}
			break;

		case 'e':
			if (ofl->ofl_entry)
				lderror(ERR_WARNING, Errmsg_oamo,
					(CONST char *) "-e");
			ofl->ofl_entry = (CONST char *)optarg;
			break;

		case 'F':
			if (ofl->ofl_filter)
				lderror(ERR_WARNING, Errmsg_oamo,
					(CONST char *) "-F");
			ofl->ofl_filter = (CONST char *)optarg;
			break;

		case 'h':
			if (ofl->ofl_soname)
				lderror(ERR_WARNING, Errmsg_oamo,
					(CONST char *) "-h");
			ofl->ofl_soname = (CONST char *)optarg;
			break;

		case 'i':
			iflag = TRUE;
			break;

		case 'I':
			if (ofl->ofl_interp)
				lderror(ERR_WARNING, Errmsg_oamo,
					(CONST char *) "-I");
			ofl->ofl_interp = (CONST char *)optarg;
			break;

		case 'l':
			files = TRUE;
			break;

		case 'm':
			mflag = TRUE;
			break;

		case 'o':
			if (ofl->ofl_name)
				lderror(ERR_WARNING, Errmsg_oamo,
					(CONST char *) "-o");
			ofl->ofl_name = (CONST char *)optarg;
			break;
		case 'r':
			rflag = TRUE;
			break;

		case 'R':
			if (ofl->ofl_rpath)
				lderror(ERR_WARNING, Errmsg_oamo,
					(CONST char *) "-R");
			ofl->ofl_rpath = (CONST char *)optarg;
			break;

		case 's':
			sflag = TRUE;
			break;

		case 't':
			tflag = TRUE;
			break;

		case 'u':
			break;

		case 'z':
			if (strncmp(optarg, "defs", 4) == SAME) {
				if (zseen)
					lderror(ERR_WARNING, Errmsg_oamo,
						(CONST char *) "-zdefs/nodefs");
				else
					zseen = TRUE;
				znflag = !(zdflag = TRUE);
			} else if (strcmp(optarg, "nodefs") == SAME) {
				if (zseen)
					lderror(ERR_WARNING, Errmsg_oamo,
						(CONST char *) "-zdefs/nodefs");
				else
					zseen = TRUE;
				zdflag = !(znflag = TRUE);
			} else if (strncmp(optarg, "text", 4) == SAME) {
				ztflag = TRUE;
			} else {
				lderror(ERR_FATAL, Errmsg_ohia,
					(CONST char *) "-z", optarg);
			}
			break;

		case 'D':
			/*
			 * If we have not yet read any input files go ahead
			 * and process any debugging options (this allows any
			 * argument processing, entrance criteria and library
			 * initialization to be displayed).  Otherwise, if an
			 * input file has been seen, skip interpretation until
			 * process_files (this allows debugging to be turned
			 * on and off around individual groups of files).
			 */
			if (!files)
				dbg_setup(optarg);
			break;

		case 'B':
			if (strcmp(optarg, "dynamic") == SAME) {
				Bflag_dynamic = TRUE;
			} else if (strcmp(optarg, "static") == SAME) {
				Bflag_dynamic = FALSE;
			} else if (strcmp(optarg, "symbolic") == SAME) {
				Bflag_symbolic = TRUE;
			} else {
				lderror(ERR_FATAL, Errmsg_ohia,
					(CONST char *) "-B", optarg);
			}
			break;

		case 'G':
			Gflag = TRUE;
			break;

		case 'L':
			break;

		case 'M':
			if (Mflag != NULL)
				lderror(ERR_WARNING, Errmsg_oamo,
					(CONST char *) "-M");
			Mflag = optarg;
			break;

		case 'Q':
			if (strcmp(optarg, "y") == SAME) {
				if (Qflag != NOT_SET)
					lderror(ERR_WARNING, Errmsg_oamo,
						(CONST char *) "-Q");
				Qflag = SET_TRUE;
			} else if (strcmp(optarg, "n") == SAME) {
				if (Qflag != NOT_SET)
					lderror(ERR_WARNING, Errmsg_oamo,
						(CONST char *) "-Q");
				Qflag = SET_FALSE;
			} else
				lderror(ERR_FATAL, Errmsg_ohia,
					(CONST char *) "-Q", optarg);
			break;

		case 'V':
			if (!Vflag)
				(void) fprintf(stderr,
				    "%sld: %s %s\n", Sgs, Sgu_pkg, Sgu_rel);
			Vflag = TRUE;
			break;

		case 'Y':
			if (strncmp(optarg, "L,", 2) == SAME) {
				ofl->ofl_Llibdir = optarg + 2;
			} else if (strncmp(optarg, "U,", 2) == SAME) {
				ofl->ofl_Ulibdir = optarg + 2;
			} else if (strncmp(optarg, "P,", 2) == SAME) {
				YPflag = TRUE;
				ofl->ofl_libpath = optarg + 2;
			} else {
				lderror(ERR_FATAL, Errmsg_ohia,
					(CONST char *) "-Y", optarg);
			}
			break;

		case '?':
			error = ERR_FATAL;
			break;

		default:
			break;
		}		/* END: switch (c) */
	}
	for (; optind < argc; optind++) {

		/*
		 * If we detect some more options return to getopt().
		 * Checking argv[optind][1] against null prevents a forever
		 * loop if an unadorned `-' argument is passed to us.
		 */
		if (argv[optind][0] == '-')
			if (argv[optind][1] == '\0')
				continue;
			else
				goto getmore;
		files = TRUE;
	}

	/*
	 * Having parsed everything, did we have any errors.
	 */
	if (error) {
		usage_mesg(TRUE);
		exit(EXIT_FAILURE);
	}
}

/*
 * Processes the command line files.  Argc and argv are the usual
 * stuff passed to main.
 * Pass 2 -- process_files: skips the flags collected in pass 1 and
 *    processes files.
 */
Error
#ifdef	__STDC__
process_files(Ofl_desc * ofl, int argc, char ** argv)
#else
process_files(ofl, argc, argv)
	Ofl_desc *	ofl;
	int		argc;
	char **		argv;
#endif
{
	int	c;
	Error	_error, error = 0;

	optind = 1;		/* reinitialize optind */
getmore:
	while ((c = getopt(argc, argv, Options)) != -1) {
		DBG_CALL((DBG_ARGS_1, (optind - 1), c));
		switch (c) {
			case 'l':
				if (_error = find_library(optarg, ofl))
					error = _error;
				break;
			case 'B':
				if (strcmp(optarg, "dynamic") == SAME) {
					if (dmode)
					    Bflag_dynamic = TRUE;
					else
					    lderror(ERR_FATAL, Errmsg_oain,
						(CONST char *) "-dn",
						(CONST char *) "-Bdynamic");
				} else if (strcmp(optarg, "static") == SAME)
					Bflag_dynamic = FALSE;
				break;
			case 'L':
				add_libdir(optarg);
				break;
			case 'D':
				dbg_setup(optarg);
				break;
			case 'u':
				sym_add_usym(optarg);
				break;
			default:
				break;
			}
		}
	for (; optind < argc; optind++) {
		Elf *	elf;
		int	fd;
		/*
		 * If we detect some more options return to getopt().
		 * Checking argv[optind][1] against null prevents a forever
		 * loop if an unadorned `-' argument is passed to us.
		 */
		if (argv[optind][0] == '-')
			if (argv[optind][1] == '\0')
				continue;
			else
				goto getmore;

		files = TRUE;
		if ((fd = open(argv[optind], O_RDONLY)) == -1) {
			lderror(ERR_FATAL, Errmsg_file, argv[optind],
			    (CONST char *)"open", errno);
		}

		DBG_CALL((DBG_ARGS_2, optind, argv[optind]));
		if ((elf = elf_begin(fd, ELF_C_READ, NULL)) == NULL)
			lderror(ERR_ELF, Errmsg_ebgn, argv[optind]);
		if (_error = process_ifl(argv[optind], NULL, fd, elf,
		    IFL_EXPLICIT, ofl)) {
			error = _error;
		}
		(void) close(fd);
	}
	if (_error = finish_libs(ofl)) {
		error = _error;
	}
	check_ent_crit();
	return (error);
}
