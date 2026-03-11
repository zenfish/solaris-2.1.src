/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident  "@(#)pkgexec.c 1.7 92/08/10"

#include "defs.h"
#include "software.h"
#include "admin.h"
#include "host.h"
#include "events.h"
#include "ui.h"
#include <errno.h>
#include <signal.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/fstyp.h>
#include <sys/fsid.h>
#include <sys/filio.h>
#include <sys/mount.h>
#include <sys/mnttab.h>
#include <sys/mntent.h>
#include <sys/param.h>
#include <sys/wait.h>
#ifdef SVR4
#include <sys/statvfs.h>
#else
#include <sys/vfs.h>
#endif

#ifdef XVIEW
#include <xview/termsw.h>
#include <xview/ttysw.h>
#include "swmtool.h"
#endif

#define	MAXCHLD		1	/* XXX up this in a future release */

#define	ADMIN_FILE	".swm_admin"

#define	PKGADD_CMD	"/usr/sbin/pkgadd"
#define	PKGRM_CMD	"/usr/sbin/pkgrm"

struct slot {
	pid_t	pid;
	int	fd;
	Hostlist *host;
};
static struct slot slots[MAXCHLD];
static int	notdone;	/* number of hosts yet to complete */
static int	maxchildren;	/* max number of processes to run in parallel */
static int	nhosts;		/* number of hosts selected for operation */
static int	nlocal;		/* number of above using our [local] disk */
static int	dospool;	/* are we spooling this package? */
static int	interactive;
static int	total_errors;
static int	toproc;		/* interactive only -- fd of process stdin */
static char	pkgdir[MAXPATHLEN];	/* where package spooled/located */

static Node	*cur_node;	/* XXX -- fix this */
static Module	*cur_pkg;
static char	*cur_pkgdir;
static Function	cur_func;

static 	Hostlist *local, *remote;

#ifdef __STDC__
static void pkg_spool(Node *, char *);
static void pkg_despool(Node *, char *);
static void pkg_host(
		struct slot *, Hostlist *, Module *, char *, int, Function);
static void pkg_local(Module *, char *, int, Function);
static void pkg_remote(Hostlist *, Module *, char *, Function);
static void pkg_diskless(Hostlist *, Module *, char *, int, Function);
#else
static void pkg_spool();
static void pkg_despool();
static void pkg_host();
static void pkg_local();
static void pkg_remote();
static void pkg_diskless();
#endif

/*
 * Execute install or remove for a single package on all
 * hosts selected by the user.
 */
void
pkg_exec(tnode)
	Node	*tnode;		/* ptr to package we're installing/removing */
{
	static Client_event client_event;
	Module	*pkg = tnode->data;
	Hostlist *hlp;
	Function func = get_mode();		/* INSTALL or REMOVE */

	total_errors = 0;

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
	notdone = nhosts;

	if (nhosts > 1 || nlocal == 0)
		dospool = 1;
	else
		dospool = 0;

	interactive = get_interactive();

	cur_node = tnode;
	cur_pkg = pkg;
	cur_func = func;

	if (dospool) {
		(void) strcpy(pkgdir, get_spooldir());
		cur_pkgdir = pkgdir;
		if (func == INSTALL) {
			/*
			 * Spool package if we're installing on
			 * more than one host or a single remote
			 * host.  We spool for a single remote
			 * to handle the [future] case of a remote
			 * media server (so we can export the pkg).
			 */
			pkg_spool(tnode, pkgdir);
			return;
		}
		client_event.ce_code = INTERNAL_CLIENT_EVENT;
		client_event.ce_type = CLIENT_START_SHARE;
		client_event.ce_arg = (Client_event_arg)tnode;
	} else {
		/*
		 * Not spooling:  set pkgdir to
		 * where package is located and use
		 * the existing temporary admin file.
		 */
		if (pkg->product)
			(void) sprintf(pkgdir, "%s/%s",
				pkg->media->med_dir,
				pkg->product->dir_name);
		else
			(void) strcpy(pkgdir, pkg->media->med_dir);
		cur_pkgdir = pkgdir;

		client_event.ce_code = INTERNAL_CLIENT_EVENT;
		client_event.ce_type = CLIENT_START_ADMIN;
		client_event.ce_arg = (Client_event_arg)tnode;
	}
	notify_post_event(Termscreen, (Notify_event)&client_event, NOTIFY_SAFE);
}

