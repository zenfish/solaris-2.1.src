/*
 * Copyright (c) 1991 Sun Microsystems, Inc. All rights reserved.
 */

#ident	"@(#)fdformat.c	1.2	92/08/27 SMI"	/* from SunOS4.1.2 1.6 */

/*
 * fdformat program - formats floppy disks, and then adds a label to them
 *
 */

#include <stdio.h>
#include <fcntl.h>
#include <sys/ioccom.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/time.h>
#include <sys/file.h>
#include <string.h>
#include <memory.h>
#include <sys/dklabel.h>
#include <sys/ioctl.h>
#include <sys/dkio.h>
#include <sys/fdio.h>
#include <errno.h>
#include <sys/vtoc.h>

/* DEFINES */
#define getbyte(A,N)	(((unsigned char *)(&(A)))[N])
#define htols(S)	((getbyte(S, 1) <<8) | getbyte(S, 0))
#define uppercase(c)	((c)>= 'a' && (c) <= 'z' ? (c) - 'a' + 'A' : (c))
#define min(a,b)	((a) < (b) ? (a) : (b))

/* INITIALIZED DATA */
char	*dev_name = "/dev/rdiskette";
char	*nullstring = "";
/* default ascii label is high density */
char	*asciilabel = "3.5\" floppy cyl 80 alt 0 hd 2 sec 18";
int	fd_debug = 1;	/* 1 if debug XXX */

/* UNINITIALIZED DATA */
struct fd_char fdchar;
struct dk_label Label;

/* EXTERN */
extern char     *optarg;
extern int	optind;

/* for verify buffers */
char	*ibuf1;
char	*obuf;

int	b_flag = 0;	/* install a volume label to the dos diskette */
int	d_flag = 0;	/* format the diskette in dos format */
int	e_flag;		/* "eject" diskette when done (if supported) */
int	f_flag;		/* "force" (no confirmation before start) flag */
int	l_flag;		/* low density flag */
int	x_flag = 0;	/* skip the format, only install SunOS label or */
			/* DOS file system */
int	n_flag = 0;	/* format the diskette in NEC-DOS format */
int	m_flag = 0;	/* medium density */
int	v_flag = 0;	/* verify format/diskette flag */
int	z_flag = 0;	/* debugging only, setting partial formatting */

char	*myname;

/* FDRAW ioctl command structures for seeking and formatting */
struct fd_raw fdr_seek = {
	0x0f, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	3,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0,
	0
};

struct fd_raw fdr_form = {
	0x4d, 0, 2, 0, 0x54, (char)0xe5, 0, 0, 0, 0,
	6,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0,	/* nbytes */
	0	/* addr */
};


