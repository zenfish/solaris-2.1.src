/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)df.c	1.21	92/08/18 SMI"	/* SVr4.0 1.34	*/

#include <unistd.h>
#include <stdio.h>
#include <limits.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/vfstab.h>
#include <sys/mnttab.h>
#include <sys/mntent.h>
#include <sys/param.h>		/* for MAXNAMELEN - used in devnm() */
#include <dirent.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <errno.h>
#include <locale.h>
#include <libintl.h>
#include <string.h>

static char	*zap_chroot();
static char	*pathsuffix();
static char	*xmalloc();
static char	*is_resource();
static char	*dsearch();
static int	chroot_stat();
static dev_t	devfromopts();
static int	abspath(), subpath();
static struct mntlist	*mkmntlist();
static struct mnttab	*mntdup();
static struct mntlist	*findmntent();

int ignore_getmntent(FILE *fp, struct mnttab *mp);

#define	MNTTAB		"/etc/mnttab"
#define	VFSTAB		"/etc/vfstab"
#define	REMOTE_FS	"/etc/dfs/fstypes"
#define	RFS		"rfs"
#define	MAX_OPTIONS	20	/* max command line options */

#define	dbtok(x, b)	\
	((b) < 1024 ? (x) / (1024 / (b)) : (x) * ((b) / 1024))

char	line_buf[81];
char	remote_fs[8][16];	/* 8 16-byte entries for remote fs */
char	*argp[MAX_OPTIONS];	/* command line for specific module */
int	argpc;
int	status;
char	path[BUFSIZ];
int	k_header = 0;
int	header = 0;
int	eb_flg = 0;
unsigned long	used;
unsigned long	avail;
unsigned long	kbytes;
unsigned long	capacity;

int 	usgflg, a_flg, b_flg, e_flg, V_flg, o_flg, k_flg;
int 	t_flg, g_flg, n_flg, l_flg, f_flg, F_flg;
int	errcode = 0;
char	*typestr;
long	t_totalblks, t_avail, t_free, t_used, t_reserved;
int	t_inodes, t_iused, t_ifree;

static char *progname;


/*
 * cached information recording previous chroot history.
 */
static char	*chrootpath;
static int	chrootlen;

/*
 * This structure is used to chain mntent structures into a list
 * and to cache stat information for each member of the list.
 */
struct mntlist {
	struct mnttab	*mntl_mnt;
	struct mntlist	*mntl_next;
	dev_t		mntl_dev;
	int		mntl_devvalid;
};

extern char *default_fstype();
extern char *hasmntopt();

#ifndef MNTTYPE_LOFS
#define	MNTTYPE_LOFS	"lofs"
#endif

#define	DEVLEN	1024	/* for devnm() */
struct stat Sbuf;
char *devnm();
#ifdef __STDC__
char *basename(char *s);
#else
char *basename();
#endif

/* Generic DF */

/*
 * This is the generic part of the df code. It is used as a
 * switchout mechanism and in turn executes the file system
 * type specific code located at /usr/lib/fs/FSType.
 *
 */

main (argc, argv)
int argc;
char *argv[];

