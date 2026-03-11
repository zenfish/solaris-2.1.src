
/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 *	@(#)	fmthard.c	Version 1.4	(90/05/14)
 *
 *	Portions of this source code were provided by International
 *	Computers Limited (ICL) under a development agreement with AT&T.
 */


#ifndef lint
#ident	"@(#)fmthard.c	1.2	92/01/16 SMI"
#endif	lint


/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 * Sun Microsystems version of fmthard:
 *
 * Supports the following arguments:
 *
 *	-i		Writes VTOC to stdout, rather than disk
 *	-q		Quick check: exit code 0 if VTOC ok
 *	-d <data>	Incremental changes to the VTOC
 *	-n <vname>	Change volume name to <vname>
 *	-s <file>	Read VTOC information from <file>, or stdin ("-")
 *	-u <state>	Reboot after writing VTOC, according to <state>:
 *				boot: AD_BOOT (standard reboot)
 *				firm: AD_IBOOT (interactive reboot)
 *
 * Note that fmthard cannot write a VTOC on a unlabeled disk.
 * You must use format or SunInstall for this purpose.
 *
 * The primary motification for fmthard is to duplicate the
 * partitioning from disk to disk:
 *
 *	prtvtoc /dev/rdsk/c0t0d0s2 | fmthard -s - /dev/rdsk/c0t1d0s2
 */

#include <stdio.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/param.h>
#include <sys/stat.h>
#include <sys/open.h>
#include <sys/uadmin.h>
#include <sys/vtoc.h>
#include <sys/dkio.h>
#include <macros.h>

#ifndef	SECSIZE
#define	SECSIZE			DEV_BSIZE
#endif	SECSIZE


/*
 * Fixed Partitions
 */
#define	P_BACKUP	2	/* whole disk partition */

/*
 * External functions.
 */
extern	int	read_vtoc(int, struct vtoc *);
extern	int	write_vtoc(int, struct vtoc *);

/*
 * Externals
 */
extern	char	*optarg;
extern	int	optind;
extern	int	errno;
extern	char	*sys_errlist[];

/*
 * Internal functions.
 */
extern	int	main(int, char **);
static	void	display(struct dk_geom *, struct vtoc *, char *);
static	void	insert(char *, struct vtoc *);
static	void	load(FILE *, struct dk_geom *, struct vtoc *);
static	void	usage(void);
static	void	validate(struct dk_geom *, struct vtoc *);
static	void	vread(int, struct vtoc *, char *);
static	void	vwrite(int, struct vtoc *, char *);

/*
 * Static variables.
 */
static char	*delta;		/* Incremental update */
static short	iflag;		/* Prints VTOC w/o updating */
static short	qflag;		/* Check for a formatted disk */
static short	uflag;		/* Exit to firmware after writing  */
				/* new vtoc and reboot. Used during */
				/* installation of core floppies */

static char	*uboot = "boot";
static char	*ufirm = "firm";

int
main(argc, argv)
int	argc;
char	**argv;
{
	int		fd;
	int		c;
	char		*dfile;
	char		*vname;
	struct stat	statbuf;
	struct vtoc	disk_vtoc;
	struct dk_geom	disk_geom;
	int		n;


	dfile = NULL;
	vname = NULL;
	while ((c = getopt(argc, argv, "d:u:in:qs:")) != EOF)
		switch (c) {
		case 'd':
			delta = optarg;
			break;
		case 'i':
			++iflag;
			break;
		case 'n':
			vname = optarg;
			break;
		case 'q':
			++qflag;
			break;
		case 's':
			dfile = optarg;
			break;
		case 'u':
			if (strcmp(uboot, optarg) == 0)
				++uflag;
			else if (strcmp(ufirm, optarg) == 0)
				uflag = 2;

			break;
		default:
			usage();
		}


	if (argc - optind != 1)
		usage();

	if (stat(argv[optind], (struct stat *) &statbuf) == -1) {
		(void) fprintf(stderr, "fmthard:  Cannot stat device %s\n",
			argv[optind]);
		exit(1);
	}

	if ((statbuf.st_mode & S_IFMT) != S_IFCHR) {
		(void) fprintf(stderr, "fmthard:  %s must be a raw device.\n",
			argv[optind]);
		exit(1);
	}

	if ((fd = open(argv[optind], O_RDWR)) < 0) {
		(void) fprintf(stderr, "fmthard:  Cannot open device %s - %s\n",
			argv[optind], sys_errlist[errno]);
		exit(1);
	}

	/*
	 * Read the vtoc on the disk
	 */
	vread(fd, &disk_vtoc, argv[optind]);

	/*
	 * Get the geometry information for this disk from the driver
	 */
	if (ioctl(fd, DKIOCGGEOM, &disk_geom)) {
		(void) fprintf(stderr, "%s: Cannot get disk geometry\n",
			argv[optind]);
		exit(1);
	}

	/*
	 * Quick check for valid disk: 0 if ok, 1 if not
	 */
	if (qflag) {
		exit(disk_vtoc.v_sanity == VTOC_SANE ? 0 : 1);
	}

	/*
	 * Incremental changes to the VTOC
	 */
	if (delta) {
		insert(delta, &disk_vtoc);
		validate(&disk_geom, &disk_vtoc);
		vwrite(fd, &disk_vtoc, argv[optind]);
		exit (0);
	}

	/*
	 * Read new VTOC from stdin or data file
	 */
	if (dfile) {
		if (vname) {
			n = strlen(vname) + 1;
			n = min(n, LEN_DKL_VVOL);
			memcpy(disk_vtoc.v_volume, vname, n);
		}
		if (strcmp(dfile, "-") == 0) {
			load(stdin, &disk_geom, &disk_vtoc);
		} else {
			FILE *fp;
			if ((fp = fopen(dfile, "r")) == NULL) {
				(void) fprintf(stderr, "Cannot open file %s\n",
					dfile);
				exit(1);
			}
			load(fp, &disk_geom, &disk_vtoc);
			fclose(fp);
		}
	} else if (vname) {
		n = strlen(vname) + 1;
		n = min(n, LEN_DKL_VVOL);
		memcpy(disk_vtoc.v_volume, vname, n);
	} else {
		usage();
	}


	/*
	 * Print the modified VTOC, rather than updating the disk
	 */
	if (iflag) {
		display(&disk_geom, &disk_vtoc, argv[optind]);
		exit(0);
	}

	/*
	 * Write the new VTOC on the disk
	 */
	validate(&disk_geom, &disk_vtoc);
	vwrite(fd, &disk_vtoc, argv[optind]);

	/*
	 * Shut system down after writing a new vtoc to disk
	 * This is used during installation of core floppies.
	 */
	if (uflag == 1)
		uadmin(A_REBOOT, AD_BOOT, 0);
	else if (uflag == 2)
		uadmin(A_REBOOT, AD_IBOOT, 0);

	(void) printf("fmthard:  New volume table of contents now in place.\n");

	return (0);
	/*NOTREACHED*/
}



/*
 * display ()
 *
 * display contents of VTOC without writing it to disk
 */
static void
display(geom, vtoc, device)
struct dk_geom	*geom;
struct vtoc	*vtoc;
char 		*device;
{
	register int	i;
	register int	c;

	/*
	 * Print out the VTOC
	 */
	printf("* %s default partition map\n", device);
	if (*vtoc->v_volume) {
		printf("* Volume Name:  ");
		for (i = 0; i < LEN_DKL_VVOL; i++) {
			if ((c = vtoc->v_volume[i]) == 0)
				break;
			printf("%c", c);
		}
		printf("\n");
	}
	printf("*\n");
	printf("* Dimensions:\n");
	printf("*     %d bytes/sector\n", SECSIZE);
	printf("*      %d sectors/track\n", geom->dkg_nsect);
	printf("*       %d tracks/cylinder\n", geom->dkg_nhead);
	printf("*     %d cylinders\n", geom->dkg_pcyl);
	printf("*     %d accessible cylinders\n", geom->dkg_ncyl);
	printf("*\n");
	printf("* Flags:\n");
	printf("*   1:  unmountable\n");
	printf("*  10:  read-only\n");
	printf("*\n");
	printf(
"\n* Partition    Tag     Flag	    First Sector    Sector Count\n");
	for (i = 0; i < V_NUMPAR; i++) {
		if (vtoc->v_part[i].p_size > 0)
			printf(
"    %d		%d	0%x		%ld		%ld\n",
				i, vtoc->v_part[i].p_tag,
				vtoc->v_part[i].p_flag,
				vtoc->v_part[i].p_start,
				vtoc->v_part[i].p_size);
	}
	exit(0);
}


/*
 * insert()
 *
 * Insert a change into the VTOC.
 */
static void
insert(data, vtoc)
char		*data;
struct vtoc	*vtoc;
{
	int	part;
	int	tag;
	uint	flag;
	daddr_t	start;
	long	size;

	if (sscanf(data, "%d:%d:%x:%ld:%ld",
	    &part, &tag, &flag, &start, &size) != 5) {
		(void) fprintf(stderr, "Delta syntax error on \"%s\"\n", data);
		exit(1);
	}
	if (part >= V_NUMPAR) {
		(void) fprintf(stderr,
			"Error in data \"%s\": No such partition %x\n",
			data, part);
		exit(1);
	}
	vtoc->v_part[part].p_tag = (ushort) tag;
	vtoc->v_part[part].p_flag = (ushort) flag;
	vtoc->v_part[part].p_start = start;
	vtoc->v_part[part].p_size = size;
}

/*
 * load()
 *
 * Load VTOC information from a datafile.
 */
static void
load(fp, geom, vtoc)
FILE		*fp;
struct dk_geom	*geom;
struct vtoc	*vtoc;
{
	int	part;
	int	tag;
	uint	flag;
	daddr_t	start;
	long	size;
	char	line[256];
	int	i;
	long	nblks;

	for (i = 0; i < V_NUMPAR; ++i) {
		vtoc->v_part[i].p_tag = 0;
		vtoc->v_part[i].p_flag = V_UNMNT;
		vtoc->v_part[i].p_start = 0;
		vtoc->v_part[i].p_size = 0;
	}

	nblks = geom->dkg_nsect * geom->dkg_nhead;

	while (fgets(line, sizeof (line) - 1, fp)) {
		if (line[0] == '\0' || line[0] == '\n' || line[0] == '*')
			continue;
		line[strlen(line) - 1] = '\0';
		if (sscanf(line, "%d %d %x %ld %ld",
		    &part, &tag, &flag, &start, &size) != 5) {
			(void) fprintf(stderr, "Syntax error: \"%s\"\n",
				line);
			exit(1);
		}
		if (part >= V_NUMPAR) {
			(void) fprintf(stderr,
				"No such partition %x: \"%s\"\n",
				part, line);
			exit(1);
		}
		if ((start % nblks) != 0 || (size % nblks) != 0) {
			(void) fprintf(stderr,
"Partition %d not aligned on cylinder boundary: \"%s\"\n",
					part, line);
			exit(1);
		}
		vtoc->v_part[part].p_tag = (ushort) tag;
		vtoc->v_part[part].p_flag = (ushort) flag;
		vtoc->v_part[part].p_start = start;
		vtoc->v_part[part].p_size = size;
	}
	for (part = 0; part < V_NUMPAR; part++) {
		vtoc->timestamp[part] = (time_t)0;
	}
}





static void
usage()
{
	(void) fprintf(stderr,
"Usage:	fmthard [ -i ] [ -n volumename ] [ -s datafile ] [ -d arguments] \
raw-device\n");
	exit(2);
}

/*
 * validate()
 *
 * Validate the new VTOC.
 */
static void
validate(geom, vtoc)
struct dk_geom	*geom;
struct vtoc	*vtoc;
{
	int	i;
	int	j;
	long	fullsz;
	long	total;
	long	endsect;
	daddr_t	istart;
	daddr_t	jstart;
	long	isize;
	long	jsize;

	fullsz = geom->dkg_ncyl * geom->dkg_nsect * geom->dkg_nhead;

	for (i = 0, total = 0; i < V_NUMPAR; i++) {
		if (vtoc->v_part[i].p_tag == V_BACKUP) {
			if (vtoc->v_part[i].p_size != fullsz) {
				(void) fprintf(stderr, "\
fmthard: Partition %d specifies the full disk and is not equal\n\
full size of disk.  The full disk capacity is %lu sectors.\n", i, fullsz);
			exit(1);
			}
		}
		if (vtoc->v_part[i].p_size == 0)
			continue;	/* Undefined partition */
		if (vtoc->v_part[i].p_start > fullsz ||
			vtoc->v_part[i].p_start +
				vtoc->v_part[i].p_size > fullsz) {
			(void) fprintf(stderr, "\
fmthard: Partition %d specified as %lu sectors starting at %lu\n\
\tdoes not fit. The full disk contains %lu sectors.\n",
				i, vtoc->v_part[i].p_size,
				vtoc->v_part[i].p_start, fullsz);
			exit(1);
		}

		if (vtoc->v_part[i].p_tag != V_BACKUP &&
		    vtoc->v_part[i].p_size != fullsz) {
			for (j = 0; j < V_NUMPAR; j++) {
				if (vtoc->v_part[j].p_tag == V_BACKUP)
					continue;
				if (vtoc->v_part[j].p_size == fullsz)
					continue;
				isize = vtoc->v_part[i].p_size;
				jsize = vtoc->v_part[j].p_size;
				istart = vtoc->v_part[i].p_start;
				jstart = vtoc->v_part[j].p_start;
				if ((i != j) &&
				    (isize != 0) && (jsize != 0)) {
					endsect = jstart + jsize -1;
					if ((jstart <= istart) &&
						(istart <= endsect)) {
						(void) fprintf(stderr, "\
fmthard: Partition %d overlaps partition %d. Overlap is allowed\n\
\tonly on partition on the full disk partition).\n",
						    i, j);
						exit(1);
					}
				}
			}
		}
	}
}


/*
 * Read the VTOC
 */
void
vread(fd, vtoc, devname)
int		fd;
struct vtoc	*vtoc;
char		*devname;
{
	int	i;

	if ((i = read_vtoc(fd, vtoc)) < 0) {
		if (i == VT_EINVAL) {
			(void) fprintf(stderr, "%s: Invalid VTOC\n",
				devname);
		} else {
			(void) fprintf(stderr, "%s: Cannot read VTOC\n",
				devname);
		}
		exit(1);
	}
}


/*
 * Write the VTOC
 */
void
vwrite(fd, vtoc, devname)
int		fd;
struct vtoc	*vtoc;
char		*devname;
{
	int	i;

	if ((i = write_vtoc(fd, vtoc)) != 0) {
		if (i == VT_EINVAL) {
			(void) fprintf(stderr,
			"%s: invalid entry exists in vtoc\n",
				devname);
		} else {
			(void) fprintf(stderr, "%s: Cannot write VTOC\n",
				devname);
		}
		exit(1);
	}
}
