/*
 *
 * mp_server.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include <mp/mp_global.h>
#include <dm/dm.h>
#include <mp/mp_mp.h>
#include <mp/mp_ptype.h>     
#include <mp/mp_session.h>
#include <mp/mp_typedb.h>
#include <util/copyright.h>
#include <util/tt_enumname.h>
#include <util/tt_global_env.h>
#include "util/tt_port.h"
#include <sys/wait.h>
#include <signal.h>
#include <sys/stat.h>

#define MAXARGS 256
#define MAXPIDS 256

#if defined(sun) && !defined(SVR4)

// This is needed to get around a bug in C++ 2.1 FCS

extern "C" {
	extern pid_t wait(union wait*);
}

#endif /* !SVR4 */

#include <sys/resource.h>

#if defined(SVR4)
#include <unistd.h>
#else
#include <sysent.h>
// setpgid() is in unistd.h, but unistd.h conflicts with stdlib.h in C++ 2.1
extern "C" { int setpgid(int, int); }
#endif /* SYSV */

#if defined(sgi)
#include <getopt.h>
#endif

TT_INSERT_COPYRIGHT

#ifdef OPT_PATCH
static char PatchID[] = "Patch Id: 100626_03.";
static int Patch_ID100626_03;
#endif

extern _Tt_db_manager	*_tt_dm;
extern char		**environ;
int			signal_types_changed = 0;
#ifdef OPT_CLASSING_ENGINE
int			option_classing_engine = 1;
#else
int			option_classing_engine = 0;
#endif
int			option_kill_parent = 1;
int			option_dialin_session = 0;
char			*option_auth_level = (char *)0;
int			check_failed_proc_start = 0;
pid_t			pid;	
void			sig_handler(int sig);
char			buf[255];
int			ds_fds[2];
FILE			*errstr;
int			retval;
pid_t			failed_procs[MAXPIDS];
pid_t			process_tree_pid = (pid_t)-1;
char			*usage = 
"Usage: %s [-A <max_msgs>][-a <level>][-d <display>][-s][-t][-v]"
#ifdef OPT_CLASSING_ENGINE
"[-{E|X}]"
#endif
"[-h]\n"
"          [-c <command>]\n"
" -A <max_msgs>  -- Specify the maximum number of messages in-progress\n"
"                   before a TT_ERR_OVERFLOW condition is returned.\n"
"                   Default is 2000\n"
" -a <level>     -- set server authentication level to <level> which should be\n"
"                   either unix, xauth or des\n"
" -c [<command>] -- starts a process tree session and runs the specified\n"
"                   command. Everything after -c on the command line is taken\n""                   as the command to be executed, so -c should be the last\n"
"                   option specified.\n"
" -d <display>   -- join X session named by 'display'\n"
" -s             -- silent. Don't print out any warnings\n"
" -t             -- set message trace mode on server\n"
" -v             -- print out server's version number\n"
#ifdef OPT_CLASSING_ENGINE
" -E             -- use the Classing Engine databases to read in types. \n"
" -X             -- use XDR format databases\n"
#endif
" -h             -- print out this message\n"
"Signal interface:\n"
" kill -USR1 <server_pid> -- toggle trace mode\n"
" kill -USR2 <server_pid> -- re-read types files\n";