{
	int arg;			/* argument from getopt() */
	int i, j;
	int returncode = 0;

	mode_t mode;

	extern char *optarg;		/* getopt(3c) specific */
	extern int optind;
	extern int opterr;
	char *res_name, *s;
	int errcnt = 0;
	int exitcode = 0;
	int notfound = 1;
	int res_found = 0;

	char *FSType = NULL;		/* FSType */
	char *oargs;			/* FSType specific argument */
	char *cmdname; 			/* command name or path */
	char options[MAX_OPTIONS];	/* options for specific module */
	FILE *fp1;			/* for REMOTE_FS */
	char *mntpt;
	char *usage;
	FILE *fp, *fp2, *fdopen();
	struct mnttab mountb;
	struct mnttab mm;
	struct statvfs statbuf;
	struct vfstab	vfsbuf;
	struct mntlist *mntl;
	struct stat *argstat;
	struct stat S;

	(void) setlocale(LC_ALL, "");
#if !defined(TEXT_DOMAIN)	/* Should be defined by cc -D */
#define	TEXT_DOMAIN "SYS_TEST"	/* Use this only if it weren't */
#endif
	(void) textdomain(TEXT_DOMAIN);

	usage = gettext("Usage:\n"
			"df [-F FSType] \n"
			"df [-F FSType] [-abeglntkV] [options] [-o spec_opt] "
			"[directory | special ...]\n");

	F_flg = o_flg = 0;
	cmdname = progname = argv[0];
	strcpy(options, "-");

	/* see if the command called is devnm */

	s = basename(argv[0]);
	if (!strncmp(s, "devnm", 5)) {

		if (argc == 1) {
			fprintf(stderr,
				gettext("Usage: devnm pathname\n"));
			exit(1);
		}

		(void) init_remote_fs();

		while (--argc) {
			if (stat(*++argv, &S) == -1) {
				fprintf(stderr, gettext(
"devnm: %s not found\n"), *argv);
				errcnt++;
				continue;
			}
			if (!is_remote_fs(S.st_fstype) &&
			    (strcmp(S.st_fstype, "tmpfs") != 0) &&
			    (res_name = devnm(S.st_dev)))
				printf("%s %s\n", res_name, *argv);
			else {
				fprintf(stderr, gettext(
"devnm: %s not found\n"), *argv);
				errcnt++;
			}
		}
		exit (errcnt);
	}

	/* open MNTTAB and VFSTAB */

	if ((fp = fopen(MNTTAB, "r")) == NULL){
		fprintf(stderr, gettext("%s: cannot open mnttab\n"), cmdname);
		exit(2);
	}

	if ((fp2 = fopen(VFSTAB, "r")) == NULL){
		fprintf(stderr, gettext("%s: cannot open vfstab\n"), cmdname);
		exit(2);
	}

	/*
	 * If there are no arguments to df then the generic
	 * determines the file systems mounted from /etc/mnttab
	 * and does a statvfs on them and reports on the generic
	 * superblock information
	 */

	if (argc == 1) {		/* no arguments or options */

		while ((i = ignore_getmntent(fp, &mountb)) == 0) {
			if (strcmp(mountb.mnt_fstype, MNTTYPE_LOFS) == 0 ||
			    strcmp(mountb.mnt_fstype, MNTTYPE_SWAP) == 0)
				continue;
			if ((j = statvfs(mountb.mnt_mountp, &statbuf)) != 0){
				fprintf(stderr, gettext(
"df: cannot statvfs %s\n"), mountb.mnt_mountp);
				continue;
			}
			print_statvfs(&mountb, &statbuf, 'x');
		}
		if (i > 0) {
			mnterror(i, cmdname);
			exit (1);
		}
		exit (exitcode);
	}

	/* One or more options or arguments */
	/* Process the Options */
	while ((arg = getopt(argc, argv, "F:o:?abekVtgnlf")) != -1) {
		switch (arg) {
		case 'a':
			/* report on all filesystems including automounter */
			a_flg = 1;
			strcat(options, "a");
			k_flg = 1;
			strcat(options, "k");
			break;
		case 'b':	/* print kilobytes free */
			b_flg = 1;
			strcat(options, "b");
			break;
		case 'e':	/* print file entries free */
			e_flg = 1;
			strcat(options, "e");
			break;
		case 'V':	/* echo complete command line */
			V_flg = 1;
			break;
		case 't':	/* full listing with totals */
			t_flg = 1;
			strcat(options, "t");
			break;
		case 'g':	/* print entire statvfs structure */
			g_flg = 1;
			strcat(options, "g");
			break;
		case 'n':	/* print FSType name */
			n_flg = 1;
			strcat(options, "n");
			break;
		case 'l':	/* report on local File systems only */
			l_flg = 1;
			strcat(options, "l");
			break;
		case 'F':	/* FSType specified */
			if (F_flg) {
				fprintf(stderr,
				gettext("%s: more than one FSType specified\n"),
				    cmdname);
				fprintf(stderr, usage);
				exit(2);
			}
			F_flg = 1;
			FSType = optarg;
			if ((i = strlen(FSType)) > 8) {
				fprintf(stderr,
				gettext("df: FSType %s exceeds 8 characters\n"),
				    FSType);
				exit(2);
			}
			break;
		case 'o':	/* FSType specific arguments */
			o_flg = 1;
			oargs = optarg;
			break;
		case 'f':	/* perform actual count on free list */
			f_flg = 1;
			strcat(options, "f");
			break;
		case 'k':	/* new format */
			k_flg = 1;
			strcat(options, "k");
			break;
		case '?':	/* print usage message */
			usgflg = 1;
			strcat(options, "?");
		}
	}

	if ((!F_flg) && (usgflg)) {
		fprintf(stderr, usage);
		exit (2);
	}
	if (b_flg && e_flg) {
		eb_flg++;
	}

	/*
	 * Read remote file system types from /etc/dfs/fstypes into
	 * a static allocated table "remote_fs"
	 */
	if (init_remote_fs() != 0)
		l_flg = 0;

	/*
	 * Cache CHROOT information for later use; assume that $CHROOT matches
	 * the cumulative arguments given to chroot calls.
	 */
	getenv("CHROOT", chrootpath);
	if (chrootpath != NULL && strcmp(chrootpath, "/") == 0)
		chrootpath = NULL;
	if (chrootpath != NULL)
		chrootlen = strlen(chrootpath);

	/* if no arguments (only options): process mounted file systems only */
	if (optind == argc) {
		if (V_flg) {
			while ((i = ignore_getmntent(fp, &mountb)) == 0) {
				if ((F_flg) &&
				    (strcmp(FSType, mountb.mnt_fstype) != 0))
					continue;
				if ((l_flg) &&
				    (is_remote_fs(mountb.mnt_fstype)))
					continue;
				mk_cmdline(mountb.mnt_fstype,
						options,
						o_flg,
						oargs,
						mountb.mnt_special);
				echo_cmdline(argp, argpc, mountb.mnt_fstype);
			}
			if (i > 0) {
				mnterror(i, cmdname);
				exit (1);
			}
			exit (0);
		}
		if (f_flg || o_flg) {	/* specific df */
			while ((i = ignore_getmntent(fp, &mountb)) == 0) {
				if ((F_flg) &&
				    (strcmp(FSType, mountb.mnt_fstype) != 0))
					continue;
				mk_cmdline(mountb.mnt_fstype,
						options,
						o_flg,
						oargs,
						mountb.mnt_special);
				build_path(mountb.mnt_fstype, path);
				exec_specific(mountb.mnt_fstype);
			}
			if (i > 0) {
				mnterror(i, cmdname);
				exit (1);
			}
			exit (0);
		} /* end specific df */

		if (F_flg && usgflg) {
			mk_cmdline(FSType,
					options,
					o_flg,
					oargs,
					NULL);
			build_path(FSType, path);
			exec_specific(FSType);
			exit (0); 	/* only one usage mesg required */
		}

		/* f or o flags are not set */
		while ((i = getmntent(fp, &mountb)) == 0) {
			if (!a_flg) {
				if (ignore(mountb.mnt_mntopts))
					continue;
			}
			if ((F_flg) && (strcmp(FSType, mountb.mnt_fstype) != 0))
				continue;
			if ((l_flg) && (is_remote_fs(mountb.mnt_fstype)))
				continue;
			if ((j = statvfs(mountb.mnt_mountp, &statbuf)) != 0){
				fprintf(stderr, gettext(
"df: cannot statvfs %s\n"), mountb.mnt_mountp);
				continue;
			}
			if (g_flg) {
				print_statvfs(&mountb, &statbuf, 'g');
				continue;
			}
			if (k_flg) {
				print_statvfs(&mountb, &statbuf, 'k');
				continue;
			}
			if (t_flg) {
				print_statvfs(&mountb, &statbuf, 't');
				continue;
			}
			if (a_flg){
				print_statvfs(&mountb, &statbuf, 'a');
			}
			if (b_flg){
				print_statvfs(&mountb, &statbuf, 'b');
			}
			if (e_flg){
				print_statvfs(&mountb, &statbuf, 'e');
			}
			if (n_flg) {
				print_statvfs(&mountb, &statbuf, 'n');
			}
			if (a_flg || b_flg || n_flg || e_flg)
				continue;
			if (F_flg){
				print_statvfs(&mountb, &statbuf, 'x');
				continue;
			}
			print_statvfs(&mountb, &statbuf, 'x');
		}
		if (i > 0) {
			mnterror(i, cmdname);
			exit (1);
		}
		exit (0);

	}  /* end case of no arguments */

	/*
	 * Obtain stat information for each argument before
	 * constructing the list of mounted file systems.  This
	 * ordering forces the automounter to establish any
	 * mounts required to access the arguments, so that the
	 * corresponding mount table entries will exist when
	 * we look for them.
	 */
	argstat = (struct stat *)xmalloc(argc * sizeof (*argstat));
	for (i = optind; i < argc; i++) {
		if (stat(argv[i], &argstat[i-1]) < 0) {
			if ((mntpt = is_resource(argv[i])) == (char *)NULL) {
				(void) fprintf(stderr, "df: ");
				perror(argv[i]);
				/*
				 * Mark as no longer interesting.
				 */
				argv[i] = NULL;
			}
			continue;
		}
	}

	/*
	 * Construct the list of mounted file systems.
	 */
	mntl = mkmntlist();

	/* arguments could be mounted/unmounted file systems */
	for (i = optind; i < argc; i++) {
		register struct mntlist *mlp;

		/*
		 * Skip if we've already determined that we can't
		 * process it.  Flag non-zero return status.
		 */
		if (argv[i] == NULL) {
			returncode = 1;
			continue;
		}

		fclose(fp);
		fclose(fp2);
		if ((fp = fopen(MNTTAB, "r")) == NULL) {
			fprintf(stderr, gettext("%s: cannot open mnttab\n"),
			    cmdname);
			exit(2);
		}
		if ((fp2 = fopen(VFSTAB, "r")) == NULL) {
			fprintf(stderr, gettext("%s: cannot open vfstab\n"),
			    cmdname);
			exit(2);
		}

		mntnull(&mm);
		mm.mnt_special = argv[i];

		/* case argument is special from mount table */
		if ((j = getmntany(fp, &mountb, &mm)) == 0) {

			if ((l_flg) && (is_remote_fs(mountb.mnt_fstype)))
				continue;
			if ((F_flg) &&
			    (strcmp(mountb.mnt_fstype, FSType) != 0)) {
				fprintf(stderr, gettext(
"df: Warning: %s mounted as a %s file system\n"),
				    mm.mnt_special, mountb.mnt_fstype);
				exitcode = 1;
				continue;
			}
			if (V_flg) {
				if (!F_flg)
					FSType = mountb.mnt_fstype;
				mk_cmdline(FSType,
						options,
						o_flg,
						oargs,
						mountb.mnt_special);
				echo_cmdline(argp, argpc, FSType);
				continue;
			}
			if (f_flg || o_flg) {
				if (!F_flg)
					FSType = mountb.mnt_fstype;
				mk_cmdline(FSType,
						options,
						o_flg,
						oargs,
						mountb.mnt_special);
				build_path(FSType, path);
				exec_specific(FSType);
				continue;
			}
			if ((j = statvfs(mountb.mnt_mountp, &statbuf)) != 0) {
				fprintf(stderr, gettext(
"df: cannot statvfs %s\n"), mountb.mnt_mountp);
				exit (2);
			}
			if (F_flg && usgflg) {
				mk_cmdline(FSType,
					options,
					o_flg,
					oargs,
					mountb.mnt_special);
				exec_specific(FSType);
				exit (0);
			}
			if (g_flg) {
				print_statvfs(&mountb, &statbuf, 'g');
				continue;
			}
			if (k_flg) {
				print_statvfs(&mountb, &statbuf, 'k');
				continue;
			}
			if (t_flg) {
				print_statvfs(&mountb, &statbuf, 't');
				continue;
			}
			if (n_flg) {
				print_statvfs(&mountb, &statbuf, 'n');
			}
			if (a_flg) {
				print_statvfs(&mountb, &statbuf, 'a');
			}
			if (b_flg) {
				print_statvfs(&mountb, &statbuf, 'b');
			}
			if (e_flg) {
				print_statvfs(&mountb, &statbuf, 'e');
			}
			if (a_flg || b_flg || e_flg || n_flg)
				continue;
			if (F_flg) {
				print_statvfs(&mountb, &statbuf, 'x');
				continue;
			}
			print_statvfs(&mountb, &statbuf, 'x');
			continue;
		}

		/* perform a stat(2) to determine file type */

		if (((argstat[i-1].st_mode & S_IFMT) == S_IFREG) ||
			((argstat[i-1].st_mode & S_IFMT) == S_IFIFO)) {
			fprintf(stderr, gettext(
"df: (%-10.32s) not a file system, directory or mounted resource\n"), argv[i]);
			continue;
		}

		/* if block or character device */

		if (((mode = (argstat[i-1].st_mode & S_IFMT)) == S_IFBLK) ||
		    (mode == S_IFCHR)) {

			/* check if the device exists in vfstab */
			if ((errcode = getvfsspec(fp2, &vfsbuf, argv[i]))
			    != 0) {
				if (!F_flg) {
					FSType = default_fstype(argv[i]);
				}
				mk_cmdline(FSType,
					options,
					o_flg,
					oargs,
					argv[i]);
				if (V_flg) {
					echo_cmdline(argp, argpc, FSType);
					continue;
				}
				build_path(FSType, path);
				exec_specific(FSType);
				continue;
			}

			/* device exists in vfstab */
			if (!F_flg)
				FSType = vfsbuf.vfs_fstype;
			if (g_flg || n_flg || l_flg) {
				fprintf(stderr, gettext(
"df: options g, n, or l not supported\n"));
				exit (2);
			}
			mk_cmdline(FSType,
					options,
					o_flg,
					oargs,
					vfsbuf.vfs_special);
			if (V_flg) {
				echo_cmdline(argp, argpc, FSType);
				continue;
			}
			build_path(FSType, path);
			exec_specific(FSType);
			continue;

		} /* end: block or character device */
		/* argument is a path */

		if ((j = statvfs(argv[i], &statbuf)) != 0) {
			fprintf(stderr, gettext(
"df: cannot statvfs %s\n"), mountb.mnt_mountp);
			exit (2);
		}
		if ((F_flg) && (strcmp(statbuf.f_basetype, FSType) != 0)) {
			fprintf(stderr, gettext(
"df: Warning: %s mounted as a %s file system\n"), argv[i], statbuf.f_basetype);
			exitcode = 1;

			continue;
		}
		if (V_flg) {
			mk_cmdline(statbuf.f_basetype,
					options,
					o_flg,
					oargs,
					argv[i]);
			echo_cmdline(argp, argpc, statbuf.f_basetype);
			continue;
		}
		if (f_flg || o_flg) {
			mk_cmdline(statbuf.f_basetype,
					options,
					o_flg,
					oargs,
					argv[i]);
			build_path(statbuf.f_basetype, path);
			exec_specific(statbuf.f_basetype);
			continue;
		}
		mountb.mnt_fstype  = statbuf.f_basetype;

		/*
		 * Get this argument's corresponding mount table
		 * entry.
		 */
		mlp = findmntent(argv[i], &argstat[i-1], mntl);

		if (mlp == NULL) {
			(void) fprintf(stderr,
				gettext("Could not find mount point for %s\n"),
				argv[i]);
			continue;
		}

		dfreemnt(mlp->mntl_mnt->mnt_mountp, mlp->mntl_mnt);

	}	/* end: for all arguments */
	exit(returncode);
}	/* end main */

