/* Copyright (c) 1991 by Sun Microsystems, Inc. */
#ident	"@(#)audioplay.c	1.14	92/08/21 SMI"

/* Command-line audio play utility */

#include <stdio.h>
#include <errno.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <signal.h>
#include <locale.h>
#include <sys/types.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/param.h>
#include <stropts.h>
#include <sys/ioctl.h>
#include <sys/mman.h>

#include <multimedia/libaudio.h>

/* localization stuff */
#ifndef TEXT_DOMAIN
#define TEXT_DOMAIN "SYS_AUDIO"
#endif
#ifndef SUNOS41
#define T(s)		gettext(s)
#else
#define T(s)		s
#endif

#define	Error		(void) fprintf


/* Local variables */
char *prog;
#define PROG_DESC	T("Play an audio file")

char prog_opts[] = 	"VEiv:b:d:p:?";		/* getopt() flags */

char*		Stdin = "stdin";

#define	MAX_GAIN		(100)		/* maximum gain */

#define LEFT_BAL		(-100)		/* min/max balance */
#define MID_BAL			(0)
#define RIGHT_BAL		(100)
/*
 * This defines the tolerable sample rate error as a ratio between the
 * sample rates of the audio data and the audio device.
 */
#define	SAMPLE_RATE_THRESHOLD	(.01)

#define BUFFER_LEN		10	/* seconds - for file i/o */
#define ADPCM_SIZE		(1000*8) /* adpcm conversion output buf size */

unsigned	Volume = ~0;		/* output volume */
double		Savevol;		/* saved volume level */
unsigned int	Balance = ~0;		/* output balance */
unsigned int	Savebal;		/* saved output balance */
int		Verbose = FALSE;	/* verbose messages */
int		Immediate = FALSE;	/* don't hang waiting for device */
int		Errdetect = FALSE;	/* don't worry about underrun */
char*		Audio_dev = "/dev/audio";

int		Audio_fd = -1;		/* file descriptor for audio device */
Audio_hdr	Dev_hdr;		/* audio header for device */
char*		Ifile;			/* current filename */
Audio_hdr	File_hdr;		/* audio header for file */
int		G721_decode = FALSE;	/* flag to decode adpcm */

unsigned char*	buf = NULL;		/* dynamically alloc'd */
unsigned	bufsiz = 0;		/* size of output buffer  */
unsigned char	adpcm_buf[ADPCM_SIZE];	/* for adpcm conversion */
unsigned char*	inbuf;			/* current input buffer pointer */
unsigned	insiz;			/* current input buffer size */
struct audio_g72x_state	adpcm_state;	/* state structure for adpcm */

unsigned int	Port = 0;		/* output port (spkr, line, hp-jack) */
unsigned int	Saveport = 0;		/* save prev. val so we can restore */
char*		Audio_path = NULL;	/* path to search for audio files */

/* Global variables */
extern int	getopt(int, char*const *, const char*);
extern int	optind;
extern char*	optarg;

/* Local functions  */
static int path_open(char* fname, int flags, mode_t mode, char* path);

usage()
{
	Error(stderr, T("%s -- usage:\n\t%s "), PROG_DESC, prog);
	Error(stderr, T(" [-iV] [-v #] [-d dev] [-p speaker|headphone|line] [-b #] [file ...]\nwhere:\n"));
	Error(stderr, T("\t-i\tDon't hang if audio device is busy\n"));
	Error(stderr, T("\t-V\tPrint verbose warning messages\n"));
 	Error(stderr, T("\t-E\tReport output underflow errors\n"));
	Error(stderr, T("\t-v #\tSet output volume (0 - %d)\n"), MAX_GAIN);
	Error(stderr, T("\t-b #\tSet output balance (%d=left, %d=center, %d=right)\n"), LEFT_BAL, MID_BAL, RIGHT_BAL);
	Error(stderr, T("\t-d dev\tSpecify audio device (default: /dev/audio)\n"));
	Error(stderr, T("\t-p speaker|headphone|line\tSpecify output port\n"));
	Error(stderr, T("\tfile\tList of files to play\n"));
	Error(stderr, T("\t\tIf no files specified, read stdin\n"));
	exit(1);
}

void
sigint(
	int		sig)
{
	/* flush output queues before exiting */
	if (Audio_fd >= 0) {
		(void) audio_flush_play(Audio_fd);
		if (Volume != ~0)
			(void) audio_set_play_gain(Audio_fd, &Savevol);
		(void) close(Audio_fd);			/* close output */
	}
	exit(1);
}

