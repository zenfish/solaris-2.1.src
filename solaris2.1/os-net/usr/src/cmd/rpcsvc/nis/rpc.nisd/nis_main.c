#ifndef LINT
static char SCCSID[] = "@(#)nis_main.c	1.15	92/05/12 SMI";
#endif
/* Ported from 
 *	"@(#)nis_main.c 1.44 91/03/18 Copyr 1990 Sun Micro";
 *
 * nis_main.c
 *
 *	Copyright (c) 1991, 1992 Sun Microsystems Inc
 *	All rights reserved.
 *
 * This is the main() module for the nis service. It is compiled separately
 * so that the service can parse certain options and initialize the database
 * before starting up.
 */

#include <stdio.h>
#include <rpc/rpc.h>
#include <syslog.h>
#include <signal.h>
#include <time.h>
#ifndef TDRPC
#include <wait.h>
#else
#include <sys/wait.h>
#include <sys/fcntl.h>
#endif
#include <sys/types.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/errno.h>
#include <rpcsvc/nis.h>
#include "nis_svc.h"
#include "nis_proc.h"

#define YPPROG 100004L
#define YPVERS 2L

#ifdef MEM_DEBUG
extern void init_malloc();
extern void xdump();
#endif

FILE	*cons = NULL;

int _rpcsvcdirty;
int children 	= 0;	/* Current forked children 		*/
pid_t master_pid = 0;		/* Master PROCESS id */
int max_children 	= 128;  /* Very large number 			*/
int secure_level 	= 2;	/* Security level 2 = max supported  	*/
int need_checkpoint	= 0;	/* The log is "dirty"			*/
int force_checkpoint	= 0;	/* Set when we wish to force a c.p. op	*/
int readonly		= 0;	/* When true the service is "read only" */
int readonly_pid	= 0;	/* Our child who is watching out for us.*/
int hup_received	= 0;	/* To tell us when to exit 		*/
int auth_verbose	= 0;	/* Messages on auth info	        */
extern unsigned long __maxloglen; /* maximum transaction log size */
struct timeval 		start_time; /* Time service started running.	*/
#ifdef DEBUG
int debug		= 1;
#else
int debug		= 0;
#endif
#define MAXRAGS 1024
cleanup	*looseends = NULL,	/* Things that need cleaning up		*/
	rags[MAXRAGS],		/* pointers to them			*/
	*free_rags = NULL;	/* Available structs			*/
struct upd_log	*nis_log;	/* Pointer to the mmap'd log.   	*/
extern int errno; 		/* for the reap() function below 	*/
extern char *sys_errlist[]; 	/* Error strings 			*/
extern cp_result *do_checkpoint();
extern void nis_prog_svc();
extern void ypprog_svc();

extern int optind, opterr;
extern char *optarg;

/*
 * Global state variables, these variables contain information about the
 * state of the server. 
 */
int verbose = 0;		/* Verbose mode, LOG_INFO messages are 	*/
				/* generated for most functions.	*/
int root_server = 0;		/* TRUE if this server is a root server	*/
int static_root = 0;		/* TRUE if the network is partitioned.	*/
NIS_HASH_TABLE ping_list;	/* List of directory names that need to */
				/* be notified of updates		*/
int	ping_pid = 0;		/* Pinger pid for pinger process	*/
NIS_HASH_TABLE upd_list;	/* List of directory names that have    */
				/* pending updates 			*/
u_long cp_time = 0;		/* Time of last checkpoint		*/
extern struct checkpoint *cpl;	/* List of tables that need to be 	*/
				/* checkpointed, NULL means we're fine  */
static void
reap(proc)
	int	proc;
{
	int	lerr;
	int	pid;
	int	status;

	lerr = errno; /* Save it */
	pid = waitpid(-1, &status, WNOHANG);
	if (pid != -1) {
		/* See if it was the resyncing replica process */
		if (pid == readonly_pid) {
			readonly_pid = 0;
			readonly = 0;
		}
		else if (pid == ping_pid)
			ping_pid = 0;
		children--; /* One less child process */
	}
	errno = lerr;
	signal(SIGCHLD, reap);
	return;
}

static void
timetodie(proc)
	int	proc;
{
	int lerr;

	lerr = errno;
	hup_received = 1;
	return;
}

