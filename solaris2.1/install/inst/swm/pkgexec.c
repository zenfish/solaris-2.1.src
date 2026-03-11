/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident	"@(#)pkgexec.c 1.10 92/08/10"

#include "software.h"
#include "admin.h"
#include "host.h"
#include "ui.h"
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/fstyp.h>
#include <sys/fsid.h>
#include <sys/mount.h>
#include <sys/mnttab.h>
#include <sys/mntent.h>
#include <sys/param.h>
#include <sys/types.h>
#include <sys/wait.h>
#ifdef SVR4
#include <sys/statvfs.h>
#else
#include <sys/vfs.h>
#endif

#define	MAXCHLD		5

#define	ADMIN_FILE	".swm_admin"

#define	PKGADD_CMD	"/usr/sbin/pkgadd"
#define	PKGRM_CMD	"/usr/sbin/pkgrm"

struct slot {
	pid_t	pid;
	Hostlist *host;
};
static struct slot slots[MAXCHLD];

static struct sigaction	saveint;
static struct sigaction	savequit;

#ifdef __STDC__
static int pkg_spool(Module *, char *);
static int pkg_despool(Module *, char *);
static pid_t pkg_host(Hostlist *, Module *, char *, int, Function);
static void pkg_local(Module *, char *, int, Function);
static void pkg_remote(Hostlist *, Module *, char *, Function);
static void pkg_diskless(Hostlist *, Module *, char *, int, Function);
#else
static int pkg_spool();
static int pkg_despool();
static pid_t pkg_host();
static void pkg_local();
static void pkg_remote();
static void pkg_diskless();
#endif

/*
 * Execute install or remove for a single package on all
 * hosts selected by the user.  Before entering this routine,
 * spooldir should have been exported to the world.  Note
 * that this routine returns success if the local operation
 * succeeded (regardless of any errors on remote machines).
 *
 * Returns:
 *	-1	error
 *	0	package was successfully installed/removed
 *			on at least the local system
 */
