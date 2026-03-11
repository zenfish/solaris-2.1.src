#pragma ident	"@(#)mount.c	1.5	92/07/30 SMI" 

/*
 * Copyright (c) 1985 Sun Microsystems, Inc.
 */

#define	LOFS
#define	MNTTYPE_LOFS "lofs"
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <sys/errno.h>
#include <sys/fstyp.h>
#include <sys/fsid.h>
#include <sys/mntent.h>
#include <sys/mnttab.h>
#include <sys/mount.h>
#include <sys/signal.h>
#include <sys/stat.h>

#define	RET_OK		0
#define	RET_ERR		33
#define	TIME_MAX	16

extern int errno;
extern int optind;
extern char *optarg;

void usage();
char *hasmntopt();

#define	RO 0

char *myopts[] = {
	"ro",
	NULL
};

char *myname;
char typename[64];

int nmflg;
int errflag;

char fstype[] = MNTTYPE_LOFS;

/*
 * usage: mount -F lo [-r] [-o options] fsname dir
 *
 * This mount program is exec'ed by /usr/sbin/mount if '-F lofs' is
 * specified.
 */
main(argc, argv)
	int argc;
	char **argv;
{
	int c;
	char *fsname;		/* Directory being mounted */
	char *dir;		/* Directory being mounted on */
	int flags = 0;
	struct mnttab mnt;
	int	fs_ind;
	char tbuf[TIME_MAX];
	FILE *mnted;
	struct stat st;
	char obuff[256], *pb = obuff;
	char *options, *value;

	myname = strrchr(argv[0], '/');
	myname = myname ? myname+1 : argv[0];
	(void) sprintf(typename, "%s %s", MNTTYPE_LOFS, myname);
	argv[0] = typename;

	while ((c = getopt (argc, argv, "o:rm")) != EOF) {
		switch (c) {
		case '?':
			errflag++;
			break;

		case 'o':
			options = optarg;
			while (*options != '\0') {
				switch (getsubopt(&options, myopts, &value)) {
				case RO:
					flags |= MS_RDONLY;
					break;
				default:
					usage();
					/* NOTREACHED */
				}
			}
			break;
		case 'r':
			flags |= MS_RDONLY;
			break;

		case 'm':
			nmflg++;
			break;

		default:
			usage();
		}
	}
	if ((argc - optind != 2) || errflag) {
		usage();
	}
	fsname = argv[argc - 2];
	dir = argv[argc - 1];

	if (getuid() != 0) {
		fprintf(stderr, "%s, not super user\n", myname);
		exit (RET_ERR);
	}

	if ((fs_ind = sysfs(GETFSIND, MNTTYPE_LOFS)) < 0) {
		(void) fprintf(stderr, "mount: ");
		perror("sysfs");
		exit(RET_ERR);
	}

	if (nmflg) {
		signal(SIGHUP,  SIG_IGN);
		signal(SIGQUIT, SIG_IGN);
		signal(SIGINT,  SIG_IGN);

		if (mount(fsname, dir, flags | MS_FSS, fs_ind, 0, 0) < 0) {
			(void) fprintf(stderr, "mount: ");
			perror(dir);
			exit (RET_ERR);
			/* NOTREACHED */
		}
		exit (0);
		/* NOTREACHED */
	}

	mnt.mnt_special = fsname;
	mnt.mnt_mountp = dir;
	mnt.mnt_fstype = fstype;
	sprintf(tbuf, "%ld", time(0L));
	mnt.mnt_time = tbuf;
	mnt.mnt_mntopts = (flags & MS_RDONLY) ? MNTOPT_RO : MNTOPT_RW;
	/* 4.1 dev=buyback */
	if (stat(mnt.mnt_mountp, &st) < 0) {
		(void) fprintf(stderr, "mount: ");
		perror(mnt.mnt_mountp);
		exit (RET_ERR);
	}
	(void) strcpy(pb, mnt.mnt_mntopts);
	pb += strlen(pb);
	(void) sprintf(pb, ",%s=%x", MNTOPT_DEV, st.st_dev);
	mnt.mnt_mntopts = obuff;

	if ((mnted = fopen(MNTTAB, "r+")) == NULL) {
		(void) fprintf(stderr, "mount: ");
		perror(MNTTAB);
		exit (RET_ERR);
		/* NOTREACHED */
	}

        /*
	 * Lock the file to prevent many updates at once.
	 * This may sleep for the lock to be freed.
	 * This is done to ensure integrity of the mnttab.
	 */
	if (lockf(fileno(mnted), F_LOCK, 0L) < 0) {
		(void) fprintf(stderr, "%s: cannot lock mnttab\n", myname);
		perror(MNTTAB);
		exit (1);
	}

	signal(SIGHUP,  SIG_IGN);
	signal(SIGQUIT, SIG_IGN);
	signal(SIGINT,  SIG_IGN);

	if (mount(fsname, dir, flags | MS_FSS, fs_ind, 0, 0) < 0) {
		(void) fprintf(stderr, "mount: ");
		perror(fsname);
		exit (RET_ERR);
	}

	/* end of file may have changed behind our backs */
	fseek(mnted, 0L, 2);

	putmntent(mnted, &mnt);
	fclose (mnted);

	exit (0);
	/* NOTREACHED */
}

void
usage()
{
	(void) fprintf(stderr,
	    "Usage: mount -F lofs [-r | -o ro] dir mountpoint\n");
	exit (RET_ERR);
}
