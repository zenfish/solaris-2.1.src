#pragma ident	"@(#)eject.c	1.8	92/07/14 SMI"
/*
 * Copyright (c) 1989 Sun Microsystems, Inc. All rights reserved.
 */

/*
 * eject - program to eject removeable media
 *
 * XXX limited to floppies and CDROMs (for now)
 *	planned to later enhance it to eject SCSI floppies, tapes, CDROMS,
 * has more dodads than maybe it should, but it is very friendly.
 *
 * returns exit codes:	(KEEP THESE - especially important for query)
 *	0 = -n, -d or eject operation was ok, -q = media in drive
 *	1 = -q only = media not in drive
 *	2 = various parameter errors, etc.
 *	3 = eject ioctl failed
 */
#include <sys/types.h>
#include <sys/param.h>
#include <fcntl.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <sys/mntent.h>
#include <sys/mnttab.h>
#include <sys/ioccom.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/dkio.h>
#include <sys/fdio.h>
#include <sys/cdio.h>
#include <locale.h>

#define	STILL_MOUNTED	0
#define	UNMOUNTED	1

#define	IT_IS_UNKNOWN	0
#define	IT_IS_FLOPPY	1
#define	IT_IS_CDROM	2

static int whatisthisdevice(int fd, char *opened);
static int try_unmount(char *rawd);

extern void exit();
extern int ioctl();
extern char getopt();
extern void chdir();
extern int system();

static char *myname;
static char *default_dev = { "/dev/rdiskette" };

static struct niknames {
	char	*nn;
	char	*rn;
	short	dt;
} niknames[] = {
/* nicknames for floppy */
	{ "fd",		"/dev/rdiskette", IT_IS_FLOPPY },
	{ "fd0",	"/dev/rdiskette", IT_IS_FLOPPY },
	{ "floppy",	"/dev/rdiskette", IT_IS_FLOPPY },
	{ "/dev/rdiskette", "/dev/rdiskette", IT_IS_FLOPPY },
	/* so people trying to do ioctls on block devices don't freak */
	{ "/dev/fd0",	"/dev/rdiskette", IT_IS_FLOPPY },
	{ "/dev/fd0a",	"/dev/rdiskette", IT_IS_FLOPPY },
	{ "/dev/fd0b",	"/dev/rdiskette", IT_IS_FLOPPY },
	{ "/dev/fd0c",	"/dev/rdiskette", IT_IS_FLOPPY },
	{ "diskette",	"/dev/rdiskette", IT_IS_FLOPPY },
	{ "/dev/diskette", "/dev/rdiskette", IT_IS_FLOPPY },
/* nicknames for cdrom */
	{ "sr",		"/dev/rdsk/c0t6d0s0", IT_IS_CDROM },
	{ "sr0",	"/dev/rdsk/c0t6d0s0", IT_IS_CDROM },
	{ "cd",		"/dev/rdsk/c0t6d0s0", IT_IS_CDROM },
	{ "cdrom",	"/dev/rdsk/c0t6d0s0", IT_IS_CDROM },
	{ "/dev/sr0",	"/dev/rdsk/c0t6d0s0", IT_IS_CDROM },
	{ "c0t6d0s0",	"/dev/rdsk/c0t6d0s0", IT_IS_CDROM },
	{ 0, 0, 0 }
};

