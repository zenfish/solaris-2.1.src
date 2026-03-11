/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 * +++++++++++++++++++++++++++++++++++++++++++++++++++++++++
 * 		PROPRIETARY NOTICE (Combined)
 *
 * This source code is unpublished proprietary information
 * constituting, or derived under license from AT&T's UNIX(r) System V.
 * In addition, portions of such source code were derived from Berkeley
 * 4.3 BSD under license from the Regents of the University of
 * California.
 *
 *
 *
 * 		Copyright Notice
 *
 * Notice of copyright on this source code product does not indicate
 * publication.
 * 
 * 	(c) 1986,1987,1988,1989  Sun Microsystems, Inc
 * 	(c) 1983,1984,1985,1986,1987,1988,1989  AT&T.
 * 	          All rights reserved.
 *  
 */

#ident	"@(#)mount.c	1.18	92/07/14 SMI"	/* SVr4.0 1.15 */

/*
 * mount
 */
#include <ctype.h>
#include <string.h>
#include <fcntl.h>
#include <signal.h>
#include <unistd.h>
#include <sys/param.h>
#include <sys/types.h>
#include <sys/mntent.h>

#define bcopy(f,t,n)    memcpy(t,f,n)
#define bzero(s,n)	memset(s,0,n)
#define bcmp(s,d,n)	memcmp(s,d,n)

#define index(s,r)	strchr(s,r)
#define rindex(s,r)	strrchr(s,r)

#include <sys/errno.h>
#include <sys/vfs.h>
#include <sys/stat.h>
#include <stdio.h>
#include <sys/mnttab.h>
#include <sys/mount.h>
#include <sys/wait.h>
#include <sys/fstyp.h>
#include <sys/fsid.h>
#include <sys/vfstab.h>

#include <sys/fs/ufs_mount.h>

#include <locale.h>

int	ro = 0;
int	fake = 0;
int	passno = 2;
int	nosuid = 0;

int	mflg = 0;

char	*basename;

char temp[] = "/etc/mnttab.temp";

extern int	optind;
extern char	*optarg;
extern time_t	time();

#define TIME_MAX	16
#define NAME_MAX	64		/* sizeof "fstype myname" */

#define MNTOPT_DEV	"dev"

extern int errno;

static void	replace_opts();
static void	rmopt();
static void	addtomtab();
static void	rmfrommtab();
static void	usage();
static void	rpterr();
static void	mountfs();
static void	fixopts();
static int	eatmntopt();
static char	*mntopt();

static char	fstype[] = MNTTYPE_UFS;
static char	opts[MNTMAXSTR];
static char	tbuf[TIME_MAX];
static char	typename[NAME_MAX], *myname;

main(argc, argv)
	int argc;
	char *argv[];
{
	struct mnttab mnt;
	int	c;
	char *x;

	(void) setlocale(LC_ALL,"");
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

	opts[0] = '\0';

	/*
	 * Set options
	 */
	while ((c = getopt (argc, argv, "mo:prV")) != EOF) {
		switch (c) {

		case 'o':
			(void) strcpy(opts, optarg);
			break;

		case 'r':
			ro++;
			break;

		case 'm':
			mflg++;
			break;

		default:
			usage();
		}
	}

	if (geteuid() != 0) {
		(void) fprintf(stderr, gettext("Must be root to use mount\n"));
		exit(32);
	}

	if ((argc - optind) != 2)
		usage();

	mnt.mnt_special = argv[optind];
	mnt.mnt_mountp = argv[optind+1];
	mnt.mnt_fstype = fstype;
	mnt.mnt_mntopts = opts;
	if ((x=hasmntopt(&mnt, "f")) != 0 && strlen(x) == 1)
		fake++;
	if ((x=hasmntopt(&mnt, "n")) != 0 && strlen(x) == 1)
		mflg++;
	if (hasmntopt(&mnt, MNTOPT_NOSUID))
		nosuid++;
	replace_opts(opts, nosuid, MNTOPT_NOSUID, "suid");
	replace_opts(opts, ro, MNTOPT_RO, MNTOPT_RW);

	sprintf(tbuf, "%ld", time(0L));
	mnt.mnt_time = tbuf;
	mountfs(&mnt);
	/* NOTREACHED */
}

/*
 * attempt to mount file system, return errno or 0
 */
void
mountfs(mnt)
	struct mnttab *mnt;
{
	char opt[1024], *opts=opt;
	int error;
	extern int errno;
	int flags = 0;
	struct ufs_args	args;

	(void) bzero((char *)&args, sizeof (args));
	(void) strcpy(opts, mnt->mnt_mntopts);

