/* Copyright (c) 1991 by Sun Microsystems, Inc. */
#ident	"@(#)audiorecord.c	1.12	92/08/21 SMI"

/* Command-line audio record utility */

#include <stdio.h>
#include <errno.h>
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <locale.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/param.h>
#include <stropts.h>
#include <poll.h>
#include <sys/ioctl.h>

#include <multimedia/libaudio.h>
#include <multimedia/audio_device.h>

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

#define 	PROG_DESC	T("Record an audio file")

/* Local variables */
char*		prog;
char		prog_opts[] 	= "aft:v:b:m:d:p:i:e:s:c:?"; /* getopt() flags */
char*		Stdout		= "stdout";

/* XXX - the input buffer size should depend on sample_rate */
unsigned char	buf[1024 * 64];


#define	MAX_GAIN		(100)	/* maximum gain */

#define LEFT_BAL		(-100)	/* min/max balance */
#define MID_BAL			(0)
#define RIGHT_BAL		(100)

char*		Info = NULL;		/* pointer to info data */
unsigned	Ilen = 0;		/* length of info data */
unsigned	Volume = ~0;		/* record volume */
double		Savevol;		/* saved  volume */
unsigned	Monvol = ~0;		/* monitor volume */
double		Savemonvol;		/* saved monitor volume */
unsigned int	Balance = ~0;		/* input balance */
unsigned int	Savebal;		/* saved input balance */
int		Append = FALSE;		/* append to output file */
int		Force = FALSE;		/* ignore rate differences on append */
double		Time = -1.;		/* recording time */
unsigned	Limit = AUDIO_UNKNOWN_SIZE;	/* recording limit */
char*		Audio_dev = "/dev/audio";

int		Audio_fd = -1;		/* file descriptor for audio device */
Audio_hdr	Dev_hdr;		/* audio header for device */
char*		Ofile;			/* current filename */
Audio_hdr	File_hdr;		/* audio header for file */
int		Cleanup = FALSE;	/* SIGINT sets this flag */
unsigned	Size = 0;		/* Size of output file */
unsigned	Oldsize = 0;		/* Size of input file, if append */

unsigned	Port = 0;		/* Input port (line, mic) */
unsigned	Saveport = 0;		/* restore value of input port */
unsigned	Sample_rate = 0;
unsigned	Channels = 0;
unsigned	Precision = 0;		/* based on encoding */
unsigned	Encoding = 0;

/* Global variables */
extern int getopt();
extern int optind;
extern char* optarg;


usage()
{
	Error(stderr, T("%s -- usage:\n\t%s "), PROG_DESC, prog);
	Error(stderr, T(" [-a] [-v #] [-b #] [-m #] [-t #] [-i msg] [-d dev] [-p mic|line]\n"));
	Error(stderr, T("\t\t     [-s #] [-c 1|2] [-e ulaw|alaw|linear] [file]\n"));
	Error(stderr, T("where:\n\t-a\t\tAppend to output file\n"));
	Error(stderr, T("\t-f\t\tIgnore sample rate differences on append\n"));
	Error(stderr, T("\t-v #\t\tSet record volume (0 - %d)\n"), MAX_GAIN);
	Error(stderr, T("\t-b #\t\tSet record balance (%d=left, %d=center, %d=right)\n"), LEFT_BAL, MID_BAL, RIGHT_BAL);
	Error(stderr, T("\t-m #\t\tSet monitor volume (0 - %d)\n"), MAX_GAIN);
	Error(stderr, T("\t-t #\t\tSpecify record time (hh:mm:ss.dd)\n"));
	Error(stderr, T("\t-i msg\t\tSpecify a file header information string\n"));
	Error(stderr, T("\t-d dev\t\tSpecify audio device (default: /dev/audio)\n"));
	Error(stderr, T("\t-p mic|line\tSpecify input port\n"));
	Error(stderr, T("\t-s sample rate\tSpecify in samples per second\n"));
	Error(stderr, T("\t-c channels\tSpecify number to channels to record\n"));
	Error(stderr, T("\t-e encoding\tSpecify encoding (default: ulaw)\n"));
	Error(stderr, T("\tfile\t\tRecord to named file\n"));
	Error(stderr, T("\t\t\tIf no file specified, write to stdout\n"));
	Error(stderr, T("\t\t\tIf no -t specified, recording continues until ^C\n"));
	exit(1);
}

