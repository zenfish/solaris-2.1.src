/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/


#ident	"@(#)auto_main.c	1.12	92/07/14 SMI"	/* SVr4.0 1.6	*/

/*
 * +++++++++++++++++++++++++++++++++++++++++++++++++++++++++
 *	PROPRIETARY NOTICE (Combined)
 *
 * This source code is unpublished proprietary information
 * constituting, or derived under license from AT&T's UNIX(r) System V.
 * In addition, portions of such source code were derived from Berkeley
 * 4.3 BSD under license from the Regents of the University of
 * California.
 *
 *
 *
 *     Copyright Notice 
 * 
 * Notice of copyright on this source code product does not indicate 
 * publication.
 *
 *  (c) 1986,1987,1988.1989  Sun Microsystems, Inc
 *  (c) 1983,1984,1985,1986,1987,1988,1989  AT&T.
 *            All rights reserved.
 *
 */
#include <stdio.h>
#include <unistd.h>
#include <ctype.h>
#include <syslog.h>
#include <errno.h>
#include <string.h>
#include <rpc/rpc.h>
#include <sys/param.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <rpcsvc/nfs_prot.h>
#include <netinet/in.h>
#include <sys/mnttab.h>
#include <sys/mntent.h>
#include <sys/mount.h>
#include <netdb.h>
#include <sys/signal.h>
#include <sys/file.h>
#include <sys/select.h>
#include <setjmp.h>
#include <nfs/nfs_clnt.h>
#include <netconfig.h>
#include <locale.h>

#define NFSCLIENT
typedef nfs_fh fhandle_t;
#include <nfs/mount.h>

#include "automount.h"

extern errno;

void catch();
void set_timeout();
struct netconfig *loopback_trans();
void getmapbyname();

#define	MAXDIRS	10
#define DEFAULT_MASTER_MAP "auto_master"

int maxwait = 60;
int mount_timeout = 30;
int max_link_time = 5*60;
char str_arch[32];
char str_cpu[32];
dev_t tmpdev;
int verbose, syntaxok;
dev_t tmpdev;
struct mntlist *current_mounts;
struct mntlist *mkmntlist();
void stack_op();
void nis_setup();