	flags |= eatmntopt(mnt, MNTOPT_RO) ? MS_RDONLY : 0;
	flags |= eatmntopt(mnt, MNTOPT_NOSUID) ? MS_NOSUID : 0;
	flags |= eatmntopt(mnt, MNTOPT_REMOUNT) ? MS_REMOUNT : 0;
	if (eatmntopt(mnt, MNTOPT_NOINTR))
		args.flags |= UFSMNT_NOINTR;
	if (eatmntopt(mnt, MNTOPT_INTR))
		args.flags &= ~UFSMNT_NOINTR;

	if (fake)
		goto itworked;

	signal(SIGHUP,  SIG_IGN);
	signal(SIGQUIT, SIG_IGN);
	signal(SIGINT,  SIG_IGN);

	if (mount(mnt->mnt_special, mnt->mnt_mountp, flags | MS_DATA, "ufs",
		(char *)&args, sizeof (args)) < 0) {
		rpterr(mnt->mnt_special, mnt->mnt_mountp);
		exit(32);
	}

	if (mflg)
		exit(0);

itworked:
	if (flags & MS_REMOUNT) {
		if (!mflg)
			rmfrommtab(mnt);
		replace_opts(mnt->mnt_mntopts, 1, MNTOPT_RW, MNTOPT_RO);
	}
	fixopts(mnt, opts);
	if (*opts) {
		(void) fprintf(stderr, gettext(
		    "mount: %s on %s WARNING unknown options %s\n"),
		    mnt->mnt_special, mnt->mnt_mountp, opts);
	}
	if (!mflg)
		addtomtab(mnt);
	exit(0);
}

/*
 * same as hasmntopt but remove the option from the option string and return
 * true or false
 */
static int
eatmntopt(mnt, opt)
	struct mnttab *mnt;
	char *opt;
{
	int has;

	has = (hasmntopt(mnt, opt) != NULL);
	rmopt(mnt, opt);
	return (has);
}

/*
 * remove an option string from the option list
 */
static void
rmopt(mnt, opt)
	struct mnttab *mnt;
	char *opt;
{
	char *str;
	char *optstart;

	if (optstart = hasmntopt(mnt, opt)) {
		for (str = optstart; *str != ',' && *str != '\0'
			&& *str != ' '; str++)
			;
		if (*str == ',') {
			str++;
		} else if (optstart != mnt->mnt_mntopts) {
			optstart--;
		}
		while (*optstart++ = *str++)
			;
	}
}

/*
 * mnt->mnt_ops has un-eaten opts, opts is the original opts list.
 * Set mnt->mnt_opts to the original list minus the un-eaten opts.
 * Set "opts" to the un-eaten opts minus the "default" options ("rw",
 * "hard", "noquota", "noauto") and "bg".  If there are any options left after
 * this, they are uneaten because they are unknown; our caller will print a
 * warning message.
 */
static void
fixopts(mnt, opts)
	struct mnttab *mnt;
	char *opts;
{
	char *comma;
	char *ue;
	char uneaten[1024];

 	rmopt(mnt, MNTOPT_RW);
	rmopt(mnt, MNTOPT_NOQUOTA);
/*	rmopt(mnt, MNTOPT_NOAUTO);*/
	rmopt(mnt, "suid");
	rmopt(mnt, "f");
	(void) strcpy(uneaten, mnt->mnt_mntopts);
	(void) strcpy(mnt->mnt_mntopts, opts);
	rmopt(mnt, "f");
	(void) strcpy(opts, uneaten);

	for (ue = uneaten; *ue; ) {
		for (comma = ue; *comma != '\0' && *comma != ','; comma++)
			;
		if (*comma == ',') {
			*comma = '\0';
			rmopt(mnt, ue);
			ue = comma+1;
		} else {
			rmopt(mnt, ue);
			ue = comma;
		}
	}
	if (*mnt->mnt_mntopts == '\0') {
		(void) strcpy(mnt->mnt_mntopts, MNTOPT_RW);
	}
}

static void
addtomtab(mnt)
	struct mnttab *mnt;
{
	FILE *mnted;
	struct	stat st;
	char	obuff[256], *pb=obuff;

	/* for 4.1 dev= buyback */
	if (stat(mnt->mnt_mountp, &st) < 0) {
		perror(mnt->mnt_mountp);
		exit (32);
	}
	(void) strcpy(pb, mnt->mnt_mntopts);
	pb += strlen(pb);
	(void) sprintf(pb, ",%s=%x", MNTOPT_DEV, st.st_dev);
	mnt->mnt_mntopts = obuff;

	mnted = fopen(MNTTAB, "a+");
	if (mnted == NULL) {
		(void) fprintf(stderr, "mount: ");
		perror(MNTTAB);
		exit(32);
	}
	if (lockf(fileno(mnted), F_LOCK, 0L) < 0) {
		(void) fprintf(stderr, "mount: ");
		perror(MNTTAB);
		exit(32);
	}
	(void) fseek(mnted, 0L, 2); /* guarantee at EOF */