void
sigint(
	int		sig)
{
	/* If this is the first ^C, set a flag for the main loop */
	if (!Cleanup && (Audio_fd >= 0)) {
		/* flush input queues before exiting */
		Cleanup = TRUE;
		if (audio_pause_record(Audio_fd) == AUDIO_SUCCESS)
			return;
		Error(stderr, T("%s: could not flush input buffer\n"), prog);
	}

	/* If double ^C, really quit */
	if ((Volume != ~0) && (Audio_fd >= 0)) {
		(void) audio_set_record_gain(Audio_fd, &Savevol);
	}
	exit(1);
}

/*
 * Record from the audio device to a file.
 */
main(
	int		argc,
	char**		argv)
{
	int		i;
	int		cnt;
	int		err;
	int		ofd;
	double		vol;
	int		bal;
	struct stat	st;
	struct pollfd	pfd;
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
	while ((i = getopt(argc, argv, prog_opts)) != EOF)  switch (i) {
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
	case 'm':
		if (parse_unsigned(optarg, &Monvol, "-m")) {
			err++;
		} else if (Monvol > MAX_GAIN) {
			Error(stderr, T("%s: invalid value for -m\n"), prog);
			err++;
		}
		break;
	case 't':
		Time = audio_str_to_secs(optarg);
		if ((Time == HUGE_VAL) || (Time < 0.)) {
			Error(stderr, T("%s: invalid value for -t\n"), prog);
			err++;
		}
		break;
	case 'd':
		Audio_dev = optarg;
		break;
	case 'p':
		/* a partial match is OK */
		if (strncmp(optarg, "microphone", strlen(optarg)) == 0) {
			Port = AUDIO_MICROPHONE;
		} else if (strncmp(optarg, "line", strlen(optarg)) == 0) {
			Port = AUDIO_LINE_IN;
		} else {
			Error(stderr, T("%s: invalid value for -p\n"), prog);
			err++;
		}
		break;
	case 'f':
		Force = TRUE;
		break;
	case 'a':
		Append = TRUE;
		break;
	case 'i':
		Info = optarg;		/* set information string */
		Ilen = strlen(Info);
		break;
	case 's':
		if (parse_sample_rate(optarg, &Sample_rate)) {
			err++;
		}
		break;
	case 'c':
		if (strncmp(optarg, "mono", strlen(optarg)) == 0) {
			Channels = 1;
		} else if (strncmp(optarg, "stereo", strlen(optarg)) == 0) {
			Channels = 2;
		} else if (parse_unsigned(optarg, &Channels, "-c")) {
			err++;
		} else if ((Channels != 1) && (Channels != 2)) {
			Error(stderr, "%s: invalid value for -c\n", prog);
			err++;
		}
		break;
	case 'e':
		if (strncmp(optarg, "ulaw", strlen(optarg)) == 0) {
			Encoding = AUDIO_ENCODING_ULAW;
			Precision = 8;
		} else if (strncmp(optarg, "alaw", strlen(optarg)) == 0) {
			Encoding = AUDIO_ENCODING_ALAW;
			Precision = 8;
		} else if ((strncmp(optarg, "linear", strlen(optarg)) == 0)
			   || (strncmp(optarg, "pcm", strlen(optarg)) == 0)) {
			Encoding = AUDIO_ENCODING_LINEAR;
			Precision = 16;
		} else {
			Error(stderr, "%s: invalid value for -e\n", prog);
			err++;
		}
		break;
	case '?':
		usage();
/*NOTREACHED*/
	}
	if (Append && (Info != NULL)) {
		Error(stderr, T("%s: cannot specify -a and -i\n"), prog);
		err++;
	}
	if (err > 0)
		exit(1);

	argc -= optind;		/* update arg pointers */
	argv += optind;

	/* Open the output file */
	if (argc <= 0) {
		Ofile = Stdout;
	} else {
		Ofile = *argv++;
		argc--;

		/* Interpret "-" filename to mean stdout */
		if (strcmp(Ofile, "-") == 0)
			Ofile = Stdout;
	}

	if (Ofile == Stdout) {
		ofd = fileno(stdout);
		Append = FALSE;
	} else {
		ofd = open(Ofile,
		    (O_RDWR | O_CREAT | (Append ? 0 : O_TRUNC)), 0666);
		if (ofd < 0) {
			Error(stderr, T("%s: cannot open "), prog);
			perror(Ofile);
			exit(1);
		}
		if (Append) {
			/*
			 * Check to make sure we're appending to an audio file.
			 * It must be a regular file (if zero-length, simply
			 * write it from scratch).  Also, its file header
			 * must match the input device configuration.
			 */
			if ((fstat(ofd, &st) < 0) || (!S_ISREG(st.st_mode))) {
				Error(stderr, T("%s: %s is not a regular file\n"),
				    prog, Ofile);
				exit(1);
			}
			if (st.st_size == 0) {
				Append = FALSE;
				goto openinput;
			}

			err = audio_read_filehdr(ofd, &File_hdr,
			    (char *)NULL, 0);

			if (err != AUDIO_SUCCESS) {
				Error(stderr,
				    T("%s: %s is not a valid audio file\n"),
				    prog, Ofile);
				exit(1);
			}
			/* Get the current size, if possible */
			Oldsize = File_hdr.data_size;
			if ((Oldsize == AUDIO_UNKNOWN_SIZE) &&
			    ((err = (int)lseek(ofd, 0L, SEEK_CUR)) >= 0))
				Oldsize = st.st_size - err;

			/* Seek to end to start append */
			if ((int)lseek(ofd, st.st_size, SEEK_SET) < 0) {
				Error(stderr,
				    T("%s: cannot find end of %s\n"), prog, Ofile);
				exit(1);
			}
		}
	}
openinput:
	/* Validate and open the audio device */
	err = stat(Audio_dev, &st);
	if (err < 0) {
		Error(stderr, T("%s: cannot open "), prog);
		perror(Audio_dev);
		exit(1);
	}
	if (!S_ISCHR(st.st_mode)) {
		Error(stderr, T("%s: %s is not an audio device\n"), prog,
		    Audio_dev);
		exit(1);
	}
	Audio_fd = open(Audio_dev, O_RDONLY | O_NONBLOCK);
	if (Audio_fd < 0) {
		if (errno == EBUSY) {
			Error(stderr, T("%s: %s is busy\n"), prog, Audio_dev);
		} else {
			Error(stderr, T("%s: error opening "), prog);
			perror(Audio_dev);
		}
		exit(1);
	}
	if (audio_pause_record(Audio_fd) != AUDIO_SUCCESS) {
		Error(stderr, T("%s: not able to pause recording\n"), prog);
		exit(1);
	}
	if (audio_flush_record(Audio_fd) != AUDIO_SUCCESS) {
		Error(stderr, T("%s: not able to flush recording\n"), prog);
		exit(1);
	}
	if (audio_get_record_config(Audio_fd, &Dev_hdr) != AUDIO_SUCCESS) {
		Error(stderr, T("%s: %s is not an audio device\n"),
		    prog, Audio_dev);
		exit(1);
	}

	if ((Sample_rate != 0) || (Channels != 0) ||
		(Precision != 0) || (Encoding != 0)) {
		if (Sample_rate != 0) {
			Dev_hdr.sample_rate = Sample_rate;
		}
		if (Channels != 0) {
			Dev_hdr.channels = Channels;
		}
		if (Precision != 0) {
			Dev_hdr.bytes_per_unit = Precision / 8;
		}
		if (Encoding != 0) {
			Dev_hdr.encoding  = Encoding;
		}
	}

	if (audio_set_record_config(Audio_fd, &Dev_hdr) != AUDIO_SUCCESS) {
		Error(stderr, "%s: Invalid Configuration Parameters\n", prog);
		exit(1);
	}
  
	if (audio_resume_record(Audio_fd) != AUDIO_SUCCESS) {
		Error(stderr, "%s: not able to resume recording\n", prog);
		exit(1);
	}

	/* If appending to an existing file, check the configuration */
	if (Append) {
		char	msg[AUDIO_MAX_ENCODE_INFO];

		switch (audio_cmp_hdr(&Dev_hdr, &File_hdr)) {
		case 0:			/* configuration matches */
			break;
		case 1:			/* all but sample rate matches */
			if (Force) {
				Error(stderr,
		    T("%s: WARNING: appending %.3fkHz data to %s (%.3fkHz)\n"),
				prog, ((double)Dev_hdr.sample_rate / 1000.),
				Ofile, ((double)File_hdr.sample_rate / 1000.));
				break;
			}		/* if not -f, fall through */

		default:		/* encoding mismatch */
			(void) audio_enc_to_str(&Dev_hdr, msg);
			Error(stderr,
			    T("%s: device encoding [%s]\n"), prog, msg);
			(void) audio_enc_to_str(&File_hdr, msg);
			Error(stderr,
			    T("\tdoes not match file encoding [%s]\n"), msg);
			exit(1);
		}
	} else if (!isatty(ofd)) {
		if (audio_write_filehdr(ofd, &Dev_hdr, Info, Ilen) !=
		    AUDIO_SUCCESS) {
			Error(stderr, T("%s: error writing header for \n"), prog);
			perror(Ofile);
			exit(1);
		}
	}

	/* If -v flag, set the record volume now */
	if (Volume != ~0) {
		vol = (double) Volume / (double) MAX_GAIN;
		(void) audio_get_record_gain(Audio_fd, &Savevol);
		err = audio_set_record_gain(Audio_fd, &vol);
		if (err != AUDIO_SUCCESS) {
			Error(stderr,
			    T("%s: could not set record volume for %s\n"),
			    prog, Audio_dev);
			exit(1);
		}
	}

	if (Balance != ~0) {
		(void) audio_get_record_balance(Audio_fd, &Savebal);
		err = audio_set_record_balance(Audio_fd, &Balance);
		if (err != AUDIO_SUCCESS) {
			Error(stderr,
			    T("%s: could not set record balance for %s\n"),
			    prog, Audio_dev);
			exit(1);
		}
	}

	/* If -m flag, set monitor volume now */
	if (Monvol != ~0) {
		vol = (double) Monvol / (double) MAX_GAIN;
		(void) audio_get_monitor_gain(Audio_fd, &Savemonvol);
		err = audio_set_monitor_gain(Audio_fd, &vol);
		if (err != AUDIO_SUCCESS) {
			Error(stderr,
			    T("%s: could not set monitor volume for %s\n"),
			    prog, Audio_dev);
			exit(1);
		}
	}

	/* If -p flag, set the input port */
	if (Port != 0) {
		(void) audio_get_record_port(Audio_fd, &Saveport);
		err = audio_set_record_port(Audio_fd, &Port);
		if (err != AUDIO_SUCCESS) {
			Error(stderr,
			      T("%s: could not set input port %s\n"),
			      prog, Audio_dev);
			exit(1);
		}
	}

	if (isatty(ofd)) {
#ifdef notdef
		/* XXX - maybe if we add a Verbose flag? ... */
		Error(stderr, T("%s: No files - setting audio device parameters.\n"),
		      prog);
#endif
		close(Audio_fd);
		exit(0);
	}

	/* Set up SIGINT handler so that final buffers may be flushed */
	signal(SIGINT, sigint);

	/*
	 * At this point, we're (finally) ready to copy the data.
	 * Init a poll() structure, to use when there's nothing to read.
	 */
	if (Time > 0)
		Limit = audio_secs_to_bytes(&Dev_hdr, Time);
	pfd.fd = Audio_fd;
	pfd.events = POLLIN;
	while ((Limit == AUDIO_UNKNOWN_SIZE) || (Limit != 0)) {
		/* Fill the buffer or read to the time limit */
		cnt = read(Audio_fd, (char *)buf,
		    ((Limit != AUDIO_UNKNOWN_SIZE) && (Limit < sizeof (buf)) ?
		    (int)Limit : sizeof (buf)));

		if (cnt == 0)		/* normally, eof can't happen */
			break;

		/* If error, probably have to wait for input */
		if (cnt < 0) {
			if (Cleanup)
				break;		/* done if ^C seen */
			switch (errno) {
			case EAGAIN:
#ifdef SUNOS41	/* same on SVr4 */
			case EWOULDBLOCK:
#endif
				(void) poll(&pfd, 1L, -1);
				break;
			default:
				Error(stderr, T("%s: error reading "), prog);
				perror(Audio_dev);
				exit(1);
			}
			continue;
		}
		err = write(ofd, (char *)buf, cnt);
		if (err != cnt) {
			Error(stderr, T("%s: error writing "), prog);
			perror(Ofile);
			break;
		}
		Size += cnt;
		if (Limit != AUDIO_UNKNOWN_SIZE)
			Limit -= cnt;
	}

	/* Attempt to rewrite the data_size field of the file header */
	if (!Append || (Oldsize != AUDIO_UNKNOWN_SIZE)) {
		if (Append)
			Size += Oldsize;
		(void) audio_rewrite_filesize(ofd, Size);
	}

	(void) close(ofd);			/* close input file */


	/* Check for error during record */
	if (audio_get_record_error(Audio_fd, (unsigned *)&err) != AUDIO_SUCCESS)
		Error(stderr, T("%s: error reading device status\n"), prog);
	else if (err)
		Error(stderr, T("%s: WARNING: Data overflow occurred\n"), prog);

	/* Reset record volume, balance and monitor volume */
	if (Volume != ~0) {
		(void) audio_set_record_gain(Audio_fd, &Savevol);
	}
	if (Balance != ~0) {
		(void) audio_set_record_balance(Audio_fd, &Savebal);
	}
	if (Monvol != ~0) {
		(void) audio_set_monitor_gain(Audio_fd, &Savemonvol);
	}
	/* Reset input port */
	if (Port != 0)
		(void) audio_set_record_port(Audio_fd, &Saveport);

	(void) close(Audio_fd);

	exit(0);
/*NOTREACHED*/
}