main(argc, argv)
int	argc;
char	*argv[];
{
	int	fd;
	int	err;
	int	force = 0;
	int	query = 0;
	int	out = -1;
	char	*fname, *opened, c;
	struct niknames *np;
	extern int errno;
	extern int optind;
	struct stat st;

	(void) setlocale(LC_ALL, "");
#if !defined(TEXT_DOMAIN)
#define	TEXT_DOMAIN	"SYS_TEST"
#endif
	(void) textdomain(TEXT_DOMAIN);

	myname = argv[0];

	while ((c = getopt(argc, argv, "dfnq")) != -1) {
		switch (c) {
		case 'd':	/* show default */
			(void) printf(gettext("%s: default device is \"%s\"\n"),
					myname, default_dev);
			out = 0;
			break;

		case 'f':	/* force eject, even if busy */
			force++;
			break;

		case 'n':	/* print nicknames */
			(void) printf(gettext("%s: nicknames are:\n"), myname);
			for (np = niknames; np->nn; np++) {
				(void) printf("\t%s -> %s\n", np->nn, np->rn);
			}
			out = 0;
			break;

		case 'q':	/* query - see if device is there? */
			query++;
			break;

		case '?':
			(void) printf(gettext(
			"usage: %s -dfnq [ name | nickname ]\n"
			"\toptions: -d  show default device\n"
			"\t\t -f  force eject even if device is mounted\n"
			"\t\t -n  show nicknames\n"
			"\t\t -q  query for media presence\n"),
					myname);
			out = 2;
		}
	}

	if (out != -1)
		exit(out);	/* 0 = ok (for -d, -n); 2 = error - bad flag */
		/* NOTREACHED */

	if (optind == argc)
		fname = default_dev;
	else
		fname = argv[optind];

	/* go to /dev so short path names work smoothly */
	(void) chdir("/dev");

	st.st_mode = S_IFCHR;	/* in case open fails */
	if (((fd = open(fname, O_RDONLY|O_NDELAY)) == -1) ||
	    (fstat(fd, &st) == -1) ||
	    ((st.st_mode & S_IFMT) != S_IFCHR)) {
		/*
		 * we can't open the named -OR- it isn't a character device
		 * (upon which ioctls are possible), check for nicknames
		 * like "fd", "sf", ... before giving up.
		 * block devices handled by nicknames lookup
		 */
		if ((errno == ENOENT) || ((st.st_mode & S_IFMT) != S_IFCHR)) {
			/* look thru nicknames */
			for (np = niknames; np->nn; np++) {
				if (strcmp(fname, np->nn) == 0)
					break;
			}
			/* if we had found one, try to open it */
			if (np->nn) {
				if ((fd = open(np->rn,
					O_RDONLY|O_NDELAY)) != -1) {
					opened = np->rn;
					goto got_one;
				} /* else */
				(void) fprintf(stderr,
				    gettext("%s: open failed on %s -> %s: "),
				    myname, fname, np->rn);
				perror("");
				exit(2);
			} else {
				(void) fprintf(stderr, gettext(
"%s: open failed on %s, and no nickname found: "),
						myname, fname);
				perror("");
				exit(2);
			}
		}
		/* XXX */
		/* give up! */
		(void) fprintf(stderr,
				gettext("%s: open failed on %s: "),
				myname, fname);
		perror("");
		exit(2);
	} else {
		opened = fname;
	}

got_one:
	/* XXX query overrides eject */
	if (query) {
		int	chgd;

		switch (whatisthisdevice(fd, opened)) {
		case IT_IS_FLOPPY:

			if (ioctl(fd, FDGETCHANGE, &chgd) != 0) {
				fprintf(stderr, gettext(
					"cannot do FDGETCHANGE on %s\n"),
					opened);
				perror(opened);
				exit(3);
			}
			/*
			 * if disk changed is now clear, a diskette is in
			 * the drive.
			 */
			if ((chgd & FDGC_CURRENT) == 0) {
				fprintf(stdout,
					gettext("diskette is in drive\n"));
				exit(0);
			} else {
				fprintf(stdout,
					gettext("diskette is NOT in drive\n"));
				exit(1);
			}

			/*
			 * if is is CDROM, the caddy is in. You cannot open
			 * the device if there is no media in the drive.
			 * Therefore always true.
			 */
		case IT_IS_CDROM:
			fprintf(stdout, gettext("CD-ROM is in drive\n"));
			exit(0);
			break;

		case IT_IS_UNKNOWN:
			fprintf(stderr,
				gettext("query not supported on %s\n"),
				opened);
			exit(3);
			break;
		}
	}

	/*
	 * XXX - Check to see if this device contains a mounted filesystem.
	 * This is kind of hacky, as it depends on conventional device names.
	 * Try to unmount any mounted partitions.).
	 */
	if (try_unmount(opened) == STILL_MOUNTED) {
		if (force) {
			(void) fprintf(stderr, gettext(
			    "warning: device \"%s\" has mounted partitions.\n"),
			    fname);
		} else {
			(void) fprintf(stderr,
					gettext("%s: eject of \"%s\" failed: "),
					myname, fname);
			perror("");
			exit(1);
		}
	}

	/* FUTURE: have to find out what kind of thing this is */
	/* FUTURE: for floppy, try a FDIOCGCHAR ioctl to see if floppy */

	switch (whatisthisdevice(fd, opened)) {
		case IT_IS_FLOPPY:
			err = ioctl(fd, DKIOCEJECT);
			break;
		case IT_IS_CDROM:
			err = ioctl(fd, DKIOCEJECT);
			break;
		case IT_IS_UNKNOWN:
			err = ioctl(fd, DKIOCEJECT);
			break;
	}

	if (err == -1) {
		(void) fprintf(stderr, gettext("%s: eject of \"%s\" failed: "),
		    myname, fname);
		perror("");
		exit(3);
	}
	exit(0);
	return;
}

