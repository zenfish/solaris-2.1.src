/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident  "@(#)mount.c 1.3 92/07/09"

#include "defs.h"
#include "ui.h"
#include "admin.h"
#include "events.h"
#include "host.h"
#include <string.h>
#include <errno.h>
#ifdef SVR4
#include <netdb.h>
#endif
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/fstyp.h>
#include <sys/fsid.h>
#include <sys/mount.h>
#include <sys/mnttab.h>
#include <sys/mntent.h>
#include <sys/param.h>
#include <sys/wait.h>

#define	MNTTAB_NEW	"/etc/mnttab.temp"
#define	LOCKFILE	"/etc/.mnt.lock"

#define	SHARECMD	"/usr/sbin/share"
#define	UNSHARECMD	"/usr/sbin/unshare"

#define	STACKSIZ	100

#ifdef __STDC__
static void addtomnttab(struct mnttab *);
static void rmfrommnttab(char *);
static void lockmnttab(void);
static void unlockmnttab(void);
#else
static void addtomnttab();
static void rmfrommnttab();
static void lockmnttab();
static void unlockmnttab();
#endif

/*
 * function: mount_fs()
 *
 * arguments:	special - block special node or directory to be mounted
 *		mountp - mount point
 *		fstype - [optional] file system type
 *
 * return value: 0 on success, -1 for failure
 *
 * Build a mnttab entry and mount the filesystem.  If file system type is
 * unspecified, we go through all the possible filesystem types to be
 * mounted until we find one that works or exhaust the possibilities.
 * Note that this mode does not allow you to check for specific error
 * conditions, making it nearly useless.
 */
mount_fs(special, mountp, fstype)
	char	*special;
	char	*mountp;
	char	*fstype;
{
	struct mnttab mnt;		/* monttab entry struct */
	char	tbuf[20];		/* buffer for time string */
	char	buf[FSTYPSZ];		/* a buffer for the filesystem type */
	int	flags;			/* flags for the mount */
	int	fstypes;		/* number of filesystem types */
	int	i, m;

	/*
	 * set flags for both mount(2) call
	 * and putting in the mount table
	 */
	flags = MS_FSS | MS_RDONLY;
	mnt.mnt_mntopts = MNTOPT_RO;

	/*
	 * set device, mountpoint and time for mnttab
	 */
	mnt.mnt_special = special;
	mnt.mnt_mountp = mountp;
	(void) sprintf(tbuf, "%ld", time(0L));
	mnt.mnt_time = tbuf;

	if (fstype == (char *)0) {
		/*
		 * get the number of filesystem types
		 * configured into this system
		 */
		fstypes = sysfs(GETNFSTYP);

		/*
		 * run through all possible file system types
		 * until the mount works or we're out of types
		 */
		for (i = 0; i < fstypes; i++) {
			m = mount(special, mountp, flags, i);
			if (m == 0)
				break;
		}
		/*
		 * get the string for the filesystem
		 * type and put it in mnttab
		 */
		(void) sysfs(GETFSTYP, i, buf);
		fstype = buf;
	} else {
		/*
		 * Use argument file system type
		 */
		i = sysfs(GETFSIND, fstype);
		if (i < 0) {
			(void) sprintf(buf, gettext(
		    "PANIC:  cannot get index of %s file system type\n"),
				fstype);
			die(buf);
		}
		m = mount(special, mountp, flags, i);
	}

	if (m < 0)
		return (-1);

	mnt.mnt_fstype = fstype;

	/*
	 * add the new entry to the mount table
	 */
	addtomnttab(&mnt);
	return (0);
}

umount_fs(mountp)
	char	*mountp;
{
	int	status;

	status = umount(mountp);
	if (status == 0 || errno == EINVAL)
		rmfrommnttab(mountp);	/* remove from mnttab */
	return (status);
}