/*
 * Spool a package to the indicated directory
 */
static void
pkg_spool(tnode, pkgdir)
	Node	*tnode;
	char	*pkgdir;
{
#ifdef DEMO
	static Client_event client_event;
#endif
	Module	*pkg = tnode->data;
	struct statvfs vfs;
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
		errstr = gettext(
    "Installation of package instance <%s> cannot be attempted because\n\
there is not enough space in directory `%s' to spool it (%d\n\
Kbytes are required, only %d Kbytes are available).  To remedy this\n\
situation, you can do one of the following:  make more space available\n\
on the file system containing `%s', edit the \"spooldir\"\n\
entry in %s's configuration file to point to a directory on a different\n\
file system, or make `%s' a symbolic link to a directory on\n\
another file system.\n\n\
Without corrective action, installation of other packages will proceed\n\
but may fail for this same reason.\n");

		if (interactive)
			asktoproceed(Termscreen, errstr,
				pkg->short_name, pkgdir, used, free,
				pkgdir, progname, pkgdir);
		else
			msg(Termscreen, 1, errstr,
				pkg->short_name, pkgdir, used, free,
				pkgdir, progname, pkgdir);
		post_next_pkg_event((Client_event_arg)tnode);
	} else {
		if (pkg->product != (Module *)0)
			(void) sprintf(cmd, "%s -s %s -d %s/%s %s",
				PKGADD_CMD, pkgdir,
				pkg->media->med_dir, pkg->product->dir_name,
				pkg->dir_name);
		else
			(void) sprintf(cmd, "%s -s %s -d %s %s",
				PKGADD_CMD, pkgdir,
				pkg->media->med_dir, pkg->dir_name);
#ifdef DEMO
		msg(Termscreen, 1, "%s\n", cmd);
		client_event.ce_code = INTERNAL_CLIENT_EVENT;
		client_event.ce_type = CLIENT_START_SHARE;
		client_event.ce_arg = (Client_event_arg)tnode;
		notify_post_event(Termscreen,
			(Notify_event)&client_event, NOTIFY_SAFE);
#else
		if (run_cmd(cmd, complete_spool_event, 0) != 0)
			post_next_pkg_event((Client_event_arg)tnode);
#endif
	}
}

/*
 * Remove spooled copy of package.  Removal from
 * the spool directory is always non-interactive.
 */
static void
pkg_despool(tnode, pkgdir)
	Node	*tnode;
	char	*pkgdir;
{
	Module	*pkg = tnode->data;
	char	cmd[MAXPATHLEN*2];

	(void) sprintf(cmd, "%s -n -s %s %s",
		PKGRM_CMD, pkgdir, pkg->short_name);

#ifdef DEMO
	msg(Termscreen, 1, "%s\n", cmd);
#else
	run_cmd(cmd, 0, 0);
#endif
}

/* 
 * pkg_host -- determine if package is to be installed
 * on argument host, fork child process, enable interrupt
 * and quit processing in child, and call package routine
 * appropriate for host type.  Once in child, this routine
 * never returns, as the host type-specific routines all
 * call exec/exit.
 */