echo_cmdline(argp, argpc, fstype)
char *argp[];
int argpc;
char *fstype;
{
	int i;

	printf("%s", argp[0]);
	if (fstype != NULL)
		printf(" -F %s", fstype);
	for (i = 1; i < argpc; i++)
		printf(" %s", argp[i]);
	printf("\n");
}

mnterror(flag, cmdname)
	int	flag;
	char	*cmdname;
{
	switch (flag) {
	case MNT_TOOLONG:
		fprintf(stderr,
			gettext("%s: line in mnttab exceeds %d characters\n"),
			cmdname, MNT_LINE_MAX-2);
		break;
	case MNT_TOOFEW:
		fprintf(stderr,
			gettext("%s: line in mnttab has too few entries\n"),
			cmdname);
		break;
	case MNT_TOOMANY:
		fprintf(stderr,
			gettext("%s: line in mnttab has too many entries\n"),
			cmdname);
		break;
	}
	exit (1);
}

/* function to generate command line to be passed to specific */

mk_cmdline(fstype, options, o_flg, oargs, argument)
	char *fstype;
	char *options;
	int  o_flg;
	char *oargs;
	char *argument;
{
	argpc = 0;
	argp[argpc++] = "df";
	if (strcmp(options, "-") != 0)
		argp[argpc++] = options;
	if (o_flg) {
		argp[argpc++] = "-o";
		argp[argpc++] = oargs;
	}
	argp[argpc++] = argument;
	argp[argpc] = NULL;
}