/*
 * Play a list of audio files.
 */
main(
	int		argc,
	char**		argv)
{
	int		i;
	int		cnt;
	int		outsiz;
	int		len;
	int		err;
	int		ifd;
	int		stdinseen;
	int		regular;
	int		bal;
	char		*outbuf;
	caddr_t		mapaddr;
	double		vol;
	struct stat	st;
	char		*cp;

	/* Get the program name */
	prog = strrchr(argv[0], '/');
	if (prog == NULL)
		prog = argv[0];
	else
		prog++;

#ifndef SUNOS41
	/* set locale info */
        (void)setlocale(LC_ALL, "");
        (void) textdomain(TEXT_DOMAIN);
#endif

	/* first check AUDIODEV environment for audio device name */
	if (cp = getenv("AUDIODEV")) {
		Audio_dev = cp;
	}

	err = 0;
	while ((i = getopt(argc, argv, prog_opts)) != EOF) switch (i) {
	case 'v':
		if (parse_unsigned(optarg, &Volume, "-v")) {
			err++;
		} else if (Volume > MAX_GAIN) {
			Error(stderr, T("%s: invalid value for -v\n"), prog);
			err++;
		}
		break;
	case 'b':
		bal = atoi(optarg);
		if ((bal > RIGHT_BAL) || (bal < LEFT_BAL)) {
			Error(stderr, T("%s: invalid value for -b\n"), prog);
			err++;
		} else {
			Balance = (unsigned) scale_balance(bal);
		}
		break;
	case 'd':
		Audio_dev = optarg;
		break;
	case 'V':
		Verbose = TRUE;
		break;
	case 'E':
		Errdetect = TRUE;
		break;
	case 'i':
		Immediate = TRUE;
		break;
	case 'p':
		/* a partial match is OK */
		if (strncmp(optarg, "speaker", strlen(optarg)) == 0) {
			Port = AUDIO_SPEAKER;
		} else if (strncmp(optarg, "headphone", strlen(optarg)) == 0) {
			Port = AUDIO_HEADPHONE;
		} else if (strncmp(optarg, "line", strlen(optarg)) == 0) {
			Port = AUDIO_LINE_OUT;
		} else {
			Error(stderr, T("%s: invalid value for -p\n"), prog);
			err++;
		}
		break;
	case '?':
		usage();
/*NOTREACHED*/
	}
	if (err > 0)
		exit(1);

	argc -= optind;		/* update arg pointers */
	argv += optind;

	/* Validate and open the audio device */
	err = stat(Audio_dev, &st);
	if (err < 0) {
		Error(stderr, T("%s: cannot stat "), prog);
		perror(Audio_dev);
		exit(1);
	}
	if (!S_ISCHR(st.st_mode)) {
		Error(stderr, T("%s: %s is not an audio device\n"), prog,
		    Audio_dev);
		exit(1);
	}

	/* Try it quickly, first */
	Audio_fd = open(Audio_dev, O_WRONLY | O_NONBLOCK);
	if ((Audio_fd < 0) && (errno == EBUSY)) {
		if (Immediate) {
			Error(stderr, T("%s: %s is busy\n"), prog, Audio_dev);
			exit(1);
		}
		if (Verbose) {
			Error(stderr, T("%s: waiting for %s..."), 
			      prog, Audio_dev);
			(void) fflush(stderr);
		}
		/* Now hang until it's open */
		Audio_fd = open(Audio_dev, O_WRONLY);
		if (Verbose)
			Error(stderr, "%s\n", (Audio_fd < 0) ? "" : T("open"));
	}
	if (Audio_fd < 0) {
		Error(stderr, T("%s: error opening "), prog);
		perror(Audio_dev);
		exit(1);
	}

	/* Clear the non-blocking flag (in System V it persists after open) */
	(void) fcntl(Audio_fd, F_SETFL,
	    (fcntl(Audio_fd, F_GETFL, 0) & ~(O_NDELAY | O_NONBLOCK)));

	/* Get the device output encoding configuration */
	if (audio_get_play_config(Audio_fd, &Dev_hdr) != AUDIO_SUCCESS) {
		Error(stderr, T("%s: %s is not an audio device\n"),
		    prog, Audio_dev);
		exit(1);
	}

	/* If -v flag, set the output volume now */
	if (Volume != ~0) {
		vol = (double) Volume / (double) MAX_GAIN;
		(void) audio_get_play_gain(Audio_fd, &Savevol);
		err = audio_set_play_gain(Audio_fd, &vol);
		if (err != AUDIO_SUCCESS) {
			Error(stderr,
			    T("%s: could not set output volume for %s\n"),
			    prog, Audio_dev);
			exit(1);
		}
	}

	if (Balance != ~0) {
		(void) audio_get_play_balance(Audio_fd, &Savebal);
		err = audio_set_play_balance(Audio_fd, &Balance);
		if (err != AUDIO_SUCCESS) {
			Error(stderr,
			    T("%s: could not set output balance for %s\n"),
			    prog, Audio_dev);
			exit(1);
		}
	}

	/* If -p flag, set the output port now */
	if (Port != 0) {
		(void) audio_get_play_port(Audio_fd, &Saveport);
		err = audio_set_play_port(Audio_fd, &Port);
		if (err != AUDIO_SUCCESS) {
			Error(stderr,
			    T("%s: could not set output port %s\n"),
			    prog, Audio_dev);
			exit(1);
		}
	}

	if ((argc <= 0) && isatty(fileno(stdin))) {
		if (Verbose) {
			Error(stderr, T("%s: No files - setting audio device parameters.\n"),
					prog);
		}
		close(Audio_fd);
		exit(0);
	}

	/* store AUDIOPATH so we don't keep doing getenv() */
	Audio_path = getenv("AUDIOPATH");

	/* Set up SIGINT handler to flush output */
	signal(SIGINT, sigint);

	/* If no filenames, read stdin */
	stdinseen = FALSE;
	if (argc <= 0) {
		Ifile = Stdin;
	} else {
		Ifile = *argv++;
		argc--;
	}

	/* Loop through all filenames */
	do {
		/* Interpret "-" filename to mean stdin */
		if (strcmp(Ifile, "-") == 0)
			Ifile = Stdin;

		if (Ifile == Stdin) {
			if (stdinseen) {
				Error(stderr, T("%s: stdin already processed\n"),
				    prog);
				goto nextfile;
			}
			stdinseen = TRUE;
			ifd = fileno(stdin);
		} else {
			if ((ifd = path_open(Ifile, O_RDONLY, 0, Audio_path))
			    < 0) {
				Error(stderr, T("%s: cannot open "), prog);
				perror(Ifile);
				goto nextfile;
			}
		}

		/* Check to make sure this is an audio file */
		err = audio_read_filehdr(ifd, &File_hdr, (char*)NULL, 0);

		if (err != AUDIO_SUCCESS) {
			Error(stderr, T("%s: %s is not a valid audio file\n"),
			    prog, Ifile);
			goto closeinput;
		}

		/* If G.721 adpcm, set flags for conversion */
		if ((File_hdr.encoding == AUDIO_ENCODING_G721) &&
		    (File_hdr.samples_per_unit == 2)) {
			G721_decode = TRUE;
			File_hdr.encoding = AUDIO_ENCODING_ULAW;
			File_hdr.samples_per_unit = 1;
			g721_init_state(&adpcm_state);
		} else {
			G721_decode = FALSE;
		}

		/* Check the device configuration */
		if (audio_cmp_hdr(&Dev_hdr, &File_hdr) != 0) {
			/*
			 * The device does not match the input file.
			 * Wait for any old output to drain, then attempt
			 * to reconfigure the audio device to match the
			 * input data.
			 */
			if (audio_drain(Audio_fd, FALSE) != AUDIO_SUCCESS) {
				Error(stderr, T("%s: "), prog);
				perror(T("AUDIO_DRAIN error"));
				exit(1);
			}
			if (!reconfig())
				goto closeinput;
		}


		/* try to do the mmaping - for regular files only ... */
		err = fstat(ifd, &st);
		if (err < 0) {
			Error(stderr, T("%s: cannot stat "), prog);
			perror(Ifile);
			exit(1);
		}
		regular = (S_ISREG(st.st_mode));

		/* If regular file, map it.  Else, allocate a buffer */
		mapaddr = 0;
		if (regular && ((mapaddr =
		    mmap(0, st.st_size, PROT_READ, MAP_SHARED, ifd, 0))
		    != (caddr_t) -1)) {
			(void) madvise(mapaddr, st.st_size, MADV_SEQUENTIAL);

			/* Skip the file header and set the proper size */
			cnt = lseek(ifd, 0, SEEK_CUR);
			inbuf = (unsigned char*) mapaddr + cnt;
			len = cnt = st.st_size - cnt;
		} else {
			/* Allocate buffer to hold 10 seconds of data */
			cnt = BUFFER_LEN * File_hdr.sample_rate *
			    File_hdr.bytes_per_unit * File_hdr.channels;
			if (bufsiz != cnt) {
				if (buf != NULL)
					(void) free(buf);
				buf = malloc(cnt);
				if (buf == NULL) {
					Error(stderr,
					  T("%s: couldn't allocate %dK buf\n"),
					  prog, bufsiz / 1000);
					exit(1);
				}
				inbuf = buf;
				bufsiz = cnt;
			}
		}

  		/*
  		 * At this point, we're all ready to copy the data.
  		 */
		if (mapaddr == 0) {
			if (G721_decode) {
				inbuf = buf;
				insiz = ADPCM_SIZE / 2;
				outbuf = (char*)adpcm_buf;
			} else {
				inbuf = buf;
				insiz = bufsiz;
				outbuf = (char*)buf;
			}
			
			while ((cnt = read(ifd, inbuf, insiz)) >= 0) {
				/* If decoding adpcm, convert now */
				if (G721_decode) {
					err = g721_decode(inbuf, cnt, 
							  &File_hdr,
							  (void*)outbuf, &cnt,
							  &adpcm_state);
					if (err != AUDIO_SUCCESS) {
						Error(stderr, 
					      T("%s: error decoding g721\n"),
						      prog);
						break;
					}
				}

				/* If input EOF, write an eof marker */
				err = write(Audio_fd, outbuf, cnt);

				if (err != cnt) {
					Error(stderr, T("%s: output error: "),
					    prog);
					perror("");
  					break;
  				}
				if (cnt == 0) {
					break;
				}
  			}
			if (cnt < 0) {
				Error(stderr, T("%s: error reading "), prog);
				perror(Ifile);
			}
		} else {
			if (G721_decode) {
				for (i = 0; i <= len; i += cnt) {
					cnt = (ADPCM_SIZE/2);
					if ((i + cnt) > len) {
						cnt = len - i;
					}
					err = g721_decode(inbuf, cnt,
							  &File_hdr,
							  (void*)adpcm_buf,
							  &outsiz,
							  &adpcm_state);
					if (err != AUDIO_SUCCESS) {
						Error(stderr, 
					      T("%s: error decoding g721\n"),
						      prog);
						break;
					}
					inbuf += cnt;

					/* If input EOF, write an eof marker */
					err = write(Audio_fd, (char*)adpcm_buf,
						    outsiz);
					if (outsiz == 0) {
						break;
					}
					
				}
			} else {
				/* write the whole thing at once!  */
				err = write(Audio_fd, inbuf, len);
				if (err != len) {
					Error(stderr, T("%s: output error: "),
					      prog);
					perror("");
					break;
				}
				err = write(Audio_fd, inbuf, 0);
			}
  		}
  
  closeinput:
		if (mapaddr != 0)
			munmap(mapaddr, st.st_size);
  		(void) close(ifd);		/* close input file */
		if (Errdetect) {
			cnt = 0;
			audio_set_play_error(Audio_fd, (unsigned int *)&cnt);
			if (cnt) {
				Error(stderr,
				      T("%s: output underflow in %s\n"),
				      Ifile, prog);
			}
		}
nextfile:;
	} while ((argc > 0) && (argc--, (Ifile = *argv++) != NULL));

	/*
	 * Though drain is implicit on close(), it's performed here
	 * for the sake of completeness, and to ensure that the volume
	 * is reset after all output is complete.
	 */
	(void) audio_drain(Audio_fd, FALSE);
	if (Volume != ~0) {
		(void) audio_set_play_gain(Audio_fd, &Savevol);
	}
	if (Balance != ~0) {
		(void) audio_set_play_balance(Audio_fd, &Savebal);
	}
	if (Port != 0) {
		(void) audio_set_play_port(Audio_fd, &Saveport);
	}

	(void) close(Audio_fd);			/* close output */
	exit(0);
/*NOTREACHED*/
}