static void
pkg_host(slotp, host, pkg, pkgdir, spooled, func)
	struct slot *slotp;	/* RETURN */
	Hostlist *host;
	Module	*pkg;
	char	*pkgdir;
	int	spooled;	/* =1 if installing from spool directory */
	Function func;
{
	pid_t	pid;
	int	ifds[2];
	int	ofds[2];
	extern void setup_term(int);

	slotp->pid = (pid_t) -1;
	slotp->fd = -1;
	slotp->host = (Hostlist *)0;

	/*
	 * Skip host if software not accessible
	 */
	if ((host->h_status & (HOST_MOUNTED | HOST_LOCAL)) == 0)
		return;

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
			msg(Termscreen, 1, gettext(
	"WARNING:  `%s' type package <%s> cannot be installed on host `%s'\n"),
				pkg->pkgtype, pkg->short_name, host->h_name);
			return;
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
				msg(Termscreen, 1, gettext(
	"WARNING:  package <%s> cannot be installed in `/usr' on host `%s'\n"),
					pkg->short_name, host->h_name);
				return;
			}
		} else if (strcmp(pkg->instdir, "/usr") == 0) {
			/*
			 * install path is "/usr"
			 */
			msg(Termscreen, 1, gettext(
	"WARNING:  package <%s> cannot be installed in `/usr' on host `%s'\n"),
				pkg->short_name, host->h_name);
			return;
		}
	}

	if (pipe(ifds) < 0)
		msg(Termscreen, 1, gettext(
		    "WARNING:  cannot create input pipe:  %s\n"),
			strerror(errno));
	if (interactive && pipe(ofds) < 0)
		msg(Termscreen, 1, gettext(
		    "WARNING:  cannot create output pipe:  %s\n"),
			strerror(errno));

	pid = fork();
	switch (pid) {
	case -1:	/* error */
		(void) close(ifds[0]);
		(void) close(ifds[1]);
		(void) close(ofds[0]);
		(void) close(ofds[1]);
		return;
	case 0:		/* child */
		if (interactive)
			(void) dup2(ofds[0], 0);
		(void) dup2(ifds[1], 1);
		(void) dup2(ifds[1], 2);
		(void) close(ifds[0]);
		(void) close(ofds[1]);
		break;
	default:	/* parent */
		/*
		 * Setting TTY_PID does not cause the normal Xview
		 * wait3 handler to be installed, so we have to set
		 * (not interpose) our wait3 function.
		 */
		xv_set(Base_CmdWin->Term, TTY_PID, pid, NULL);
		notify_set_wait3_func(Base_CmdWin->Term,
			complete_host_event, pid);
		slotp->pid = pid;
		slotp->fd = ifds[0];
		slotp->host = host;
		(void) close(ifds[1]);
		if (interactive) {
			(void) close(ofds[0]);
			toproc = ofds[1];
			notify_set_input_func(
			    Base_CmdWin->Term,
			    get_input_event,
			    (int)xv_get(Base_CmdWin->Term, TTY_TTY_FD));
		} else
			toproc = -1;
		notify_set_input_func(
			Base_CmdWin->Term, get_output_event, ifds[0]);
		return;	/* back to notifier */
	}

	/*
	 * Now in child
	 *	Turn off Xview notifier
	 *	Enable signal handling
	 */
	notify_stop();

	setbuf(stdin, (char *)0);
	setbuf(stdout, (char *)0);
	setbuf(stderr, (char *)0);

	setup_term(interactive);

	if (strcmp(host->h_name, thishost) == 0)
		pkg_local(pkg, pkgdir, spooled, func);
	else if (host->h_type != diskless)
		pkg_remote(host, pkg, pkgdir, func);
	else
		pkg_diskless(host, pkg, pkgdir, spooled, func);
	/* NOTREACHED */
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
		    "%s %s%s-d %s -a %s %s",
			PKGADD_CMD, get_showcr() ? " " : "-S ",
			interactive ? " " : "-n ", pkgdir,
			admin_file((char *)0),
			spooled ? pkg->short_name : pkg->dir_name);
		(void) fprintf(stderr, gettext(
		    "Installing <%s> package instance on host <%s>\n"),
			pkg->short_name, thishost);
	} else {
		(void) sprintf(cmd, "%s %s-a %s %s",
		    PKGRM_CMD, interactive ? " " : "-n ",
		    admin_file((char *)0), pkg->dir_name);
		(void) fprintf(stderr, gettext(
		    "Removing <%s> package instance from host <%s>\n"),
			pkg->short_name, thishost);
	}

