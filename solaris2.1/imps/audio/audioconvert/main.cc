/* Copyright (c) 1992 by Sun Microsystems, Inc. */
#ident	"@(#)main.cc	1.7	92/09/09 SMI"

#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <sys/param.h>

#include "convert.h"

const char *opt_string = "pf:o:i:F";
#define USAGE_STRING T("[-pF] [-f ofmt] [-o outfile] [[-i ifmt] file ...] ...]")
#define PROG_DESC T("Convert between audio file formats and data encodings")

char *Stdin = "stdin";
char *Stdout = "stdout";
char *Suffix = ".AUDCVTMP";

char *progname; // program name

char *fake_argv[] = {"-", NULL}; // used to process stdin when no args spec'd 

void usage();

main(int argc, char *argv[])
{
	AudioUnixfile*	ifp = NULL; // input & output audio objects
	AudioUnixfile*	ofp = NULL;
	AudioHdr	ihdr;	 	// input/output headers
	AudioHdr	ohdr;
	char*		infile = NULL; 	// input/output file names
 	char*		outfile = NULL;
	char*		realfile = NULL;
	char*		out_fmt = NULL;	// output fmt string
	AudioError	err;		// for error msgs
	int		c;	   	// for getopt
	extern char	*optarg;
	extern int	optind;
	int		pflag = 0; 	// in place flag
	int		fflag = 0;	// ignore header (force conversion)
	int		stdin_seen = 0;	// already read stdin
	int		israw = 0;	// once we've seen -i, it's raw data
	format_type	ofmt = F_SUN;	// output format type
	format_type	ifmt = F_SUN;	// expected input format type
	format_type	fmt = F_SUN;	// actual input format type
	off_t		o_offset = 0;	// output offset (ignored)
	off_t		i_offset = 0;	// input offset
	int		i;
	struct stat	st;
	
	// basename of program
	if (progname = strrchr(argv[0], '/')) {
		progname++;
	} else {
		progname = argv[0];
	}

	// set locale info
        (void)setlocale(LC_ALL, "");
#ifndef SUNOS41			// use dgettext for 4.x
        (void) textdomain(TEXT_DOMAIN);
#endif

	// init the input & output headers
	init_header(ihdr);
	init_header(ohdr);

	// some conversions depend on invocation name. we'll create
	// default input/output formats based on argv[0] that
	// can be overridden by -o or -i options.

	if (strcmp(progname, "ulaw2pcm") == 0) {
		(void) parse_format("ulaw", ihdr, ifmt, i_offset);
		(void) parse_format("pcm", ohdr, ofmt, o_offset);
	} else if (strcmp(progname, "pcm2ulaw") == 0) {
		(void) parse_format("pcm", ihdr, ifmt, i_offset);
		(void) parse_format("ulaw", ohdr, ofmt, o_offset);
	} else if (strcmp(progname, "adpcm_enc") == 0) {
		(void) parse_format("ulaw", ihdr, ifmt, i_offset);
		(void) parse_format("g721", ohdr, ofmt, o_offset);
	} else if (strcmp(progname, "adpcm_dec") == 0) {
		(void) parse_format("g721", ihdr, ifmt, i_offset);
		(void) parse_format("ulaw", ohdr, ofmt, o_offset);
	} else if (strcmp(progname, "raw2audio") == 0) {
		(void) parse_format("ulaw", ihdr, ifmt, i_offset);
		(void) parse_format("ulaw", ohdr, ofmt, o_offset);
		israw++;
		pflag++;
	}

	// now parse the rest of the arg's
	while ((c = getopt(argc, argv, opt_string)) != -1) {
		switch(c) {
		case 'p':
			// XXX - doesn't work if stdin is input
			if (outfile != NULL) {
				Err(T("can't use -p with -o\n"));
				exit(1);
			}
			pflag++;
			break;
		case 'F':
			// force treatment of audio files as raw files
			// (ignore filehdr). 
			fflag++;
			break;
		case 'f':
			out_fmt = optarg;
#ifdef notdef
			// bogus output format, exit ...
			if (parse_format(optarg, ohdr, ofmt, o_offset) == -1) {
				exit(1);
			}
#endif
			break;
		case 'o':
			if (pflag) {
				Err(T("can't use -o with -p\n"));
				exit(1);
			}
			outfile = optarg;
			break;
		case 'i':
			// bogus input header, exit ...
			if (parse_format(optarg, ihdr, ifmt, i_offset) == -1) {
				exit(1);
			}
			israw++;
			break;
		default:
		case '?':
			usage();
		}
	}

	// XXX - should check argument consistency here....

	/*
	 * XXX - hack attack! if no args left, we're taking input from stdin.
	 * in this case, make argv point to a fake argv with "-" as a file
	 * name, and set optind and argc apropriately so we'll go through
	 * the loop below once.
	 */

	if (optind >= argc) {
		argv = fake_argv;
		argc = 1;
		optind = 0;
		/*
		 * XXX - we turn off pflag if stdin is the only input file.
		 * this is kindof a hack. if invoked as raw2audio, pflag
		 * it turned on. if no files are given, we want to turn
		 * it off, otherwise we'll complain about using -p with
		 * stdin, which won't make sense if invoked as raw2audio.
		 * instead, just silently ignore. the message is still given
		 * and stdin is ignored if it's specified as one of several
		 * input files.
		 */
		pflag = 0;
	}


	/*
	 * create output file if not converting in place. if no
	 * outfile specified, use stdout.
	 */
#ifdef notdef
	if (!pflag) {
		ofp = create_output_file(outfile, ohdr, ofmt);
	}
#endif

	/*
	 * from this point on we're looking at file names or -i
	 * arg's for input format spec's.
	 */
	for (;optind < argc; optind++) {
		// new input format spec.
		if (strcmp(argv[optind], "-i") == 0) {
			// bogus input header, exit ...
			init_header(ihdr);
			i_offset = 0;
			ifmt = F_SUN;
			if (parse_format(argv[++optind], ihdr, ifmt, i_offset)
			    == -1) {
				exit(1);
			}
			israw++;
		} else if (strcmp(argv[optind], "-") == 0) {
			// ignore stdin argument if in place
			if (pflag) {
				Err(T("can't use %s with -p flag\n"),
				      Stdin);
				continue;
			}

			if (stdin_seen) {
				Err(T("already used stdin for input\n"));
				continue;
			} else {
				stdin_seen++;
			}

			infile = Stdin;
		} else {
			infile = argv[optind];
		}

		// if no audio object returned, just continue to the next
		// file. if a fatal error occurs, open_input_file()
		// will exit the program.
		ifp = open_input_file(infile, ihdr, israw, fflag, i_offset, 
				      fmt);
		if (!ifp) {
			continue;
		}

		if ((err = ifp->Open()) != AUDIO_SUCCESS) {
			Err(T("open error on input file %s - %s\n"),
			      infile, err.msg());
			exit(1);
		}
		ifp->Reference();
		
		// create the output file if not created yet, or if
		// converting in place. ofp will be NULL only the first 
		// time through. use the header of the first input file
		// to base the output format on - then create the output
		// header w/the output format spec.
		if ((ofp == NULL) && !pflag) {
			ohdr = ifp->GetHeader();
			o_offset = i_offset;
			ofmt = ifmt;
			// just use input hdr if no output hdr spec
			if (out_fmt) {
				if (parse_format(out_fmt, ohdr, ofmt, o_offset)
				    == -1) {
					exit(1);
				}
			}

			// need to check before output is opened ...
			if (verify_conversion(ifp->GetHeader(), ohdr) == -1) {
				// XXX - bomb out or skip?
				exit(3);
			}
			ofp = create_output_file(outfile, ohdr, ofmt);
		} else if (pflag) {
			// create new output header based on each input file
			ohdr = ifp->GetHeader();
			o_offset = i_offset;
			ofmt = ifmt;
			// just use input hdr if no output hdr spec
			if (out_fmt) {
				if (parse_format(out_fmt, ohdr, ofmt, o_offset)
				    == -1) {
					exit(1);
				}
			}


			// get the *real* path of the infile (follow
			// sym-links), and the stat info.
			realfile = infile;
			get_realfile(realfile, &st);

			// if the file is read-only, give up
			if (access(realfile, W_OK)) {
				// XXX - do we really want to exit?
				perror(infile);
				Err(T("cannot rewrite in place\n"));
				exit(1);
			}
			
			// this is now the output file.
			i = strlen(realfile) + strlen(Suffix) + 1;
			outfile = (char*) malloc((unsigned)i);
			if (outfile == NULL) {
				Err(T("out of memory\n"));
				exit(1);
			}
			(void) sprintf(outfile, "%s%s", realfile, Suffix);

			// outfile will get re-assigned to a tmp file
			if (verify_conversion(ifp->GetHeader(), ohdr) == -1) {
				// XXX - bomb out or skip?
				exit(3);
			}

			if (noop_conversion(ifp->GetHeader(), ohdr,
					    fmt, ofmt,
					    i_offset, o_offset)) {
#ifdef notdef
				Err(
				T("%s - conversion is a no-op, skipping...\n"),
				    infile);
#endif
				continue;
			}

			ofp = create_output_file(outfile, ohdr, ofmt);
		}

		// verify that it's a valid conversion by looking at the
		// file headers. (this will be called twice for the first
		// file if *not* converting in place. that's ok....
		if (!pflag && (verify_conversion(ifp->GetHeader(), ohdr)
		    == -1)) {
			// XXX - bomb out or skip file if invalid conversion?
			exit(3);
		}

		// do the conversion, if error, bomb out
		if (do_convert(ifp, ofp) == -1) {
			exit(4);
		}
		
		ifp->Close();
		ifp->Dereference();

		// if in place, finish up by renaming the outfile to
		// back to the infile.
		if (pflag) {
			delete(ofp); // will close and deref, etc.

			if (rename(outfile, realfile) < 0) {
				perror(outfile);
				Err(T("error renaming %s to %s"), 
				      outfile, realfile);
				exit(1);
			}
			/* Set the permissions to match the original */
			if (chmod(realfile, (int)st.st_mode) < 0) {
				Err(T("WARNING: could not reset mode of"));
				perror(realfile);
			}
		}
	}

	if (!pflag) {
		delete (ofp);		// close output file
	}

	exit(0);		// outta here!
}


