/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident	"@(#)subr.c 1.10 92/04/15"

#include "defs.h"
#include "ui.h"
#include <stdio.h>
#include <ctype.h>
#include <sys/types.h>
#include <fcntl.h>
#include <signal.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/param.h>
#include <sys/time.h>
#include <sys/filio.h>
#include <sys/stat.h>
#include <sys/wait.h>
#ifdef SVR4
#include <stdarg.h>
#else
#define	SA_RESTART	0
#include <malloc.h>
#include <varargs.h>
#endif
#ifdef MMAP
#include <sys/mman.h>
#endif

#ifdef __STDC__
static void	printdots(int);
/*
 * XXX missing declaration in header files
 */
extern int	select(int, fd_set *, fd_set *, fd_set *, struct timeval *);
#else
static void	printdots();
extern int	select();
#endif

/*
 * die() - print an informative message, then exit
 */
#ifdef SVR4
/* VARARGS1 */
void
die(char *format, ...)
{
	va_list	args;

	va_start(args, format);
	cleanup(0);
	(void) fprintf(stderr, "%s:  ", progname);
	(void) vfprintf(stderr, format, args);
	va_end(args);
	exit(1);
}
#else
void
die(va_alist)
	va_dcl
{
	va_list	args;
	char	*format;

	va_start(args);
	/*LINTED [alignment ok]*/
	format = va_arg(args, char *);
	cleanup(0);
	(void) fprintf(stderr, "%s:  ", progname);
	(void) vfprintf(stderr, format, args);
	va_end(args);
	exit(1);
}
#endif

char *
get_value(str, delim)
	char	*str;
	int	delim;
{
	char	*cp, *cp1;

	cp = strchr(str, delim);	/* TOKEN=value\n, or TOKEN: value\n */
	if (cp == (char *)0)
		return ("");
	cp += 1;		/* value\n */
	cp1 = strchr(str, '\n');
	if (cp1 && *cp1)
		*cp1 = '\0';	/* value */
	while (*cp && isspace((u_char)*cp))
		++cp;		/* skip white space */
	if (*cp)
		return (cp);
	else
		return ("");
}

void *
xmalloc(size)
	size_t size;
{
	void	*mp;

	mp = malloc(size);
	if (mp == (void *)0)
		die("Out of memory\n");
	return (mp);
}

void *
xrealloc(mp, size)
	void	*mp;
	size_t size;
{
	if (mp == (void *)0)
		mp = xmalloc(size);
	else {
		mp = realloc(mp, size);
		if (mp == (void *)0)
			die("Out of memory\n");
	}
	return (mp);
}

char *
xstrdup(str)
	char *str;
{
	char	*cp;

	if (str != (char *)0) {
		cp = (char *)xmalloc(strlen(str)+1);
		(void) strcpy(cp, str);
	} else
		cp = str;
	return (cp);
}

void
xfree(ptr)
	void	*ptr;
{
	if (ptr != (void *)0) {
#ifdef SVR4
		free(ptr);
#else
		(void) free((char *)ptr);
#endif
	}
}

/*
 * Open and memory-map a file (for reading, only).  This is
 * optimized for the type of files we'll be reading from CD-ROM,
 * as it uses madvise(MADV_WILLNEED) to get the kernel to read
 * in the whole file so we don't have to wait for it.  MFILE
 * structs are dynamically allocated as needed and destroyed
 * on close.
 */
MFILE *
mopen(name)
	char	*name;
{
#ifdef MMAP
	struct stat st;
	MFILE	*mp;
	caddr_t	addr;
	/*
	 * XXX Don't turn this on until the
	 * hsfs INVALIDATE bug is fixed!!!
	 */
	int	fd;

	fd = open(name, O_RDONLY);
	if (fd < 0)
		return ((MFILE *)0);
	if (fstat(fd, &st) < 0) {
		(void) close(fd);
		return ((MFILE *)0);
	}
	addr =
	    mmap((caddr_t)0, st.st_size, PROT_READ, MAP_PRIVATE, fd, (off_t)0);
	if (addr == (caddr_t)-1) {
		(void) close(fd);
		return ((MFILE *)0);
	}
	(void) madvise(addr, st.st_size, MADV_WILLNEED);
	mp = (MFILE *)xmalloc(sizeof (MFILE));
	mp->m_fd = fd;
	mp->m_base = addr;
	mp->m_ptr = addr;
	mp->m_size = st.st_size;
	return (mp);
#else
	return (fopen(name, "r"));
#endif
}

/*
 * Unmap, close, and free resources associated
 * with an mopen'ed file.
 */
void
mclose(mp)
	MFILE	*mp;
{
#ifdef MMAP
	(void) munmap(mp->m_base, mp->m_size);
	(void) close(mp->m_fd);
	free(mp);
#else
	(void) fclose(mp);
#endif
}

