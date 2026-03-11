/*
 * Copyright (c) 1980 Regents of the University of California.
 * All rights reserved.  The Berkeley software License Agreement
 * specifies the terms and conditions for redistribution.
 */

#ident	"@(#)dumpoptr.c	1.17	92/07/14 SMI" /* from UCB 5.1 6/5/85 */

#include "dump.h"
#include <grp.h>

void	alarmcatch();

/*
 *	Query the operator; This fascist piece of code requires
 *	an exact response.
 *	It is intended to protect dump aborting by inquisitive
 *	people banging on the console terminal to see what is
 *	happening which might cause dump to croak, destroying
 *	a large number of hours of work.
 *
 *	Every 2 minutes we reprint the message, alerting others
 *	that dump needs attention.
 */
int	timeout;
char	*attnmessage;		/* attention message */
query(question)
	char	*question;
{
	char	replybuffer[64];
	int	back;
	time_t	now;

	attnmessage = question;
	timeout = 0;
	now = time((time_t *)0);
	telapsed += now - tstart_writing;
	alarmcatch();
	for (;;) {
		if (fgets(replybuffer, 63, stdin) == NULL) {
			if (ferror(stdin)) {
				clearerr(stdin);
				continue;
			} else
				dumpabort();
		} else if ( (strcmp(replybuffer, "yes\n") == 0) ||
			    (strcmp(replybuffer, "Yes\n") == 0)) {
				back = 1;
				goto done;
		} else if ( (strcmp(replybuffer, "no\n") == 0) ||
			    (strcmp(replybuffer, "No\n") == 0)) {
				back = 0;
				goto done;
		} else {
			msg("\"Yes\" or \"No\"?\n");
			alarmcatch();
		}
	}
    done:
	/*
	 *	Turn off the alarm, and reset the signal to trap out..
	 */
	alarm(0);
	if (signal(SIGALRM, sigalrm) == SIG_IGN)
		signal(SIGALRM, SIG_IGN);
	tstart_writing = time((time_t *)0);
	return(back);
}
/*
 *	Alert the console operator, and enable the alarm clock to
 *	sleep for 2 minutes in case nobody comes to satisfy dump
 */
void
alarmcatch()
{
	if (timeout)
		msgtail("\n");
	msg("NEEDS ATTENTION: %s: (\"yes\" or \"no\") ",
		attnmessage);
	signal(SIGALRM, alarmcatch);
	if (isatty(fileno(stdin))) {
		timeout += 120;
		alarm(timeout);
	}
}
/*
 *	Here if an inquisitive operator interrupts the dump program
 */
void
interrupt()
{
	msg("Interrupt received.\n");
	if (query("Do you want to abort dump?"))
		dumpabort();
	signal(SIGINT, interrupt);
}

/*
 *	The following variables and routines manage alerting
 *	operators to the status of dump.
 *	This works much like wall(1) does.
 */
struct	group *gp;

/*
 *	Get the names from the group entry "operator" to notify.
 */
set_operators()
{
	if (!notify)		/*not going to notify*/
		return;
	gp = getgrnam(OPGRENT);
	endgrent();
	if (gp == (struct group *)0){
		msg("No entry in /etc/group for %s.\n",
			OPGRENT);
		notify = 0;
		return;
	}
}

#ifndef USG
static FILE *f_utmp = NULL;

void
setutent()
{
	f_utmp = fopen("/etc/utmp", "r");
}

struct utmp *
getutent()
{
	static struct utmp utmp;

	if (f_utmp == NULL) {
		perror("  DUMP:  /etc/utmp");
		exit(0);
	}
	if (fread((char *)&utmp, sizeof (utmp), 1, f_utmp) == 1)
		return (&utmp);
	return (NULL);
}

void
endutent()
{
	fclose(f_utmp);
	f_utmp = NULL;
}
#endif

struct tm *localtime();
struct tm *localclock;

#include <setjmp.h>
jmp_buf sjbuf;

void
unhang()
{
	longjmp(sjbuf, 1);
}

/*
 *	We fork a child to do the actual broadcasting, so
 *	that the process control groups are not messed up
 */