extern "C" { void _doprnt(char *, ...); }

// report a fatal error and exit
void
Err(char *format, ...)
{
	
	va_list ap;
	
	va_start(ap, format);
	
	fprintf(stderr, "%s: ", progname);
	_doprnt(format, ap, stderr);
	fflush(stderr);
	va_end(ap);
}

void
usage()
{
	fprintf(stderr,T("%s -- usage:\n"), PROG_DESC);
	fprintf(stderr,T("\t%s %s\nwhere:\n"), progname, USAGE_STRING);
	fprintf(stderr,T("\t-p\t\tConvert files in place\n"));
	fprintf(stderr,T("\t-F\t\tForce interpretation of -i (ignore existing file hdr)\n"));
	fprintf(stderr,T("\t-f ofmt\t\tOutput format description\n"));
	fprintf(stderr,T("\t-o outfile\tOutput file (default: stdout)\n"));
	fprintf(stderr,T("\t-i ifmt\t\tInput format description\n"));
	fprintf(stderr,T("\tfile\t\tList of files to convert (default: stdin)\n\n"));
	fprintf(stderr,T("Format Description:\n"));
	fprintf(stderr,T("\tkeyword=value[,keyword=value...]\n"));
	fprintf(stderr,T("where:\n"));
	fprintf(stderr,T("\t\tKeywords:\tValues:\n"));
	fprintf(stderr,T("\t\trate\t\tSample Rate in samples/second\n"));
	fprintf(stderr,T("\t\tchannels\tNumber of interleaved channels\n"));
	fprintf(stderr,T("\t\tencoding\tAudio encoding. One of:\n"));
	fprintf(stderr,T("\t\t\t\t    ulaw, g721, pcm8, pcm16, pcm24, pcm32\n"));
	fprintf(stderr,T("\t\t\t\t    pcm   (same as pcm16)\n"));
	fprintf(stderr,T("\t\t\t\t    voice (ulaw,mono,rate=8k)\n"));
	fprintf(stderr,T("\t\t\t\t    cd    (pcm16,stereo,rate=44.1k)\n"));
	fprintf(stderr,T("\t\t\t\t    dat   (pcm16,stereo,rate=48k)\n"));
	fprintf(stderr,T("\t\tformat\t\tFile format. One of:\n"));
	fprintf(stderr,T("\t\t\t\t    sun, raw (no format)\n"));
	fprintf(stderr,T("\t\toffset\t\tByte offset (raw input only)\n"));
	exit(1);
}
