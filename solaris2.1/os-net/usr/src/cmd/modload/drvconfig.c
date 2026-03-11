/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

#ident	"@(#)drvconfig.c	1.10	92/08/06 SMI"

#include <sys/types.h>
#include <stdlib.h>
#include <string.h>
#include <sys/modctl.h>
#include <unistd.h>
#include <stdio.h>
#include <sys/wait.h>
#include <sys/dditypes.h>
#include <sys/hwconf.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <grp.h>
#include <pwd.h>
#include <signal.h>
#include <fcntl.h>
#include <sys/instance.h>
#include <errno.h>
#include <sys/t_lock.h>

struct modconfig mc;

int add_bind;

struct mperm *mphead;
#define	PERMFILE "/etc/minor_perm"
#define	ALIASFILE "/etc/driver_aliases"

char *permfile = PERMFILE;
char *alias_file = ALIASFILE;
char *instance_file = INSTANCE_FILE;

int  iflg;

#define	ROOTDIR "/devices"
#define	TMPDIR "/tmp/devices"

time_t timestamp = -1;
struct timeval tv;
char *tp;

struct aliases *a_head, *a_tail;

static void do_perm(char *, struct mperm *);
static void change_perm(char *);
static int alias(char *, char *);
static void ___exit(int);

/*
 * Config the system
 */
main(int argc, char *argv[], char *envp[])
{

	char cmd[256];
	char opt;
	extern int optind;
	extern char *optarg;
	char modname[256];
	char *p;
	struct group *gp;
	int num_aliases = 0;
	struct aliases *ap = NULL;
	int len;
	int retval;
	int timefd = -1;
	struct stat statbuf;

	mc.major = -1;
	gp = getgrnam("sys");		/* the default group is sys */
	if (gp != NULL)
		setgid(gp->gr_gid);
	memset(modname, 0, 256);
	strcpy(mc.rootdir, ROOTDIR);
	while ((opt = getopt(argc, argv, "a:bc:dm:p:r:i:")) != -1) {
		switch (opt) {
		case 'a':
			ap = calloc(sizeof (struct aliases), 1);
			len = strlen(optarg) + 1;
			if (len > 256) {
				fprintf(stderr,
				    "drvconfig: alias name '%s' too long\n",
				    optarg);
				___exit(1);
			}
			ap->a_name = calloc(len, 1);
			strcpy(ap->a_name, optarg);
			ap->a_len = len;
			if (a_tail == NULL)
				a_head = ap;
			else
				a_tail->a_next = ap;
			a_tail = ap;
			num_aliases++;
			break;
		case 'b':
			add_bind++;
			break;
		case 'c':
			strcpy(mc.class, optarg);
			break;
		case 'd':
			mc.debugflag++;
			break;
		case 'm':
			mc.major = atoi(optarg);
			break;
		case 'p':
			instance_file = optarg;
			break;
		case 'r':
			strcpy(mc.rootdir, optarg);
			break;
		case 'i':
			iflg++;
			strcpy(mc.drvname, optarg);
			break;
		case '?':
			usage();
			exit(2);
		}
	}
	if (add_bind && (mc.major == -1 || mc.drvname[0] == NULL)) {
		fprintf(stderr, "drvconfig: Must have major number and driver name when using the -b flag\n");
		exit (1);
	}
	if (add_bind) {
		mc.num_aliases = num_aliases;
		mc.ap = a_head;
		retval =  modctl(MODADDMAJBIND, NULL, (caddr_t)&mc);
		exit (retval);
	}
	if (iflg && mc.drvname[0] == NULL) {
		fprintf(stderr, "drvconfig: No name given with -i flag\n");
		exit (1);
	}

	signal(SIGINT, SIG_IGN);
	/*
	 * call into kernel to actually build device tree
	 */
	if ((tp = tempnam("/tmp", "drvcf")) != NULL)
		timefd = open(tp, O_RDWR | O_CREAT | O_TRUNC, 0777);
	if (timefd == -1) {
		if (gettimeofday(&tv) == -1) {
			tv.tv_sec = 0;
			tv.tv_usec = 0;
		}
	} else {
		close(timefd);
		if (stat(tp, &statbuf) == 0)
			timestamp = statbuf.st_mtime;
		else if (gettimeofday(&tv) == -1) {
			tv.tv_sec = 0;
			tv.tv_usec = 0;
		}
	}
	if (modctl(MODCONFIG, NULL, (caddr_t)&mc) < 0) {
		perror("Drvconfig: System call 'modctl_modconfig' failed");
		___exit(1);
	}
	if (instance_sync("Drvconfig", instance_file, 0) == -1) {
		___exit(1);
	}
	change_perm(mc.drvname);	/* fix  up permissions */
	signal(SIGINT, SIG_DFL);
	___exit(0);

}
static void
change_perm(char *drvname)
{
	char devname[256];
	char devname1[256];
	char *p;
	int fd[2];
	int child;
	int count;
	int waitstat;
	char *q;
	struct mperm *mp;

	if (read_perm_file() == -1) {
		fprintf(stderr, "read of permissions file failed\n");
		___exit (1);
	}

	pipe(fd);				/* open up a pipe between */
						/* and child */
	dup2(fd[1], 1);
	dup2(fd[0], 0);
	while ((child = fork()) == -1)
		sleep(1);		/* wait for memory or proc slot */

	if (child == 0) {
		/*
		 * Exec 'find' to look for all block and char files in
		 * the devfs tree.
		 * Find will print to stdout which will come back to parent
		 * via the pipe
		 */
		execlp("find", "find", mc.rootdir, "(", "-type", "b", "-o",
		    "-type", "c", ")", "-print", 0);
	}
	close(fd[1]);				/* parent doesn't need stdout */
	close(1);
	while (gets(devname) != NULL) {		/* get a device name */
		strcpy(devname1, devname);
		p = strrchr(devname, '/');	/* node name is the last */
						/* component */
		if (p == NULL)
			continue;
		q = strchr(++p, '@');		/* see if it has address part */
		if (q != NULL)
			*q++ = '\0';
		else
			q = p;
		q = strchr(q, ':');		/* look for minor name */
		if (q == NULL) {
			fprintf(stderr, "no minor for %s\n", p);
			continue;
		}
		*q++ = '\0';
		/*
		 * Now go through list of permissions and see if we have found
		 * a permissions entry for this device.  If we were passed a
		 * driver name then only do that driver else do all devices in
		 * the tree that have entries in the permissions file.
		 */
		for (mp = mphead; mp != NULL; mp = mp->mp_next) {
			if ((drvname[0] == '\0' &&
			    strcmp(mp->mp_drvname, p) == 0) ||
			    (strcmp(drvname, mp->mp_drvname) == 0 &&
			    strcmp(drvname, p) == 0) ||
			    (strcmp(drvname, mp->mp_drvname) == 0 &&
			    alias(drvname, p) == 1) ||
			    (strcmp(p, "clone") == 0 &&
			    strcmp(drvname, q) == 0) &&
			    strcmp(mp->mp_drvname, "clone") == 0) {
				if (strcmp(mp->mp_minorname, "*") == 0 ||
				    strcmp(mp->mp_minorname, q) == 0) {
					(void) do_perm(devname1, mp);
				}
			}
		}
	}
	waitpid(child, &waitstat, 0);

	return;
}