/*
 * Sort of like fgets
 */
char *
mgets(buf, len, mp)
	char	*buf;
	int	len;
	MFILE	*mp;
{
#ifdef MMAP
	register char *src, *dest;

	src = (char *)mp->m_ptr;
	dest = buf;

	while (*src != '\0' &&			/* end of file text */
	    src < mp->m_base + mp->m_size &&	/* end of mapped data */
	    src < mp->m_ptr + len - 1) {	/* end of buffer len */
		if ((*dest++ = *src++) == '\n')
			break;
	}

	if (mp->m_ptr == src)
		return ((char *)0);		/* return EOF indication */

	*dest = '\0';				/* null-terminate */
	mp->m_ptr = src;			/* advance file pointer */
	return (dest);
#else
	return (fgets(buf, len, mp));
#endif
}

void
begin_wait(text)
	char	*text;
{
	struct sigaction sa;
	struct itimerval itv;
	struct timeval tv;

	sa.sa_flags = SA_RESTART;
	sa.sa_handler = printdots;
	(void) sigemptyset(&sa.sa_mask);
	(void) sigaction(SIGALRM, &sa, (struct sigaction *)0);

	msg(1, text);

	tv.tv_sec = 5;
	tv.tv_usec = 0;

	itv.it_interval = tv;
	itv.it_value = tv;

	(void) setitimer(ITIMER_REAL, &itv, (struct itimerval *)0);
}

/*
 * turn off timer
 */
void
#ifdef __STDC__
end_wait(void)
#else
end_wait()
#endif
{
	struct itimerval itv;
	struct timeval tv;

	tv.tv_sec = 0;
	tv.tv_usec = 0;

	itv.it_value = tv;

	(void) setitimer(ITIMER_REAL, &itv, (struct itimerval *)0);
	msg(0, "...Ready.\n");
}

/*ARGSUSED*/
static void
printdots(sig)
	int	sig;
{
	msg(0, ".");
}

int
ok_device(path)
	char	*path;
{
	struct stat st;

	if (path[0] == '\0') {
		asktoproceed(
		    "You must supply the name of a block special device.\n");
		return (0);
	} else if (stat(path, &st) < 0) {
		asktoproceed("`%s' does not exist\n", path);
		return (0);
	} else if (S_ISBLK(st.st_mode) == 0) {
		asktoproceed("`%s' is not a block special device\n", path);
		return (0);
	}
	return (1);
}

int
ok_directory(path, askcreate)
	char	*path;
	int	askcreate;
{
	struct stat st;

	if (path[0] == '\0') {
		asktoproceed("You must supply the name of a directory.\n");
		return (0);
	} else if (stat(path, &st) < 0) {
		if (!askcreate && errno == ENOENT) {
			asktoproceed(
			    "Directory `%s' does not exist\n", path);
			return (0);
		}
		if (!askcreate) {
			asktoproceed(
			    "Cannot get status of directory `%s':  %s\n", path,
				strerror(errno));
			return (0);
		}
		if (mk_directory(path) < 0)
			return (0);
	} else if (S_ISDIR(st.st_mode) == 0) {
		asktoproceed("`%s' is not a directory\n", path);
		return (0);
	}
	return (1);
}

#define	FLAGFILE	".created_by_swm"

mk_directory(path)
	char	*path;
{
	struct stat st;
	char	partial[MAXPATHLEN];
	char	flagfile[MAXPATHLEN];
	char	*cp, *last;
	int	creating, unwind;
	int	n, fd;

	if (confirm(
    "Directory `%s' does not exist.  Would you like %s to create it for you?\n",
	    path, progname) == 0)
		return (-1);

	creating = 0;
	unwind = 0;

	(void) strcpy(partial, path);
	last = partial;

	while (last && *last) {
		cp = strchr(&last[1], '/');
		if (cp != (char *)0)
			*cp = '\0';	/* temporarily terminate */
		last = cp;
		if (!creating) {
        		n = stat(partial, &st);
			if (n < 0) {	/* stat failed */
				if (errno != ENOENT) {
					asktoproceed(
		    "Cannot stat component `%s' of directory `%s':  %s.\n",
						partial, path, strerror(errno));
					return (-1);
				} else
					creating = 1;	/* start making 'em */
			} else if (!S_ISDIR(st.st_mode)) {
				asktoproceed(
		    "Cannot create directory `%s' because component\n\
`%s' is not a directory.\n",
					path, partial);
				return (-1);
			} else {	/* stat ok, directory ok */
				if (cp != (char *)0)
					*cp = '/';	/* un-terminate */
				continue;
			}
		}
		if (mkdir(partial, (mode_t)0755) < 0) {
			asktoproceed(
		    "Cannot create component `%s' of directory `%s':  %s.\n",
				partial, path, strerror(errno));
			unwind++;
			break;
		}
		/*
		 * Install a turd in any directory we create
		 * so we know what to remove when we're done.
		 * Failure at this point isn't fatal, it just
		 * means we won't remove the directory later.
		 */
		(void) sprintf(flagfile, "%s/%s", partial, FLAGFILE);
		fd = open(flagfile, O_WRONLY|O_CREAT, (mode_t)0600);
		if (fd >= 0)
			(void) close(fd);
		if (cp != (char *)0)
			*cp = '/';	/* un-terminate */
	}
	if (creating && unwind) {
		(void) rm_directory(partial);
		return (-1);
	}
	return (0);
}