void
check_updaters()
{
	ping_item	*pp, *nxt;
	int		pid;
	u_long		lu;

	/*
	 * Replication management :
	 * 	Part 1. Check to see that we need to resync,
	 *		haven't spawned to many children/threads,
	 *		and haven't already got a readonly listener.
	 *		If any are true, return to main loop.
	 */
	if ((children >= max_children) || (upd_list.first == NULL) || 
	    (readonly != 0)) {
		return;
	}

	/*
	 * Part 2. Start up a read only listener process to handle
	 *	   lookup requests while we're updating the real databases.
	 */
	pid = fork();
	if (pid == -1) {
		syslog(LOG_ERR, "rpc.nisd: Unable to fork readonly process.");
		return;
	} else if (pid == 0) {
		if (cons)
			fprintf(cons, 
			    "readonly process spawned in check_updaters()\n");
		if (verbose)
			syslog(LOG_INFO, "rpc.nisd: readonly process spawned.");
		readonly = 1;
		/* these are the number of children we can spawn for callback */
		max_children = max_children - children;
		if (max_children <= 0)
			max_children = 1;
		children = 0;
		signal(SIGHUP, timetodie);
		/* now in child and in readonly mode */
		return;
	}
	
	/*
	 * Part 3. The parent process begins to resync each directory on the
	 * 	   update list.
	 */
	children++;

	if (cons)
		fprintf(cons, "check_updaters : starting resync\n");
	if (verbose)
		syslog(LOG_INFO, "check_updaters: Starting resync.");
	pp = (ping_item *)(upd_list.first);
	for (pp = (ping_item *)(upd_list.first); pp; pp = nxt) {
		nxt = (ping_item *)(pp->item.nxt_item);
		lu = last_update(pp->item.name);
		if (cons) 
			fprintf(cons, "c_u : update %s\n", pp->item.name);
		if ((pp->mtime > lu) && replica_update(pp)) {
			(void) nis_remove_item(pp->item.name, &upd_list);
			XFREE(pp->item.name);
			if (pp->obj)
				nis_destroy_object(pp->obj);
			XFREE(pp);
		} else if (pp->mtime <= lu) {
			(void) nis_remove_item(pp->item.name, &upd_list);
			XFREE(pp->item.name);
			if (pp->obj)
				nis_destroy_object(pp->obj);
			XFREE(pp);
		} else {
			if (cons)
				fprintf(cons,"check_updaters: UNABLE TO UPDATE.\n");
			syslog(LOG_WARNING, 
				"check_updaters: unable to resync %s", 
								pp->item.name);
		}
	}

	/* We're done now so tell the child to exit */
	kill(pid, SIGHUP);
	return;
}

void
check_pingers()
{
	ping_item	*pp, *nxt;
	int		pid;
	struct timeval	ctime;

	if (ping_list.first == NULL)
		return;

	gettimeofday(&ctime, 0);
	if (cons)
		fprintf(cons,"check_pingers : \n");
	for (pp = (ping_item *)ping_list.first; pp; pp = nxt) {
		/* save next pointer in case we remove it */
		nxt = (ping_item *)(pp->item.nxt_item);
		if ((pp->mtime + 120) >= ctime.tv_sec)
			continue;
		if (children >= max_children)
			continue;
		if (cons)
			fprintf(cons, "c_p: ping %s\n", pp->item.name);
		if (ping_replicas(pp)) {
			children++;
			if (pp->obj)
				nis_destroy_object(pp->obj);
			nis_remove_item(pp->item.name, &ping_list);
			XFREE(pp->item.name);
			XFREE(pp);
		}
	}
	return;
}

/*
 * actual_main()
 *
 * This main function is called by the C++ wrapper main function. It is a bug
 * in our C++ compilation system that if you want to link with a library that
 * has C++ objects in it (like libnisdb) then you have to have a C++ main
 * and _not_ a C main.
 */