broadcast(message)
	char	*message;
{
	time_t	clock;
	FILE	*f_utmp;
	struct	utmp	*utp;
	char	**np;
	int	pid;

	if (!notify || gp == 0)
		return;
	switch (pid = fork()) {
	case -1:
		return;
	case 0:
		break;
	default:
		while (wait(NULL) != pid)
			continue;
		return;
	}

	clock = time((time_t *)0);
	localclock = localtime(&clock);

	setutent();
	while ((utp = getutent()) != NULL) {
		if (utp->ut_name[0] == 0)
			continue;
		for (np = gp->gr_mem; *np; np++){
			if (strncmp(*np, utp->ut_name,
			    sizeof (utp->ut_name)) != 0)
				continue;
			/*
			 *	Do not send messages to operators on dialups
			 */
			if (strncmp(utp->ut_line, DIALUP, strlen(DIALUP)) == 0)
				continue;
#ifdef DEBUG
			msg("Message to %s at %s\n",
				utp->ut_name, utp->ut_line);
#endif /* DEBUG */
			if (setjmp(sjbuf) != 0)
				continue;
			signal(SIGALRM, unhang);
			alarm(10);
			sendmes(utp->ut_line, message);
			alarm(0);
		}
	}
	endutent();
	Exit(0);	/* the wait in this same routine will catch this */
	/* NOTREACHED */
}

sendmes(tty, message)
	char *tty, *message;
{
	char t[50], buf[BUFSIZ];
	register char *cp;
	register int c, ch;
	int	msize;
	FILE *f_tty;

	msize = strlen(message);
	strcpy(t, "/dev/");
	strcat(t, tty);

	if((f_tty = fopen(t, "w")) != NULL) {
		setbuf(f_tty, buf);
		fprintf(f_tty,
"\nMessage from the dump program to all operators at %d:%02d ...\r\n\n",
		       localclock->tm_hour, localclock->tm_min);
		for (cp = message, c = msize; c-- > 0; cp++) {
			ch = *cp;
			if (ch == '\n')
				putc('\r', f_tty);
			putc(ch, f_tty);
		}
		fclose(f_tty);
	}
}

/*
 *	print out an estimate of the amount of time left to do the dump
 */

time_t	tschedule = 0;

timeest(force)
	int force;
{
	time_t	tnow, deltat;
	extern int ntrec;

	time (&tnow);
	if (force || tnow >= tschedule) {
		tschedule = tnow + 300;
		if (!force && blockswritten < 50 * ntrec)
			return;
		deltat = (telapsed + (tnow - tstart_writing))
				* ((double)esize / blockswritten - 1.0);
		msg("%3.2f%% done, finished in %d:%02d\n",
			(blockswritten*100.0)/esize,
			deltat/3600, (deltat%3600)/60);
	}
}

#include <varargs.h>

/* VARARGS */
msg(va_alist)
	va_dcl
{
	va_list args;
	char *fmt;

	va_start(args);
	fprintf(stderr,"  DUMP: ");
#ifdef TDEBUG
	fprintf(stderr,"pid=%d ", getpid());
#endif
	fmt = va_arg(args, char *);
	vfprintf(stderr, fmt, args);
	fflush(stdout);
	fflush(stderr);
	va_end(args);
}

/* VARARGS */
msgtail(va_alist)
	va_dcl
{
	va_list args;
	char *fmt;

	va_start(args);
	fmt = va_arg(args, char *);
	vfprintf(stderr, fmt, args);
	va_end(args);
}
/*
 *	Tell the operator what has to be done;
 *	we don't actually do it
 */

struct fstab *
allocfsent(fs)
	register struct fstab *fs;
{
	register struct fstab *new;
#define	fsstrdup(s)	((s)?strdup((s)):"")

	new = (struct fstab *)malloc(sizeof (*fs));
	new->fs_file = fsstrdup(fs->fs_file);
	new->fs_spec = fsstrdup(fs->fs_spec);
#ifdef USG
	new->vfs_fstype = fsstrdup(fs->vfs_fstype);
	new->vfs_fsckpass = fsstrdup(fs->vfs_fsckpass);
	new->vfs_mntopts = fsstrdup(fs->vfs_mntopts);
#else
	new->fs_type = fsstrdup(fs->fs_type);
	new->fs_passno = fs->fs_passno;
	new->fs_freq = fs->fs_freq;
#endif
	return (new);
#undef fsstrdup
}

struct	pfstab {
	struct	pfstab *pf_next;
	struct	fstab *pf_fstab;
};

static	struct pfstab *table = NULL;

#ifdef USG
static FILE *_vfstab;

static int
setfsent()
{
	return ((_vfstab = fopen(VFSTAB, "r")) != NULL);
}