main(argc, argv)
	int argc;
	char *argv[];
{
	SVCXPRT *xprt;
	extern void nfs_program_2();
	extern void read_mnttab();
	extern void check_mnttab();
	struct netconfig *nconf;
	struct nfs_args args;
	struct autodir *dir, *dir_next;
	int pid;
	int bad;
	int command_line_maps = 0;
	int master_map_not_specified = 0;
	char *master_map = NULL;
	struct stat sb;
	struct knetconfig knconf;
	extern int trace;
	char pidbuf[64];
	struct stat stbuf;
	int timeo;

	(void)setlocale(LC_ALL, "");

#if !defined(TEXT_DOMAIN)
#define TEXT_DOMAIN "SYS_TEST"
#endif
	(void) textdomain(TEXT_DOMAIN);

	if (geteuid() != 0) {
		fprintf(stderr, gettext("Must be root to use automount\n"));
		exit(1);
	}

	argc--;
	argv++;

	openlog("automount", LOG_PID | LOG_NOWAIT | LOG_CONS, LOG_DAEMON);
	(void) umask(0);
	(void) setbuf(stdout, (char *)NULL);
	(void) gethostname(self, sizeof self);
	(void) strcpy(tmpdir, "/tmp_mnt");
	(void) ns_setup();
	syntaxok = 1;	/* OK to log map syntax errs to console */

	while (argc && argv[0][0] == '-') switch (argv[0][1]) {
	case 'n':
		nomounts++;
		argc--;
		argv++;
		break;
	case 'f':
		if ((argc < 2) || (argv[1][0] == '-')) {
			(void) fprintf(stderr,gettext("Bad Master file name\n"));
			usage();
		}
		master_map = argv[1];
		argc -= 2;
		argv += 2;
		break;
	case 'M':
		if ((argc < 2) || (argv[1][0] != '/')) {
			(void) fprintf(stderr,gettext("Bad Mount Directory\n"));
			usage ();
		}
		(void) strcpy(tmpdir, argv[1]);
		argc -= 2;
		argv += 2;
		break;
	case 't':	/* timeout */
		if (argc < 2) {
			(void) fprintf(stderr, gettext("Bad timeout value\n"));
			usage();
		}
		if (argv[0][2]) {
			set_timeout(argv[0][2], atoi(argv[1]));
		} else {
			char *s;

			for (s = strtok(argv[1], ","); s;
				s = strtok(NULL, ",")) {
				if (*(s+1) != '=') {
					(void) fprintf(stderr,
						gettext("Bad timeout value\n"));
					usage();
				}
				set_timeout(*s, atoi(s+2));
			}
		}
		argc -= 2;
		argv += 2;
		break;

	case 'T':
		trace++;
		argc--;
		argv++;
		break;

	case 'D':
		if (argv[0][2])
			(void) putenv(&argv[0][2]);
		else {
			if (argc < 2) {
			        (void) fprintf(stderr,
				gettext("Bad Automount environ assignment\n"));
				usage();
			} else {
			
				(void) putenv(argv[1]);
				argc--;
				argv++;
			}
		}
		argc--;
		argv++;
		break;

	case 'v':
		verbose++;
		argc--;
		argv++;
		break;

	default:
		usage();
	}

	read_mnttab();
	current_mounts = mkmntlist();
	if (current_mounts == NULL) {
		(void) fprintf(stderr,
			"Couldn't establish current mounts\n");
		exit (1);
	}

	/*
	 * Get mountpoints and maps off the command line
	 */
	
	stack_op(INIT, NULL);
	while (argc >= 2) {
		command_line_maps = 1;
		if (argv[0][0] != '/') {
			(void) fprintf(stderr,
			        gettext("Directory must be full path name\n"));
			usage ();
		} else {
			if (argc >= 3 && argv[2][0] == '-') {
				dirinit(argv[0], argv[1], argv[2]+1, 0);
				argc -= 3;
				argv += 3;
			} else {
				dirinit(argv[0], argv[1], "rw", 0);
				argc -= 2;
				argv += 2;
			}
		}
	}

	if (argc)
		usage();

	if (getenv("ARCH") == NULL) {
		char buf[16], str[32];
		int len;
		FILE *f;

		if ((f = popen("/usr/kvm/arch", "r")) != NULL) {
			(void) fgets(buf, 16, f);
			(void) pclose(f);
			if (len = strlen(buf))
				buf[len - 1] = '\0';
			(void) sprintf(str_arch, "ARCH=%s", buf);
			(void) putenv(str_arch);
		}
	}
	if (getenv("CPU") == NULL) {
		char buf[16], str[32];
		int len;
		FILE *f;

		if ((f = popen("uname -p", "r")) != NULL) {
			(void) fgets(buf, 16, f);
			(void) pclose(f);
			if (len = strlen(buf))
				buf[len - 1] = '\0';
			(void) sprintf(str_cpu, "CPU=%s", buf);
			(void) putenv(str_cpu);
		}
	}
	

	if ((master_map == NULL) && (!command_line_maps)) {
		master_map_not_specified = 1;
		master_map = strdup(DEFAULT_MASTER_MAP);
	}		
	stack_op(ERASE, NULL);
	if (master_map != NULL)
		/* the third parameter is for type of map.
		 * 0 = master map, 1 = direct map
		 */
		(void) getmapbyname(master_map, "rw", 0);

	if (master_map_not_specified && master_map)
		free(master_map);


	__nis_reset_state();
	
	/*
	 * Free the current mount list - don't need it anymore 
	 */
	freemntlist(current_mounts);

	/*
	 * Remove -null map entries
	 */
	for (dir = HEAD(struct autodir, dir_q); dir; dir = dir_next) {
	    	dir_next = NEXT(struct autodir, dir);
		if (strcmp(dir->dir_map, "-null") == 0) {
			REMQUE(dir_q, dir);
		}
	}
	if (HEAD(struct autodir, dir_q) == NULL)   /* any maps ? */
		exit(1);

	nconf = loopback_trans();
	if (nconf == (struct netconfig *) NULL) {
		syslog(LOG_ERR, "no tpi_clts loopback transport available");
		exit(1);
	}
	xprt = svc_tli_create(RPC_ANYFD, nconf, (struct t_bind *) NULL, 0, 0);
	if (xprt == (SVCXPRT *) NULL) {
		syslog(LOG_ERR, "Cannot create server handle");
		exit(1);
	}
	if (!svc_reg(xprt, NFS_PROGRAM, NFS_VERSION, nfs_program_2,
		(struct netconfig *)0)) {
		syslog(LOG_ERR, "Could not register service");
		exit(1);
	}
	if (mkdir_r(tmpdir) < 0) {
		syslog(LOG_ERR, "couldn't create %s: %m", tmpdir);
		exit(1);
	}
	if (stat(tmpdir, &stbuf) < 0) {
		syslog(LOG_ERR, "couldn't stat %s: %m", tmpdir);
		exit(1);
	}
	tmpdev = stbuf.st_dev;

	/*
	 *  Fork the automount daemon here
	 */
	switch (pid = fork()) {
	case -1:
		syslog(LOG_ERR, "Cannot fork: %m");
		exit(1);
	case 0:
		/* child */
		(void) setsid();
		signal(SIGTERM, catch);
		signal(SIGHUP,  check_mnttab);
		signal(SIGCHLD, SIG_IGN); /* no zombies */
		auto_run();
		syslog(LOG_ERR, "svc_run returned");
		exit(1);
	}

	/* parent */
	args.flags = NFSMNT_INT + NFSMNT_TIMEO +
		     NFSMNT_HOSTNAME + NFSMNT_RETRANS;
	args.addr = &xprt->xp_ltaddr;

	if (stat(nconf->nc_device, &sb) < 0) {
		syslog(LOG_ERR, "Couldn't stat %s", nconf->nc_device);
		exit(1);
	}
	knconf.knc_semantics = nconf->nc_semantics;
	knconf.knc_protofmly = nconf->nc_protofmly;
	knconf.knc_proto = nconf->nc_proto;
	knconf.knc_rdev = sb.st_rdev;
	args.flags |= NFSMNT_KNCONF;
	args.knconf = &knconf;

	args.timeo = (mount_timeout + 5) * 10;
	args.retrans = 5;
	bad = 1;
	/*
	 * Mount the daemon at its mount points.
	 * Start at the end of the list because that's
	 * the first on the command line.
	 */
	for (dir = TAIL(struct autodir, dir_q); dir;
	    dir = PREV(struct autodir, dir)) {
		(void) sprintf(pidbuf, "(pid%d@%s)", pid, dir->dir_name);
		if (strlen(pidbuf) >= (size_t) HOSTNAMESZ-1)
			(void) strcpy(&pidbuf[HOSTNAMESZ-3], "..");
		args.hostname = pidbuf;
		args.fh = (caddr_t)&dir->dir_vnode.vn_fh; 

		if (mount("", dir->dir_name, MS_RDONLY | MS_DATA, MNTTYPE_NFS, 
				&args, sizeof(args)) < 0) {
			syslog(LOG_ERR, "Can't mount %s: %m", dir->dir_name);
			bad++;
		} else {
			domnttab(pid, dir);
			bad = 0;
		}
	}
	if (bad)
		(void) kill(pid, SIGKILL);
	exit(bad);
	/*NOTREACHED*/
}