int
pkg_exec(pkg, func)
	Module	*pkg;		/* package we're installing/removing */
	Function func;		/* INSTALL or REMOVE */
{
	Hostlist *local, *remote, *hlp;
	struct sigaction sa;
	Admin	admin;
	char	adminfile[MAXPATHLEN];
	char	pkgdir[MAXPATHLEN];
	pid_t	childpid;	/* pid of last child to exit */
	int	childstat;	/* status of last child to exit */
	int	maxchildren;	/* max number of processes to run in parallel */
	int	nhosts;		/* number of hosts selected for operation */
	int	nlocal;		/* number of above using our [local] disk */
	int	notdone;	/* number of hosts yet to complete */
	int	dospool;	/* are we spooling this package? */
	int	interactive = get_interactive();
	char	*errstr;
	int	total_errors = 0;
	int	local_error = 0;
	register int i;

	local = remote = &hostlist;
	/*
	 * Count number of hosts on which package
	 * is to be installed or removed.
	 */
	nhosts = nlocal = 0;
	for (hlp = hostlist.h_next; hlp != &hostlist; hlp = hlp->h_next) {
		if (hlp->h_status & HOST_SELECTED) {
			nhosts++;
			if (strcmp(hlp->h_name, thishost) == 0 ||
			    hlp->h_type == diskless)
				nlocal++;
		}
	}
	if (nhosts == 0)
		return (0);
	notdone = nhosts;

	if (nhosts > 1 || nlocal == 0)
		dospool = 1;
	else
		dospool = 0;

	if (dospool) {
		(void) strcpy(pkgdir, get_spooldir());

		if (func == INSTALL) {
			/*
			 * Spool package if we're installing on
			 * more than one host or a single remote
			 * host.  We spool for a single remote
			 * to handle the [future] case of a remote
			 * media server (so we can export the pkg).
			 */
			if (pkg_spool(pkg, pkgdir) < 0)
				return (-1);
		}

		/*
		 * Export the package spool directory if
		 * we haven't already.  We do this even
		 * for removes because we put the admin
		 * file there.
		 */
		if (share_fs(pkgdir) < 0)
			return (-1);
		/*
		 * Mount spool directory on all selected
		 * remote hosts (if not mounted already).
		 */
		if (rmount_fs(pkgdir) < 0)
			return (-1);

		/*
		 * Create admin file in spool directory
		 * (handles relocation and interaction)
		 * so we can export it along with the pkg(s).
		 */
		(void) sprintf(adminfile, "%.*s/%s",
			MAXPATHLEN - (strlen(ADMIN_FILE) + 2), pkgdir,
			ADMIN_FILE);
		(void) admin_file(adminfile);	/* set admin file name */
	} else {
		/*
		 * Not spooling:  set pkgdir to
		 * where package is located and use
		 * the existing temporary admin file.
		 */
		if (pkg->parent)
			(void) sprintf(pkgdir, "%s/%s",
				pkg->media->med_dir,
				pkg->parent->ml_data->dir_name);
		else
			(void) strcpy(pkgdir, pkg->media->med_dir);
		(void) strcpy(adminfile, admin_file((char *)0));
	}

	/*
	 * Get current admin parameters, set basedir
	 * to where package is to be installed and
	 * write out admin file.
	 */
	admin_get(&admin);
	admin.basedir = pkg->instdir;

	if (admin_write(adminfile, &admin) < 0) {
		errstr = "Cannot create temporary admin file `%s'\n\
to control the actions of pkgadd/pkgrm\n";
		if (interactive)
			asktoproceed(errstr, adminfile);
		else
			msg(1, errstr, adminfile);
		(void) unlink(adminfile);
		return (-1);
	}

	/*
	 * If running interactively, we can only
	 * run one process at a time, because it's
	 * tough to respond to prompts otherwise.
	 */
	if (interactive)
		maxchildren = 1;
	else
		maxchildren = MAXCHLD;

	/*
	 * Parent ignores SIGINT and SIGQUIT so
	 * these signals are passed on to child,
	 * allowing user to interrupt execution
	 * of pkgadd/pkgrm.
	 */
	sa.sa_handler = SIG_IGN;
	sa.sa_flags = SA_RESTART;
	(void) sigemptyset(&sa.sa_mask);

	(void) sigaction(SIGINT, &sa, &saveint);
	(void) sigaction(SIGQUIT, &sa, &savequit);

	/*
	 * Idea is to keep N processes running
	 * in parallel.  We only allow one "local"
	 * process (handling diskless install)
	 * at a time.
	 */
	for (i = 0; i < maxchildren; i++) {
		if (nhosts > 0) {
			nhosts--;
			if (i == 0 && nlocal > 0) {
				local = host_next(local, NEXT_LOCAL);
				local->h_status &= ~HOST_ERROR;
				slots[i].host = local;
				slots[i].pid = pkg_host(
					local, pkg, pkgdir, dospool, func);
				nlocal--;
			} else {
				remote = host_next(remote, NEXT_REMOTE);
				remote->h_status &= ~HOST_ERROR;
				slots[i].host = remote;
				slots[i].pid = pkg_host(
					remote, pkg, pkgdir, dospool, func);
			}
			if (slots[i].pid == -1)
				notdone--;
		} else
			slots[i].pid = -1;	/* mark slot unused */
	}

	while (notdone) {
		/*
		 * Do a blocking wait on any
		 * child in our process group
		 */
		while ((childpid = waitpid((pid_t)0, &childstat, 0)) < 0 &&
		    errno == EINTR)
			;
		for (i = 0; i < maxchildren; i++) {
			if (childpid != -1 && slots[i].pid == childpid) {
				notdone--;
				slots[i].pid = -1;
				if (WEXITSTATUS(childstat) != 0) {
					slots[i].host->h_status |= HOST_ERROR;
					total_errors++;
				}
			}
			/*
			 * Try to keep all slots full
			 */
			if (slots[i].pid == -1 && nhosts > 0) {
				nhosts--;
				if (i == 0 && nlocal > 0) {
					local = host_next(local, NEXT_LOCAL);
					local->h_status &= ~HOST_ERROR;
					slots[i].host = local;
					slots[i].pid = pkg_host(
					    local, pkg, pkgdir, dospool, func);
					nlocal--;
				} else {
					remote = host_next(remote, NEXT_REMOTE);
					remote->h_status &= ~HOST_ERROR;
					slots[i].host = remote;
					slots[i].pid = pkg_host(
					    remote, pkg, pkgdir, dospool, func);
				}
				if (slots[i].pid == -1)
					notdone--;
			}
		}
	}

	/*
	 * Become responsive to signals again
	 */
	(void) sigaction(SIGINT, &saveint, (struct sigaction *)0);
	(void) sigaction(SIGQUIT, &savequit, (struct sigaction *)0);

	if (total_errors) {
		if (func == INSTALL)
			errstr =
	"\nWARNING:  Errors were encountered installing <%s> package instance\n\
on the following hosts:\n       ";
		else
			errstr =
	"\nWARNING:  Errors were encountered removing <%s> package instance\n\
on the following hosts:\n       ";

		msg(1, errstr, pkg->short_name);
		for (hlp = hostlist.h_next;
		    hlp != &hostlist; hlp = hlp->h_next) {
			if (hlp->h_status & HOST_SELECTED &&
			    hlp->h_status & HOST_ERROR) {
				msg(0, " %s", hlp->h_name);
				if (strcmp(hlp->h_name, thishost) == 0)
					local_error = -1;
			}
		}
		if (interactive)
			asktoproceed("\n");
		else
			msg(0, "\n");
	}

	(void) unlink(adminfile);

	if (func == INSTALL && dospool) {
		/*
		 * Remove spooled copy of package
		 */
		if (pkg_despool(pkg, pkgdir) == 0 && local_error == 0)
			return (0);
		return (-1);
	}
	return (local_error);
}

