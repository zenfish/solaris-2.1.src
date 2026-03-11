#ident "@(#)session.c	1.10 91/04/19 OWLOGIN SMI"

#include <signal.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <pwd.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <string.h>
#include "misc.h"


void KillServer();


/*
 * Session management
 */


typedef struct {
    int pid;
} SessionInfo;
static SessionInfo session;



void
CleanupSession()
{
    void owl_CleanupTmpAuthFile();
    void CleanupLoginStuff();

    owl_CleanupTmpAuthFile();
    unlink(GR.authFile);
    CleanupLoginStuff();
}

void
KillSession()
{
    if (session.pid > 0)
	(void) killpg(session.pid, SIGTERM);
}

void
TerminateSession()
{
    KillServer();
    KillSession();
    CleanupSession();
    return;
}


/* ARGSUSED */
static void
CheckSession(client, pid, status, rusage)
    Notify_client client;
    int pid;
    union wait *status;
    struct rusage *rusage;
{
    if (session.pid == pid) {
	TerminateSession();
	session.pid = -1;
	notify_stop();
    } else {
	LogWarning("Unknown pid in callback (pid %d)\n", pid);
    }
    return;
}


static char **
buildSessionStart(session)
    SessionPtr session;
{
    char **argv;
    extern struct passwd *loginPW;
    char *shell, *minusname;

    argv = (char **) malloc(5 * sizeof(char *));
    if (!loginPW->pw_shell)
	loginPW->pw_shell = "/bin/sh";

    if ((shell = strrchr(loginPW->pw_shell, '/')) == NULL)
	shell = loginPW->pw_shell;
    else
	shell++;

    if (session->loginshell) {
	minusname = malloc(strlen(shell) + 2);
	strcpy(minusname, "-");
	strcat(minusname, shell);
    } else {
	minusname = shell;
    }
    argv[0] = minusname;

    /*
     * Don't generate any arguments if we are going to be writing
     * them down the pty, or if none exist.
     */
    if ((session->usepty == false) && (session->sessionstart[0] != '\0')) {
	argv[1] = "-c";
	argv[2] = session->sessionstart;
	argv[3] = 0;
    } else {
	argv[1] = 0;
    }
    return argv;
}


/* ARGSUSED */
static Notify_value
read_input(client, fd)
    Notify_client   client;
    int             fd;
{
    char            buf[BUFSIZ];
    int             i;
    static int      tty_fd = -1;
    static int      use_syslog = FALSE;
    extern int      errno;

    if (tty_fd == -1) {
	char    tty[100];
	(void)strcpy(tty, "/dev/");
	(void)strcat(tty, GR.tty);

	tty_fd = open(tty, O_WRONLY);
	if (tty_fd < 0) {
	    use_syslog = TRUE;
	    tty_fd = 0;
	    LogWarning("Error %d opening tty [%s (%m)]\n",errno,tty);
	}

	/*
	 * REMIND: this is a hack!
	 *
	 * The first time this routine gets called, it is almost
	 * certainly the output from the shell prompt.  In other words,
	 * the users shell is printing out a prompt, and getting ready
	 * read our session start string.  We want to consume this
	 * prompt and not pass it along to the console device (which
	 * would scribble it on the screen).
	 *
	 * This hack runs the risk of eating something valuable that
	 * the user actually would want to know about.  Unlikely, but
	 * possible.
	 */
	(void) read(fd, buf, sizeof(buf));
    }

    while ((i = read(fd, buf, sizeof(buf) - 1)) > 0) {
	if (use_syslog) {
	    buf[i] = '\0';
	    LogInfo(buf);
	} else {
	    (void) write(tty_fd, buf, i);
	}
    }
    return NOTIFY_DONE;
}



static int
CheckUserShell()
{
    extern struct passwd *loginPW;
    char *sh, *getusershell();

    while ((sh = getusershell()) != NULL) {
	if (!strcmp(loginPW->pw_shell, sh))
	    return True;
    }
    LogInfo("Bad user shell - %s", loginPW->pw_shell);
    return False;
}

/*
 * If we are going to go ahead and log this user into the
 * window system, make sure that we can start the sesssion.
 * This is a work around for a csh bug (BugTraq 1042216)
 */