void
set_timeout(letter, t)
	char letter ; int t;
{
	if (t <= 1) {
		(void) fprintf(stderr, gettext("Bad timeout value\n"));
		usage();
	}
	switch (letter) {
	case 'm':
		mount_timeout = t;
		break;
	case 'l':
		max_link_time = t;
		break;
	case 'w':
		maxwait = t;
		break;
	default:
		(void) fprintf(stderr, gettext("automount: bad timeout switch\n"));
		usage();
		break;
	}
}

/*
 * Get a netconfig entry for loopback transport
 */
struct netconfig *
loopback_trans()
{
	struct netconfig *nconf;
	struct netconfig *getnetconfig();
	struct netconfig *getnetconfigent();
	NCONF_HANDLE *nc;

	nc = setnetconfig();
	if (nc == NULL)
		return (NULL);

	while (nconf = getnetconfig(nc)) {
		if (nconf->nc_flag & NC_VISIBLE &&
		    nconf->nc_semantics == NC_TPI_CLTS &&
		    strcmp(nconf->nc_protofmly, NC_LOOPBACK) == 0) {
			nconf = getnetconfigent(nconf->nc_netid);
			break;
		}
	}

	endnetconfig(nc);
	return (nconf);
}

#define TIME_MAX 16

domnttab(pid, dir)
	int pid;
	struct autodir *dir;
{
	FILE *f;
	struct mnttab mnt;
	struct stat st;
	char fsname[64];
	char mntopts[100];
	char buf[16];
	char tbuf[TIME_MAX];

	f = fopen(MNTTAB, "a");
	if (f == NULL) {
		syslog(LOG_ERR, "Can't update %s", MNTTAB);
		return;
	}

	if (lockf(fileno(f), F_LOCK, 0L) < 0) {
		syslog(LOG_ERR, "cannot lock %s: %m", MNTTAB);
		(void) fclose(f);
		return;
	}