u_char bootsec_NEC[512] = {

	0xeb, 0x1c, 0x90, 0x4e, 0x45, 0x43, 0x20, 0x32,
	0x2e, 0x30, 0x30, 0x0, 0x4, 0x1, 0x1, 0x0,
	0x2, 0xc0, 0x0, 0xd0, 0x4, 0xfe, 0x2, 0x0,
	0x8, 0x0, 0x2, 0x0, 0x0, 0x0, 0x33, 0xc0,
	0x8e, 0xd8, 0x8e, 0xc0, 0x8e, 0xd0, 0xbc, 0x8a,
	0x2, 0xfc, 0xbe, 0xb, 0x0, 0x2e, 0xad, 0x3d,
	0x80, 0x0, 0x75, 0x38, 0xbe, 0xb9, 0x1, 0xb8,
	0x0, 0xa, 0xcd, 0x18, 0xb4, 0xc, 0xcd, 0x18,
	0xb4, 0x12, 0xcd, 0x18, 0xe, 0x1f, 0x33, 0xc0,
	0x8e, 0xc0, 0xb8, 0x0, 0xa0, 0x26, 0xf6, 0x6,
	0x1, 0x5, 0x8, 0x74, 0x3, 0xb8, 0x0, 0xe0,
	0x8e, 0xc0, 0xbf, 0x40, 0x1, 0xac, 0xa, 0xc0,
	0x74, 0x4, 0xaa, 0x47, 0xeb, 0xf7, 0xb0, 0x6,
	0xe6, 0x37, 0xeb, 0xfe, 0x3d, 0x0, 0x2, 0x75,
	0xe, 0x2e, 0x83, 0x7c, 0xd, 0x1, 0x74, 0xbc,
	0x2e, 0x80, 0x7c, 0x8, 0xfd, 0x74, 0xb5, 0xa0,
	0x84, 0x5, 0x24, 0xf0, 0xbb, 0x0, 0x2, 0xc7,
	0x6, 0x2, 0x2, 0x5, 0x1, 0xba, 0x6, 0x0,
	0xc7, 0x6, 0x4, 0x2, 0x0, 0x8, 0xc7, 0x6,
	0x6, 0x2, 0x0, 0x10, 0xb5, 0x2, 0x2e, 0x80,
	0x7c, 0x8, 0xf9, 0x75, 0x13, 0x3c, 0x90, 0x74,
	0x15, 0xc7, 0x6, 0x2, 0x2, 0x6, 0x1, 0xba,
	0x8, 0x0, 0xc7, 0x6, 0x6, 0x2, 0x0, 0x12,
	0xa8, 0x80, 0x75, 0x19, 0xeb, 0x2e, 0xc7, 0x6,
	0x2, 0x2, 0xf, 0x1, 0xba, 0x1, 0x1, 0xc7,
	0x6, 0x4, 0x2, 0x0, 0x2, 0xc7, 0x6, 0x6,
	0x2, 0x0, 0x1e, 0xeb, 0x17, 0xbb, 0x0, 0x4,
	0xc7, 0x6, 0x2, 0x2, 0x4, 0x1, 0xc7, 0x6,
	0x4, 0x2, 0x0, 0x14, 0xc7, 0x6, 0x6, 0x2,
	0x0, 0x20, 0xb5, 0x3, 0xbd, 0x0, 0x6, 0xb1,
	0x0, 0xa0, 0x84, 0x5, 0xe8, 0x5f, 0x0, 0x1e,
	0xe, 0x1f, 0x51, 0xb9, 0xb, 0x0, 0xbe, 0xe9,
	0x1, 0xbf, 0x0, 0x6, 0x26, 0xf6, 0x45, 0xb,
	0x8, 0x74, 0x3, 0x83, 0xc7, 0x20, 0xf3, 0xa6,
	0x74, 0x8, 0x59, 0x1f, 0xbe, 0xcf, 0x1, 0xe9,
	0x1d, 0xff, 0x59, 0x1f, 0xbe, 0x0, 0xf0, 0xb4,
	0x1, 0x8b, 0x1e, 0x4, 0x2, 0x8b, 0x16, 0x2,
	0x2, 0xbd, 0x94, 0x19, 0x8e, 0xc5, 0xbd, 0x60,
	0x0, 0x89, 0x2e, 0x0, 0x2, 0x33, 0xff, 0xa0,
	0x84, 0x5, 0xe8, 0x19, 0x0, 0xb2, 0x1, 0xe8,
	0x37, 0x0, 0x74, 0xd, 0xe8, 0xf, 0x0, 0xe8,
	0x31, 0x0, 0x74, 0x5, 0xe8, 0x7, 0x0, 0xeb,
	0xee, 0xea, 0x0, 0x0, 0x60, 0x0, 0x50, 0xc6,
	0x6, 0x8, 0x2, 0xa, 0x90, 0xb4, 0xd6, 0xcd,
	0x1b, 0x73, 0xc, 0xfe, 0xe, 0x8, 0x2, 0x74,
	0x8, 0xb4, 0x7, 0xcd, 0x1b, 0xeb, 0xee, 0x58,
	0xc3, 0x58, 0x58, 0xbe, 0xdf, 0x1, 0xe9, 0xbe,
	0xfe, 0xfe, 0xc1, 0x80, 0xf6, 0x1, 0x53, 0x50,
	0x1e, 0x8e, 0x1e, 0x0, 0x2, 0x26, 0x8a, 0x46,
	0x0, 0x45, 0x88, 0x5, 0x47, 0x75, 0xc, 0x36,
	0xc7, 0x6, 0x0, 0x2, 0x60, 0x10, 0x36, 0x8e,
	0x1e, 0x0, 0x2, 0x4b, 0x75, 0xe7, 0x33, 0xed,
	0x1f, 0x58, 0x5b, 0x2b, 0xf3, 0x80, 0xdc, 0x0,
	0x8b, 0x1e, 0x6, 0x2, 0x3b, 0xf3, 0x73, 0x6,
	0xa, 0xe4, 0x75, 0x2, 0x8b, 0xde, 0xb, 0xf6,
	0xc3, 0x54, 0x68, 0x69, 0x73, 0x20, 0x69, 0x73,
	0x20, 0x74, 0x68, 0x65, 0x20, 0x64, 0x61, 0x74,
	0x61, 0x20, 0x64, 0x69, 0x73, 0x6b, 0x0, 0x4e,
	0x6f, 0x20, 0x73, 0x79, 0x73, 0x74, 0x65, 0x6d,
	0x20, 0x66, 0x69, 0x6c, 0x65, 0x73, 0x0, 0x49,
	0x2f, 0x4f, 0x20, 0x65, 0x72, 0x72, 0x6f, 0x72,
	0x0, 0x49, 0x4f, 0x20, 0x20, 0x20, 0x20, 0x20,
	0x20, 0x53, 0x59, 0x53, 0x55, 0x8b, 0xec, 0x83,
	0xec, 0x2e, 0x56, 0xc7, 0x46, 0xf6, 0x0, 0x0

};


/*
 *	MS-DOS Disk layout:
 *
 *	--------------------
 *	|    Boot sector    |
 *	|-------------------|
 *	|   Reserved area   |
 *	|-------------------|
 *	|	FAT #1      |
 *	|-------------------|
 *	|	FAT #2      |
 *	|-------------------|
 *	|   Root directory  |
 *	|-------------------|
 *	|     File area     |
 *	|___________________|
 *
 */

