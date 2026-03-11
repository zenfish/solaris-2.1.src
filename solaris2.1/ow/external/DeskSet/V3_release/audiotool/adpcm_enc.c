/* Copyright (c) 1991 by Sun Microsystems, Inc. */
#ident	"@(#)adpcm_enc.c 1.4	91/07/18 SMI"

#include <stdio.h>
#include <fcntl.h>

#include <multimedia/audio_g721.h>

#define	Error		(void) fprintf

/* Local variables */
char *prog;
char prog_desc[] = "CCITT g.721 ADPCM voice compression";
char prog_opts[] = "?";			/* getopt() flags */

char		*Stdin = "stdin";
unsigned char	buf[2048];		/* size should depend on sample_rate */
unsigned char	out_buf[4096];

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
	Error(stderr, "\tfile\tList of files to compress\n");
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
	G721_STATE	*state_ptr = NULL, *decode_state;
	int		samples;
	char		first = TRUE;
	int		numfiles;

	prog = argv[0];		/* save program initiation name */

	err = 0;
	while ((i = getopt(argc, argv, prog_opts)) != EOF) switch (i) {
	case '?':
		usage();
	}
	if (err > 0)
		exit(1);

	argc -= optind;		/* update arg pointers */
	argv += optind;

	/* If no filenames, read stdin */
	stdinseen = FALSE;
	if (argc <= 0) {
		Ifile = Stdin;
		numfiles = 1;
	} else {
		Ifile = *argv++;
		numfiles = argc--;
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
		} else if ((ifd = open(Ifile, O_RDONLY, 0)) < 0) {
			Error(stderr, "%s: cannot open ", prog);
			perror(Ifile);
			goto nextfile;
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
			    "%s: %s is not a mu-law or adpcm encoded file\n",
			    prog, Ifile);
			goto closeinput;
		}
		if (first) {
			Out_hdr = File_hdr;
			Out_hdr.encoding = AUDIO_ENCODING_G721;
			Out_hdr.bytes_per_unit = 1;
			Out_hdr.samples_per_unit = 2;
			if (audio_write_filehdr(ofd, &Out_hdr, NULL, 0) !=
			    AUDIO_SUCCESS) {
                        	Error(stderr,
				    "%s: error writing header for \n", prog);
                        	exit(1);
                	}
			state_ptr = g721_create_state();
			decode_state = g721_create_state();
			samples = 0;
		} else if (File_hdr.encoding == AUDIO_ENCODING_G721)
			g721_init_state(decode_state);

		/*
		 * At this point, we're all ready to copy the data.
		 */
		while ((cnt = read(ifd, (char *)buf, sizeof (buf))) >= 0) {
			if (cnt == 0)
				break;
			else if (File_hdr.encoding == AUDIO_ENCODING_G721) {
				if (numfiles > 1) { /* for multi files only */
					if (first) {
						/* build state for next file */
						g721_decode(buf, cnt,
						    state_ptr, out_buf);
					} else {
						/*
						 * decode then encode to kill
						 * discontinuity between files
						 */
						cnt = g721_decode(buf, cnt,
						    decode_state, out_buf);
						cnt = g721_encode(out_buf, cnt,
						    state_ptr, buf);
					}
				}
				write(ofd, buf, cnt);
				samples += cnt;
			} else {
				/* do CCITT g.721 ADPCM compression */
				cnt = g721_encode(buf, cnt, state_ptr, out_buf);

				/* output result */
				write(ofd, out_buf, cnt);
				samples += cnt;
			}
		}
		if (cnt < 0) {
			Error(stderr, "%s: error reading ", prog);
			perror(Ifile);
		}
closeinput:
		(void) close(ifd);		/* close input file */
nextfile:
		first = FALSE;
	} while ((argc > 0) && (argc--, (Ifile = *argv++) != NULL));
	if (state_ptr != NULL) {
		if (g721_encode(NULL, 0, state_ptr, out_buf)) {
			write(ofd, out_buf, 1);
			samples++;
		}
		g721_destroy_state(state_ptr);
		audio_rewrite_filesize(ofd, samples);
	}
	if (decode_state != NULL)
		g721_destroy_state(decode_state);
	exit(0);
/*NOTREACHED*/
}