print_statvfs(mountb, statbuf, flag)
	struct mnttab *mountb;
	struct statvfs *statbuf;
	int flag;
{
	long used, avail, free;
	long totalblks, reserved;
	int physblks;
	char fsystem[MAXPATHLEN];

	physblks = statbuf->f_frsize / 512;
	switch (flag) {
	case 'g':
		/*
		 * TRANSLATION_NOTE
		 * Following string is used as a table contents.
		 * Translated items should start at the same
		 * columns as the original items.
		 */
		printf(gettext(
"%-18s(%-15s):  %6u block size  %7u frag size\n"),
			mountb->mnt_mountp,
			mountb->mnt_special,
			statbuf->f_bsize,
			statbuf->f_frsize);
		/*
		 * TRANSLATION_NOTE
		 * Following string is used as a table contents.
		 * Translated items should start at the same
		 * columns as the original items.
		 */
		printf(gettext(
"%7u total blocks%7u free blocks%7u available   %7u total files\n"),
			statbuf->f_blocks*physblks,
			statbuf->f_bfree*physblks,
			statbuf->f_bavail*physblks,
			statbuf->f_files);
		/*
		 * TRANSLATION_NOTE
		 * Following string is used as a table contents.
		 * Translated items should start at the same
		 * columns as the original items.
		 */
		printf(gettext("%7u free files  %7u filesys id %32s \n"),
			statbuf->f_ffree,
			statbuf->f_fsid,
			statbuf->f_fstr);
		/*
		 * TRANSLATION_NOTE
		 * Following string is used as a table contents.
		 * Translated items should start at the same
		 * columns as the original items.
		 */
		printf(gettext(
"%7s fstype   0x%8.8X flag       %7u filename length\n\n"),
			statbuf->f_basetype,
			statbuf->f_flag,
			statbuf->f_namemax);
		break;

	case 't':
		/*
		 * TRANSLATION_NOTE
		 * Following string is used as a table contents.
		 * Translated items should start at the same
		 * columns as the original items.
		 */
		printf(gettext("%-19s(%-16s):  %8d blocks%8d files\n"),
			mountb->mnt_mountp,
			mountb->mnt_special,
			statbuf->f_bfree*physblks,
			statbuf->f_ffree);
		/*
		 * TRANSLATION_NOTE
		 * Following string is used as a table contents.
		 * Translated items should start at the same
		 * columns as the original items.
		 */
		printf(gettext(
"                                total:\t%8d blocks%8d files\n"),
			statbuf->f_blocks * physblks, statbuf->f_files);
		break;

	case 'b':
		if (eb_flg) {
			/*
			 * TRANSLATION_NOTE
			 * Following string is used as a table contents.
			 * Translated items should start at the same
			 * columns as the original items.
			 */
			printf(gettext("%-19s(%-16s):  %8d kilobytes\n"),
				mountb->mnt_mountp,
				mountb->mnt_special,
				((statbuf->f_bfree * physblks) / 1024) * 512);
		} else {
			if (!header) {
				/*
				 * TRANSLATION_NOTE
				 * Following string is used as a table header.
				 * Translated items should start at the same
				 * columns as the original items.
				 */
				printf(gettext(
"Filesystem             avail\n"));
				header++;
			}
			printf("%-16s       %-8d\n",
				mountb->mnt_special,
				((statbuf->f_bfree * physblks) / 1024) * 512);
		}
		break;

	case 'e':
		if (eb_flg) {
			/*
			 * TRANSLATION_NOTE
			 * Following string is used as a table contents.
			 * Translated items should start at the same
			 * columns as the original items.
			 */
			printf(gettext("%-19s(%-16s):  %8d files\n"),
			mountb->mnt_mountp,
			mountb->mnt_special,
			statbuf->f_ffree);
		} else {
			if (!header) {
				/*
				 * TRANSLATION_NOTE
				 * Following string is used as a table header.
				 * Translated items should start at the same
				 * columns as the original items.
				 */
				printf(gettext(
"Filesystem             ifree\n"));
				header++;
			}
			printf("%-16s       %-8d\n",
				mountb->mnt_special, statbuf->f_ffree);
		}
		break;

	case 'n':
		printf("%-19s: %-10s\n",
			mountb->mnt_mountp,
			statbuf->f_basetype);
		break;

	case 'k':
		if (!k_header) {
			/*
			 * TRANSLATION_NOTE
			 * Following string is used as a table header.
			 * Translated items should start at the same
			 * columns as the original items.
			 */
			printf(gettext(
"Filesystem            kbytes    used   avail capacity  Mounted on\n"));
			k_header = 1;
		}
		totalblks = statbuf->f_blocks;
		free = statbuf->f_bfree;
		used = totalblks - free;
		avail = statbuf->f_bavail;
		reserved = free - avail;
		strcpy(fsystem, mountb->mnt_special);
		if (avail < 0)
			avail = 0;
		if (strlen(fsystem) > (size_t) 20) {
			printf("%-60s\n", fsystem);
			strcpy(fsystem, " ");
		}
		printf("%-20s %7ld %7ld %7ld %5.0f%%    %-19s\n",
			fsystem,
			totalblks * statbuf->f_frsize /1024,
			used * statbuf->f_frsize /1024,
			avail * statbuf->f_frsize /1024,
			totalblks == 0 ? 0.0 :
			(double)used/(double)(totalblks - reserved) * 100.0,
				mountb->mnt_mountp);
		break;

	case 'a':
		dfreemnt(mountb->mnt_mountp, mountb);
		break;

	default:
		/*
		 * TRANSLATION_NOTE
		 * Following string is used as a table contents.
		 * Translated items should start at the same
		 * columns as the original items.
		 */
		printf(gettext("%-19s(%-16s):%8d blocks%8d files\n"),
			mountb->mnt_mountp,
			mountb->mnt_special,
			statbuf->f_bfree * physblks,
			statbuf->f_ffree);
		break;
	}
}