/*
 * Spool a package to the indicated directory
 *
 * Returns:
 *	 -1:	package spool command failed, or not enough space
 *	  0:	spool command succeeded
 */
static int
pkg_spool(pkg, pkgdir)
	Module	*pkg;
	char	*pkgdir;
{
	struct statvfs vfs;
	int	interactive = get_interactive();
	char	cmd[MAXPATHLEN*3];
	char	*errstr;
	u_long	free;
	u_long	used;
	int	i;

	/*
	 * Determine space required for package spooling
	 */
	for (i = 0, used = 0; i < FS_MAX; i++) {
		used += pkg->reqd[ABS][i];
		used += pkg->reqd[REL][i];
	}

	/*
	 * Check spool directory for sufficient space -- if it
	 * doesn't have enough we abort.
	 */
	if (statvfs(pkgdir, &vfs) == 0)
		/*
		 * get free space in Kbytes
		 */
		free = vfs.f_bavail * (vfs.f_frsize / 1024);
	else
		free = 0;

	if (used > free) {
		errstr =
    "\nInstallation of package instance <%s> cannot be attempted because\n\
there is not enough space in directory `%s' to spool it (%d\n\
Kbytes are required, only %d Kbytes are available).  To remedy this\n\
situation, you can do one of the following:  make more space available\n\
on the file system containing `%s', edit the \"spooldir\"\n\
entry in %s's configuration file to point to a directory on a different\n\
file system, or make `%s' a symbolic link to a directory on\n\
another file system.\n\n\
Without corrective action, installation of other packages will proceed\n\
but may fail for this same reason.\n\n";

		if (interactive)
			asktoproceed(errstr,
				pkg->short_name, pkgdir, used, free,
				pkgdir, progname, pkgdir);
		else
			msg(1, errstr,
				pkg->short_name, pkgdir, used, free,
				pkgdir, progname, pkgdir);
		return (-1);
	}

	if (pkg->parent != (Modlist *)0)
		(void) sprintf(cmd, "%s -s %s -d %s/%s %s 2>&1",
			PKGADD_CMD, pkgdir,
			pkg->media->med_dir, pkg->parent->ml_data->dir_name,
			pkg->dir_name);
	else
		(void) sprintf(cmd, "%s -s %s -d %s %s 2>&1",
			PKGADD_CMD, pkgdir, pkg->media->med_dir, pkg->dir_name);

#ifdef DEMO
	msg(1, "%s\n", cmd);
#else
	if (run_cmd(cmd) != 0) {
		errstr =
	"\nInstallation of package instance <%s> failed because the package\n\
could not be spooled.  The remaining package installations will be\n\
attempted but may fail for this same reason.\n\n";
		if (interactive)
			asktoproceed(errstr, pkg->short_name);
		else
			msg(1, errstr, pkg->short_name);
		return (-1);
	}
#endif
	return (0);
}

/*
 * Remove spooled copy of package.  Removal from
 * the spool directory is always non-interactive.
 */
static int
pkg_despool(pkg, pkgdir)
	Module	*pkg;
	char	*pkgdir;
{
	int	interactive = get_interactive();
	char	cmd[MAXPATHLEN*2];
	char	*errstr;

	(void) sprintf(cmd, "/usr/sbin/pkgrm -n -s %s %s 2>&1",
		pkgdir, pkg->short_name);

#ifdef DEMO
	msg(1, "%s\n", cmd);
#else
	if (run_cmd(cmd) != 0) {
		errstr =
	"\nCannot remove spooled copy of package <%s>.  Failure to\n\
correct this problem may result later in running out of space.\n\n";
		if (interactive)
			asktoproceed(errstr, pkg->short_name);
		else
			msg(1, errstr, pkg->short_name);
		return (-1);
	}
#endif
	return (0);
}

