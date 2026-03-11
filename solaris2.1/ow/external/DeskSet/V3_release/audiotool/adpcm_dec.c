/* Copyright (c) 1991 by Sun Microsystems, Inc. */
#ident	"@(#)adpcm_dec.c 1.3	91/04/19 SMI"

#include <stdio.h>
#include <fcntl.h>

#include <multimedia/audio_g721.h>

#define	Error		(void) fprintf

/* Local variables */
char *prog;
char prog_desc[] = "CCITT g.721 ADPCM voice decompression";
char prog_opts[] = "?";			/* getopt() flags */

char		*Stdin = "stdin";
unsigned char	buf[2048];		/* size should depend on sample_rate */
unsigned char	out_buf_mulaw[4096];

char		*Ifile;			/* current filename */
Audio_hdr	File_hdr;		/* audio header for file */
Audio_hdr	Out_hdr;

/* Global variables */
extern int getopt();
extern int optind;
extern char *optarg;

usage()
{
	Error(stderr, "%s -- usage:\n\t%s ", prog_desc, prog);
	Error(stderr, "\t[file ...]\nwhere:\n");
	Error(stderr, "\tfile\tList of files to de-compress\n");
	Error(stderr, "\t\tIf no files specified, read stdin\n");
	Error(stderr, "\t\tThe output goes to stdout\n");
	exit(1);
}

/*
 * Convert a list of audio files.
 */
main(argc, argv)
	int		argc;
	char		**argv;
{
	int		i;
	int		cnt;
	int		err;
	int		ifd, ofd;
	int		stdinseen;
	G721_STATE	*state_ptr;
	int		samples;
	char		first = TRUE;

	prog = argv[0];		/* save program initiation name */

	err = 0;
	while ((i = getopt(argc, argv, prog_opts)) != EOF) switch (i) {
	case '?':
		usage();
/*NOTREACHED*/
	}
	if (err > 0)
		exit(1);

	argc -= optind;		/* update arg pointers */
	argv += optind;

	/* If no filenames, read stdin */
	stdinseen = FALSE;
	if (argc <= 0) {
		Ifile = Stdin;
	} else {
		Ifile = *argv++;
		argc--;
	}

	ofd = fileno(stdout);
	if (isatty(ofd)) {
		Error(stderr,
	    "%s: Specify a filename or redirect stdout to a file\n", prog);
		exit(1);
	}

	/* Loop through all filenames */
	do {
		/* Interpret "-" filename to mean stdin */
		if (strcmp(Ifile, "-") == 0)
			Ifile = Stdin;

		if (Ifile == Stdin) {
			if (stdinseen) {
				Error(stderr, "%s: stdin already processed\n",
				    prog);
				goto nextfile;
			}
			stdinseen = TRUE;
			ifd = fileno(stdin);
		} else {
			if ((ifd = open(Ifile, O_RDONLY, 0)) < 0) {
				Error(stderr, "%s: cannot open ", prog);
				perror(Ifile);
				goto nextfile;
			}
		}

		/* Check to make sure this is an audio file */
		err = audio_read_filehdr(ifd, &File_hdr, (char *)NULL, 0);

		if (err != AUDIO_SUCCESS) {
			Error(stderr, "%s: %s is not a valid audio file\n",
			    prog, Ifile);
			goto closeinput;
		} else if ((File_hdr.encoding != AUDIO_ENCODING_ULAW) &&
		    (File_hdr.encoding != AUDIO_ENCODING_G721)) {
			Error(stderr,
			    "%s: %s is not a mu-law or adpcm audio file\n",
			    prog, Ifile);
			goto closeinput;
		}
		if (first) {
			first = FALSE;
			Out_hdr = File_hdr;
			Out_hdr.encoding = AUDIO_ENCODING_ULAW;
			Out_hdr.samples_per_unit = 1;
			Out_hdr.bytes_per_unit = 1;
			if (audio_write_filehdr(ofd, &Out_hdr, NULL, 0) !=
			    AUDIO_SUCCESS) {
                        	Error(stderr,
				    "%s: error writing header for \n", prog);
                        	exit(1);
                	}
			state_ptr = g721_create_state();
			samples = 0;
		} else if (File_hdr.encoding == AUDIO_ENCODING_G721)
			g721_init_state(state_ptr);
/*
		} else if (audio_cmp_hdr(&File_hdr, &Out_hdr) != 0)
			goto closeinput;
*/
		/*
		 * At this point, we're all ready to copy the data.
		 */
		while ((cnt = read(ifd, (char *)buf, sizeof (buf))) >= 0) {
			if (cnt == 0)
				break;
			else if (File_hdr.encoding == AUDIO_ENCODING_ULAW) {
				write(ofd, buf, cnt);
				samples += cnt;
			} else {
				/* do CCITT g.721 ADPCM decompression */
				cnt = g721_decode(buf, cnt, state_ptr,
				    out_buf_mulaw);

				/* output result */
				write(ofd, out_buf_mulaw, cnt);
				samples += cnt;
			}
		}
		if (cnt < 0) {
			Error(stderr, "%s: error reading ", prog);
			perror(Ifile);
		}

closeinput:
		(void) close(ifd);		/* close input file */
nextfile:;
	} while ((argc > 0) && (argc--, (Ifile = *argv++) != NULL));
	g721_destroy_state(state_ptr);
	audio_rewrite_filesize(ofd, samples);

	exit(0);
/*NOTREACHED*/
}