int
build_path(FSType, path)
	char *FSType;
	char *path;
{
	strcpy(path, "/usr/lib/fs/");
	strcat(path, FSType);
	strcat(path, "/df");
	return (0);
}

exec_specific(FSType)
	char *FSType;
{
	int pid, c_ret;

	switch (pid = fork()) {
	case (pid_t)-1:
		fprintf(stderr, gettext("df: cannot fork process\n"));
		exit (2);

	case 0:
		if (execvp(path, argp) == -1) {
			if (errno == EACCES) {
				fprintf(stderr, gettext(
"df: cannot execute %s\n"), path);
				exit (2);
			}
			fprintf(stderr,
			gettext("df: operation not applicable for FSType %s\n"),
			    FSType);
			exit (2);
		}
		exit (2);

	default:
		if (wait(&status) == pid) {
			if ((c_ret = WHIBYTE(status)) != 0) {
				exit (c_ret);
			}
		}
	}
}

/* code used by devnm */
char *
basename(s)
	char *s;
{
	int n = 0;

	while (*s++ != '\0') n++;
	while (n-- > 0)
		if (*(--s) == '/')
			return (++s);
	return (--s);
}

static char *
devnm_build_nm(subdir, nm)
	char *subdir;
	char *nm;
{
	static char devnam[DEVLEN];

	strcpy(devnam, subdir);
	strcat(devnam, "/");
	strncat(devnam, nm, MAXNAMELEN);
	free(nm);
	return (strdup(devnam));
}


static char *
search_in_mnttab(fno)
	dev_t	fno;
{
	static struct mntlist	*mntlst;
	struct mntlist		*lst;
	struct mnttab		*mnt;
	struct stat		S;

	if (mntlst == NULL)
		mntlst = mkmntlist();

	for (lst = mntlst; lst != NULL; lst = lst->mntl_next) {
		mnt = lst->mntl_mnt;
		if (!lst->mntl_devvalid) {
			if ((*mnt->mnt_special == '/') &&
			    (stat(mnt->mnt_special, &S) == 0) &&
			    S_ISBLK(S.st_mode)) {
				lst->mntl_dev = S.st_rdev;
				lst->mntl_devvalid = 1;
			}
		}

		if (lst->mntl_devvalid && (lst->mntl_dev == fno))
			return (strdup(mnt->mnt_special));
	}

	return (0);
}

static char *
search_in_dirs(fno)
	dev_t	fno;
{
	int i;
	int n_devd;
	char *devnm;
	static struct devs {
		char *devdir;
		DIR *dfd;
	} devd[] = {		/* in order of desired search */
		"/dev/dsk", 0,
		"/dev", 0,
	};

	n_devd = sizeof (devd) / sizeof (struct devs);
	for (i = 0; i < n_devd; i++) {
		if (devd[i].dfd == NULL)
			devd[i].dfd = opendir(devd[i].devdir);
		if ((chdir(devd[i].devdir) == 0) &&
		    (devnm = dsearch(devd[i].dfd, fno)))
			return (devnm_build_nm(devd[i].devdir, devnm));
	}

	return (0);
}

char *
devnm(fno)
	dev_t fno;
{
	char *devnm;

	if (devnm = search_in_mnttab(fno))
		return (devnm);

	return (search_in_dirs(fno));
}