static void
do_perm(char *devname, struct mperm *mp)
{
	uid_t uid;
	gid_t gid;
	struct passwd *pp;
	struct group *gp;
	struct stat statbuf;

	if (mp->mp_owner == NULL)
		pp = NULL;
	else
		pp = getpwnam(mp->mp_owner);
	if (mp->mp_group == NULL)
		gp = NULL;
	else
		gp = getgrnam(mp->mp_group);

	if (pp == NULL)
		uid = 0;		/* root???? */
	else
		uid = pp->pw_uid;
	if (gp == NULL)
		gid = 0;		/* root???? */
	else
		gid = gp->gr_gid;

	if (timestamp != -1 || tv.tv_sec != 0) {
		if (stat(devname, &statbuf) == 0) {
			if ((long)statbuf.st_mtime >= (timestamp == -1 ?
			    tv.tv_sec : timestamp)) {
				chmod(devname, mp->mp_perm);
				chown(devname, uid, gid);
			}
		}
	} else {
		chmod(devname, mp->mp_perm);
		chown(devname, uid, gid);
	}
}



int
read_perm_file()
{
	FILE *pfd;
	struct mperm *mp, *mp1;
	char line[256];
	char *cp;
	char *p;
	char c;
	char t;
	struct mperm *mptail;
	int offset;
	int count;

	if ((pfd = fopen(permfile, "r")) == NULL) {
		fprintf(stderr, "drvconfig: %s file not found\n",
		    permfile);
		return (-1);
	}
	while (fgets(line, 255, pfd) != NULL) {
		mp = (struct mperm *)calloc(sizeof (struct mperm), 1);
		if (mp == NULL) {
			fprintf(stderr,
			    "Not enough memory for permission file\n");
			return (-1);
		}
		cp = line;
		getnexttoken(cp, &cp, &p, &t);
		mp->mp_drvname = calloc(strlen(p) + 1, 1);
		if (mp->mp_drvname == NULL) {
			fprintf(stderr,
			    "Not enough memory for permission file\n");
			return (-1);
		}
		strcpy(mp->mp_drvname, p);
		if (t == '\n' || t == '\0'){
			fprintf(stderr, "No permission in permissions file\n");
			continue;
		}
		if (t == ':') {
			getnexttoken(cp, &cp, &p, 0);
			mp->mp_minorname = calloc(strlen(p) +1, 1);
			if (mp->mp_minorname == NULL) {
				fprintf(stderr,
				    "Not enough memory for permission file\n");
				return (-1);
			}
			strcpy(mp->mp_minorname, p);
		}
		if (t == '\n' || t == '\0'){
			fprintf(stderr, "No permission in permissions file\n");
			continue;
		}
		getnexttoken(cp, &cp, &p, &t);
		getvalue(p, &mp->mp_perm);
		if (t == '\n' || t == '\0'){ /* no owner or group */
			goto link;
		}
		getnexttoken(cp, &cp, &p, &t);
		mp->mp_owner = calloc(strlen(p) + 1, 1);
		if (mp->mp_owner == NULL) {
			fprintf(stderr,
			    "Not enough memory for permission file\n");
			return (-1);
		}
		strcpy(mp->mp_owner, p);
		if (t == '\n' || t == '\0'){ /* no group */
			goto link;
		}
		getnexttoken(cp, &cp, &p, 0);
		mp->mp_group = calloc(strlen(p) + 1, 1);
		if (mp->mp_group == NULL) {
			fprintf(stderr,
			    "Not enough memory for permission file\n");
			return (-1);
		}
		strcpy(mp->mp_group, p);
link:
		if (mphead == NULL)
			mphead = mp;
		else
			mptail->mp_next = mp;
		mptail = mp;
	}
	fclose(pfd);
	return (0);
}


