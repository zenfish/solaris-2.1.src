/*	@(#)mount.c 1.5 91/10/29  SMI */

/*
 * mount_hsfs: fsname dir type opts
 * Copyright (c) 1989 by Sun Microsystem, Inc.
 */

#include <ctype.h>
#include <string.h>
#include <sys/param.h>
#include <sys/types.h>
#include <sys/mntent.h>
#include <sys/errno.h>
#include <sys/vfs.h>
#include <sys/stat.h>
#include <stdio.h>
#include <unistd.h>	/* defines F_LOCK for lockf */
#include <sys/mnttab.h>
#include <sys/mount.h>
#include <sys/wait.h>
#include <sys/fstyp.h>
#include <sys/fsid.h>
#include <sys/vfstab.h>
#include <sys/signal.h>
#include <locale.h>
#include <sys/fs/hsfs_susp.h>
#include <sys/fs/hsfs_rrip.h>

extern int errno;
extern int optind;
extern char *optarg;

#define	FSTYPE "hsfs"
#define	TIME_MAX 16
#define	NAME_MAX 64
#define	READONLY 0
#define	NORRIP	 1
#define MNTOPT_DEV	"dev"

int nrrflag = 0; /* no rock ridge flag */
int roflag = 0;
int mflg = 0;	/* don't update /etc/mnttab flag */

char fstype[] = FSTYPE;
char mnttab[] = MNTTAB;
char typename[NAME_MAX], *myname;
char *myopts[] = {
	"ro",
	"nrr",
	NULL
};

main(argc, argv)
	int argc;
	char **argv;
{
	FILE *fwp;
	char *options, *value;
	char *special, *mountp;
	struct mnttab mm;
	int c;
	char tbuf[TIME_MAX];
	struct	stat st;
	char	obuff[256], *pb=obuff;

	int flags;

    	(void)setlocale(LC_ALL, "");

#if !defined(TEXT_DOMAIN)
#define TEXT_DOMAIN "SYS_TEST"
#endif
	(void) textdomain(TEXT_DOMAIN);

	myname = strrchr(argv[0], '/');
	if (myname)
		myname++;
	else
		myname = argv[0];
	sprintf(typename, "%s %s", fstype, myname);
	argv[0] = typename;

	/* check for proper arguments */

	while ((c = getopt(argc, argv, "o:rm")) != EOF) {
		switch (c) {
			case 'o':
				options = optarg;
				while (*options != '\0')
				switch (getsubopt(&options, myopts, &value)) {
					case READONLY:
						roflag++;
						break;
					case NORRIP:
						nrrflag++;
						break;
					default:
						fprintf(stderr,
					gettext("%s: illegal -o suboptions: %s\n"), 
						typename, value);
						usage();
				}
				break;
			case 'r':
				roflag++;
				break;
			case 'm':
				mflg++;
				break;
		}
	}

	if ((argc - optind) != 2)
		usage();

	special = argv[optind++];
	mountp = argv[optind++];

	if (roflag == 0) {
		(void) fprintf(stderr, gettext("%s: %s must be mounted readonly\n"), 
			myname, special);
		usage();
	}

	if (getuid() != 0) {
		fprintf(stderr, gettext("%s: not super user\n"), myname);
		exit(31+2);
	}

	if (nrrflag)
		flags = MS_RDONLY | MS_NO_RRIP;
	else
		flags = MS_RDONLY;

	if (mflg) {
		signal(SIGHUP,  SIG_IGN);
		signal(SIGQUIT, SIG_IGN);
		signal(SIGINT,  SIG_IGN);

		/*
		 *	Perform the mount.
		 */

		do_mount(special, mountp, flags);
		exit(0);
		/* NOTREACHED */
	}

	mm.mnt_special = special;
	mm.mnt_mountp = mountp;
	mm.mnt_fstype = fstype;
	if (nrrflag)
		mm.mnt_mntopts = "ro,nrr";
	else
		mm.mnt_mntopts = "ro";
	sprintf(tbuf, "%ld", time(0L));
	mm.mnt_time = tbuf;

	/* Open /etc/mnttab read-write to allow locking the file */
	if ((fwp = fopen(mnttab, "r+")) == NULL) {
		fprintf(stderr, gettext("%s: cannot open mnttab\n"), myname);
		exit(31+1);
	}

	/*
	 * Lock the file to prevent many updates at once.
	 * This may sleep for the lock to be freed.
	 * This is done to ensure integrity of the mnttab.
	 */
	if (lockf(fileno(fwp), F_LOCK, 0L) < 0) {
		fprintf(stderr, gettext("%s: cannot lock mnttab\n"), myname);
		perror(myname);
		exit(31+1);
	}


	signal(SIGHUP,  SIG_IGN);
	signal(SIGQUIT, SIG_IGN);
	signal(SIGINT,  SIG_IGN);

	/*
	 *	Perform the mount.
	 *	Only the low-order bit of "roflag" is used by the system
	 *	calls (to denote read-only or read-write).
	 */

	do_mount(special, mountp, flags);

	/* for 4.1 dev= buyback */
	if (stat(mountp, &st) < 0) {
		perror(mountp);
		(void) fclose(fwp);
		exit (31+1);
	}
	(void) strcpy(pb, mm.mnt_mntopts);
	pb += strlen(pb);
	(void) sprintf(pb, ",%s=%x", MNTOPT_DEV, st.st_dev);
	mm.mnt_mntopts = obuff;

	fseek(fwp, 0L, 2);
	putmntent(fwp, &mm);
	fclose(fwp);

	exit(0);
	/* NOTREACHED */
}

rpterr(bs, mp)
	register char *bs, *mp;
{
	switch (errno) {
	case EPERM:
		fprintf(stderr, gettext("%s: not super user\n"), myname);
		break;
	case ENXIO:
		fprintf(stderr, gettext("%s: %s no such device\n"), myname, bs);
		break;
	case ENOTDIR:
		fprintf(stderr,
			gettext("%s: %s not a directory\n\tor a component of %s is not a directory\n"),
			myname, mp, bs);
		break;
	case ENOENT:
		fprintf(stderr, gettext("%s: %s or %s, no such file or directory\n"),
			myname, bs, mp);
		break;
	case EINVAL:
		fprintf(stderr, gettext("%s: %s is not an hsfs file system.\n"), 
			typename, bs);
		break;
	case EBUSY:
		fprintf(stderr,
			gettext("%s: %s is already mounted, %s is busy,\n\tor allowable number of mount points exceeded\n"),
			myname, bs, mp);
		break;
	case ENOTBLK:
		fprintf(stderr, gettext("%s: %s not a block device\n"), myname, bs);
		break;
	case EROFS:
		fprintf(stderr, gettext("%s: %s write-protected\n"), myname, bs);
		break;
	case ENOSPC:
		fprintf(stderr, gettext("%s: %s is corrupted. needs checking\n"), myname, bs);
		break;
	default:
		perror(myname);
		fprintf(stderr, gettext("%s: cannot mount %s\n"), myname, bs);
	}
}

do_mount(special, mountp, flag)
	char	*special, *mountp;
	int	flag;
{
	register char *ptr;
	int i;

	if (mount(special, mountp, flag | MS_DATA, fstype, NULL, 0)) {
		rpterr(special, mountp);
		exit(31+2);
	}
}

usage()
{
	(void) fprintf(stdout,
gettext("hsfs usage: mount [-F hsfs] {-r | -o ro | -o nrr} {special | mount_point}\n"));
	(void) fprintf(stdout,
gettext("hsfs usage: mount [-F hsfs] {-r | -o ro | -o nrr} special mount_point\n"));
	exit(32);
}