#ifdef DEMO
	(void) fprintf(stderr, "%s\n", cmd);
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
			interactive ? " " : "-n ",
			rmntdir, thishost,
			rmntdir, thishost, ADMIN_FILE,
			pkg->short_name);	/* always from spool dir */
		(void) fprintf(stderr, gettext(
		    "Installing <%s> package instance on host <%s>\n"),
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
				interactive ? " " : "-n ",
				rmntdir, thishost, ADMIN_FILE,
				pkg->short_name);
		else
			(void) sprintf(cmd,
			    "%s %s-a %s/%s.swm_pkg/%s %s 2>&1",
				PKGRM_CMD,
				interactive ? " " : "-n ",
				rmntdir, thishost, ADMIN_FILE,
				pkg->dir_name);
		(void) fprintf(stderr, gettext(
		    "Removing <%s> package instance from host <%s>\n"),
			pkg->short_name, host->h_name);
	}
#ifdef DEMO
	(void) fprintf(stderr, "%s\n", cmd);
	exit(0);
#else
	status = host_run_cmd(host, cmd);
	exit (status);
#endif
}

/*
 * Diskless client host package operation routine.  Called
 * to install packages on diskless clients via use of
 * multi-loopback mount method.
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
	char	cmd[BUFSIZ];
	char	*pkgname;

	if (func == INSTALL) {
		(void) fprintf(stderr, gettext(
		    "Installing <%s> package instance on host <%s>\n"),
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
			interactive ? " " : "-n ",
			pkgdir, admin_file((char *)0),
			host->h_rootdir, pkgname);
	} else {
		(void) fprintf(stderr, gettext(
		    "Removing <%s> package instance on host <%s>\n"),
			pkg->short_name, host->h_name);

		(void) sprintf(cmd,
		    "%s %s-a %s -R %s \"%s.*\"",
			PKGRM_CMD,
			interactive ? " " : "-n ",
			admin_file((char *)0),
			host->h_rootdir,
			pkg->short_name);
	}
#ifdef DEMO
	(void) fprintf(stderr, "%s\n", cmd);
	exit(0);
#else
	(void) execl("/sbin/sh", "sh", "-c", cmd, (char *)0);
	exit(-1);	/* shouldn't happen */
#endif
}

/*
 * XXX Uses global variables to keep track of
 * list positions -- should use stack-based to
 * enable multi-threading.
 */
/*ARGSUSED*/
Notify_value
start_host_event(client, event, arg, when)
	Notify_client   client;
	Notify_event    event;
	Notify_arg      arg;
	Notify_event_type when;
{
	static Client_event next_event;
	Client_event *this_event = (Client_event *)event;
	/*LINTED [alignemnt ok]*/
	Node	*tnode = (Node *)this_event->ce_arg;
	Module	*pkg = (Module *)tnode->data;
	register int i;

	if (this_event->ce_type != CLIENT_START_HOST)
		return (NOTIFY_UNEXPECTED);

	/*
	 * Idea is to keep N processes running
	 * in parallel.  We only allow one "local"
	 * process (handling diskless install)
	 * at a time.
	 */
	i = 0;
	while (i < maxchildren && nhosts > 0) {
		if (slots[i].pid != -1) {
			/*
			 * This slot's busy;
			 * try the next one.
			 */
			i += 1;
			continue;
		}
		nhosts--;
		if (i == 0 && nlocal > 0) {
			local = host_next(local, NEXT_LOCAL);
			local->h_status &= ~HOST_ERROR;
			pkg_host(&slots[i],
			    local, pkg, cur_pkgdir, dospool, cur_func);
			nlocal--;
		} else {
			remote = host_next(remote, NEXT_REMOTE);
			remote->h_status &= ~HOST_ERROR;
			pkg_host(&slots[i],
			    remote, pkg, cur_pkgdir, dospool, cur_func);
		}
		if (slots[i].pid == -1)
			notdone--;	/* do this slot over */
		else
			i += 1;		/* go on to next slot */
	}

	if (notdone == 0) {
		next_event.ce_code = INTERNAL_CLIENT_EVENT;
		next_event.ce_type = CLIENT_COMPLETE_MODULE;
		next_event.ce_arg = (Client_event_arg)tnode;
		notify_post_event(Termscreen,
			(Notify_event)&next_event, NOTIFY_SAFE);
	}
	return (NOTIFY_DONE);
}