/*
 * The following is a copy of MS-DOS 3.3 boot block.
 * It consists of the BIOS parameter block, and a disk
 * bootstrap program.
 *
 * The BIOS parameter block contains the right value
 * for the 3.5" quad-density 1.44M floppy format.
 *
 */
u_char bootsec[512] = {
	0xeb, 0x34, 0x90,	/* 8086 short jump + displacement + NOP */
	'M', 'S', 'D', 'O', 'S', '3', '.', '3',	/* OEM name & version */
	0, 2, 1, 1, 0,		/* Start of BIOS parameter block */
	2, 224, 0, 0x40, 0xb, 0xf0, 9, 0,
	18, 0, 2, 0, 0, 0,	/* End of BIOS parameter block */
	0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
	0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x12,
	0x0, 0x0, 0x0, 0x0,
	0x1, 0x0, 0xfa, 0x33,	/* 0x34, start of the bootstrap. */
	0xc0, 0x8e, 0xd0, 0xbc, 0x0, 0x7c, 0x16, 0x7,
	0xbb, 0x78, 0x0, 0x36, 0xc5, 0x37, 0x1e, 0x56,
	0x16, 0x53, 0xbf, 0x2b, 0x7c, 0xb9, 0xb, 0x0,
	0xfc, 0xac, 0x26, 0x80, 0x3d, 0x0, 0x74, 0x3,
	0x26, 0x8a, 0x5, 0xaa, 0x8a, 0xc4, 0xe2, 0xf1,
	0x6, 0x1f, 0x89, 0x47, 0x2, 0xc7, 0x7, 0x2b,
	0x7c, 0xfb, 0xcd, 0x13, 0x72, 0x67, 0xa0, 0x10,
	0x7c, 0x98, 0xf7, 0x26, 0x16, 0x7c, 0x3, 0x6,
	0x1c, 0x7c, 0x3, 0x6, 0xe, 0x7c, 0xa3, 0x3f,
	0x7c, 0xa3, 0x37, 0x7c, 0xb8, 0x20, 0x0, 0xf7,
	0x26, 0x11, 0x7c, 0x8b, 0x1e, 0xb, 0x7c, 0x3,
	0xc3, 0x48, 0xf7, 0xf3, 0x1, 0x6, 0x37, 0x7c,
	0xbb, 0x0, 0x5, 0xa1, 0x3f, 0x7c, 0xe8, 0x9f,
	0x0, 0xb8, 0x1, 0x2, 0xe8, 0xb3, 0x0, 0x72,
	0x19, 0x8b, 0xfb, 0xb9, 0xb, 0x0, 0xbe, 0xd6,
	0x7d, 0xf3, 0xa6, 0x75, 0xd, 0x8d, 0x7f, 0x20,
	0xbe, 0xe1, 0x7d, 0xb9, 0xb, 0x0, 0xf3, 0xa6,
	0x74, 0x18, 0xbe, 0x77, 0x7d, 0xe8, 0x6a, 0x0,
	0x32, 0xe4, 0xcd, 0x16, 0x5e, 0x1f, 0x8f, 0x4,
	0x8f, 0x44, 0x2, 0xcd, 0x19, 0xbe, 0xc0, 0x7d,
	0xeb, 0xeb, 0xa1, 0x1c, 0x5, 0x33, 0xd2, 0xf7,
	0x36, 0xb, 0x7c, 0xfe, 0xc0, 0xa2, 0x3c, 0x7c,
	0xa1, 0x37, 0x7c, 0xa3, 0x3d, 0x7c, 0xbb, 0x0,
	0x7, 0xa1, 0x37, 0x7c, 0xe8, 0x49, 0x0, 0xa1,
	0x18, 0x7c, 0x2a, 0x6, 0x3b, 0x7c, 0x40, 0x38,
	0x6, 0x3c, 0x7c, 0x73, 0x3, 0xa0, 0x3c, 0x7c,
	0x50, 0xe8, 0x4e, 0x0, 0x58, 0x72, 0xc6, 0x28,
	0x6, 0x3c, 0x7c, 0x74, 0xc, 0x1, 0x6, 0x37,
	0x7c, 0xf7, 0x26, 0xb, 0x7c, 0x3, 0xd8, 0xeb,
	0xd0, 0x8a, 0x2e, 0x15, 0x7c, 0x8a, 0x16, 0xfd,
	0x7d, 0x8b, 0x1e, 0x3d, 0x7c, 0xea, 0x0, 0x0,
	0x70, 0x0, 0xac, 0xa, 0xc0, 0x74, 0x22, 0xb4,
	0xe, 0xbb, 0x7, 0x0, 0xcd, 0x10, 0xeb, 0xf2,
	0x33, 0xd2, 0xf7, 0x36, 0x18, 0x7c, 0xfe, 0xc2,
	0x88, 0x16, 0x3b, 0x7c, 0x33, 0xd2, 0xf7, 0x36,
	0x1a, 0x7c, 0x88, 0x16, 0x2a, 0x7c, 0xa3, 0x39,
	0x7c, 0xc3, 0xb4, 0x2, 0x8b, 0x16, 0x39, 0x7c,
	0xb1, 0x6, 0xd2, 0xe6, 0xa, 0x36, 0x3b, 0x7c,
	0x8b, 0xca, 0x86, 0xe9, 0x8a, 0x16, 0xfd, 0x7d,
	0x8a, 0x36, 0x2a, 0x7c, 0xcd, 0x13, 0xc3, '\r',
	'\n', 'N', 'o', 'n', '-', 'S', 'y', 's',
	't', 'e', 'm', ' ', 'd', 'i', 's', 'k',
	' ', 'o', 'r', ' ', 'd', 'i', 's', 'k',
	' ', 'e', 'r', 'r', 'o', 'r', '\r', '\n',
	'R', 'e', 'p', 'l', 'a', 'c', 'e', ' ',
	'a', 'n', 'd', ' ', 's', 't', 'r', 'i',
	'k', 'e', ' ', 'a', 'n', 'y', ' ', 'k',
	'e', 'y', ' ', 'w', 'h', 'e', 'n', ' ',
	'r', 'e', 'a', 'd', 'y', '\r', '\n', '\0',
	'\r', '\n', 'D', 'i', 's', 'k', ' ', 'B',
	'o', 'o', 't', ' ', 'f', 'a', 'i', 'l',
	'u', 'r', 'e', '\r', '\n', '\0', 'I', 'O',
	' ', ' ', ' ', ' ', ' ', ' ', 'S', 'Y',
	'S', 'M', 'S', 'D', 'O', 'S', ' ', ' ',
	' ', 'S', 'Y', 'S', '\0', 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0x55, 0xaa
};