main(int argc, char **argv)
{
	void		install_signal_handler();
	void		notify_start_failure();
	int		init_types();
	void		print_usage_and_exit();
	char		*cmd = (char *)0;
	char		*cargv[MAXARGS];
	int		c;
	extern char 	*optarg;
	extern int	optind;
	extern int	opterr;
	int		maxfds;
	Tt_status	status;
#if defined(sun) && !defined(SVR4)
	union wait	ch_status;
#else
	int		ch_status;
#endif 
	struct stat	bf;
	int		i;

	// XXX: insure that 0,1,2 are open file descriptors
	for (i=0; i < 3; i++) {
		if (fstat(i, &bf) == -1) {
			if (i==0) {
				errstr = fopen("/dev/null","r");
			} else {
				errstr = fopen("/dev/console","w");
			}
		}
	}
	if (errstr == (FILE *)0) {
		errstr = stderr;
	}
	_tt_global = new _Tt_global();
	_tt_mp = new _Tt_mp(_TT_MP_MODE_SERVER);
	_tt_s_mp = new _Tt_s_mp();
	_tt_s_mp->exit_main_loop = 1;
	// parse options
	_tt_global->progname = argv[0];
	opterr = 0;
	while ((c = getopt(argc, argv, "A:pa:XEhtvcd:sS")) != -1) {
		switch (c) {
		      case 'A':
			_tt_s_mp->max_active_messages = atoi(optarg);
			break;
		      case 'a':
			option_auth_level = optarg;
			break;
		      case 'S':
			option_kill_parent = 0;
			break;
		      case 's':
			_tt_global->silent = 1;
			break;
		      case 'v':
			_TT_PRINT_VERSIONS((char *)_tt_global->progname)
			exit(0);
		      case 'c':
			_tt_mp->initial_session->set_env(_TT_ENV_PROCESS_TREE,
							(char *)0);
			for (i=0;argv[optind] && i < MAXARGS; i++, optind++) {
				cargv[i] = argv[optind];
			}
			if (i==MAXARGS) {
				fprintf(errstr, "%s: Too many args\n",
					(char *)(_tt_global->progname));
				exit(1);
			}
			cargv[i] = '\0';
			if (! cargv[0]) {
				cargv[0] = getenv("SHELL");
				cargv[1] = '\0';
			}
			cmd = cargv[0];
			option_kill_parent = 0;
			goto endopt;
		      case 'd':
			_tt_mp->initial_session->set_env(_TT_ENV_X11, optarg);
			break;
		      case 't':
			_tt_s_mp->trace_on = 1;
			break;
#ifdef OPT_CLASSING_ENGINE
		      case 'E':
			option_classing_engine = 1;
			break;
#endif			
		      case 'X':
			option_classing_engine = 0;
			break;
		      case 'p':
			_tt_mp->initial_session->set_env(_TT_ENV_PROCESS_TREE,
							 (char *)0);
			cmd = (char *)0;
			option_kill_parent = 1;
			option_dialin_session = 1;
			break;
		      case 'h':
		      case '?':
		      default:
			print_usage_and_exit();
			break;
		}
	}
      endopt:
	if (_tt_mp->initial_session->env() == _TT_ENV_LAST) {
		fprintf(stderr,"%s: Illegal environment (-c or -d not specified and DISPLAY variable not set).\n", (char *)_tt_global->progname);
		exit(1);
	}
	if (option_auth_level == (char *)0) {
		option_auth_level = getenv("TOOLTALK_AUTH_LEVEL");
	}
	if (option_auth_level == (char *)0) {
		_tt_mp->initial_session->set_auth_level(_TT_AUTH_UNIX);
	} else if (!strcmp(option_auth_level, "unix")) {
		_tt_mp->initial_session->set_auth_level(_TT_AUTH_UNIX);
	} else if (!strcmp(option_auth_level,"xauth")) {
		_tt_mp->initial_session->set_auth_level(_TT_AUTH_XAUTH);
	} else if (!strcmp(option_auth_level,"des")) {
		_tt_mp->initial_session->set_auth_level(_TT_AUTH_DES);
	}
	if (option_kill_parent && ! option_dialin_session &&
	    _tt_mp->initial_session->env() == _TT_ENV_PROCESS_TREE) {
		fprintf(errstr,"%s: Can't use -S option with -c\n",
			(char *)_tt_global->progname);
		exit(1);
	}
	install_signal_handler();
	if (option_dialin_session) {
		pipe(ds_fds);
	}
	if (!option_kill_parent || fork()==0) {
		// set ourselves to be the process group leader
		// so that our parent's signals won't propagate
		// down to us.
		setpgid(0,0);
		install_signal_handler();
		if ((status = _tt_mp->s_init()) != TT_OK) {
			if (!option_kill_parent &&
			    (status != TT_ERR_SESSION || ! _tt_global->silent)) {
				fprintf(errstr,	"%s: Can't init server.\n",
					(char *)_tt_global->progname);
			}
		}
		// now we check startup status, if we found another
		// session running then we return status=2. For other
		// errors we return status=1. (See auto-start code in
		// mp_session.cc in _Tt_session::init)
		switch (status) {
		      case TT_ERR_SESSION:
			exit(2);
		      case TT_OK:
			if (option_dialin_session) {
				sprintf(buf,"%s",
					(char *)(_tt_mp->initial_session->address_string()));
				write(ds_fds[1], buf, 255);
			}
			if (! init_types()) {
				fprintf(errstr,"%s: exiting\n",
					(char *)_tt_global->progname);
				exit(1);
			}
			if (option_kill_parent) {
				option_kill_parent = 0;
				// now were ready to accept requests so
				// kill the parent app.
				kill(getppid(), SIGTERM);
			}
			break;
		      default:
			exit(1);
		}
	} else if (option_kill_parent) {
		wait(&ch_status);

		// if the wait returns then child ttsession must have
		// died abnormally. Return the status returned by the
		// child process.

		// An exit status==2 is returned if the child
		// ttsession already found a session that is
		// active so we avoid printing out an error
		// message in this case. 
		if ((int)WEXITSTATUS(ch_status) != 2) {
			fprintf(errstr,	"%s: Can't init server.\n",
				(char *)_tt_global->progname);
		}
		exit((int)WEXITSTATUS(ch_status));
	}

	if (_tt_s_mp->trace_on) {
		fprintf(_tt_global->tstream,
			"*\n* ttsession (version %s, library %s)\n*\n",
			TT_VERSION, _tt_lib_version);
	}
	pid = 0;
	if (cmd != (char *)0 &&
	    _tt_mp->initial_session->env() == _TT_ENV_PROCESS_TREE) {
		int i;
		switch(pid = fork()) {
		      case -1:
			fprintf(errstr,"%s: can't fork\n",
				(char *)_tt_global->progname);
			exit(1);
		      case 0:
			maxfds = _tt_getdtablesize();

			for (i = 3; i < maxfds; i++) {
				close(i);
			}
#if defined(SYSV) && !defined(sgi)
			(void)signal(SIGHUP, (void (*)(int))SIG_IGN); 
#else
			(void)signal(SIGHUP, (SIG_PF)SIG_IGN); 
#endif
			execvp(cmd, cargv);
			perror((char *)_tt_global->progname);
			exit(1);
			break;
		      default:
			process_tree_pid = pid;
#if defined(SYSV)
			waitpid(-1, 0, WNOHANG);
#else
			retval = wait3(&ch_status, WNOHANG, 0);
			if(retval < 0){
				perror((char *)_tt_global->progname);
				if(errno == ECHILD){
					exit(1);
				}
			}
			if(retval == pid){
				if(WIFEXITED(ch_status)){
					switch ((int)WEXITSTATUS(ch_status)) {
					      case 0:
					      case 2:
						break;
					      default:
						fprintf(errstr,
							"%s: Child died with status %d\n",
							(char*)_tt_global->progname, WEXITSTATUS(ch_status));
					}
					exit(WEXITSTATUS(ch_status));
				}
			}
#endif /* SYSV */
			break;
		}
	}

	if (!_tt_global->silent) {
		fprintf(errstr,"%s: starting\n",
			(char *)_tt_global->progname);
	}
#ifndef SYSV
	if (mallopt(M_MXFAST, 32) != 0 || mallopt(M_NLBLKS, 1000) != 0) {
		fprintf(stderr,"Warning: mallopt failed\n");
	}
#endif
	while (1) {
		_tt_s_mp->exit_main_loop = 0;
		if (_tt_s_mp->fout != _tt_s_mp->fin) {
			notify_start_failure();
		}
		_tt_s_mp->main_loop();
		if (_tt_s_mp->xfd == -2) {
			// X server exited
			break;
		}
		//
		// exit from main_loop method is the result of
		// a signal (see sig_handler below)
		//
		if (signal_types_changed) {
			if (init_types()) {
				fprintf(errstr,"%s: re-read types file.\n",
					(char *)_tt_global->progname);
			} else {
				fprintf(errstr,
					"%s: error in types file, keeping old definitions.",
					(char *)_tt_global->progname);
			}
			signal_types_changed = 0;
		}
		if (_tt_s_mp->fout != _tt_s_mp->fin) {
			notify_start_failure();
		}
	}
	delete _tt_mp;
	exit(0);
}