/* 
 * pkg_host -- determine if package is to be installed
 * on argument host, fork child process, enable interrupt
 * and quit processing in child, and call package routine
 * appropriate for host type.  Returns process-id of child.
 * Once in child, this routine never returns, as the host
 * type-specific routines all call exec/exit.
 */
static pid_t
pkg_host(host, pkg, pkgdir, spooled, func)
	Hostlist *host;
	Module	*pkg;
	char	*pkgdir;
	int	spooled;	/* =1 if installing from spool directory */
	Function func;
{
	pid_t	pid;

	/*
	 * Skip host if software not accessible
	 */
	if ((host->h_status & (HOST_MOUNTED | HOST_LOCAL)) == 0)
		return (-1);

	if (func == INSTALL && host->h_type != standalone) {
		char	*cp;
		/*
		 * We only install usr- and kvm-type
		 * packages on server/standalone systems
		 * (because they have local /usr).  We'll
		 * short-circuit the fork process here.
		 */
		if (pkg->pkgtype != (char *)0 &&
		    (strcmp(pkg->pkgtype, "usr") == 0 ||
		    strcmp(pkg->pkgtype, "kvm") == 0)) {
			msg(1,
	"WARNING:  `%s' type package <%s> cannot be installed on host `%s'\n",
				pkg->pkgtype, pkg->short_name, host->h_name);
			return (-1);
		}
		/*
		 * Likewise, we only allow package to be
		 * installed in /usr if /usr is local.
		 */
		cp = strchr(&pkg->instdir[1], '/');
		if (cp != (char *)0) {
			/*
			 * install path is "/usr.../..."
			 */
			if (strncmp(
			    pkg->instdir, "/usr/", strlen("/usr/")) == 0) {
				msg(1,
	"WARNING:  package <%s> cannot be installed in `/usr' on host `%s'\n",
					pkg->short_name, host->h_name);
				return (-1);
			}
		} else if (strcmp(pkg->instdir, "/usr") == 0) {
			/*
			 * install path is "/usr"
			 */
			msg(1,
	"WARNING:  package <%s> cannot be installed in `/usr' on host `%s'\n",
				pkg->short_name, host->h_name);
			return (-1);
		}
	}

	pid = fork();

	if (pid)
		return (pid);		/* error or child pid */

	/*
	 * Child now responds to signals
	 */
	(void) signal(SIGINT, SIG_DFL);
	(void) signal(SIGQUIT, SIG_DFL);

	if (strcmp(host->h_name, thishost) == 0)
		pkg_local(pkg, pkgdir, spooled, func);
	else if (host->h_type != diskless)
		pkg_remote(host, pkg, pkgdir, func);
	else
		pkg_diskless(host, pkg, pkgdir, spooled, func);
	/*NOTREACHED*/
}

/*
 * Host type specific installation and removal routines.  Sometimes we
 * need to use the package ID (short_name), sometimes the instance name
 * (dir_name) as arguments to pkgadd and pkgrm.  Here are the rules:
 *
 * For spooled installations, we always use the package ID name (short
 * name) because only one instance of a package is ever spooled at a
 * time.  This rule also applies to all remote installations (because
 * all remote installs are spooled) and to spooled diskless installs.
 *
 * For local, non-spooled installations, we use the instance name (dir
 * name) because we are installing directly from the distribution media
 * and dir_name is the name of the package directory on the media.  This
 * rule also applies to non-spooled diskless client installs.
 *
 * For local removes, we also use the instance (dir) name, since we have
 * an exact record of what is installed on the local system and the user
 * picked a specific instance to remove.
 *
 * For remote removes, we have something of a problem since we don't know
 * exactly what's installed on the remote machine (we only keep this infor-
 * mation about the local host).  For diskless and dataless clients, we
 * remove all instances of the installed package.  Note that pkgrm's syntax
 * for this "pkg.*" requires escaping the wild-card or entire command so as
 * not to conflict with shell metacharacter expansion.  For server/standalone
 * systems, we make the assumption that the remote host is being administered
 * in parallel to the local host and remove only the "dir_name" instance
 * (the one the user picked).  A future version of swm will be smarter and
 * more flexible about this.
 */
/*
 * Local host package operation routine.  Called to
 * install packages on the local filesystem.
 */