/* Parse an unsigned integer */
parse_unsigned(
	char*		str,
	unsigned*	dst,
	char*		flag)
{
	char		x;

	if (sscanf(str, "%u%c", dst, &x) != 1) {
		Error(stderr, T("%s: invalid value for %s\n"), prog, flag);
		return (1);
	}
	return (0);
}

/*
 * set the sample rate. assume anything is ok. check later on to make sure 
 * the sample rate is valid.
 */
int
parse_sample_rate(
	char*		s,
	unsigned*	rate)
{
	char*		cp;
	double		drate;

	/* 
	 * check if it's "cd" or "dat" or "voice". these also set 
	 * the precision and encoding, etc.
	 */
	if (strcasecmp(s, "dat") == 0) {
		drate = 48000.0;
	} else if (strcasecmp(s, "cd") == 0) {
		drate = 44100.0;
	} else if (strcasecmp(s, "voice") == 0) {
		drate = 8000.0;
	} else {
		/* just do an atof */
		drate = atof(s);

		/* 
		 * if the first non-digit is a "k" multiply by 1000, 
		 * if it's an "h", leave it alone. anything else, 
		 * return an error.
		 */

		/* 
		 * XXX bug alert: could have multiple "." in string
		 * and mess things up.
		 */
		for(cp = s; *cp && (isdigit(*cp) || (*cp == '.')); cp++)
			;
		if (*cp != NULL) {
			if ((*cp == 'k') || (*cp == 'K')) {
				drate *= 1000.0;
			} else if ((*cp != 'h') || (*cp != 'H')) {
				/* bogus! */
				Error(stderr, 
				      T("invalid sample rate spec.: %s\n"), s);
				return(1);
			}
		}

	}

	*rate = irint(drate);
	return(0);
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