static void
rmfrommnttab(mountp)
	char *mountp;
{
	FILE *mounted, *newmnt;		/* old and new mnttab files */
	struct mnttab mnt;		/* struct containing mntab entry */
	int	errs = 0;

	lockmnttab();			/* lock old mnttab */
	/*
	 * Open old mnttab for reading
	 */
	mounted = fopen(MNTTAB, "r");
	if (mounted != (FILE *)0) {
		/*
		 * Open new mnttab for writing
		 */
		newmnt = fopen(MNTTAB_NEW, "w");
		if (newmnt != (FILE *)0) {
			while (getmntent(mounted, &mnt) != -1) {
				/*
				 * If not the entry we're deleting,
				 * append the entry to the new mnttab.
				 */
				if (strcmp(mountp, mnt.mnt_mountp) != 0)
					if (putmntent(newmnt, &mnt) == EOF)
						errs = 1;
			}
			if (fclose(newmnt) == EOF)
				errs = 1;
		}
		(void) fclose(mounted);
		if (errs == 0)
			(void) rename(MNTTAB_NEW, MNTTAB);
	}
	unlockmnttab();			/* unlock mnttab */
}

/*
 * function: addtomnttab()
 *
 * argument: mnt - mounttab entry
 *
 * returns: nothing
 *
 * add the specified mnttab entry to the system mnttab
 */
static void
addtomnttab(mnt)
	struct mnttab *mnt;
{
	FILE *mnted;

	lockmnttab();
	/*
	 * Open mount tab. Failure isn't nice,
	 * but we can still work
	 */
	mnted = fopen(MNTTAB, "a+");
	if (mnted != (FILE *)0) {
		/*
		 * append the new entry to mnttab
		 */
		(void) putmntent(mnted, mnt);
		(void) fclose(mnted);
	}
	unlockmnttab();
}

static int	lockfile;		/* fd of mnttab lock file */
static int	mnttab_locked;		/* lock status */

static void
#ifdef __STDC__
lockmnttab(void)
#else
lockmnttab()
#endif
{
	if (mnttab_locked)
		die(gettext(
		    "PANIC:  lockmnttab called while mnttab locked!\n"));

	lockfile = creat(LOCKFILE, 0600);
	if (lockfile < 0)
		/*
		 * Use syslog instead?
		 */
		(void) fprintf(stderr, gettext(
		    "Warning:  cannot create temp file <%s>\n"),
			LOCKFILE);
	else if (lockf(lockfile, F_LOCK, 0L) < 0)
		/*
		 * Use syslog instead?
		 */
		(void) fprintf(stderr, gettext(
		    "Warning:  cannot lock temp file <%s>\n"),
			LOCKFILE);
	else
		mnttab_locked = 1;	/* mark locked */
}

static void
#ifdef __STDC__
unlockmnttab(void)
#else
unlockmnttab()
#endif
{
	if (mnttab_locked) {
		if (lockf(lockfile, F_ULOCK, 0L) < 0)
			/*
			 * Use syslog instead?
			 */
			(void) fprintf(stderr, gettext(
			    "warning: cannot unlock temp file <%s>\n"),
				LOCKFILE);
		mnttab_locked = 0;	/* mark unlocked */
	}
}

/*
 * Export a file system ro to the world
 * TODO:  export to only a set of clients
 *
 * 1) Find out if file system is already shared;
 *	if it is, we're done. (TODO)
 * 2) Share the file system (system(share)).
 *	Keep track of the fact we started initiated the sharing.
 * 3) Determine if nfsd is running.  If not, start some.
 *	Keep track of the fact we started nfsd.
 * 4) Determine if mountd is running.  If not, start it.
 *	Keep track of the fact we started mountd.
 *
 * Returns:
 *	-1:	couldn't share file system
 *	0:	file system already shared (caller must generate next event)
 *	1:	file system now shared, next event generated when share
 *			command exits
 *
 */
