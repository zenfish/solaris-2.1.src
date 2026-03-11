/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident  "@(#)subr.c 1.1 92/06/22"

#include "defs.h"
#include "ui.h"
#include <ctype.h>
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
/*
 * XXX missing declaration in header files
 */
extern int	select(int, fd_set *, fd_set *, fd_set *, struct timeval *);
#else
extern int	select();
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
		die(gettext("PANIC:  Out of memory\n"));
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
			die(gettext("PANIC:  Out of memory\n"));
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

int
ok_device(path)
	char	*path;
{
	struct stat st;

	if (path[0] == '\0') {
		asktoproceed(Loadscreen, gettext(
		    "You must supply the name of a block special device.\n"));
		return (0);
	} else if (stat(path, &st) < 0) {
		asktoproceed(Loadscreen, gettext(
			"`%s' does not exist\n"), path);
		return (0);
	} else if (S_ISBLK(st.st_mode) == 0) {
		asktoproceed(Loadscreen, gettext(
			"`%s' is not a block special device\n"), path);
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
		asktoproceed(Loadscreen, gettext(
			"You must supply the name of a directory.\n"));
		return (0);
	} else if (stat(path, &st) < 0) {
		if (!askcreate && errno == ENOENT) {
			asktoproceed(Loadscreen, gettext(
			    "Directory `%s' does not exist\n"), path);
			return (0);
		}
		if (!askcreate) {
			asktoproceed(Loadscreen, gettext(
			    "Cannot get status of directory `%s':  %s\n"), path,
				strerror(errno));
			return (0);
		}
		if (mk_directory(path) < 0)
			return (0);
	} else if (S_ISDIR(st.st_mode) == 0) {
		asktoproceed(Loadscreen,
		    gettext("`%s' is not a directory\n"), path);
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

	if (confirm(Loadscreen,
	    xstrdup(gettext("Create")),
	    xstrdup(gettext("Cancel")),
	    xstrdup(gettext("Directory `%s' does not exist.\n\
You can choose to create it or cancel your\n\
attempted mount.\n")),
	    path) == 0)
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
					asktoproceed(Loadscreen, gettext(
		    "Cannot stat component `%s' of directory `%s':  %s.\n"),
						partial, path, strerror(errno));
					return (-1);
				} else
					creating = 1;	/* start making 'em */
			} else if (!S_ISDIR(st.st_mode)) {
				asktoproceed(Loadscreen, gettext(
		    "Cannot create directory `%s' because component\n\
`%s' is not a directory.\n"),
					path, partial);
				return (-1);
			} else {	/* stat ok, directory ok */
				if (cp != (char *)0)
					*cp = '/';	/* un-terminate */
				continue;
			}
		}
		if (mkdir(partial, (mode_t)0755) < 0) {
			asktoproceed(Loadscreen, gettext(
		    "Cannot create component `%s' of directory `%s':  %s.\n"),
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

static Function	mode = INSTALL;	/* current operating mode */
Function
#ifdef __STDC__
get_mode(void)
#else
get_mode()
#endif
{
	return (mode);
}

void
set_mode(newmode)
	Function newmode;
{
	if (mode == newmode)
		return;
	mode = newmode;
	ui_set_mode(newmode);
}