/*ARGSUSED*/
Notify_value
complete_host_event(client, childpid, statusp, rusage)
	Notify_client client;
	int	childpid;	/* last child to exit */
	int	*statusp; 	/* status of last child to exit */
	struct rusage *rusage;	/* not used */
{
	static Client_event client_event;
	register int i;
	int	childstat = *statusp;

	xv_set(Base_CmdWin->Term, TTY_ARGV, TTY_ARGV_DO_NOT_FORK, NULL);
	/*
	 * Find the slot corresponding to the
	 * host that exited.
	 */
	for (i = 0; i < maxchildren; i++) {
		if (childpid != -1 && slots[i].pid == childpid) {
			notdone--;
			slots[i].pid = -1;
			/*
			 * The process may exit before any event
			 * is generated for its output so we call
			 * the read routine before blowing away
			 * the file descriptor and the callback.
			 */
			(void) get_output_event(client, slots[i].fd);
			(void) notify_set_input_func(
				client, NOTIFY_FUNC_NULL, slots[i].fd);
			(void) close(slots[i].fd);
			if (interactive) {
				(void) notify_set_input_func(
					client, NOTIFY_FUNC_NULL, toproc);
				(void) close(toproc);
			}
			if (WEXITSTATUS(childstat) != 0) {
				slots[i].host->h_status |= HOST_ERROR;
				total_errors++;
			}
			break;
		}
	}

	if (i == maxchildren)
		return (NOTIFY_IGNORED);

	if (nhosts > 0) {
		/*
		 * More hosts left to process.  Generate
		 * an event that will cause the host
		 * initiator to be invoked.
		 */
		client_event.ce_code = INTERNAL_CLIENT_EVENT;
		client_event.ce_type = CLIENT_START_HOST;
		client_event.ce_arg = (Client_event_arg)cur_node;
		notify_post_event(Termscreen,
			(Notify_event)&client_event, NOTIFY_SAFE);
	} else if (notdone == 0) {
		/*
		 * All host processing is complete.  Generate
		 * an event that will cause the module cleanup
		 * routine to be invoked.
		 */
		client_event.ce_code = INTERNAL_CLIENT_EVENT;
		client_event.ce_type = CLIENT_COMPLETE_MODULE;
		client_event.ce_arg = (Client_event_arg)cur_node;
		notify_post_event(Termscreen,
			(Notify_event)&client_event, NOTIFY_SAFE);
	}
	/*
	 * else just return; there are outstanding [host]
	 * processes whose exits will generate events.
	 */
	return (NOTIFY_DONE);
}