rm_directory(path)
	char	*path;
{
	struct stat st;
	char	partial[MAXPATHLEN];
	char	flagfile[MAXPATHLEN];
	char	*last;

	(void) strcpy(partial, path);
	last = partial;

	while (last) {
		last = strrchr(partial, '/');
		/*
		 * Check for the flag file -- if found
		 * assume we created the mount point and
		 * remove both flag file and directory.
		 */
		(void) sprintf(flagfile, "%s/%s", partial, FLAGFILE);
		if (stat(flagfile, &st) == 0) {
			if (unlink(flagfile) == 0)
				if (rmdir(partial) < 0)
					break;
		} else
			break;
		if (last != (char *)0)
			*last = '\0';	/* terminate */
	}
	return (0);
}

/*
 * This is sort of like popen/pclose/system, except that it
 * establishes a true bi-directional link between the calling
 * and executed programs.  It returns the exit status of the
 * called program.
 */
int
run_cmd(cmd)
	char	*cmd;
{
	int	status = 0;
	pid_t	pid, childpid;
	struct sigaction saveint;
	struct sigaction savequit;
	struct sigaction sa;

#ifdef DEMO
	msg(1, "%s\n", cmd);
	return (0);
#else
	switch (childpid = fork()) {
	case -1:	/* error */
		perror("fork");
		return (-1);
	case 0:		/* child */
		(void) execl("/sbin/sh", "sh",
			(const char *)"-c", cmd, (char *)0);
		exit(-1);	/* shouldn't happen */
	default:	/* parent */
		break;
	}
	/*
	 * Now executing in parent
	 */

	/*
	 * Allow the user to send interrupt or quit to
	 * the program we're running.  We'll restore
	 * the current signal handlers before we return.
	 */
	sa.sa_handler = SIG_IGN;
	sa.sa_flags = SA_RESTART;
	(void) sigemptyset(&sa.sa_mask);

	(void) sigaction(SIGINT, &sa, &saveint);
	(void) sigaction(SIGQUIT, &sa, &savequit);

	for (;;) {
		while ((pid = waitpid(childpid, &status, 0)) < 0 &&
		    errno == EINTR)
			;
		if (pid == childpid)			/* XXX */
			break;				/* only way out */
	}

	/*
	 * Restore signal handlers
	 */
	(void) sigaction(SIGINT, &saveint, (struct sigaction *)0);
	(void) sigaction(SIGQUIT, &savequit, (struct sigaction *)0);

	return (WEXITSTATUS(status));
#endif
}

#ifdef notdef
/*
 * This is sort of like popen/pclose/system, except that it
 * establishes a true bi-directional link between the calling
 * and executed programs.  It returns the exit status of the
 * called program.
 */