void notify_start_failure()
{
	// one of the starting ptypes failed to start.
	// Find which one it was and fail all the
	// messages waiting for it.
	// XXX: there should be better data-structure
	// support so we wouldn't have to iterate
	// through all the ptypes.
	_Tt_ptype_table_cursor		ptypes;
	int				ptype_found;

	while (_tt_s_mp->fout != _tt_s_mp->fin) {
		ptypes.reset(_tt_s_mp->ptable);
		ptype_found = 0;
		while (!ptype_found && ptypes.next()) {
			if (failed_procs[_tt_s_mp->fout]==ptypes->start_pid()) {
				if (ptypes->launching()) {
					ptypes->launch_failed();
					ptype_found = 1;
				}
			}
		}
		_tt_s_mp->fout++;
		if (_tt_s_mp->fout == MAXPIDS) {
			_tt_s_mp->fout = 0;
		}
	}
}


void
install_signal_handler()
{
	// XXX: in svr4, sigset causes the signal handler to be
	// maintained after a signal is caught. signal seems to have
	// the old unix behavior of resetting the signal mask after a
	// signal is caught.

#if defined(sgi) 
#define tt_sigset(signame) (void)sigset(signame,(SIG_PF)&sig_handler)
#endif
#if defined(sun) && defined(SVR4)
#define tt_sigset(signame) (void)sigset(signame,&sig_handler)
#endif
#if defined(sun) && !defined(SVR4)
#define tt_sigset(signame) (void)signal(signame,(SIG_PF)&sig_handler)
#endif	
	
	tt_sigset(SIGHUP);
	tt_sigset(SIGTERM);
	tt_sigset(SIGINT);
	tt_sigset(SIGUSR1);
	tt_sigset(SIGUSR2);
	tt_sigset(SIGCHLD);
	tt_sigset(SIGPIPE);
}