/*
 * Attempt to discern whether the device to be ejected has any mounted
 * partitions. Be lenient by design: if any part of the test fails,
 * allow the eject. Hopefully even if many things go wrong, you won't
 * have to resort to the paper clip.
 */
static int
try_unmount(char *rawd)
{
	char buf[MAXPATHLEN], *cp;
	struct stat st;
	dev_t bdevno;
	FILE *fp;
	struct mnttab mnt;

	/*
	 * Get the block device corresponding to the raw device opened,
	 * and find its device number.
	 */
	if (stat(rawd, &st) != 0) {
		(void) fprintf(stderr, gettext("%s: couldn't stat \"%s\": "),
		    myname, rawd);
		perror("");
		return (UNMOUNTED);
	}
	/*
	 * If this is a raw device, we have to build the block device name.
	 */
	if ((st.st_mode & S_IFMT) == S_IFCHR) {
		cp = strchr(rawd, 'r');
		cp = (cp == NULL) ? NULL : ++cp;
		(void) sprintf(buf, "/dev/%s", cp);
		if (stat(buf, &st) != 0) {
			(void) fprintf(stderr,
					gettext("%s: couldn't stat \"%s\": "),
					myname, buf);
			perror("");
			return (UNMOUNTED);
		}
	}
	if ((st.st_mode & S_IFMT) != S_IFBLK) {
		/*
		 * What is this thing? Ferget it!
		 */
		return (UNMOUNTED);
	}
	bdevno = st.st_rdev & (dev_t)(~0x07);	/* Mask out partition. */

	/*
	 * Now go through the mtab, looking at all 4.2 filesystems.
	 * Compare the device mounted with our bdevno.
	 */
	if ((fp = fopen(MNTTAB, "r")) == NULL) {
		(void) fprintf(stderr, gettext("couldn't open \"%s\"\n"),
				MNTTAB);
		return (UNMOUNTED);
	}
	while ((getmntent(fp, &mnt)) != -1) {
		/* avoid NFS and "ignore" entries */
		if (strcmp(mnt.mnt_fstype, MNTTYPE_NFS) == 0 ||
		    ignore(mnt.mnt_mntopts))
			continue;

		if (stat(mnt.mnt_special, &st) != 0) {
			continue;
		}
		if (((st.st_mode & S_IFMT) == S_IFBLK) &&
		    ((st.st_rdev & (dev_t)(~0x07)) == bdevno)) {
			sprintf(buf, "umount %s", mnt.mnt_mountp);
			if ((system(buf)) < 0) {
#ifdef	NOTDEF
			/*
			 * this should be restored when umount(2) is fixed
			 */
			if ((umount(mnt.mnt_mountp)) < 0) {
#endif	NOTDEF
				(void) fclose(fp);
				return (STILL_MOUNTED);
			}
		}
	}
	(void) fclose(fp);
	return (UNMOUNTED);
}


char *mntopts[] = { MNTOPT_IGNORE, NULL };
#define IGNORE  0

/*
 * Return 1 if "ignore" appears in the options string
 */
int
ignore(char *opts)
{
	char *value;
	char *s = (char *) strdup(opts);

	if (s == NULL)
		return (0);
	opts = s;

	while (*opts != '\0') {
		if (getsubopt(&opts, mntopts, &value) == IGNORE) {
			free (s);
		        return (1);
		}
	}

	free (s);
	return (0);
}

/*ARGSUSED*/
static int
whatisthisdevice(int fd, char *opened)
{
	struct niknames	*np;

	for (np = niknames; np->nn; np++) {
		if (strcmp(opened, np->rn) == 0) {
			return (np->dt);
		}
	}
	return (IT_IS_UNKNOWN);
}