/*
 * Try to reconfigure the audio device to match the file encoding.
 * If this fails, we should attempt to make the input data match the
 * device encoding.  For now, we give up on this file.
 *
 * Returns TRUE if successful.  Returns FALSE if not.
 */
reconfig()
{
	int	err;
	char	msg[AUDIO_MAX_ENCODE_INFO];

	Dev_hdr = File_hdr;
	err = audio_set_play_config(Audio_fd, &Dev_hdr);

	switch (err) {
	case AUDIO_SUCCESS:
		return (TRUE);

	case AUDIO_ERR_NOEFFECT:
		/*
		 * Couldn't change the device.
		 * Check to see if we're nearly compatible.
		 * audio_cmp_hdr() returns >0 if only sample rate difference.
		 */
		if (audio_cmp_hdr(&Dev_hdr, &File_hdr) > 0) {
			double	ratio;

			ratio = (double) abs((int)
			    (Dev_hdr.sample_rate - File_hdr.sample_rate)) /
			    (double) File_hdr.sample_rate;
			if (ratio <= SAMPLE_RATE_THRESHOLD) {
				if (Verbose) {
					Error(stderr,
			    T("%s: WARNING: %s sampled at %d, playing at %d\n"),
					    prog, Ifile, File_hdr.sample_rate,
					    Dev_hdr.sample_rate);
				}
				return (TRUE);
			}
			Error(stderr, T("%s: %s sample rate %d not available\n"),
			    prog, Ifile, File_hdr.sample_rate);
			return (FALSE);
		}
		(void) audio_enc_to_str(&File_hdr, msg);
		Error(stderr, T("%s: %s encoding not available: %s\n"),
		    prog, Ifile, msg);
		return (FALSE);

	default:
		Error(stderr, T("%s: %s audio encoding type not available\n"),
		    prog, Ifile);
		exit(1);
/*NOTREACHED*/
	}
}