/*ARGSUSED*/
Notify_value
complete_module_event(client, event, arg, when)
	Notify_client	client;
	Notify_event	event;
	Notify_arg	arg;
	Notify_event_type when;
{
	register Hostlist *hlp;
	Client_event *this_event = (Client_event *)event;
	/*LINTED [alignment ok]*/
	Node	*installed, *tnode = (Node *)this_event->ce_arg;
	Module	*pkg = (Module *)tnode->data;
	Module	*avail;
	Media	*mp;
	char	errstr[BUFSIZ];
	int i, len;

	if (this_event->ce_type != CLIENT_COMPLETE_MODULE)
		return (NOTIFY_UNEXPECTED);

	if (cur_func == INSTALL) {
		notinstalled--;
		pkg->refcnt = 0;
		DESELECT(pkg->status);
	} else {
		for (mp = avail_media; mp != (Media *)0; mp = mp->med_next) {
			if (mp->med_type == INSTALLED)
				continue;
			installed = findnode(mp->med_hash, pkg->hash_name);
			if (installed) {
				avail = (Module *)installed->data;
				if (ISLOADED(avail->status))
					UNLOAD(avail->status);
			} else {
				installed = findnode(mp->med_hash, hashname(
				    pkg->short_name,
				    pkg->arch,
				    (char *)0));
				if (installed != (Node *)0) {
					avail = (Module *)installed->data;
					if (avail->status & LOADED|VLOADED)
						UNLOAD(avail->status);
				}
			}
		}
	}

	if (total_errors) {
		if (cur_func == INSTALL)
			(void) sprintf(errstr, gettext(
			    "WARNING:  Errors were encountered installing\n\
<%s> package instance on the following hosts:\n"),
				pkg->short_name);
		else
			(void) sprintf(errstr, gettext(
			    "WARNING:  Errors were encountered removing\n\
<%s> package instance on the following hosts:\n"),
				pkg->short_name);

		i = 0;
		len = strlen(errstr);
		for (hlp = hostlist.h_next;
		    hlp != &hostlist; hlp = hlp->h_next) {
			if (hlp->h_status & HOST_SELECTED &&
			    hlp->h_status & HOST_ERROR) {
				(void) sprintf(&errstr[len], "%.*s%c",
					BUFSIZ - (len + 1), hlp->h_name,
					++i % 3 ? ' ' : '\n');
				len += (strlen(hlp->h_name) + 1);
			}
		}
		errstr[BUFSIZ-1] = '\0';
		if (interactive)
			asktoproceed(Termscreen, errstr);
		else
			msg(Termscreen, 1, errstr);
	}

	(void) unlink(admin_file((char *)0));

	if (cur_func == INSTALL && dospool) {
		/*
		 * Remove spooled copy of package
		 * XXX If despooling fails, what should we do?
		 */
		pkg_despool(tnode, cur_pkgdir);
	}
	post_next_pkg_event((Client_event_arg)tnode);
	return (NOTIFY_DONE);
}

/*
 * Get input from the user and send it to
 * the process running in the tty window.
 */
Notify_value
get_input_event(client, fd)
	Notify_client client;
	int	fd;
{
	char	buf[BUFSIZ+1];
	int	ready, n;

	if (ioctl(fd, FIONREAD, &ready) < 0 || toproc == -1)
		(void) notify_set_input_func(client, NOTIFY_FUNC_NULL, fd);
	else {
		while (ready > 0) {
			n = read(fd, (void *)buf, sizeof (buf) - 1);
			if (n > 0) {
				(void) write(toproc, (void *)buf, n);
			} else if (n < 0)
				break;
			ready -= n;
		}
	}
	return (NOTIFY_DONE);
}

/*
 * Get process output and throw it up
 * on the tty window.
 */
Notify_value
get_output_event(client, fd)
	Notify_client client;
	int	fd;
{
	char	buf[BUFSIZ+1];
	int	ready, n;

	if (ioctl(fd, FIONREAD, &ready) < 0)
		(void) notify_set_input_func(client, NOTIFY_FUNC_NULL, fd);
	else {
		while (ready > 0) {
			n = read(fd, (void *)buf, sizeof (buf) - 1);
			if (n > 0) {
				buf[n] = '\0';
				msg(Termscreen, 1, "%s", buf);
			} else if (n < 0)
				break;
			ready -= n;
		}
	}
	return (NOTIFY_DONE);
}

/*ARGSUSED*/
Notify_value
complete_spool_event(client, childpid, statusp, rusage)
	Notify_client client;
	int	childpid;	/* last child to exit */
	int	*statusp; 	/* status of last child to exit */
	struct rusage *rusage;	/* not used */
{
	static Client_event client_event;
	char	*errstr;
	int	status = *statusp;