struct bios_param_blk {
	u_char	b_bps[2];		/* bytes per sector */
	u_char  b_spcl;			/* sectors per alloction unit */
	u_char  b_res_sec[2];		/* reserved sectors, starting at 0 */
	u_char  b_nfat;			/* number of FATs */
	u_char  b_rdirents[2];		/* number of root directory entries */
	u_char  b_totalsec[2];		/* total sectors in logical image */
	char    b_mediadescriptor;	/* media descriptor byte */
	u_char	b_fatsec[2];		/* number of sectors per FAT */
	u_char	b_spt[2];		/* sectors per track */
	u_char	b_nhead[2];		/* number of heads */
	u_char	b_hiddensec[2];		/* number of hidden sectors */
};


main(argc, argv)
int	argc;
char	**argv;
{
	int	fd;
	char	*args;
	int	i, j;
	int	transfer_rate;	/* transfer rate code */
	int	spt;	/* sectors per track */
	int	sec_size;	/* sector size */
	u_char	max_cyl;	/* max number of cylinders */
	int	medium;		/* = 1 if medium density */
	int	cyl, hd;
	u_char	*fbuf, *p;
	int	chgd;	/* for testing disk changed/present */
	char	filename[DK_DEVLEN+8];
	char	*doslabel;
	int	iargc;
	char	**iargv;

	iargc = argc;
	iargv = argv;

	myname = "fdformat";

while ((i = getopt(argc, argv, "b: d e f l L m x n v V Z t:")) != -1) {
		switch (i) {

		case 'b':
			b_flag++;
			doslabel = strdup(optarg);
			break;

		case 'd':
			/* format a dos diskette */
			d_flag++;
			break;

		case 'e':
			/* eject diskette when done */
			e_flag++;
			break;

		case 'f':
			/* don't ask for confirmation */
			f_flag++;
			break;

		case 'l':
		case 'L':
			/* format a 720 k disk */
			l_flag++;
			break;

		case 'm':
			/* format a 1.2 Mb disk */
			m_flag++;
			break;

		case 'x':
			x_flag++;
			break;

		case 'v':
		case 'V':
			/* verify the diskette */
			v_flag++;
			break;

		case 'Z':
			/* for debug only, format cyl 0 only */
			if (!fd_debug) {
				usage("unknown argument");
				/* NOTREACHED */
			}
			(void)printf("\nFormat cyl Zero only\n" );
			z_flag++;
			break;

		case 't':
			/* Type of formatting: nec or dos */
			if (!strcmp(optarg, "nec")) {
				n_flag++;
			}
			if (!strcmp(optarg, "dos")) {
				d_flag++;
			}
			break;
		default:
			usage(" ");
			/* NOTREACHED */
		}
	}


	if (optind < argc -1) {
		usage("more than one device name argument");
		/* NOTREACHED */
	}

	if (optind == argc -1) {
		dev_name = argv[optind];
	}

	if (n_flag && d_flag) {
		(void) usage("switches nec and dos incompatibles");
		/* NOTREACHED */
	}

	if (n_flag && !m_flag) {
		(void) usage("switch -m required for NEC-DOS");
		/* NOTREACHED */
	}

	if (l_flag && m_flag) {
		(void) usage("switches -l and -m incompatibles");
		/* NOTREACHED */
	}
			
	if (d_flag && m_flag) {
		(void) usage("switches -d and -m incompatibles");
		/* NOTREACHED */
	}

	/*
	 * If there isn't an absolute pathname then build one
	 * up.  It is assumed that if it is a relative path name then
	 * it is just the logical device.  This is the same way format
	 * does it.
	 */
	if (dev_name[0] != '/') {
		filename[0] = '\0';
		if (strcmp(dev_name, "diskette") == 0) {
			(void) strcat(filename, "/dev/r");
			(void) strcat(filename, dev_name);
			
		} else if (strcmp(dev_name, "rdiskette") == 0) {
			(void) strcat(filename, "/dev/");
			(void) strcat(filename, dev_name);
		}
		else {
			if (dev_name[0] == 'r')
				(void) strcat(filename, "/dev/");
			else
				(void) strcat(filename, "/dev/r");
			(void) strncat(filename, dev_name, DK_DEVLEN);
			i = strlen(filename);
			filename[i] = 'c';
			filename[i+1] = '\0';
		}
		dev_name = filename;
	}

	if (!f_flag && !x_flag) {
		(void) printf("Press return to start formatting floppy. ");
		while (getchar() != '\n')
			;
	}

	if ((fd = open(dev_name, O_NDELAY | O_RDWR | O_EXCL)) == -1){
		if (errno == EROFS) {
			(void) fprintf(stderr,
					"%s: \"%s\" is write protected\n",
					myname, dev_name);
			exit(1);
		}
		/* XXX ought to check for "drive not installed", etc. */
		(void) fprintf(stderr, "%s: could not open \"%s\": ", myname,
				dev_name);
		perror(nullstring);
		exit(1);
	}

	/*
	 * for those systems that support this ioctl, they will
	 * return whether or not a diskette is in the drive.
	 * for those that don't support it, we ignore error.
	 */
	if ((ioctl(fd, FDGETCHANGE, &chgd) == 0) &&
	    (chgd & FDGC_CURRENT)) {
		(void) fprintf(stderr, "%s: no diskette in drive\n", myname);
		exit(4);
	}

	/* find out the characteristics of the drive/controller */
	if (ioctl(fd, FDIOGCHAR, &fdchar) == -1) {
		(void) fprintf(stderr, "%s: FDIOGCHAR failed, ", myname);
		perror(nullstring);
		exit(3);
	}
	if (l_flag) {
		medium = 0;
		transfer_rate = 250;
		spt = 9;
		max_cyl = 80;
		sec_size = 512;
	} else if (m_flag) {
		medium = 1;
		transfer_rate = 500;
		spt = 8;
		max_cyl = 77;
		sec_size = 1024;
	} else {
		medium = 0;
		transfer_rate = 500;
		spt = 18;
		max_cyl = 80;
		sec_size = 512;
	}

	if ((transfer_rate != fdchar.fdc_transfer_rate) ||
		(spt != fdchar.fdc_secptrack)) {
		fdchar.fdc_transfer_rate = transfer_rate;
		fdchar.fdc_secptrack = spt;
		fdchar.fdc_ncyl = max_cyl;
		fdchar.fdc_sec_size = sec_size;
		fdchar.fdc_medium = medium;

		if (ioctl(fd, FDIOSCHAR, &fdchar) == -1) {
			(void) fprintf(stderr, "%s: FDIOSCHAR failed, ",
				myname);
			perror(nullstring);
			exit(3);
		}
	}

	if (x_flag)
		goto skipformat;

	/*
	 * do the format, a track at a time
	 */
	if ((fbuf = (u_char *)malloc((unsigned)(4 * spt))) == 0) {
		(void) fprintf(stderr, "%s: can't malloc format header buffer, ",
			myname);
		perror(nullstring);
		exit(3);
	}
	for (cyl = 0; cyl < (z_flag ? 1 : fdchar.fdc_ncyl); cyl++) {
		fdr_seek.fdr_cmd[2] = cyl;
		if (ioctl(fd, FDRAW, &fdr_seek) == -1) {	/* seek */
			(void) fprintf(stderr, "%s: seek to cyl %d failed\n",
			    myname, cyl);
			exit(3);
		}
		for (hd = 0; hd < fdchar.fdc_nhead; hd++) {
			p = (u_char *)fbuf;
			for (i=1; i<=spt; i++) {
				*p++ = cyl;
				*p++ = hd;
				*p++ = i; /* sector# */
				*p++ = m_flag ? 3 : 2; /* sector size */
			}
			fdr_form.fdr_cmd[1] = (hd<<2);
			fdr_form.fdr_cmd[2] = m_flag ? 3 : 2;
			fdr_form.fdr_cmd[3] = spt;
			fdr_form.fdr_nbytes = 4*spt;
			fdr_form.fdr_addr = (char *)fbuf;
			if (ioctl(fd, FDRAW, &fdr_form) == -1) {
				(void) fprintf(stderr,
				    "%s: format of cyl %d head %d failed\n",
				    myname, cyl, hd);
				exit(3);
			}
			if (fdr_form.fdr_result[0] & 0xc0) {
				if (fdr_form.fdr_result[1] & 0x02) {
					(void) fprintf(stderr,
					    "%s: diskette is write protected\n",
					    myname);
					exit(3);
				}
				(void) fprintf(stderr,
				    "%s: format of cyl %d head %d failed\n",
				    myname, cyl, hd);
				exit(3);
			}

		}
		/*
		 *  do a verify
		 */
		if (v_flag || (cyl == 0)) {
			/* HARDCODED bytes per sector! */
			verify(fd, 2 * cyl * fdchar.fdc_secptrack,
			    fdchar.fdc_secptrack * (m_flag ? 1024 : 512) * 2);

		}
		/* write some progress msg when each cylinder is done. */
		printf(".");
		fflush(stdout);
	}
	printf("\n");

skipformat:
	if (lseek(fd, (off_t)0, 0) != 0) {
		(void) fprintf(stderr, "%s: seek to blk 0 failed, ",
		    myname);
		perror(nullstring);
		exit(3);
	}

	if (n_flag) {
		u_short fatsec;
		u_short rdirsec;
		u_short totalsec;
		char	fat_rdir[1024];
		struct	bios_param_blk *bpb;

		bpb = (struct bios_param_blk *)&(bootsec_NEC[0xb]);
		if (write(fd, &bootsec_NEC[0], 1024) != 1024) {
			(void)fprintf(stderr, "%s: write of NEC-DOS boot sector failed, ",
			    myname);
			perror(nullstring);
			exit(3);
		}
		(void) memset(fat_rdir, (char)0, 1024);
		fatsec = bpb->b_fatsec[0];
		for (i = 0; i < (int)bpb->b_nfat * (int)fatsec; ++i) {
			if ((i % (int)fatsec) == 0) {
				fat_rdir[0] = bpb->b_mediadescriptor;
				fat_rdir[1] = 0xff;
				fat_rdir[2] = 0xff;
				fat_rdir[3] = 0xff;
				fat_rdir[4] = 0xff;
				fat_rdir[5] = 0xff;
			} else {
				fat_rdir[0] = 0;
				fat_rdir[1] = 0;
				fat_rdir[2] = 0;
				fat_rdir[3] = 0;
				fat_rdir[4] = 0;
				fat_rdir[5] = 0;
			}
			if (write(fd, &fat_rdir[0], 1024) != 1024) {
				(void)fprintf(stderr, "%s: write of NEC-DOS File Allocation Table failed, ",
			    	myname);
				perror(nullstring);
				exit(3);
			}
		}
		rdirsec = (int)htols(bpb->b_rdirents[0]) * 32 /1024; 


		if (b_flag) {
			struct  timeval tv;
			struct	tm	*tp;
			u_short	dostime;
			u_short	dosday;

			/* the label can be no more than 11 characters */
			j = min(11, (int)strlen(doslabel));
			for (i = 0; i < j; i++) {
				fat_rdir[i] = uppercase(doslabel[i]);
			}
			for (; i < 11; i++) {
				fat_rdir[i] = ' ';
			}
			fat_rdir[0xb] = 0x28;
			(void) gettimeofday(&tv, (struct timezone *)0);
			tp = localtime(&tv.tv_sec);
			dostime = tp->tm_sec / 2;   /* get the time & day into DOS format */
			dostime |= tp->tm_min << 5;
			dostime |= tp->tm_hour << 11;
			dosday = tp->tm_mday;
			dosday |= (tp->tm_mon + 1) << 5;
			dosday |= (tp->tm_year - 80) << 9;
			fat_rdir[0x16] = getbyte(dostime, 1);
			fat_rdir[0x17] = getbyte(dostime, 0);
			fat_rdir[0x18] = getbyte(dosday, 1);
			fat_rdir[0x19] = getbyte(dosday, 0);

			if (write(fd, &fat_rdir[0], 1024) != 1024) {
				(void)fprintf(stderr, "%s: write of NEC-DOS root directory failed, ",
			    	myname);
				perror(nullstring);
				exit(3);
			}
			(void) memset(fat_rdir, (char)0, 512);
			i = 1;
		} else {
			i = 0;
		}
		for (; i < (int)rdirsec; ++i) {
			if (write(fd, &fat_rdir[0], 1024) != 1024) {
				(void)fprintf(stderr, "%s: write of NEC-DOS root directory failed, ",
			    	myname);
				perror(nullstring);
				exit(3);
			}
		}
	}

	if (d_flag) {
		u_short fatsec;
		u_short rdirsec;
		u_short totalsec;
		char	fat_rdir[512];
		struct	bios_param_blk *bpb;

		bpb = (struct bios_param_blk *)&(bootsec[0xb]);
		bpb->b_bps[0] = 512 & 0xff;
		bpb->b_bps[1] = 512 >> 8;
		bpb->b_res_sec[0] = 1;
		bpb->b_res_sec[1] = 0;
		bpb->b_nfat = 2;
		totalsec = fdchar.fdc_ncyl * fdchar.fdc_nhead *
				fdchar.fdc_secptrack;
		bpb->b_totalsec[0] = getbyte(totalsec, 1);
		bpb->b_totalsec[1] = getbyte(totalsec, 0);
		bpb->b_spt[0] = fdchar.fdc_secptrack;
		bpb->b_spt[1] = 0;
		bpb->b_nhead[0] = fdchar.fdc_nhead;
		bpb->b_nhead[1] = 0;
		bpb->b_hiddensec[0] = 0;
		bpb->b_hiddensec[1] = 0;
		if (l_flag) {
			bpb->b_spcl = 2;
			rdirsec = 112;
			bpb->b_mediadescriptor = 0xf9;
			bpb->b_fatsec[0] = 3;
			bpb->b_fatsec[1] = 0;
		} else {
			bpb->b_spcl = 1;
			rdirsec = 224;
			bpb->b_mediadescriptor = 0xf0;
			bpb->b_fatsec[0] = 9;
			bpb->b_fatsec[1] = 0;
		}
		bpb->b_rdirents[0] = getbyte(rdirsec, 1);
		bpb->b_rdirents[1] = getbyte(rdirsec, 0);
		if (write(fd, &bootsec[0], 512) != 512) {
			(void) fprintf(stderr,
				"%s: write of MS-DOS boot sector failed, ",
				myname);
			perror(nullstring);
			exit(3);
		}
		(void) memset(fat_rdir, (char)0, 512);
		fatsec = bpb->b_fatsec[0];
		for (i = 0; i < (int)bpb->b_nfat * (int)fatsec; ++i) {
			if ((i % (int)fatsec) == 0) {
				fat_rdir[0] = bpb->b_mediadescriptor;
				fat_rdir[1] = 0xff;
				fat_rdir[2] = 0xff;
			} else {
				fat_rdir[0] = 0;
				fat_rdir[1] = 0;
				fat_rdir[2] = 0;
			}
			if (write(fd, &fat_rdir[0], 512) != 512) {
				(void) fprintf(stderr,
"%s: write of MS-DOS File Allocation Table failed, ", myname);
				perror(nullstring);
				exit(3);
			}
		}
		rdirsec = (int)htols(bpb->b_rdirents[0]) * 32 / 512;
		if (b_flag) {
			struct  timeval tv;
			struct	tm	*tp;
			u_short	dostime;
			u_short	dosday;

			/* the label can be no more than 11 characters */
			j = min(11, (int)strlen(doslabel));
			for (i = 0; i < j; i++) {
				fat_rdir[i] = uppercase(doslabel[i]);
			}
			for (; i < 11; i++) {
				fat_rdir[i] = ' ';
			}
			fat_rdir[0xb] = 0x28;
			(void) gettimeofday(&tv, (struct timezone *)0);
			tp = localtime(&tv.tv_sec);
			/* get the time & day into MS-DOS format */
			dostime = tp->tm_sec / 2;
			dostime |= tp->tm_min << 5;
			dostime |= tp->tm_hour << 11;
			dosday = tp->tm_mday;
			dosday |= (tp->tm_mon + 1) << 5;
			dosday |= (tp->tm_year - 80) << 9;
			fat_rdir[0x16] = getbyte(dostime, 1);
			fat_rdir[0x17] = getbyte(dostime, 0);
			fat_rdir[0x18] = getbyte(dosday, 1);
			fat_rdir[0x19] = getbyte(dosday, 0);

			if (write(fd, &fat_rdir[0], 512) != 512) {
				(void) fprintf(stderr,
"%s: write of MS-DOS root directory failed, ", myname);
				perror(nullstring);
				exit(3);
			}
			(void) memset(fat_rdir, (char)0, 512);
			i = 1;
		} else {
			i = 0;
		}
		for (; i < (int)rdirsec; ++i) {
			if (write(fd, &fat_rdir[0], 512) != 512) {
				(void) fprintf(stderr,
"%s: write of MS-DOS root directory failed, ", myname);
				perror(nullstring);
				exit(3);
			}
		}
	} else if (!m_flag) {
		/*
		 *  write a SunOS label
		 */
		register short *sp;
		short	sum;
		register short count;

		/* for compatibility, the ascii label */
		asciilabel = "3.5\" floppy cyl 80 alt 0 hd 2 sec 18";
		if (l_flag) {
			asciilabel = "3.5\" floppy cyl 80 alt 0 hd 2 sec 9";
		}
		if (m_flag) {
			asciilabel = "3.5\" floppy cyl 77 alt 0 hd 2 sec 8";
		}
		(void) strcpy(Label.dkl_asciilabel, asciilabel);
		/* old style label */
		Label.dkl_vtoc.v_version = 0;
		/* rotations per minute */
		Label.dkl_rpm = m_flag ? 360 : 300;
		Label.dkl_pcyl = max_cyl;	/* # physical cylinders */
		Label.dkl_apc = 0;	/* alternates per cylinder */
		Label.dkl_intrlv = 1;	/* interleave factor. XXX TBD better? */
		Label.dkl_ncyl = max_cyl;	/* # of data cylinders */
		Label.dkl_acyl = 0;	/* # of alternate cylinders */
		Label.dkl_nhead = 2;	/* # of heads in this partition */
		if (l_flag) {
			/* # of 512 byte sectors per track */
			Label.dkl_nsect = 9;
			j = 9;
		} else {
			/* # of 512 byte sectors per track */
			Label.dkl_nsect = 18;
			j = 18;
		}
		if (m_flag) {
			/* # of sectors per track */
			Label.dkl_nsect = 8;
			j = 8;
		}
		/* logical partitions */
		/* part. "A" is all but last cylinder */
		Label.dkl_map[ 0 ].dkl_cylno = 0;
		Label.dkl_map[ 0 ].dkl_nblk = ((max_cyl - 1) * j * 2) << m_flag;
		/* part. "B" is the last cylinder */
		Label.dkl_map[ 1 ].dkl_cylno = max_cyl - 1;
		Label.dkl_map[ 1 ].dkl_nblk = (j * 2) << m_flag;
		/* part. "C" is the whole diskette */
		Label.dkl_map[ 2 ].dkl_cylno = 0;
		Label.dkl_map[ 2 ].dkl_nblk = (max_cyl * j * 2) << m_flag;
		/* identifies this label format */
		Label.dkl_magic = DKL_MAGIC;

		/*
		 * This calculates the label checksum
		 */
		sum = 0;
		count = (sizeof (struct dk_label)) / (sizeof (short));
		/*
		 * we are generating a checksum, don't include the checksum
		 * in the rolling xor.
		 */
		count -= 1;
		sp = (short *)&Label;
		/*
		 * Take the xor of all the half-words in the label.
		 */
		while (count--)
			sum ^= *sp++;
		/* we are generating the checksum, fill it in.  */
		Label.dkl_cksum = sum;		/* xor checksum of sector */
		if (write(fd, (char *)&Label, sizeof (Label)) !=
			sizeof (Label)) {
			(void) fprintf(stderr,
				"%s: write of SunOS label failed, ", myname);
			perror(nullstring);
			exit(3);
		}
	}

	if (e_flag) {
/* XXX do ioctl to query ejectability of diskette */
		/* eject it if possible */
		if (ioctl(fd, FDEJECT, 0)) {
			(void) fprintf(stderr, "%s: could not eject diskette, ",
				myname);
			perror(nullstring);
			exit(3);
		}
	}
	exit(0);
	/* NOTREACHED */
}