/*
 * Tokens are separated by ' ', '\t', ':', '=', '&', '|', ';', '\n', or '\0'
 *
 * Returns 0 if token found, 1 otherwise.
 */
static int
getnexttoken(next, nextp, tokenpp, tchar)
	char *next;
	char **nextp;
	char **tokenpp;
	char *tchar;
{
	register char *cp;
	register char *cp1;
	char *tokenp;

	cp = next;
	while (*cp == ' ' || *cp == '\t')
		cp++;			/* skip leading spaces */
	tokenp = cp;			/* start of token */
	while (*cp != '\0' && *cp != '\n' && *cp != ' ' && *cp != '\t' &&
	    *cp != ':' && *cp != '=' && *cp != '&' && *cp != '|' && *cp != ';')
		cp++;			/* point to next character */
	/*
	 * If terminating character is a space or tab, look ahead to see if
	 * there's another terminator that's not a space or tab.
	 * (This code handles trailing spaces.)
	 */
	if (*cp == ' ' || *cp == '\t') {
		cp1 = cp;
		while (*++cp1 == ' ' || *cp1 == '\t')
			;
		if (*cp1 == '=' || *cp1 == ':' || *cp1 == '&' || *cp1 == '|' ||
		    *cp1 == ';' || *cp1 == '\n' || *cp1 == '\0') {
			*cp = NULL;	/* terminate token */
			cp = cp1;
		}
	}
	if (tchar != NULL) {
		*tchar = *cp;		/* save terminating character */
		if (*tchar == '\0')
			*tchar = '\n';
	}
	*cp++ = '\0';			/* terminate token, point to next */
	*nextp = cp;			/* set pointer to next character */
	if (cp - tokenp - 1 == 0)
		return (1);
	*tokenpp = tokenp;
	return (0);
}

/*
 * get a decimal octal or hex number. Handle '~' for one's complement.
 */