	if (childpid > 0)
		notify_next_wait3_func(client, childpid, statusp, rusage);

	if (WEXITSTATUS(status) != 0) {
		errstr = gettext(
	"Installation of package instance <%s> failed because the package\n\
could not be spooled.  Any remaining package installations will be\n\
attempted but may fail for this same reason.\n");
		if (interactive)
			asktoproceed(Termscreen, errstr, cur_pkg->short_name);
		else
			msg(Termscreen, 1, errstr, cur_pkg->short_name);
		post_next_pkg_event((Client_event_arg)cur_node);
	} else {
		client_event.ce_code = INTERNAL_CLIENT_EVENT;
		client_event.ce_type = CLIENT_START_SHARE;
		client_event.ce_arg = (Client_event_arg)cur_node;
		notify_post_event(Termscreen,
			(Notify_event)&client_event, NOTIFY_SAFE);
	}
	return (NOTIFY_DONE);
}

/*ARGSUSED*/
Notify_value
start_share_event(client, event, arg, when)
	Notify_client   client;
	Notify_event    event;
	Notify_arg      arg;
	Notify_event_type when;
{
	static Client_event client_event;
	Client_event *this_event = (Client_event *)event;
	int	status;

	if (this_event->ce_type != CLIENT_START_SHARE)
		return (NOTIFY_UNEXPECTED);

	/*
	 * Export the package spool directory if
	 * we haven't already.  We do this even
	 * for removes because we put the admin
	 * file there.
	 */
	status = share_fs(cur_pkgdir);
	if (status < 0)	/* error */
		post_next_pkg_event(this_event->ce_arg);
	else if (status == 0) {	/* already shared */
		client_event.ce_code = INTERNAL_CLIENT_EVENT;
		client_event.ce_type = CLIENT_START_RMOUNT;
		client_event.ce_arg = (Client_event_arg)cur_node;
		notify_post_event(Termscreen,
			(Notify_event)&client_event, NOTIFY_SAFE);
	}
#ifdef DEMO
	else {
		client_event.ce_code = INTERNAL_CLIENT_EVENT;
		client_event.ce_type = CLIENT_START_RMOUNT;
		client_event.ce_arg = (Client_event_arg)cur_node;
		notify_post_event(Termscreen,
			(Notify_event)&client_event, NOTIFY_SAFE);
	}
#endif
	return (NOTIFY_DONE);
}

/*ARGSUSED*/
Notify_value
complete_share_event(client, childpid, statusp, rusage)
	Notify_client client;
	int	childpid;	/* last child to exit */
	int	*statusp; 	/* status of last child to exit */
	struct rusage *rusage;	/* not used */
{
	static Client_event client_event;
	int	status = *statusp;

	if (childpid > 0)
		notify_next_wait3_func(client, childpid, statusp, rusage);

	if (WEXITSTATUS(status) != 0) {
                msg(Termscreen, 1, gettext(
                    "Cannot share file system `%s' (status %d)\n"),
                        cur_pkgdir, WEXITSTATUS(status));
		post_next_pkg_event((Client_event_arg)cur_node);
	} else {
		client_event.ce_code = INTERNAL_CLIENT_EVENT;
		client_event.ce_type = CLIENT_START_RMOUNT;
		client_event.ce_arg = (Client_event_arg)cur_node;
		notify_post_event(Termscreen,
			(Notify_event)&client_event, NOTIFY_SAFE);
	}
	return (NOTIFY_DONE);
}

