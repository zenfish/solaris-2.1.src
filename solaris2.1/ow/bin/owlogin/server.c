#ident "@(#)server.c	1.8 91/04/17 OWLOGIN SMI"


#include <errno.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <signal.h>
#include <memory.h>
#include <pwd.h>

#include "misc.h"

#include <xview/xview.h>
#include <xview/server.h>

extern int timeToDie;
void KillSession();




typedef struct {
    int		pid;
    Xv_server	server;
} Server;

static Server server;


void
KillServer()
{
    int pid = 0;

    if (server.pid > 0) {
	(void) kill(server.pid, SIGTERM);
	while (pid != server.pid) {
	    pid = wait((union wait *)0);
	    if (pid < 0 && errno == ECHILD)
		break;
	}
    }
    return;
}

void
NiceServer(prio)
    int prio;
{
    if (server.pid > 0)
	setpriority(PRIO_PROCESS, server.pid, prio);
    return;
}

int
ServerIsAlive()
{
    return (server.pid > 0);
}

Xv_server
ServerXvServer()
{
    return server.server;
}


/*
 * SIGTERM and SIGINT handler
 */
void
ShutDown()
{
    KillServer();
    KillSession();
    exit(0);
}


#ifndef DEBUGUI
/* ARGSUSED */
static void
ServerDied(client, pid, status, rusage)
    Notify_client client;
    int pid;
    union wait *status;
    struct rusage *rusage;
{
    if (server.pid == pid) {
	server.pid = -1;
	KillSession();
	exit(0);
    } else {
	LogWarning("Unknown pid in CHLD callback (pid %d)\n", pid);
    }
    return;
}
#endif




/*
 * Set up the server connection.
 */
int
InitServerConnection(display)
    char *display;
{
    Xv_Server s;
    int argc;
    char *argv[6];
    extern char *ApplicationName;

#ifndef DEBUGUI
    void SetAuthorization();

    SetAuthorization();
#endif

    /*
     * Yes, this is gross.  But it is the only way to deal
     * with the XView defaults disaster
     */
    argc = 5;
    argv[0] = ApplicationName;
    argv[1] = "-display";
    argv[2] = display;
    argv[3] = "-xrm";
    argv[4] = "OpenWindows.KeyboardCommands: Full";
    argv[5] = NULL;

    s = (Xv_server) xv_init(XV_INIT_ARGS, argc, argv, NULL);

    if (s != NULL) {
	server.server = s;
	return True;
    } else {
	LogWarning("Failed to establish connection with server (display %s)\n",
		display);
	return False;
    }
}

#ifdef DEBUGUI
static void
JustStartUI(callback)
    void (*callback)();
{
    (*callback)();
    return;
}

#else

/*
 * SIGUSR1 handler
 */
/* ARGSUSED */
static Notify_value
CatchSigUSR1(callback, signal, when)
    void (*callback)();
    int signal;
    Notify_signal_mode when;
{
    extern int runAsRoot;

    notify_set_signal_func((Notify_client) callback,
	NOTIFY_FUNC_NULL, SIGUSR1, NOTIFY_SYNC);

    if (runAsRoot && setreuid(geteuid(), -1) == -1)
	LogWarning("Couldn't revert user ID (%m)");

    (*callback)();
    return(NOTIFY_DONE);
}



static void
StartServer(server_name, server_args, callback)
    char *server_name;
    char *server_args;
    void (*callback)();
{
    int pid;
    char **argv, **parseArgs();
    extern struct passwd *loginPW;
    extern int runAsRoot;
    void SetupUserEnv();
    void SetLocalAuthorization();


    notify_set_signal_func((Notify_client) callback,
	CatchSigUSR1, SIGUSR1, NOTIFY_SYNC);

    SetLocalAuthorization();

    /*
     * We have to set our effective UID to the harmless user so that
     * the server can signal us when it is done initializing.
     */
    if (runAsRoot && setreuid(GR.serverUID, -1) == -1)
	LogWarning("Couldn't set user ID (%m)");

    if ((pid = fork()) != 0) {
	if (pid < 0) {
	    LogWarning("Fork failed (%m)\n");
	    exit(-1);
	} else {
	    server.pid = pid;
	}
    } else {
	(void) signal(SIGUSR1, SIG_IGN);
	(void) signal(SIGALRM, SIG_DFL);

	/*
	 * parse all of the arguments
	 */
	argv = parseArgs((char **) NULL, server_name);
	argv = parseArgs(argv, GR.Display);
	argv = parseArgs(argv, server_args);
	if (GR.authorizations) {
	    argv = parseArgs(argv, "-auth");
	    argv = parseArgs(argv, GR.authFile);
	}

	SetupUserEnv(loginPW, TRUE);

	if (runAsRoot && setregid(GR.serverGID, GR.serverGID) == -1)
	    LogWarning("Couldn't set server group ID (%m)\n");
	if (runAsRoot && initgroups(GR.HarmlessUser, GR.serverGID) == -1)
	    LogWarning("Couldn't set server supplementary group ID's (%m)\n");
	if (runAsRoot && setreuid(GR.serverUID, GR.serverUID) == -1)
	    LogWarning("Couldn't set server user ID (%m)\n");

	(void) execv (argv[0], argv);
	LogWarning("Exec failed - couldn't find %s\n", argv[0]);
	exit(-1);
    }
}
#endif


/*
 * Start a server
 *
 * Session indicates whether or not this server will be used for a user
 * session.  If not, we may start up a faster server.
 */
void
InitServer(callback)
    void (*callback)();
{
#ifndef DEBUGUI
    StartServer(GR.Server, GR.ServerArgs, callback);

    notify_set_wait3_func(client, ServerDied, server.pid);
    NiceServer(GR.ServerNice);
#else
    JustStartUI(callback);
#endif

    return;
}


/*
 * Force server to re-initialize.  X11/NeWS does not currently support
 * this functionality.
 */
void
ReinitServer()
{
    kill(server.pid, SIGHUP);
    NiceServer(GR.ServerNice);
    return;
}