static int	started_nfsd;	/* so we can kill any nfsd's we start */
static int	started_mountd;	/* so we can kill any mountd's we start */
static int	shared;		/* so we can unshare spool dir when done */

share_fs(fsname)
	char	*fsname;
{
	char	cmd[BUFSIZ];
	int	status;
	pid_t	pid;

	if (shared)
		return (0);

	msg(Termscreen, 1, gettext("Exporting package spool directory\n"));

	(void) sprintf(cmd,
	    "%s -F nfs -o ro -d \"%s[%lu]:  pkg spool directory\" %s %s",
		SHARECMD, progname, (u_long)getpid(), fsname, fsname);
#ifdef DEMO
	msg(Termscreen, 1, "%s\n", cmd);
#else
	status = run_cmd(cmd, complete_share_event, 0);
	if (status < 0) {
		msg(Termscreen, 1, gettext(
		    "Cannot share file system `%s' (%s)\n"),
			fsname, strerror(errno));
		return (status);
	}
#endif
	shared = 1;

	if (proc_walk(proc_running, "nfsd") == 0) {
#ifdef DEMO
		msg(Termscreen, 1, "/usr/lib/nfs/nfsd -a 8\n");
#else
		pid = fork();
		if (pid > 0)
			started_nfsd = 1;
		else if (pid < 0)
			msg(Termscreen, 1, gettext(
			    "Cannot start /usr/lib/nfs/nfsd:  %s\n"),
				strerror(errno));
		else {
			execl("/usr/lib/nfs/nfsd", "nfsd", "-a", "8", 0);
			exit(-1);
		}
#endif
	}

	if (proc_walk(proc_running, "mountd") == 0) {
#ifdef DEMO
		msg(Termscreen, 1, "/usr/lib/nfs/mountd\n");
#else
		pid = fork();
		if (pid > 0)
			started_mountd = 1;
		else if (pid < 0)
			msg(Termscreen, 1, gettext(
			    "Cannot start /usr/lib/nfs/mountd:  %s\n"),
				strerror(errno));
		else {
			execl("/usr/lib/nfs/mountd", "mountd", 0);
			exit(-1);
		}
#endif
	}

	return (shared);
}

/*
 * Make a shared file system private to our
 * machine again.
 *
 * 1) If we didn't share the file system,
 *	we're done.
 * 2) Unshare the file system.
 * 3) If we started nfsd, kill all nfsd's.
 * 4) If we started mount, kill mountd.
 *
 */
unshare_fs(fsname)
	char	*fsname;
{
	char	cmd[BUFSIZ];
	int	status;

	if (!shared || fsname == (char *)0)
		return (0);

	(void) sprintf(cmd, "%s -F nfs %s", UNSHARECMD, fsname);
#ifdef DEMO
	msg(Termscreen, 1, "%s\n", cmd);
#else
	status = run_cmd(cmd, 0, 0);
	if (status < 0) {
		msg(Termscreen, 1, gettext(
		    "Cannot unshare file system `%s' (%s)\n"),
			fsname, strerror(errno));
		return (-1);
	} else if (WEXITSTATUS(status) != 0) {
		msg(Termscreen, 1, gettext(
		    "Cannot unshare file system `%s' (status %d)\n"),
			fsname, WEXITSTATUS(status));
		return (-1);
	}
#endif
	shared = 0;

	if (started_nfsd) {
#ifndef DEMO
		(void) proc_walk(proc_kill, "nfsd");
#endif
		started_nfsd = 0;
	}

	if (started_mountd) {
#ifndef DEMO
		(void) proc_walk(proc_kill, "mountd");
#endif
		started_mountd = 0;
	}
	return (0);
}

/*
 * Remotely mount a file system.  Uses
 * /tmp_mnt/nfs/<host>.swm_pkg as the
 * remote mount point.
 *
 * 1) See if it's already mounted, if so, return
 * 2) Create the mount point
 * 3) Mount the file system
 */