static void
CheckForCshWorkaround(session)
    SessionPtr session;
{
    char *sh;

    /*
     * Don't touch if we haven't been asked too.
     */
    if (session->usepty != trueifcsh)
	return;

    sh = strrchr(loginPW->pw_shell, '/');
    sh++;
    if (!strcmp(sh, "csh") || !strcmp(sh, "tcsh")) {
	session->usepty = true;
	LogInfo("Enabling /bin/csh workaround - usepty set to TRUE");
    } else {
	session->usepty = false;
    }
    return;
}




static void
ContinueInitUserSession()
{
    SessionPtr current_session;
    int pid;
    char **argv;
    int pty_fd, tty_fd;
    char pty_name[20];
    extern struct passwd *loginPW;
    void SetupUserEnv();
    void DoLoginStuff();
    void SetUserAuthorization();
    void DoNormalLogin();
    void ReinitServer();
    void owl_AllocateTmpAuthFile();
    void DoGettyStuff();
    void ResetLocalAuthorization();


    current_session = &GR.SessionList[GR.DefaultSession];

    /*
     * If the user has a shell that we don't know how to deal with,
     * punt by just * exec'ing the shell.  There is no way we can figure
     * out what how this unknown shell will communicate (it is probably
     * /bin/sync, or something like that).
     */
    if (!CheckUserShell()) {
	KillServer();
	DoNormalLogin(current_session);
    }

    /*
     * Otherwise...we are in the middle of starting some kind of
     * session.  If the session doesn't want the X11 server, kill it.
     */
    if (current_session->killserveronstart) {
	KillServer();
    } else {
	ResetLocalAuthorization((caddr_t) loginPW);
	ReinitServer();
	owl_AllocateTmpAuthFile();
    }

    CheckForCshWorkaround(current_session);

    /*
     * If we are going to use a pty to talk to the session manager,
     * allocate one at this point.  Loop until we get a reasonable
     * (i.e. not hung) pty.
     */
    tty_fd = pty_fd = -1;
    if (current_session->usepty == true) {
	do {
	    pty_fd = open_pty(pty_name);
	    if (pty_fd < 0) {
		FatalError("All pty's in use.  Cannot start session manager\n");
	    }
	    pty_name[5] = 't';
	    tty_fd = open(pty_name, O_RDWR);
	    if (tty_fd < 0) {
		close(pty_fd);
	    }
	} while(tty_fd < 0);
    }

    if ((pid = fork()) != 0) {
	if (pid < 0) {
	    LogWarning("InitUserSession fork failed (%m)\n");
	    exit(0);
	} else {
	    session.pid = pid;
	    notify_set_wait3_func(client, CheckSession, pid);

	    if (current_session->usepty == true) {
		SetNoEcho(tty_fd);
		(void) close(tty_fd);
		if (current_session->sessionstart[0] != '\0') {
		    (void) write(pty_fd,
			current_session->sessionstart,
			strlen(current_session->sessionstart));
		    (void) write(pty_fd, "\n", 1);
		}
		notify_set_input_func(client, read_input, pty_fd);
	    }
	    return;
	}
    } else {
	/*
	 * Must set up the user env before doing the getty stuff.
	 * DoGettyStuff() clobbers looses our reference to the real
	 * terminal we are running on, when 'usepty' is true.
	 */
	SetupUserEnv(loginPW, !current_session->killserveronstart);

	if (current_session->usepty == true) {
	    (void) close(pty_fd);
	    DoGettyStuff(pty_name + 5);
	    (void) close(tty_fd);
	}

	argv = buildSessionStart(current_session);
	DoLoginStuff(loginPW, current_session);
#ifndef DEBUGUI
	if (!current_session->killserveronstart) {
	    SetUserAuthorization();
	}
#endif

	(void) execvp(loginPW->pw_shell, argv);
	LogWarning("Exec failed - couldn't find %s\n", loginPW->pw_shell);
	exit(-1);
    }
    return;
}



/*
 * Initialize the session
 */
void
InitUserSession()
{
    SessionPtr current_session;
    void InitServer();
    void LoadUserDefaults();

    LoadUserDefaults();

    current_session = &GR.SessionList[GR.DefaultSession];

    CleanupConsole();

    if (current_session->restartserveronstart) {
	KillServer();
	InitServer(ContinueInitUserSession);
    } else {
	ContinueInitUserSession();
    }
    return;
}