static int
getvalue(token, valuep)
	char *token;
	int *valuep;
{
	int radix;
	int retval = 0;
	int onescompl = 0;
	int negate = 0;
	char c;

	if (*token == '~') {
		onescompl++; /* perform one's complement on result */
		token++;
	} else if (*token == '-') {
		negate++;
		token++;
	}
	if (*token == '0') {
		token++;
		c = *token;

		if (c == '\0') {
			*valuep = 0;	/* value is 0 */
			return (0);
		}

		if (c == 'x' || c == 'X') {
			radix = 16;
			token++;
		} else
			radix = 8;
	} else
		radix = 10;

	while ((c = *token++)) {
		switch (radix) {
		case 8:
			if (c >= '0' && c <= '7')
				c -= '0';
			else
				return (-1);	/* invalid number */
			retval = (retval << 3) + c;
			break;
		case 10:
			if (c >= '0' && c <= '9')
				c -= '0';
			else
				return (-1);	/* invalid number */
			retval = (retval * 10) + c;
			break;
		case 16:
			if (c >= 'a' && c <= 'f')
				c = c - 'a' + 10;
			else if (c >= 'A' && c <= 'F')
				c = c - 'A' + 10;
			else if (c >= '0' && c <= '9')
				c -= '0';
			else
				return (-1);	/* invalid number */
			retval = (retval << 4) + c;
			break;
		}
	}
	if (onescompl)
		retval = ~retval;
	if (negate)
		retval = -retval;
	*valuep = retval;
	return (0);
}

static int
alias(char *drvname, char *name)
{
	static int read_alias;
	FILE *afd;
	char line[256];
	char *cp;
	char *p;
	char c;
	char t;
	int offset;
	int count;
	struct aliases *ap;

	if (read_alias == 0) {

		if ((afd = fopen(alias_file, "r")) == NULL) {
			fprintf(stderr, "drvconfig: %s file not found\n",
			    alias_file);
			return (-1);
		}
		while (fgets(line, 255, afd) != NULL) {
			cp = line;
			getnexttoken(cp, &cp, &p, &t);
			if (strcmp(p, drvname) != 0)
				continue;
			if (t == '\n' || t == '\0'){
				fprintf(stderr, "Driver name with no alias in alias file\n");
				continue;
			}
			getnexttoken(cp, &cp, &p, &t);
			if (*p == '"') {
				if (p[strlen(p) - 1] == '"') {
					p[strlen(p) - 1] = '\0';
					p++;
				}
			}
			if ((ap = (struct aliases *)
			    calloc(sizeof (*ap), 1)) == NULL) {
				fprintf(stderr,
				    "Not enough memory for alias structure\n");
				return (-1);
			}
			if ((ap->a_name = (char *)
			    calloc(strlen(p) + 1, 1)) == NULL) {
				fprintf(stderr,
				    "Not enough memory for alias name\n");
				return (-1);
			}
			strcpy(ap->a_name, p);
			if (a_head == NULL)
				a_head = ap;
			else
				a_tail->a_next = ap;
			a_tail = ap;
		}
		fclose(afd);
		read_alias = 1;
	}
	for (ap = a_head; ap != NULL; ap = ap->a_next) {
		if (ap->a_name != NULL) {
			if (strcmp(ap->a_name, name) == 0)
				return (1);
		}
	}
	return (0);
}

usage()
{
	fprintf(stderr, "\nusage: drvconfig [-a alias_name]\n");
	fprintf(stderr, "                 [-b]\n");
	fprintf(stderr, "                 [-c class_name]\n");
	fprintf(stderr, "                 [-i driver_name]\n");
	fprintf(stderr, "                 [-m major_number]\n");
	fprintf(stderr, "                 [-r rootdir]\n");
}

static void
___exit(int val)
{
	unlink(tp);
	exit(val);
}

/*
 * This routine is used to write out the kernels instance number
 * data using the 'inst_sync' syscall.  It also keeps a backup
 * copy of the old file, in case of accidents.
 *
 *	- writes out the current instance number assignments
 *	  to 'filename'.$PID
 *	- copies the current 'filename' to 'filename'.old.$PID
 *	- renames 'filename'.old.$PID to 'filename'.old
 *	- renames 'filename'.$PID to 'filename'
 *
 * 'filename' is usually /etc/path_to_inst.
 * 
 */


/*
 * Call the loadable syscall.  This probably errs on the
 * side of being over-robust ..
 */
