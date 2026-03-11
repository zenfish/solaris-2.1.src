#ident "@(#)main.c	1.5 91/04/17 OWLOGIN SMI"


#include	<sys/wait.h>
#include	"misc.h"
#include	<errno.h>
#include	<signal.h>
#include	<sys/resource.h>
#include	<memory.h>


void ShutDown();
void LoadDefaults();
void InitLogging();
void InitResources();


int runAsRoot;
Notify_client client;


#define DONTFORK 1


#ifndef DONTFORK

static int child_pid;


static void
AllDone()
{
    int pid;

    if (child_pid > 0) {
	kill(child_pid, SIGTERM);

	while (pid != child_pid) {
	    pid = wait((union wait *)0);
	    if (pid < 0 && errno == ECHILD)
		break;
	}
    }

    child_pid = -1;
    exit();
}
#endif


/* ARGSUSED */
static void
StartDisplay(client, pid, status, rusage)
    Notify_client client;
    int pid;
    union wait *status;
    struct rusage *rusage;
{
    void GreetUser();

    if (pid > 0)
	killpg(pid, SIGTERM);

#ifndef DONTFORK
    switch (pid = fork()) {
	case 0:
#endif
	    notify_set_destroy_func(client, ShutDown);
	    notify_set_signal_func(client, ShutDown, SIGINT, NOTIFY_ASYNC);
	    notify_set_signal_func(client, ShutDown, SIGPIPE, NOTIFY_SYNC);
	    notify_set_signal_func(client, ShutDown, SIGHUP, NOTIFY_SYNC);
	    notify_set_signal_func(client, ShutDown, SIGTERM, NOTIFY_SYNC);
	    GreetUser();
#ifndef DONTFORK
	    break;
	case -1:
	    FatalError("Unable to fork sub-daemon");
	    break;
	default:
	    child_pid = pid;
	    notify_set_wait3_func(client, StartDisplay, pid);
	    break;
    }
#endif
    return;
}



main(argc, argv)
    int argc;
    char **argv;
{
    extern char **environ;
    int t;
    void InitUserSession();
    void InitAuthorization();
    void DoGettyStuff();
    void DeriveOtherDefaults();


#ifdef MALLOCDEBUG
    malloc_debug(MALLOCDEBUG);
#endif

    for (t = getdtablesize(); t >= 3; t--)
	(void) close(t);

    (void) memset((char *)&GR, 0, sizeof(GR));
    InitCommandLine(argc, argv);

    InitLogging();
    runAsRoot = (geteuid() == 0);
    client = (Notify_client) &GR;

    InitResources();
    DeriveOtherDefaults();

    /* nuke environment */
    environ = (char **) malloc(sizeof (char *));
    environ[0] = (char *) 0;

    DoGettyStuff(GR.tty);
    InitAuthorization();

#ifndef DONTFORK
    notify_set_destroy_func(client, AllDone);
    notify_set_signal_func(client, AllDone, SIGINT, NOTIFY_ASYNC);
    notify_set_signal_func(client, AllDone, SIGPIPE, NOTIFY_SYNC);
    notify_set_signal_func(client, AllDone, SIGHUP, NOTIFY_SYNC);
#endif

    StartDisplay(client, 0, (union wait *) 0, (struct rusage *) 0);
    notify_start();

    /*
     * If DONTFORK is False, we only get here when in
     * the client process (the display manager).
     */
    InitUserSession();
    notify_start();

    return(0);
}