static struct vfstab *
getfsent()
{
	static struct vfstab vv;

	if (getvfsent(_vfstab, &vv) == 0)
		return (&vv);
	return (NULL);
}

static
endfsent()
{
	fclose(_vfstab);
}
#endif /* USG */

getfstab()
{
	register struct fstab *fs;
	register struct pfstab *pf;

	if (setfsent() == 0) {
		msg("Can't open %s for dump table information.\n", FSTAB);
		return;
	}
	while (fs = getfsent()) {
#ifdef USG
		if (strcmp(fs->vfs_fstype, "ufs") != 0 &&
		    strcmp(fs->vfs_fstype, "4.2") != 0)
			continue;
#else
		if (strcmp(fs->fs_type, FSTAB_RW) &&
		    strcmp(fs->fs_type, FSTAB_RO) &&
		    strcmp(fs->fs_type, FSTAB_RQ))
			continue;
#endif
		fs = allocfsent(fs);
		pf = (struct pfstab *)malloc(sizeof (*pf));
		pf->pf_fstab = fs;
		pf->pf_next = table;
		table = pf;
	}
	endfsent();
}

/*
 * Search in the fstab for a file name.
 * This file name can be either the special or the path file name.
 *
 * The entries in the fstab are the BLOCK special names, not the
 * character special names.
 * The caller of fstabsearch assures that the character device
 * is dumped (that is much faster)
 *
 * The file name can omit the leading '/'.
 */
struct fstab *
fstabsearch(key)
	char *key;
{
	register struct pfstab *pf;
	register struct fstab *fs;
	char *s;
	char *rawname();

	if (table == NULL)
		return ((struct fstab *)0);
	for (pf = table; pf; pf = pf->pf_next) {
		fs = pf->pf_fstab;
		if (strcmp(fs->fs_file, key) == 0)
			return (fs);
		if (strcmp(fs->fs_spec, key) == 0)
			return (fs);
		if ((s = rawname(fs->fs_spec)) != NULL && strcmp(s, key) == 0)
			return (fs);
		if (key[0] != '/'){
			if (*fs->fs_spec == '/' &&
			    strcmp(fs->fs_spec + 1, key) == 0)
				return (fs);
			if (*fs->fs_file == '/' &&
			    strcmp(fs->fs_file + 1, key) == 0)
				return (fs);
		}
	}
	return (0);
}

/*
 *	Tell the operator what to do
 */
lastdump(arg)
	char arg;	/* w ==> just what to do; W ==> most recent dumps */
{
	char *lastname;
	char *date;
	register int i;
	time_t tnow;
	register struct fstab *dt;
	int dumpme;
	register struct idates *itwalk;
	int idatesort();

	time(&tnow);
	getfstab();		/* /etc/fstab input */
	inititimes();		/* /etc/dumpdates input */
	qsort((char *)idatev, nidates, sizeof (struct idates *), idatesort);

	if (arg == 'w')
		fprintf(stdout, "Dump these file systems:\n");
	else
		fprintf(stdout, "Last dump(s) done (Dump '>' file systems):\n");
	lastname = "??";
	ITITERATE(i, itwalk) {
		if (strncmp(lastname, itwalk->id_name,
		    sizeof (itwalk->id_name)) == 0)
			continue;
		date = (char *)ctime(&itwalk->id_ddate);
		date[16] = '\0';	/* blast away seconds and year */
		lastname = itwalk->id_name;
		dt = fstabsearch(itwalk->id_name);
#ifdef USG
		/* XXX - should get freq out of mntopts */
		dumpme = itwalk->id_ddate < tnow - DAY;
#else
		dumpme = (  (dt != 0)
			 && (dt->fs_freq != 0)
			 && (itwalk->id_ddate < tnow - (dt->fs_freq*DAY)));
#endif
		if ((arg != 'w') || dumpme)
			printf("%c %8s\t(%6s) Last dump: Level %c, Date %s\n",
			    dumpme && (arg != 'w') ? '>' : ' ',
			    itwalk->id_name,
			    dt ? dt->fs_file : "",
			    itwalk->id_incno,
			    date);
	}
}

int
idatesort(p1, p2)
	struct idates **p1, **p2;
{
	int diff;

	diff = strncmp((*p1)->id_name, (*p2)->id_name, sizeof ((*p1)->id_name));
	if (diff == 0)
		return ((*p2)->id_ddate - (*p1)->id_ddate);
	else
		return (diff);
}