static int
do_syscall(char *pgm, char *filename, int flags)
{
	register void (*sigsaved)(int);
	register int err;

	sigsaved = signal(SIGSYS, SIG_IGN);
	if (inst_sync(filename, flags) == -1) {
		err = errno;
	} else
		err = 0;
	(void) signal(SIGSYS, sigsaved);

	switch (err) {

	case ENOSYS:
		(void) fprintf(stderr, "%s: Can't load system call\n", pgm);
		break;
		/*NOTREACHED*/

	case EPERM:
		(void) fprintf(stderr,
		    "%s: You must be superuser to sync instance numbers\n",
		    pgm);
		break;

	default:
		(void) fprintf(stderr, "%s: %s: %s\n", pgm, filename,
		    strerror(err));
		break;

	case 0:
		/*
		 * Success!
		 */
		return (0);
	}

	return (-1);
}

int
instance_sync(char *pgm, char *filename, int flags)
{
	register char *newtmp = (char *)0;
	register char *oldtmp = (char *)0;
	register char *filename_old = (char *)0;
	register FILE *fp = (FILE *)0;
	register FILE *tmp_fp = (FILE *)0;
	register int c;
	register int err;

	newtmp = malloc(strlen(filename) + 1 + 6);
	sprintf(newtmp, "%s.%d", filename, getpid());
	(void) unlink(newtmp);

	if ((err = do_syscall(pgm, newtmp, flags)) == -1) {
		goto out;
		/*NOTREACHED*/
	}

	/*
	 * Phew, it worked.
	 *
	 * Now we deal with the somewhat tricky updating and renaming
	 * of this critical piece of kernel state.
	 */

	/*
	 * Create a temporary file to contain a backup copy
	 * of 'filename'.  Of course if 'filename' doesn't exist,
	 * there's much less for us to do .. tee hee.
	 */
	if ((fp = fopen(filename, "r")) == (FILE *)0) {
		/*
		 * No such file.  Rename the new onto the old
		 */
		if ((err = rename(newtmp, filename)) != 0)
			(void) fprintf(stderr, "%s: '%s' - %s\n",
			    pgm, filename, strerror(errno));
		goto out;
		/*NOTREACHED*/
	}

	oldtmp = malloc(strlen(filename) + 1 + 4 + 6);
	sprintf(oldtmp, "%s.old.%d", filename, getpid());
	(void) unlink(oldtmp);

	if ((tmp_fp = fopen(oldtmp, "w")) == (FILE *)0) {
		/*
		 * Can't open the 'oldtmp' file for writing.
		 * This is somewhat strange given that the syscall
		 * just succeeded to write a file out.. hmm.. maybe
		 * the fs just filled up or something nasty.
		 *
		 * Anyway, abort what we've done so far.
		 */
		(void) fprintf(stderr, "%s: can't update '%s'\n",
		    pgm, oldtmp);
		err = -1;
		goto out;
		/*NOTREACHED*/
	}
		
	/*
	 * Copy current instance file into the temporary file
	 */
	while ((c = getc(fp)) != EOF)
		if ((err = putc(c, tmp_fp)) == EOF)
			break;

	if (fclose(tmp_fp) == EOF || err == EOF) {
		(void) fprintf(stderr, "%s: can't update '%s'\n",
		    pgm, oldtmp);
		err = -1;
		goto out;
		/*NOTREACHED*/
	}

	/*
	 * So far, everything we've done is more or less reversible.
	 * But now we're going to commit ourselves.
	 *
	 * Fingers crossed.
	 */

	filename_old = malloc(strlen(filename) + 1 + 4);
	sprintf(filename_old, "%s.old", filename);

	if ((err = rename(oldtmp, filename_old)) != 0) {

		(void) fprintf(stderr, "%s: '%s' - %s\n",
		    pgm, filename_old, strerror(errno));

	} else if ((err = rename(newtmp, filename)) != 0) {

		(void) fprintf(stderr, "%s: '%s' - %s\n",
		    pgm, filename, strerror(errno));
		(void) fprintf(stderr, "%s: Warning: '%s' was updated.\n",
		    pgm, filename_old, filename);
	}

out:
	if (fp)
		(void) fclose(fp);

	if (newtmp) {
		(void) unlink(newtmp);
		free(newtmp);
	}

	if (oldtmp) {
		(void) unlink(oldtmp);
		free(oldtmp);
	}

	if (filename_old)
		free(filename_old);

	if (err != 0)
		(void) fprintf(stderr,
		    "%s: Warning: failed to update '%s'\n", pgm, filename);

	return (err);
}