static char *
dsearch_subs(fno, subdir)
	dev_t fno;
	char *subdir;
{
	char	*devnm;
	DIR	*ddir;

	if ((strcmp(subdir, ".") == 0) ||
	    (strcmp(subdir, "..") == 0))
		return (0);

	if (chdir(subdir) == -1)
		return (0);

	if ((ddir = opendir(".")) == NULL)
		return (0);

	devnm = dsearch(ddir, fno);
	if (devnm != NULL)
		devnm = devnm_build_nm(subdir, devnm);

	(void) chdir("..");
	(void) closedir(ddir);

	return (devnm);
}

static char *
dsearch(ddir, fno)
	DIR *ddir;
	dev_t fno;
{
	char		*devnm;
	struct dirent	*dbufp;
	struct stat	S;

	rewinddir(ddir);

	while ((dbufp = readdir(ddir)) != (struct dirent *)NULL) {
		if (!dbufp->d_ino)
			continue;
		/*
		 * Ignore stat errors, may be a symbolic link
		 * that points to a non-existant file.
		 */
		if (stat(dbufp->d_name, &S) == -1)
			continue;

		if (S_ISDIR(S.st_mode)) {
			devnm = dsearch_subs(fno, strdup(dbufp->d_name));
			if (devnm != NULL)
			    return (devnm);
			continue;
		}

		if (S_ISBLK(S.st_mode) &&
		    (fno == S.st_rdev) &&
		    (strcmp(dbufp->d_name, "swap") != 0) &&
		    (strcmp(dbufp->d_name, "pipe") != 0))
			return (strdup(dbufp->d_name));
	}
	return (0);
}


/*
 * Read remote file system types from /etc/dfs/fstypes into
 * a static allocated table "remote_fs"
 */
init_remote_fs()
{
	FILE	*fp;
	int	i;

	if ((fp = fopen(REMOTE_FS, "r")) == NULL) {
		(void) fprintf(stderr,
			gettext("Warning: can't open %s, ignored\n"),
			REMOTE_FS);
		return (1);
	}

	for (i = 0; fgets(line_buf, sizeof (line_buf), fp) != NULL; i++) {
		sscanf(line_buf, "%s", remote_fs[i]);
		if (i == 7)
			break;
	}

	fclose(fp);
	return (0);
}


/*
 * Return 1 if fstype is a remote file system type;
 * otherwise, return 0.
 */
is_remote_fs(fstype)
	char	*fstype;
{
	int	i;

	for (i = 0; *remote_fs[i] != NULL; i++) {
		if (strcmp(fstype, remote_fs[i]) == 0)
			return (1);
		if (i == 7)
			break;
	}
	return (0);
}

/*
 * Find the entry in mlist that corresponds to the file named by path
 * (i.e., that names a mount table entry for the file system in which
 * path lies).  The pstat argument must point to stat information for
 * path.
 *
 * Return the entry or NULL if there's no match.
 *
 * As it becomes necessary to obtain stat information about previously
 * unexamined mlist entries, gather the information and cache it with the
 * entries.
 *
 * The routine's strategy is to convert path into its canonical, symlink-free
 * representation canon (which will require accessing the file systems on the
 * branch from the root to path and thus may cause the routine to hang if any
 * of them are inaccessible) and to use it to search for a mount point whose
 * name is a substring of canon and whose corresponding device matches that of
 * canon.  This technique avoids accessing unnecessary file system resources
 * and thus prevents the program from hanging on inaccessible resources unless
 * those resources are necessary for accessing path.
 */
static struct mntlist *
findmntent(path, pstat, mlist)
	char		*path;
	struct stat	*pstat;
	struct mntlist	*mlist;
{
	static char	cwd[MAXPATHLEN];
	char		canon[MAXPATHLEN];
	char		scratch[MAXPATHLEN];
	register struct mntlist *mlp;

	/*
	 * If path is relative and we haven't already determined the current
	 * working directory, do so now.  Calculating the working directory
	 * here lets us do the work once, instead of (potentially) repeatedly
	 * in realpath().
	 */
	if (*path != '/' && cwd[0] == '\0') {
		if (getcwd(cwd, MAXPATHLEN) == NULL) {
			cwd[0] = '\0';
			return (NULL);
		}
	}

	/*
	 * Find an absolute pathname in the native file system name space that
	 * corresponds to path, stuffing it into canon.
	 *
	 * If CHROOT is set in the environment, assume that chroot($CHROOT)
	 * (or an equivalent series of calls) was executed and convert the
	 * path to the equivalent name in the native file system's name space.
	 * Doing so allows direct comparison with the names in mtab entires,
	 * which are assumed to be recorded relative to the native name space.
	 */
	if (abspath(cwd, path, scratch) < 0)
		return (NULL);
	if (strcmp(scratch, "/") == 0 && chrootpath != NULL) {
		/*
		 * Force canon to be in canonical form; if the result from
		 * abspath was "/" and chrootpath isn't the null string, we
		 * must strip off a trailing slash.
		 */
		scratch[0] = '\0';
	}
	(void) sprintf(canon, "%s%s", chrootpath ? chrootpath : "", scratch);

again:
	for (mlp = mlist; mlp; mlp = mlp->mntl_next) {
		struct mnttab *mnt = mlp->mntl_mnt;

		/*
		 * Ignore uninteresting mounts (see comments above).
		 */
		if (strcmp(mnt->mnt_fstype, MNTTYPE_SWAP) == 0)
			continue;

		if (subpath(canon, mnt->mnt_mountp) != 0)
			continue;

		/*
		 * The mount entry covers some prefix of the file.
		 * See whether it's the entry for the file system
		 * containing the file by comparing device ids.
		 *
		 * Use cached information if we have it.
		 */
		if (!mlp->mntl_devvalid) {
			struct stat fs_sb;

			fs_sb.st_dev = devfromopts(mnt);
			if (fs_sb.st_dev == NODEV &&
			    stat(mnt->mnt_mountp, &fs_sb) < 0 &&
			    chroot_stat(mnt->mnt_mountp, stat, (char *)&fs_sb,
			    (char **)NULL) < 0) {
				continue;
			}
			mlp->mntl_dev = fs_sb.st_dev;
			mlp->mntl_devvalid = 1;
		}

		/*
		 * If the file lies within a loopback mount, resolve away the
		 * mount and start over. It's not necessary to recompute the
		 * information in pstat, because loopback mounts leave the
		 * device information intact.
		 */
		if (strcmp(mnt->mnt_fstype, MNTTYPE_LOFS) == 0) {
			/*
			 * Revise the pathname under consideration to resolve
			 * out the loopback mount.  Note that since subpath
			 * succeeded, pathsuffix will return non-NULL.  The
			 * ifs below handle special cases resulting from the
			 * root or a null string appearing as one component or
			 * the other.
			 */
			(void) strcpy(scratch,
			    pathsuffix(canon, mnt->mnt_mountp));
			if (strcmp(mnt->mnt_special, "/") == 0)
				(void) strcpy(canon, scratch);
			else
				(void) sprintf(canon, "%s%s", mnt->mnt_special,
				    scratch);
			if (strcmp(canon, "") == 0)
				(void) strcpy(canon, "/");
			goto again;
		}

		if (pstat->st_dev == mlp->mntl_dev ||
		    strcmp(mnt->mnt_fstype, RFS) == 0)
			return (mlp);
	}