int
run_cmd(cmd)
	char	*cmd;
{
	char	buf[1024+1];
	char	linebuf[CANBSIZ+1];
	int	n, ready;
	int	tocmd[2], fromcmd[2];
	int	to, from;
	int	nfds = sysconf(_SC_OPEN_MAX);
	int	status = 0;
	pid_t	pid, childpid;
	static struct timeval tv = { 0, 100 };	/* 1/10th sec granularity */
	fd_set	readfds;
	char	*cp = linebuf;
	struct sigaction saveint;
	struct sigaction savequit;
	struct sigaction sa;

	(void) fprintf(stderr, "%s\n", cmd);

	if (pipe(tocmd) < 0 || pipe(fromcmd) < 0) {
		perror("pipe");
		return (-1);
	}

	switch (childpid = fork()) {
	case -1:	/* error */
		perror("fork");
		return (-1);
	case 0:		/* child */
		/*
		 * set up stdin
		 */
		(void) close(0);
		(void) dup(tocmd[0]);
		(void) close(tocmd[0]);
		/*
		 * set up stdout
		 */
		(void) close(1);
		(void) dup(fromcmd[1]);
		(void) close(fromcmd[1]);
		/*
		 * used by parent only
		 */
		(void) close(tocmd[1]);
		(void) close(fromcmd[0]);
		/*
		 * NB:  needs to be execl of shell because
		 * we're passing in command as single string
		 * which contains re-direct for stderr
		 */
		(void) execl("/sbin/sh", "sh",
			(const char *)"-c", cmd, (char *)0);
		exit(-1);	/* shouldn't happen */
	default:	/* parent */
		/*
		 * used by child only
		 */
		(void) close(tocmd[0]);
		(void) close(fromcmd[1]);

		to = tocmd[1];		/* for readability, only */
		from = fromcmd[0];

		break;
	}
	/*
	 * Now executing in parent
	 */

	/*
	 * Allow the user to send interrupt or quit to
	 * the program we're running.  We'll restore
	 * the current signal handlers before we return.
	 */
	sa.sa_handler = SIG_IGN;
	sa.sa_flags = SA_RESTART;
	(void) sigemptyset(&sa.sa_mask);

	(void) sigaction(SIGINT, &sa, &saveint);
	(void) sigaction(SIGQUIT, &sa, &savequit);

	FD_ZERO(&readfds);

	for (;;) {
		FD_SET(fileno(stdin), &readfds);	/* keyboard */
		FD_SET(from, &readfds);			/* pkgadd/pkgrm */

		while ((pid = waitpid(childpid, &status, WNOHANG)) < 0 &&
		    errno == EINTR)
			;
		if (pid == childpid)			/* XXX */
			break;				/* only way out */

		ready = select(nfds, &readfds,
			(fd_set *)0, (fd_set *)0, &tv);
		if (ready < 0) {
			if (errno != EINTR) {
				asktoproceed(
				    "Lost contact with child process:  %s\n",
					strerror(errno));
				(void) kill(childpid, SIGTERM);
			}
			continue;
		} else if (ready == 0)
			continue;
		/*
		 * display program text first
		 */
		if (FD_ISSET(from, &readfds)) {
			ready = 0;
			(void) ioctl(from, FIONREAD, &ready);
			while (ready > 0) {
				n = read(from, (void *)buf, sizeof (buf));
				if (n < 0) {
					if (errno != EINTR)
						(void) kill(childpid, SIGTERM);
					break;
				} else if (n > 0) {
					buf[n] = '\0';
					(void) fprintf(stderr, "%s", buf);
				}
				ready -= n;
			}
		}
		/*
		 * then keyboard input
		 */
		if (FD_ISSET(fileno(stdin), &readfds)) {
			ready = 0;
			(void) ioctl(fileno(stdin), FIONREAD, &ready);
			while (ready-- > 0) {
				*cp = getchar();
				if (*cp == erasech) {
					if (cp == linebuf)
						continue;
					--cp;
				} else if (*cp == killch)
					cp = linebuf;
				else {
					if (*cp++ == '\n' ||
					    cp == &linebuf[CANBSIZ]) {
						*cp = '\0';
						(void) write(to,
						    (void *)linebuf,
						    strlen(linebuf));
						cp = linebuf;
					}
				}
				*cp = '\0';
			}
		}
	}

	/*
	 * Restore signal handlers
	 */
	(void) sigaction(SIGINT, &saveint, (struct sigaction *)0);
	(void) sigaction(SIGQUIT, &savequit, (struct sigaction *)0);

	(void) close(to);
	(void) close(from);

	return (WEXITSTATUS(status));
}
#endif

char *
rawname(blockdev)
	char	*blockdev;
{
	static char rawdevice[MAXPATHLEN];
	char	*cp;

	if (strstr(blockdev, "/dsk/")) {  /* safer search */
		/*
		 * System-V semantics
		 */
		cp = strstr(blockdev, "dsk/");
	} else {
		/*
		 * Assume Berkeley semantics
		 */
		cp = strrchr(blockdev, '/');
		if (cp == (char *)0)
			cp = blockdev;
		else
			cp++;
	}
	(void) strncpy(rawdevice, blockdev, cp - blockdev);
	rawdevice[cp - blockdev] = '\0';
	(void) strcat(rawdevice, "r");
	(void) strcat(rawdevice, cp);

	return (rawdevice);
}

static int errfd;		/* file descriptor where we save stderr */

/*
 * Turn off stderr.  This exists so rcmd and rexec don't
 * scribble on the screen if they encounter errors.
 */
void
#ifdef __STDC__
stderr_off(void)
#else
stderr_off()
#endif
{
	(void) fflush(stderr);

	errfd = dup(2);
	(void) fclose(stderr);
	(void) close(2);
	(void) open("/dev/null", O_WRONLY);
}

void
#ifdef __STDC__
stderr_on(void)
#else
stderr_on()
#endif
{
	FILE *fp;

	(void) close(2);
	(void) dup(errfd);
	(void) close(errfd);
	fp =  fdopen(2, "w");
	if (fp != (FILE *)0)
		*stderr = *fp;
}