usage(str)
char	*str;
{
	if (str[0] != ' ')
		(void) printf("%s: %s\n", myname, str);
	(void) printf("\n   usage: %s [-deflmv] [-b label] [-t dostype] [devname]\n", myname);
	(void) printf("      -b label install \"label\" on MS-DOS floppy\n");
	(void) printf("      -d       format MS-DOS floppy\n");
	(void) printf("      -e       eject the diskette when done\n");
	(void) printf("      -f       \"force\" - don't wait for confirmation\n");
	(void) printf("      -l       format 720k low density floppy\n");
	(void) printf("      -m       format 1.2  Medium density floppy\n");
	(void) printf("      -t dos   format MS-DOS floppy (same as -d)\n");
	(void) printf("      -t nec   format NEC-DOS floppy (with -m only)\n");
	(void) printf("      -v       verify each block of the diskette\n");
	(void) printf("      devname defaults to %s\n", dev_name);
	exit(1);
}

int	inited = 0;

verify(fd, blk, len)
int	fd;
int	blk;
int	len;
{
	off_t	off;

	if (! inited) {
		if ((ibuf1 = (char *)malloc((unsigned)(len))) == 0 ||
		    (obuf = (char *)malloc((unsigned)(len))) == 0) {
			(void) fprintf(stderr,
			    "%s: can't malloc verify buffer, ", myname);
			perror(nullstring);
			exit(4);
		}
		inited = 1;
		(void) memset(ibuf1, (char)0xA5, len);
	}

	off = (off_t)(blk * (m_flag ? 1024 : 512));

	if (lseek(fd, off, 0) != off) {
		(void) fprintf(stderr, "%s: can't seek to write verify, ",
		    myname);
		perror(nullstring);
		exit(4);
	}
	if (write(fd, ibuf1, len) != len) {
		if (blk == 0)
			(void) fprintf(stderr, "%s: check density?, ", myname);
		else
			(void) fprintf(stderr, "%s: can't write verify data, ",
			    myname);
		perror(nullstring);
		exit(4);
	}
	if (lseek(fd, off, 0) != off) {
		(void) fprintf(stderr, "%s: bad seek to read verify, ", myname);
		perror(nullstring);
		exit(4);
	}
	if (read(fd, obuf, len) != len) {
		(void) fprintf(stderr, "%s: can't read verify data, ", myname);
		perror(nullstring);
		exit(4);
	}
	if (memcmp(ibuf1, obuf, len)) {
		(void) fprintf(stderr, "%s: verify data failure", myname);
		exit(4);
	}
}