	return (NULL);
}

/*
 * The device id for the mount should be available in
 * the mount option string as "dev=%04x". If it's there
 * extract the device id and avoid having to stat.
 */
static dev_t
devfromopts(mnt)
	struct mnttab *mnt;
{
	char *str, *equal;
	extern long strtol();

	str = (char *) hasmntopt(mnt, MNTOPT_DEV);
	if (str != NULL && (equal = (char *)strchr(str, '=')))
		return (dev_t)strtol(equal + 1, (char **)NULL, 16);

	return (NODEV);
}

/*
 * Convert the path given in raw to canonical, absolute, symlink-free
 * form, storing the result in the buffer named by canon, which must be
 * at least MAXPATHLEN bytes long.  If wd is non-NULL, assume that it
 * points to a path for the current working directory and use it instead
 * of invoking getcwd; accepting this value as an argument lets our caller
 * cache the value, so that realpath (called from this routine) doesn't have
 * to recalculate it each time it's given a relative pathname.
 *
 * Return 0 on success, -1 on failure.
 */
static int
abspath(wd, raw, canon)
	char		*wd;
	register char	*raw;
	char		*canon;
{
	char	absbuf[MAXPATHLEN];

	/*
	 * Preliminary sanity check.
	 */
	if (raw == NULL || canon == NULL)
		return (-1);

	/*
	 * If the path is relative, convert it to absolute form,
	 * using wd if it's been supplied.
	 */
	if (raw[0] != '/') {
		register char	*limit = absbuf + sizeof (absbuf);
		register char	*d;

		/* Fill in working directory. */
		if (wd != NULL)
			(void) strncpy(absbuf, wd, sizeof (absbuf));
		else if (getcwd(absbuf, strlen(absbuf)) == NULL)
			return (-1);

		/* Add separating slash. */
		d = absbuf + strlen(absbuf);
		if (d < limit)
			*d++ = '/';

		/* Glue on the relative part of the path. */
		while (d < limit && (*d++ = *raw++))
			continue;

		raw = absbuf;
	}

	/*
	 * Call realpath to canonicalize and resolve symlinks.
	 */
	return (realpath(raw, canon) == NULL ? -1 : 0);
}

/*
 * Return a pointer to the trailing suffix of full that follows the prefix
 * given by pref.  If pref isn't a prefix of full, return NULL.  Apply
 * pathname semantics to the prefix test, so that pref must match at a
 * component boundary.
 */
static char *
pathsuffix(full, pref)
	register char	*full;
	register char	*pref;
{
	register int	preflen;

	if (full == NULL || pref == NULL)
		return (NULL);

	preflen = strlen(pref);
	if (strncmp(pref, full, preflen) != 0) {
		return (NULL);
	}

	/*
	 * pref is a substring of full.  To be a subpath, it cannot cover a
	 * partial component of full.  The last clause of the test handles the
	 * special case of the root.
	 */
	if (full[preflen] != '\0' && full[preflen] != '/' && preflen > 1)
		return (NULL);

	if (preflen == 1 && full[0] == '/')
		return (full);
	else
		return (full + preflen);
}

/*
 * Return zero iff the path named by sub is a leading subpath
 * of the path named by full.
 *
 * Treat null paths as matching nothing.
 */
static int
subpath(full, sub)
	register char	*full;
	register char	*sub;
{
	return (pathsuffix(full, sub) == NULL);
}

struct mnttab *
mntdup(mnt)
	register struct mnttab	*mnt;
{
	register struct mnttab	*new;

	new = (struct mnttab *)xmalloc(sizeof (*new));

	new->mnt_special =
	    (char *)xmalloc((unsigned)(strlen(mnt->mnt_special) + 1));
	(void) strcpy(new->mnt_special, mnt->mnt_special);

	new->mnt_mountp =
	    (char *)xmalloc((unsigned)(strlen(mnt->mnt_mountp) + 1));
	(void) strcpy(new->mnt_mountp, mnt->mnt_mountp);

	new->mnt_fstype =
	    (char *)xmalloc((unsigned)(strlen(mnt->mnt_fstype) + 1));
	(void) strcpy(new->mnt_fstype, mnt->mnt_fstype);

	new->mnt_mntopts =
	    (char *)xmalloc((unsigned)(strlen(mnt->mnt_mntopts) + 1));
	(void) strcpy(new->mnt_mntopts, mnt->mnt_mntopts);

#ifdef never
	new->mnt_freq = mnt->mnt_freq;
	new->mnt_passno = mnt->mnt_passno;
#endif /* never */

	return (new);
}

struct mntlist *
mkmntlist()
{
	FILE *mounted;
	struct mntlist *mntl;
	struct mntlist *mntst = NULL;
	struct mnttab mnt;
	int status;

	if ((mounted = fopen(MNTTAB, "r")) == NULL) {
		(void) fprintf(stderr, "df: ");
		perror(MNTTAB);
		exit (1);
	}
	while ((status = getmntent(mounted, &mnt)) == NULL) {
		mntl = (struct mntlist *)xmalloc(sizeof (*mntl));
		mntl->mntl_mnt = mntdup(&mnt);
		mntl->mntl_next = mntst;
		mntst = mntl;
	}
	(void) fclose(mounted);
	return (mntst);
}