static void
pkg_local(pkg, pkgdir, spooled, func)
	Module	*pkg;
	char	*pkgdir;
	int	spooled;	/* =1 if installing from spool directory */
	Function func;
{
	char	cmd[MAXPATHLEN*2 + 300];

	if (func == INSTALL) {
		(void) sprintf(cmd,
		    "%s %s%s-d %s -a %s %s 2>&1",
			PKGADD_CMD, get_showcr() ? " " : "-S ",
			get_interactive() ? " " : "-n ", pkgdir,
			admin_file((char *)0),
			spooled ? pkg->short_name : pkg->dir_name);
		msg(1,
		    "Installing <%s> package instance on host <%s>\n",
			pkg->short_name, thishost);
	} else {
		(void) sprintf(cmd, "%s %s-a %s %s 2>&1",
		    PKGRM_CMD, get_interactive() ? " " : "-n ",
		    admin_file((char *)0), pkg->dir_name);
		msg(1,
		    "Removing <%s> package instance from host <%s>\n",
			pkg->short_name, thishost);
	}

#ifdef DEMO
	msg(1, "%s\n", cmd);
	exit(0);
#else
	(void) execl("/sbin/sh", "sh", "-c", cmd, (char *)0);
	exit(-1);	/* shouldn't happen */
#endif
}

/*
 * Remote host package operation routine.  Called to install packages
 * on any *remote* host regardless of type (server, standalone, dataless).
 */
/*ARGSUSED*/
static void
pkg_remote(host, pkg, pkgdir, func)
	Hostlist *host;
	Module	*pkg;
	char	*pkgdir;
	Function func;
{
	char	cmd[BUFSIZ];
	char	*rmntdir = get_rmntdir();
	int	status;

	if (func == INSTALL) {
		(void) sprintf(cmd,
		    "%s %s%s-d %s/%s.swm_pkg -a %s/%s.swm_pkg/%s %s 2>&1",
			PKGADD_CMD,
			get_showcr() ? " " : "-S ",
			get_interactive() ? " " : "-n ",
			rmntdir, thishost,
			rmntdir, thishost, ADMIN_FILE,
			pkg->short_name);	/* always from spool dir */
		msg(1,
		    "Installing <%s> package instance on host <%s>\n",
			pkg->short_name, host->h_name);
	} else {
		/*
		 * If a dataless client, remove all package
		 * instances (same as diskless client).  If
		 * server/standalone, remove the named instance.
		 */
		if (host->h_type == dataless)
			(void) sprintf(cmd,
			    "%s %s-a %s/%s.swm_pkg/%s \"%s.*\" 2>&1",
				PKGRM_CMD,
				get_interactive() ? " " : "-n ",
				rmntdir, thishost, ADMIN_FILE,
				pkg->short_name);
		else
			(void) sprintf(cmd,
			    "%s %s-a %s/%s.swm_pkg/%s %s 2>&1",
				PKGRM_CMD,
				get_interactive() ? " " : "-n ",
				rmntdir, thishost, ADMIN_FILE,
				pkg->dir_name);
		msg(1,
		    "Removing <%s> package instance from host <%s>\n",
			pkg->short_name, host->h_name);
	}
#ifdef DEMO
	msg(1, "%s\n", cmd);
	status = 0;
#else
	status = host_run_cmd(host, cmd);
#endif
	exit (status);
}

/*
 * Diskless client host package operation routine.  Called
 * to install packages on diskless clients via use of
 * pkgadd -R.
 */
/*ARGSUSED*/
static void
pkg_diskless(host, pkg, pkgdir, spooled, func)
	Hostlist *host;
	Module	*pkg;
	char	*pkgdir;
	int	spooled;	/* =1 if installing from spool directory */
	Function func;
{
	char	cmd[MAXPATHLEN*2 + 300];
	char	*pkgname;

	if (func == INSTALL) {
		msg(1,
		    "Installing <%s> package instance on host <%s>\n",
			pkg->short_name, host->h_name);
		/*
		 * See host type comment above
		 */
		if (spooled)
			pkgname = pkg->short_name;
		else
			pkgname = pkg->dir_name;

		(void) sprintf(cmd,
		    "%s %s%s-d %s -a %s -R %s %s",
			PKGADD_CMD,
			get_showcr() ? " " : "-S ",
			get_interactive() ? " " : "-n ",
			pkgdir, admin_file((char *)0),
			host->h_rootdir, pkgname);
	} else {
		msg(1,
		    "Removing <%s> package instance on host <%s>\n",
			pkg->short_name, host->h_name);
		pkgname = pkg->short_name;

		(void) sprintf(cmd,
		    "%s %s-a %s -R %s \"%s.*\"",
			PKGRM_CMD,
			get_interactive() ? " " : "-n ",
			admin_file((char *)0),
			host->h_rootdir,
			pkg->short_name);
	}

#ifdef DEMO
	msg(1, "%s\n", cmd);
	exit(0);
#else
	(void) execl("/sbin/sh", "sh", "-c", cmd, (char *)0);
	exit(-1);	/* shouldn't happen */
#endif
}
