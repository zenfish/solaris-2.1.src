/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident  "@(#)proc.c 1.1 92/06/22"

#include <stdio.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/signal.h>
#include <sys/procfs.h>
#include <sys/param.h>

/*
 * Walk the process list by opening each file in "/proc".
 * Call func once per process with a file descriptor open
 * to the /proc entry and the [command] name of interest.
 *
 * func should return as follows:
 *
 *	-1:	error (NB:  this does not stop traversal)
 *	 0:	function completed successfully
 *	 1:	function completed successfully and
 *		process table traversal should stop
 *
 * proc_walk returns 1 on success, 0 on benign error
 * (such as no processes with given name running) and
 * -1 on system error.
 */
int
proc_walk(func, name)
#ifdef __STDC__
	int	(*func)(int, char *);
#else
	int	(*func)();
#endif
	char	*name;
{
	struct dirent *dirp;
	DIR	*proc;
	char	cwd[MAXPATHLEN];
	int	status, p;

	status = 0;

	if (getcwd(cwd, sizeof (cwd)) == (char *)0) {
		perror("chdir");
		return (-1);
	}

	proc = opendir("/proc");
	if (proc == (DIR *)0) {
		perror("opendir");
		return (-1);
	}

	if (chdir("/proc") < 0) {
		perror("chdir");
		return (-1);
	}

	while (dirp = readdir(proc)) {
		if (strcmp(dirp->d_name, ".") == 0 ||
		    strcmp(dirp->d_name, "..") == 0)
			continue;
		p = open(dirp->d_name, O_RDWR);
		if (p < 0)
			continue;
		if (func(p, name) > 0) {
			status = 1;
			(void) close(p);
			break;
		}
		(void) close(p);
	}

	(void) closedir(proc);

	if (chdir(cwd) < 0) {
		perror("chdir");
		return (-1);
	}

	return (status);
}

/*
 * Signal proc_walk to stop traversal when we find
 * a process that has the given name.
 */
int
proc_running(fd, name)
	int	fd;
	char	*name;
{
	prpsinfo_t psinfo;

	if (ioctl(fd, PIOCPSINFO, &psinfo) < 0) {
		perror("ioctl (PIOCPSINFO)");
		return (-1);
	}

	if (strcmp(psinfo.pr_fname, name) == 0)
		return (1);
	return (0);
}

/*
 * Kill process if it has the given name.
 */
int
proc_kill(fd, name)
	int	fd;
	char	*name;
{
	prpsinfo_t psinfo;
	int	term = SIGTERM;

	if (ioctl(fd, PIOCPSINFO, &psinfo) < 0) {
		perror("ioctl (PIOCPSINFO)");
		return (-1);
	}

	if (strcmp(psinfo.pr_fname, name) == 0) {
		if (ioctl(fd, PIOCKILL, &term) < 0) {
			perror("ioctl (PIOCKILL)");
			return (-1);
		}
	}
	return (0);
}

#ifdef STANDALONE
main(argc, argv)
	int	argc;
	char	**argv;
{
	if (argc < 2) {
		fprintf(stderr, "usage:  proc procname1 [procname2...]\n");
		exit(-1);
	}
	while (--argc > 0) {
		(void) proc_walk(proc_kill, *++argv);
	}
}
#endif