actual_main(argc, argv)
	int	argc;
	char	*argv[];
{
	SVCXPRT 		*transp;
	int			status = 0, i;
	short			port;
	char			*table;
	nis_fn_result		*fnr;
	nis_object		*obj;
	char			buf[80];
	struct stat 		s;
	char			c, *dict = NULL;
	struct timeval 		cp_time;
	cp_result		*res;
	fd_set 			readfds;
	int			pid;
	int 			dtbsize;
	int			force = 0, mb;
	int			emulate_yp = FALSE;
	struct rlimit		rl;
	ping_item		*pp;
	time_t			t;
	int			open_console = FALSE;
#ifdef TDRPC
	struct sockaddr_in	addr;
#endif

	/* 
	 * Process the command line arguments
	 */
	opterr = 0;
	chdir("/var/nis");
	while((c = getopt(argc, argv, "hCFDAL:fvYS:rc:d:T:")) != -1) {
		switch(c) {
			case 'h' : /* internal help screen */
fprintf(stderr, "Options supported by this version :\n");
fprintf(stderr, "\th - print this help message.\n");
fprintf(stderr, "\tC - open diagnostic channel on /dev/console\n");
fprintf(stderr, "\tF - force checkpoint at startup time\n");
fprintf(stderr, "\tA - authentication verbose messages\n");
fprintf(stderr, "\tL [n] - Max load (n) of child processes\n");
fprintf(stderr, "\tf - force registration even if program # in use\n");
fprintf(stderr, "\tv - enable verbose mode\n");
fprintf(stderr, "\tY - emulate NIS (YP) service\n");
fprintf(stderr, "\td [dictionary] - user defined dictionary\n");
fprintf(stderr, "\tS [n] - Security level (n) 0,1, or 2\n");
fprintf(stderr, "\tr - root server mode.\n");
fprintf(stderr, "\tD - debug mode (don't fork)\n");
fprintf(stderr, "\tc - checkpoint time in seconds (ignored)\n");
fprintf(stderr, "\tT n - Size of transaction log in megabytes\n");
				exit(0);
			case 'T' :
				mb = atoi(optarg);
				if ((mb < 4) || (mb > 129)) {
					fprintf(stderr, "Illegal log size.\n");
					exit(1);
				}
				__maxloglen = mb * 1024 * 1024;
				break;
	
			case 'C' :
				open_console = TRUE;
				break;
			case 'F' :
				force_checkpoint = TRUE;
				need_checkpoint = TRUE;
				break;
			case 'A' :
				auth_verbose++;
				break;
			case 'Y' :
				emulate_yp = TRUE;
				break;
			case 'v' :
				verbose = 1;
				break;
			case 'd' :
				dict = optarg;
				break;
			case 'S' :
				secure_level = atoi(optarg);
				break;
			case 'r' :
				root_server = 1;
				/* make sure the cache data is accurate */
				obj = nis_read_obj(nis_data("root.object"));
				if (!obj) {
					fprintf(stderr,
						"No root.object present!\n");
					exit(1);
				}
				writeColdStartFile(&(obj->DI_data));
				__nis_CacheInit();
				__nis_CacheRestart();
				break;
			case 'f' :
				force = TRUE;
				break;
			case 'L' :
				max_children = atoi(optarg);
				if (max_children <= 0) {
					fprintf(stderr, "Illegal load value\n");
					exit(1);
				}
				break;
				
			case 'D' :
				debug = 1;
				break;
			case '?' :
				fprintf(stderr, 
		"usage: rpc.nisd [-Yvrfl] [-S level] [-d dictionary]\n");
				exit(1);
		}
	}
	
	if (! debug)  {
		switch(fork()) {
		case -1:
			fprintf(stderr, "Couldn't fork a process exiting.\n");
			exit(1);
		case 0:
			break;
		default:
			exit(0);
		}

		getrlimit(RLIMIT_NOFILE, &rl);
		for (i = 0; i < rl.rlim_max; i++)
			(void) close(i);

		(void) open("/dev/null", O_RDONLY);
		(void) open("/dev/null", O_WRONLY);
		(void) dup(1);

#ifndef TDRPC
		rl.rlim_cur = 1024;
		rl.rlim_max = 1024;
		setrlimit(RLIMIT_NOFILE, &rl);
#endif
		pid = setsid();
	}
	/*
	 * Initialize the various parameters for select
	 */
	getrlimit(RLIMIT_NOFILE, &rl);
	dtbsize = rl.rlim_cur;
#ifdef MEM_DEBUG
	init_xmalloc();
#ifdef TDRPC
	mallomar("nisd.malloc");
	traceleak(0);
#endif
#endif
	if (open_console)
		cons = fopen("/dev/console", "w");
	openlog("nisd", LOG_PID+LOG_NOWAIT, LOG_DAEMON);
	syslog(LOG_INFO, "NIS+ service restarted.");
	gettimeofday(&start_time, 0);
	master_pid = getpid();
	if (verbose)
		syslog(LOG_INFO, "verbose mode set.");
	if (root_server && verbose)
		syslog(LOG_INFO, "Service running as root server.");


	/* Clear this out (for portability we can't assume bss == 0) */
	memset((char *)&upd_list, 0, sizeof (upd_list));
	memset((char *)rags, 0, sizeof (cleanup) * MAXRAGS);
	for (i=0; i<MAXRAGS; i++) {
		rags[i].next = free_rags;
		free_rags = &(rags[i]);
	}
		
 	if (nis_local_directory() == NULL) {
		fprintf(stderr, "NIS Directory not set. Exiting.\n");
		exit(1);
	}

	
	if (debug) {
		fprintf(stderr, "NIS+ Server startup.\n");
		fprintf(stderr, "RPC program registrations ..\n");
	}

	signal(SIGCHLD, reap);
#ifdef TDRPC
	get_myaddress(&addr);
	port = pmap_getport(&addr, NIS_PROG, NIS_VERSION, IPPROTO_UDP);
	if (port && ! force) {
		fprintf(stderr, "NIS Service already running. Exiting.\n");
		exit(1);
	}

	/* Begin the service creation process... */
	(void)pmap_unset(NIS_PROG, NIS_VERSION);
	if (emulate_yp)
		(void)pmap_unset(YPPROG, YPVERS);

	transp = svcudp_create(RPC_ANYSOCK);
	if (transp == NULL) {
		(void)syslog(LOG_ERR, "cannot create udp service.\n");
		exit(1);
	}
	if (!svc_register(transp, NIS_PROG, NIS_VERSION, nis_prog_svc, IPPROTO_UDP)) {
		(void)syslog(LOG_ERR, "unable to register (NIS_PROG, NIS_VERSION, udp).\n");
		exit(1);
	}

	if (emulate_yp) {
		if (!svc_register(transp, YPPROG, YPVERS, ypprog_svc, 
							IPPROTO_UDP)) {
			(void)syslog(LOG_ERR, 
				"unable to register (YPPROG, YPVERS, udp).\n");
			exit(1);
		}
	}

	transp = svctcp_create(RPC_ANYSOCK, 0, 0);
	if (transp == NULL) {
		(void)syslog(LOG_ERR, "cannot create tcp service.\n");
		exit(1);
	}
	if (!svc_register(transp, NIS_PROG, NIS_VERSION, nis_prog_svc, IPPROTO_TCP)) {
		(void)syslog(LOG_ERR, "unable to register (NIS_PROG, NIS_VERSION, tcp).\n");
		exit(1);
	}
	if (emulate_yp) {
		if (!svc_register(transp, YPPROG, YPVERS, ypprog_svc, IPPROTO_TCP)) {
			(void)syslog(LOG_ERR, "unable to register (YPPROG, YPVERS, tcp).\n");
			exit(1);
		}
	}
#else
	rpcb_unset(NIS_PROG, NIS_VERSION, NULL);
	rpcb_unset(YPPROG, YPVERS, NULL);
	i = svc_create(nis_prog_svc, NIS_PROG, NIS_VERSION, "VISIBLE");
	if (! i)
		exit(1);
	else if (verbose)
		syslog(LOG_INFO, "Created %d NIS handles.", i);
	if (emulate_yp) {
		i = svc_create(ypprog_svc, YPPROG, 2, "VISIBLE");
		if (! i)
			exit(1);
		else if (verbose)
			syslog(LOG_INFO, "Created %d YP handles.", i);
		
	}
#endif
	if (debug) {
		fprintf(stderr, ".. rpc registration complete.\n");
		fprintf(stderr, "Database initialization ..\n");
	}

	if (! dict) {
		if (stat(nis_data(NULL), &s) == -1) {
			if (errno == ENOENT) {
				sprintf(buf, nis_data(NULL));
				if (mkdir(buf, 0700)) {
					perror("rpc.nisd");
					syslog(LOG_ERR, 
			"rpc.nisd: Unable to create NIS directory %s.", buf);
					exit(1);
				}
			} else {
				perror("rpc.nisd");
				syslog(LOG_ERR, 
			"rpc.nisd: unable to stat NIS directory %s.", buf);
				exit(1);
			}
		}
		sprintf(buf,"%s", nis_data(NULL));
		strcat(buf, ".dict");
		dict = buf;
	}
	if (debug)
		fprintf(stderr, "Dictionary is %s\n", buf);
	status = db_initialize(dict);
	if (status == 0) {
		fprintf(stderr, "Unable to initialize %s\n", buf);
		exit(1);
	}
	if (root_server) {
		fnr = db_firstib(nis_local_directory(), 0, NULL, 
						FN_NORAGS+FN_NOERROR);
		if (fnr->status == NIS_NOSUCHTABLE) {
			table = __table_name(nis_local_directory());
			status = db_create_table(table, &tbl_prototype);
			if (! status) {
				syslog(LOG_ERR, 
				    "Unable to create root directory table.");
				exit(1);
			}
		} else if (fnr->status == NIS_SUCCESS) { 
			nis_destroy_object(fnr->obj);
			XFREE(fnr->cookie.n_bytes);
		} else if (fnr->status != NIS_NOTFOUND) {
			syslog(LOG_ERR, 
			"Unexpected database error when verifying root table.");
			exit(1);
		}
		XFREE(fnr);
	}
	syslog(LOG_INFO, "NIS+ Service restarted.");
	if (debug) {
		fprintf(stderr, ".. database initialization complete.\n");
		fprintf(stderr, "Transaction log initialization ..\n");
	}

	if (! status) 
		syslog(LOG_ERR, "WARNING: Dictionary not initialized!\n");

	if (map_log(0)) {
		fprintf(stderr, "Transaction log corrupt. Exiting.\n");
		exit(1);
	}

	if (debug) {
		fprintf(stderr, ".. transaction log initialization complete\n");
		fprintf(stderr, "Service starting.\n");
	}

	/*
 	 * An unrolled version of svc_run to allow us to checkpoint when
	 * we aren't busy.
	 */
	if (cons)
		fprintf(cons, "rpc.nisd : Ready to roll...\n");
	for (;;) {
		/* 
		 * If we've got a child out there listening for us, tell
		 * it to exit.
		 */
		if (readonly_pid) {
			if (cons)
				fprintf(cons, "killing read only pid #%d\n", 
					readonly_pid);
			kill(readonly_pid, SIGHUP);
		}

		if (readonly)
			cp_time.tv_sec = 10;
		else
			cp_time.tv_sec = 120;
		cp_time.tv_usec = 0;

		readfds = svc_fdset;
		switch (select(dtbsize, &readfds, (fd_set *)0, (fd_set *)0, 
								&cp_time)) {
			case -1:
				/*
				 * We ignore all other errors except EBADF. For
				 * all other errors, we just continue with the 
				 * assumption that it was set by the signal 
				 * handlers (or any other outside event) and 
				 * not caused by select().
				 */
				if (errno != EBADF) {
					continue;
				}
				(void) syslog(LOG_ERR, "select(2) failed: %s",
							sys_errlist[errno]);
				break;
			case 0:
				/* 
				 * Timeout, let's do a checkpoint
				 */
				if (readonly && hup_received && 
							    (children == 0)) {
					if (cons)
						fprintf(cons,
						"readonly listener exiting.\n");
					if (verbose)
					    syslog(LOG_INFO, 
						"readonly listener exiting.");
					exit(0);
				}
				break;
			default:
				svc_getreqset(&readfds);
				/*
				 * a weak attempt at fixing those memory leaks 
				 */
				if (looseends) {
					do_cleanup(looseends);
					looseends = NULL;
				}
				if (readonly && hup_received && 
							    (children == 0)) {
					if (cons)
						fprintf(cons,
						"readonly listener exiting.\n");
					if (verbose)
					    syslog(LOG_INFO, 
						"readonly listener exiting.");
					exit(0);
				}
				break;
		}
		if (! readonly) {
			check_updaters();
			check_pingers();
			(void) db_standby( 0 );      /* standby mode conserve resources */
			t = time(0);

			/* the force_checkpoint flag is set by -F or ping -C */
			if (force_checkpoint) {
				/* go readonly */
				pid = fork();
				if (pid == -1) {
					syslog(LOG_ERR,
		"rpc.nisd: Primary unable to fork readonly listener process.");
				} else if (pid != 0) {
					readonly_pid = pid;
					children++;
				} else {
					if (verbose)
						syslog(LOG_INFO,
					"rpc.nisd: Readonly listener spawned.");
					readonly = 1;
					max_children = max_children - children;
					if (max_children <= 0)
						max_children = 1;
					children = 0;
					signal(SIGHUP, timetodie);
					/* now in read only mode */
					continue;
				}
				force_checkpoint = FALSE;
				/*
				 * Give the local databases a chance to 
				 * checkpoint their data.
				 * XXX If nis_checkpoint_svc maintained
				 *     a list of directories to be checkpointed,
				 *     we should call do_checkpoint_dir
				 *     on items on that list here, rather
				 *     than calling do_checkpoint(NULL).
				 */
				if (verbose)
					syslog(LOG_INFO, "Service Checkpoint.");
				res = do_checkpoint(NULL);
				if (checkpoint_log()) {
					if (verbose)
						syslog(LOG_INFO, "succeeded.");
					need_checkpoint = FALSE;
				} else if (verbose)
					syslog(LOG_INFO, "failed.");
			}
		} 
	}
}