/*ARGSUSED*/
Notify_value
start_admin_event(client, event, arg, when)
	Notify_client   client;
	Notify_event    event;
	Notify_arg      arg;
	Notify_event_type when;
{
	static Client_event client_event;
	Client_event *this_event = (Client_event *)event;
	/*LINTED [alignment ok]*/
	Node	*tnode = (Node *)this_event->ce_arg;
	Admin	admin;
	char	adminfile[MAXPATHLEN];
	char	errstr[BUFSIZ];
	register int i;

	if (this_event->ce_type != CLIENT_START_ADMIN)
		return (NOTIFY_UNEXPECTED);

	/*
	 * Get current admin parameters, set basedir
	 * to where package is to be installed and
	 * write out admin file.
	 */
	admin_get(&admin);
	admin.basedir = ((Module *)tnode->data)->instdir;

	if (admin_write(admin_file((char *)0), &admin) < 0) {
		(void) sprintf(errstr, gettext(
		    "Cannot create temporary admin file `%s'\n\
to control the actions of pkgadd/pkgrm\n"),
			adminfile);
		if (interactive)
			asktoproceed(Termscreen, errstr);
		else
			msg(Termscreen, 1, errstr);
		(void) unlink(adminfile);
		post_next_pkg_event(this_event->ce_arg);
	} else {
		/*
		 * If running interactively, we can only
		 * run one process at a time, because it's
		 * tough to respond to prompts otherwise.
		 */
		if (interactive)
			maxchildren = 1;
		else
			maxchildren = MAXCHLD;

		for (i = 0; i < maxchildren; i++) {
			slots[i].pid = -1;
			slots[i].fd = -1;
		}
		client_event.ce_type = CLIENT_START_HOST;
		client_event.ce_arg = (Client_event_arg)this_event->ce_arg;
		client_event.ce_code = INTERNAL_CLIENT_EVENT;
		notify_post_event(Termscreen,
			(Notify_event)&client_event, NOTIFY_SAFE);
	}
	return (NOTIFY_DONE);
}

/*ARGSUSED*/
Notify_value
start_rmount_event(client, event, arg, when)
	Notify_client   client;
	Notify_event    event;
	Notify_arg      arg;
	Notify_event_type when;
{
	static Client_event client_event;
	Client_event *this_event = (Client_event *)event;
	char	adminfile[MAXPATHLEN];

	if (this_event->ce_type != CLIENT_START_RMOUNT)
		return (NOTIFY_UNEXPECTED);

	/*
	 * Mount spool directory on all selected
	 * remote hosts (if not mounted already).
	 */
	if (rmount_fs(cur_pkgdir) < 0) {
		/*LINTED [alignment ok]*/
		pkg_despool((Node *)this_event->ce_arg, cur_pkgdir);
		post_next_pkg_event((Client_event_arg)this_event->ce_arg);
	} else {
		/*
		 * Create admin file in spool directory
		 * (handles relocation and interaction)
		 * so we can export it along with the pkg(s).
		 */
		(void) sprintf(adminfile, "%.*s/%s",
			MAXPATHLEN - (strlen(ADMIN_FILE) + 2), pkgdir,
			ADMIN_FILE);
		(void) admin_file(adminfile);	/* set admin file name */

		client_event.ce_type = CLIENT_START_ADMIN;
		client_event.ce_arg = (Client_event_arg)this_event->ce_arg;
		client_event.ce_code = INTERNAL_CLIENT_EVENT;
		notify_post_event(Termscreen,
			(Notify_event)&client_event, NOTIFY_SAFE);
	}
	return (NOTIFY_DONE);
}

void
post_next_pkg_event(ce_arg)
	Client_event_arg ce_arg;
{
	static Client_event client_event;
	/*LINTED [alignment ok]*/
	Node	*tnode = (Node *)ce_arg;
	Media	*media = ((Module *)tnode->data)->media;

	if (tnode->next != media->med_hash->list) {
		client_event.ce_type = CLIENT_START_MODULE;
		client_event.ce_arg = (Client_event_arg)tnode->next;
	} else {
		client_event.ce_type = CLIENT_START_MEDIA;
		client_event.ce_arg = (Client_event_arg)media->med_next;
	}
	client_event.ce_code = INTERNAL_CLIENT_EVENT;
	notify_post_event(Termscreen, (Notify_event)&client_event, NOTIFY_SAFE);
}