char *
xmalloc(size)
	unsigned int size;
{
	register char *ret;
	char *malloc();

	if ((ret = (char *)malloc(size)) == NULL) {
		(void) fprintf(stderr, gettext("umount: ran out of memory!\n"));
		exit (1);
	}
	return (ret);
}

/*
 * Return the suffix of path obtained by stripping off the prefix
 * that is the value of the CHROOT environment variable.  If this
 * value isn't obtainable or if it's not a prefix of path, return NULL.
 */
static char *
zap_chroot(path)
	char	*path;
{
	return (pathsuffix(path, chrootpath));
}

/*
 * Stat/statfs a file after stripping off leading directory to which we are
 * chroot'd.  Used to find the TFS mount that applies to the current
 * activated NSE environment.
 */
static int
chroot_stat(dir, statfunc, statp, dirp)
	char *dir;
	int (*statfunc)();
	char *statp;
	char **dirp;
{
	if ((dir = zap_chroot(dir)) == NULL)
		return (-1);
	if (dirp)
		*dirp = dir;
	return (*statfunc)(dir, statp);
}

dfreemnt(file, mnt)
	char *file;
	struct mnttab *mnt;
{
	struct statvfs fs;
	long totalblks, avail, free, used, reserved;

	if (statvfs(file, &fs) < 0 &&
	    chroot_stat(file, statvfs, (char *)&fs, &file) < 0) {
		(void) fprintf(stderr, "df: ");
		perror(file);
		return (0);
	}

	if (!a_flg && fs.f_blocks == 0) {
		return (0);
	}

	if (g_flg) {
		print_statvfs(mnt, &fs, 'g');
		return (0);
	}
	if (e_flg) {
		print_statvfs(mnt, &fs, 'e');
		return (0);
	}
	if (b_flg) {
		print_statvfs(mnt, &fs, 'b');
		return (0);
	}
	if (l_flg) {
		print_statvfs(mnt, &fs, 'l');
		return (0);
	}
	if (n_flg) {
		print_statvfs(mnt, &fs, 'n');
		return (0);
	}
	if (t_flg) {
		print_statvfs(mnt, &fs, 't');
		return (0);
	}
	if (!k_header) {
		/*
		 * TRANSLATION_NOTE
		 * Following string is used as a table header.
		 * Translated items should start at the same
		 * columns as the original items.
		 */
		printf(gettext(
"Filesystem            kbytes    used   avail capacity  Mounted on\n"));
		k_header = 1;
	}

	if (!isatty(fileno(stdout))) {
		(void) printf("%s", mnt->mnt_special);
	} else {
		if (strlen(mnt->mnt_special) > (size_t) 20) {
			(void) printf("%s\n", mnt->mnt_special);
			(void) printf("                    ");
		} else {
			(void) printf("%-20.20s", mnt->mnt_special);
		}
	}

	totalblks = fs.f_blocks;
	free = fs.f_bfree;
	used = totalblks - free;
	avail = fs.f_bavail;
	reserved = free - avail;
	if (avail < 0)
		avail = 0;
	if (b_flg) {
		(void) printf("%8d\n", dbtok(avail, fs.f_frsize));
	} else {
		(void) printf("%8d%8d%8d",
		    dbtok(totalblks, fs.f_frsize),
		    dbtok(used, fs.f_frsize),
		    dbtok(avail, fs.f_frsize));
		totalblks -= reserved;
		(void) printf("%6.0f%%", totalblks == 0 ? 0.0 : \
		    (double)used / (double)totalblks * 100.0);
		(void) printf("  ");
		if (t_flg) {
			t_totalblks += dbtok(totalblks + reserved,
			    fs.f_bsize);
			t_reserved += reserved;
			t_used += dbtok(used, fs.f_frsize);
			t_avail += dbtok(avail, fs.f_frsize);
			t_free += free;
		}
	}
	if ((!b_flg) && (!e_flg) && (!g_flg))
		(void) printf("  %s\n", mnt->mnt_mountp);
}

char *
is_resource(name)
	char *name;
{
	FILE *fp;
	char *ret;
	struct statvfs statbuf;
	struct mnttab mountb;
	struct mnttab mm;

	/*
	 * Even if the resource name is found here, we may not
	 * have the correct mountpoint(in the case where a path
	 * was given below a mountpoint, ie, /usr is the mntpt,
	 * but the argument given was /usr/include/sys.)
	 */

	if ((fp = fopen(MNTTAB, "r")) == NULL) {
		fprintf(stderr, gettext("df: cannot open mnttab\n"));
		exit(2);
	}
	mntnull(&mm);
	mm.mnt_special = name;
	/*
	 * case argument is mountpoint from mount table
	 */
	/*
	 * if argument is a path below a mountpoint, then sat
	 * each entry in the mttab and check if the device no.
	 * matches.
	 */
	if ((errcode = getmntany(fp, &mountb, &mm)) == 0){
		if (statvfs(mountb.mnt_mountp, &statbuf) < 0) {
			fprintf(stderr, gettext(
"df: cannot statvfs %s\n"), name);			exit(2);
		}
		mountb.mnt_fstype  = statbuf.f_basetype;
		ret = mountb.mnt_mountp;
	} else {
		ret = (char *)NULL;
	}
	fclose(fp);
	return (ret);
}

/*
 * wrapper for getmntent() that returns only entries not marked as "ignore"
 */

int
ignore_getmntent(FILE *fp, struct mnttab *mp) 
{
	if (getmntent(fp, mp) < 0)
		return (-1);
	while (ignore(mp->mnt_mntopts)) {
	    if (getmntent(fp, mp) < 0)
		    return (-1);
	}
	return 0;
}

char *mntopts[] = { MNTOPT_IGNORE, NULL };
#define	IGNORE    0

/*
 * Return 1 if "ignore" appears in the options string
 */
int
ignore(opts)
	char *opts;
{
	char *value;

	while (*opts != '\0') {
		if (getsubopt(&opts, mntopts, &value) == IGNORE)
			return (1);
	}

	return (0);
}