	(void) sprintf(fsname, "%s:(pid%d)", self, pid);
	mnt.mnt_special = fsname;
	mnt.mnt_mountp  = dir->dir_name;
	mnt.mnt_fstype  = MNTTYPE_NFS;
	(void) sprintf(mntopts, "ro,ignore,map=%s,%s",
		dir->dir_map, 
		dir->dir_vnode.vn_type == VN_LINK ? "direct" : "indirect");
	if (lstat(dir->dir_name, &st) == 0) {
		(void) sprintf(buf, ",%s=%x", MNTOPT_DEV, st.st_dev);
		(void) strcat(mntopts, buf);
	}
	mnt.mnt_mntopts = mntopts;
	(void) sprintf(tbuf, "%ld", time(0L));
	mnt.mnt_time = tbuf;

	(void) fseek(f, 0L, 2); /* guarantee at EOF */
	putmntent(f, &mnt);

	(void) fclose(f);
}

jmp_buf jmp_env;

void
catch()
{
	longjmp(jmp_env, 1);
}

void
windup()
{
	struct autodir *dir;
	int child;
	struct filsys *fs, *fs_next;
	struct stat stbuf;
	struct fattr *fa;

	/*
	 *  The automounter has received a SIGTERM.
	 *  Here it forks a child to carry on servicing
	 *  its mount points in order that those
	 *  mount points can be unmounted.  The child
	 *  checks for symlink mount points and changes them
	 *  into directories to prevent the unmount system
	 *  call from following them.
	 */
	if ((child = fork()) == 0) {
		for (dir = HEAD(struct autodir, dir_q); dir;
	   	 dir = NEXT(struct autodir, dir)) {
			if (dir->dir_vnode.vn_type != VN_LINK)
				continue;
	
			dir->dir_vnode.vn_type = VN_DIR;
			fa = &dir->dir_vnode.vn_fattr;
			fa->type = NFDIR;
			fa->mode = NFSMODE_DIR + 0555;
		}
		return;
	}
	for (dir = HEAD(struct autodir, dir_q); dir;
	    dir = NEXT(struct autodir, dir)) {

		/*  This lstat is a kludge to force the kernel
		 *  to flush the attr cache.  If it was a direct
		 *  mount point (symlink) the kernel needs to
		 *  do a getattr to find out that it has changed
		 *  back into a directory.
		 */
		if (lstat(dir->dir_name, &stbuf) < 0) {
			syslog(LOG_ERR, "lstat %s: %m", dir->dir_name);
		}

		if (umount(dir->dir_name) < 0) {
			if (errno != EBUSY)
				syslog(LOG_ERR, "umount %s: %m", dir->dir_name);
		} else {
			if (dir->dir_remove)
				safe_rmdir(dir->dir_name);
			clean_mnttab(dir->dir_name, 0);
		}
	}
	(void) kill (child, SIGKILL);
	for (fs = HEAD(struct filsys, fs_q); fs; fs = fs_next) {
		fs_next = NEXT(struct filsys, fs);
		if (fs->fs_mine && fs == fs->fs_rootfs) {
			if (do_unmount(fs))
				fs_next = HEAD(struct filsys, fs_q);
		}
	}
	syslog(LOG_ERR, "exiting");
	exit(0);
}

auto_run()
{
	int read_fds, n;
	time_t time();
	long last;
	struct timeval tv;

	last = time((long *)0);
	tv.tv_sec = maxwait;
	tv.tv_usec = 0;

	if (setjmp(jmp_env)) { /* longjump from SIGTERM catch */
		windup();
	}

	for (;;) {
		read_fds = svc_fds;
		n = select(32, (fd_set *) &read_fds, (fd_set *)0,
			   (fd_set *)0, &tv);
		time_now = time((long *)0);
		if (n)
			svc_getreq(read_fds);
		if (time_now >= last + maxwait) {
			last = time_now;
			do_timeouts();
		}
	}
}

usage()
{
	fprintf(stderr, gettext("Usage: automount\n"
				"\t[-n]\t\t(no mounts)\n"
				"\t[-T]\t\t(trace nfs requests)\n"
				"\t[-v]\t\t(verbose error msgs)\n"
				"\t[-t subopts]"
				"\t([l mount duration]"
				"[,m attempt interval][,w unmount interval])\n"
				"\t[-M dir]\t(temporary mount dir)\n"
				"\t[-D n=s]\t(define env variable)\n"
				"\t[-f file]\t(get mntpnts from file)\n"
				"\t[ dir map [-mntopts] ] ...\n"));
	exit(1);
}