	putmntent(mnted, mnt);
	(void) fclose(mnted);

}

/* 
 * Remove one entry from mnttab
 */
static void
rmfrommtab(mntp)
struct mnttab *mntp;
{
	FILE *mtab, *fwp;
	int ret;
	struct mnttab omnt;

	mtab = fopen(MNTTAB, "a+");
	if (mtab == NULL) {
		fprintf (stderr, gettext("Can't open %s\n"), MNTTAB);
		perror(MNTTAB);
		exit(32);
	}

	if (lockf(fileno(mtab), F_LOCK, 0L) < 0) {
		(void) fprintf(stderr, "mount: ");
		perror(MNTTAB);
		exit(32);
	}

	if ((fwp = fopen(temp, "w")) == NULL) {
		fprintf(stderr, gettext(
			"rmfrommtab: cannot open %s for writing\n"),
			temp);
		exit(32);
	}

	/*
	 * Loop through mtab writing mount record to temp mtab.
	 * If a file system gets turn on or off modify the mount
	 * record before writing it.
	 */
	while ((ret = getmntent(mtab, &omnt)) != -1) {
		if (ret == 0 &&
		    	strcmp(omnt.mnt_special,mntp->mnt_special) != 0 &&
		     	strcmp(omnt.mnt_mountp, mntp->mnt_mountp) != 0)
			putmntent(fwp, &omnt);
	}
	fclose(fwp);
	rename(temp, MNTTAB);
	fclose(mtab);
}

static void
usage()
{
	(void) fprintf(stdout, gettext(
	    "ufs usage: mount [-F ufs] [generic options] [-o f,n] {special | mount_point}\n"));
	(void) fprintf(stdout, gettext(
	    "ufs usage: mount [-F ufs] [generic options] "));
	(void) fprintf(stdout, gettext(
	    "[-o ro,rw,nosuid,remount] special mount_point\n"));
	exit(32);
}

/*
 * Returns the next option in the option string.
 */
static char *
getnextopt(p)
        char **p;
{
        char *cp = *p;
        char *retstr;

        while (*cp && isspace(*cp))
                cp++;
        retstr = cp;
        while (*cp && *cp != ',')
                cp++;
        if (*cp) {
                *cp = '\0';
                cp++;
        }
        *p = cp;
        return (retstr);
}

/*
 * "trueopt" and "falseopt" are two settings of a Boolean option.
 * If "flag" is true, forcibly set the option to the "true" setting; otherwise,
 * if the option isn't present, set it to the false setting.
 */
static void
replace_opts(options, flag, trueopt, falseopt)
	char *options;
	int flag;
	char *trueopt;
	char *falseopt;
{
	register char *f;
	char tmptopts[MNTMAXSTR];
	char *tmpoptsp;
	register int found;


	(void) strcpy(tmptopts, options);
	tmpoptsp = tmptopts;
	(void) strcpy(options, "");

	found = 0;
	for (f = getnextopt(&tmpoptsp); *f; f = getnextopt(&tmpoptsp)) {
		if (options[0] != '\0')
			(void) strcat(options, ",");
		if (strcmp(f, trueopt) == 0) {
			(void) strcat(options, f);
			found++;
		} else if (strcmp(f, falseopt) == 0) {
			if (flag)
				(void) strcat(options, trueopt);
			else
				(void) strcat(options, f);
			found++;
		} else
			(void) strcat(options, f);
        }
	if (!found) {
		if (options[0] != '\0')
			(void) strcat(options, ",");
		(void) strcat(options, flag ? trueopt : falseopt);
	}
}

static void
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
		fprintf(stderr, gettext(
			"%s: %s or %s, no such file or directory\n"),
			myname, bs, mp);
		break;
	case EINVAL:
		fprintf(stderr, gettext("%s: %s is not this fstype.\n"), 
			myname, bs);
		break;
	case EBUSY:
		fprintf(stderr, gettext(
			"%s: %s is already mounted, %s is busy,\n\tor allowable number of mount points exceeded\n"),
			myname, bs, mp);
		break;
	case ENOTBLK:
		fprintf(stderr, gettext(
			"%s: %s not a block device\n"), myname, bs);
		break;
	case EROFS:
		fprintf(stderr, gettext("%s: %s write-protected\n"), 
			myname, bs);
		break;
	case ENOSPC:
		fprintf(stderr, gettext(
			"%s: the state of %s is not okay\n\tand it was attempted to mount read/write\n"),
			myname, bs);
		printf(gettext(
			"mount: Please run fsck and try again\n"));
		break;
	default:
		perror(myname);
		fprintf(stderr, gettext("%s: cannot mount %s\n"), myname, bs);
	}
}