rmount_fs(fsname)
	char	*fsname;
{
	Hostlist *hlp;
	static char	dircmd[MAXHOSTNAMELEN+32];
	static char	mntcmd[BUFSIZ];
	static char	rmntdir[MAXPATHLEN];
	static int doinit = 1;

	if (doinit) {
		(void) sprintf(rmntdir,
			"%s/%s.swm_pkg", get_rmntdir(), thishost);
		(void) sprintf(dircmd,
		    "/bin/rmdir %s >/dev/null 2>&1; /bin/mkdir -p %s",
			rmntdir, rmntdir);
		(void) sprintf(mntcmd, "/sbin/mount -F nfs -o ro %s:%s %s",
			thishost, fsname, rmntdir);
		doinit = 0;
	}

	for (hlp = hostlist.h_next; hlp != &hostlist; hlp = hlp->h_next) {
		/*
		 * Mount spool file system if host is selected,
		 * has its own file system(s), and we hasn't
		 * mounted the spool f/s yet.
		 */
		if ((hlp->h_status & HOST_SELECTED) &&
		    (hlp->h_status & HOST_LOCAL) == 0 &&
		    (hlp->h_status & HOST_MOUNTED) == 0) {
			msg(Termscreen, 1, gettext(
			    "Mounting package spool directory on host `%s'\n"),
				hlp->h_name);
#ifndef DEMO
			if (host_run_cmd(hlp, dircmd)) {
				msg(Termscreen, 1, gettext(
	"Cannot install software on host `%s' because the package spool\n\
directory mount point `%s' cannot be created.\n"),
					hlp->h_name, rmntdir);
				continue;
			}
			if (host_run_cmd(hlp, mntcmd)) {
				msg(Termscreen, 1, gettext(
		"Cannot install software on host `%s' because the\n\
package spool directory `%s' cannot be mounted.\n"),
					hlp->h_name, rmntdir);
				continue;
			}
#endif
			hlp->h_status |= HOST_MOUNTED;
		}
	}
	return (0);
}

/*
 * Remotely unmount a file system.
 *
 * 1) Unmount the file system
 * 2) Remove the remote mount point
 * 3) Unshare the file system
 */
rumount_fs(fsname)
	char	*fsname;
{
	Hostlist *hlp;
	char	dircmd[MAXHOSTNAMELEN+32];
	char	mntcmd[BUFSIZ];
	char	rmntdir[MAXPATHLEN];

	if (fsname == (char *)0)
		return (0);

	(void) sprintf(rmntdir, "%s/%s.swm_pkg", get_rmntdir(), thishost);
	(void) sprintf(dircmd, "/bin/rmdir %s", rmntdir);
	(void) sprintf(mntcmd, "/sbin/umount %s", rmntdir);

	for (hlp = hostlist.h_next; hlp != &hostlist; hlp = hlp->h_next) {
		/*
		 * Unmount spool file system if host has it
		 * mounted and has its own file system(s).
		 */
		if ((hlp->h_status & HOST_MOUNTED) &&
		    (hlp->h_status & HOST_LOCAL) == 0) {
			msg(Termscreen, 1, gettext(
		    "Unmounting package spool directory on host `%s'\n"),
				hlp->h_name);
#ifndef DEMO
			if (host_run_cmd(hlp, mntcmd)) {
				msg(Termscreen, 1, gettext(
		    "Warning:  cannot unmount package spool directory\n\
`%s' on host `%s'.\n"),
					rmntdir, hlp->h_name);
				continue;
			}
			if (host_run_cmd(hlp, dircmd)) {
				msg(Termscreen, 1, gettext(
		"Warning:  cannot remove package spool directory mount point\n\
`%s' on host `%s'.\n"),
					rmntdir, hlp->h_name);
				continue;
			}
#endif
			hlp->h_status &= ~HOST_MOUNTED;
		}
	}
	return (0);
}