int
init_types()
{
	_Tt_typedb_ptr		tdb;
	int			trace = _tt_s_mp->trace_on;
	Tt_status		err;

	tdb = new _Tt_typedb();
	_tt_s_mp->trace_on = 0;
	if (option_classing_engine) {
		if (tdb->init_ce() != TT_OK) {
			fprintf(errstr,"%s: Can't init type database.\n",
				(char *)_tt_global->progname);
			if (0==getenv("OPENWINHOME")) {
				fprintf(errstr,"%s: environment variable OPENWINHOME not set.\n",
					(char *)_tt_global->progname);
			}
			_tt_s_mp->trace_on = trace;
			return(0);
		}
	} else if ((err = tdb->init_xdr()) != TT_OK) {
		if (err == TT_ERR_NO_MATCH) {
			fprintf(errstr,"%s: Can't init type database - version mismatch.\n",
				(char *)_tt_global->progname);
		} else {
			fprintf(errstr,"%s: Can't init type database.\n",
				(char *)_tt_global->progname);
		}
		_tt_s_mp->trace_on = trace;
		return(0);
	}
	_tt_s_mp->trace_on = trace;
	_tt_s_mp->install_ptable(tdb->ptable);
	_tt_s_mp->install_otable(tdb->otable);
	return(1);
}


/* 
 * Prints out a usage string and exits.
 */
void
print_usage_and_exit()
{
	fprintf(stderr,usage, (char *)_tt_global->progname);
	exit(1);
}


void
sig_handler(int sig)
{
	pid_t		child_pid;
#if defined(SYSV)
	int		status;
#else
	union wait	status;
	int		intrs;
#endif /* SYSV */

	switch (sig) {
	      case SIGPIPE:
		break;
	      case SIGHUP:
		break;
	      case SIGCHLD:
#if defined(SYSV)
		child_pid = waitpid(-1, &status, WNOHANG);
#else
		intrs = 100;
		while (((child_pid = wait3(&status, WNOHANG, 0)) == -1)
		       && errno == EINTR) {
			if (! intrs--) {
				fprintf(stderr,"%s: too many interrupts\n",
					(char *)_tt_global->progname);
				break;
			}
		}
#endif /* SYSV */
		if (child_pid > 0) {
			if (WIFEXITED(status)) {
				if (child_pid == pid) {
					delete _tt_mp;
					exit((int)WEXITSTATUS(status));
				} else {
					failed_procs[_tt_s_mp->fin] = child_pid;
					_tt_s_mp->fin++;
					if (_tt_s_mp->fin == MAXPIDS) {
						_tt_s_mp->fin = 0;
					}
				}
			}
			_tt_s_mp->exit_main_loop = 1;
			return;
		}
		perror("Warning: ttsession: sig_handler");
		break;
	      case SIGTERM:
		if (option_kill_parent) {
			if (option_dialin_session) {
				read(ds_fds[0], buf, 255);
				printf("%s", buf);
			}
			// this is the signal from the forked
			// ttsession that we should exit.
			exit(0);
		}
	      case SIGINT:
		if (! _tt_global->silent) {
			fprintf(errstr,"%s: exiting\n",
				(char *)_tt_global->progname);
		}
		delete _tt_mp;

		// if this is a process tree system, let our kid know
		// it's time to depart.
		
		if (process_tree_pid > 0
		    && 0 == kill(process_tree_pid, SIGINT)) {

			// Wait for a decent interval to give him a chance
			// to clean up

			int i;
			for (i=0; i<10; i++) {
				sleep(1);
				if (process_tree_pid ==
				    waitpid(process_tree_pid, 0, WNOHANG)) {
					break;
				}
			}
			if (i==10) {
				// Won't go away, eh?  Time to get tough.
				if (0 == kill(process_tree_pid, SIGKILL)) {
					waitpid(process_tree_pid, 0, 0);
				}
			}
		}
		exit(1);
		break;
	      case SIGUSR1:
		_tt_s_mp->trace_on = (! _tt_s_mp->trace_on);
		if (! _tt_global->silent) {
			fprintf(errstr,"%s: turning %s trace mode\n",
				(char *)_tt_global->progname,
				(_tt_s_mp->trace_on) ? "on" : "off");
		}
		break;
	      case SIGUSR2:
		_tt_s_mp->exit_main_loop = 1;
		signal_types_changed = 1;
		break;
	      default:
		break;
	}
}