/* Parse an unsigned integer */
parse_unsigned(
	char*		str,
	unsigned	*dst,
	char*		flag)
{
	char		x;

	if (sscanf(str, "%u%c", dst, &x) != 1) {
		Error(stderr, T("%s: invalid value for %s\n"), prog, flag);
		return (1);
	}
	return (0);
}

/* Search for fname in path and open. Ignore path not opened O_RDONLY. */
static int
path_open(
	char*		fname,
	int		flags,
	mode_t		mode,
	char*		path)
{
	char		fullpath[MAXPATHLEN]; 	/* full path of file */
	char		buf[MAXPATHLEN];	/* tmp buf to parse path */
	char		*cp;
	struct stat	st;

	if (!fname) {		/* bogus */
		return(-1);
	}

	/*
	 * cases where we don't bother checking path:
	 *      - no path
	 *	- file not opened O_RDONLY
	 *	- not a relative path (i.e. starts with /, ./, or ../).
	 */

	if ((!path) || (flags != O_RDONLY)
	    || (*fname == '/')
	    || (strncmp(fname, "./", strlen("./")) == 0)
	    || (strncmp(fname, "../", strlen("../")) == 0)) {
		return (open(fname, flags, mode));
	}

	/* 
	 * if first character is ':', but not the one following it,
	 * skip over it - or it'll be interpreted as "./". it's OK
	 * to have "::" since that does mean "./".
	 */

	if ((path[0] == ':') && (path[1] != ':')) {
		strncpy(buf, path+1, MAXPATHLEN);
	} else {
		strncpy(buf, path, MAXPATHLEN);
	}
	
	for (path = buf; path && *path; ) {
		if (cp = strchr(path, ':')) {
			*cp++ = NULL; /* now pts to next path element */
		}

		/* the safest way to create the path string :-) */
		if (*path) {
			strncpy(fullpath, path, MAXPATHLEN);
			strncat(fullpath, "/", MAXPATHLEN);
		} else {
			/* a NULL path element means "./" */
			strncpy(fullpath, "./", MAXPATHLEN);
		}
		strncat(fullpath, fname, MAXPATHLEN);

		/* see if there's a match */
		if (stat(fullpath, &st) >= 0) {
			if (S_ISREG(st.st_mode)) {
				/* got a match! */
				if (Verbose) {
					Error(stderr,
					      T("%s: Found %s in path at %s\n"),
					      prog, fname, fullpath);
				}
				return(open(fullpath, flags, mode));
			}
		}

		/* go on to the next one */
		path = cp;
	}

	/*
	 * if we fall through with no match, just do a normal file open
	 */
	return(open(fname, flags, mode));
}


/* Convert local balance into device parameters */
int
scale_balance(int g)
{
	return (((g + RIGHT_BAL) / (double) (RIGHT_BAL - LEFT_BAL)) *
		(double)AUDIO_RIGHT_BALANCE);
}

/* Convert device bal into the local scaling factor */
int
unscale_balance(int g)
{
	return((((double)g / AUDIO_RIGHT_BALANCE) * (RIGHT_BAL - LEFT_BAL)) 
	       - (RIGHT_BAL));
}
