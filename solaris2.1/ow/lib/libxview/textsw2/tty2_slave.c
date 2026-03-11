#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)tty2_slave.c 1.13 92/03/10";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * tty2_slave.c	-- used to handle the slave process started.
 * 
 * this is used for the major routines that comprise the slave process logic in
 * the ttysw.
 */

#include <fcntl.h>
#ifdef SVR4
#include <sys/termios.h>
#endif /* SVR4 */
#include <setjmp.h>
#include <xview_private/txt2_impl.h>

#define	NEQUAL(a,b,l)	(strncmp((a),(b),(l)) != 0)

extern char    *getlogin();
extern char   **environ;
extern int      errno;
static void     tty2_slave_open_fds();
#ifdef NOTUSED
static void     tty2_setenv();
#endif /* NOTUSED */
static void     tty2_setup_environment();

/*
 * The following two strings are environment variables.  They must
 * be statically allocated.
 */
static char    *cmd_termcap = "TERMCAP=sun-cmd:te=\\E[>4h:ti=\\E[>4l:tc=sun:";
static char    *cmd_term = "TERM=sun-cmd";

/*
 * this is the guy that handles the slave process stuff that is needed
 * 
 * most all of this stuff has to work correctly or else we are hosed. in the
 * interest of tracking times that we are hosed (during the debugging cycle
 * only, hopefully), there is a unary number that is used when exiting the
 * slave process to tell us where we die..
 */
/*ARGSUSED*/
Pkg_private int
tty2_start_slave_process(ttysw, command)
    Ttysw          *ttysw;
    char           *command;	/* Not implemented */
{
    char           *argv[10];
    int             i;
    char           *localenv[1024];
    struct passwd  *passwrd;
    char           *shell;

#ifdef SVR4
    extern char	   *ptsname();
    struct sigaction vec, ovec;
#ifdef BSD_TTY_COMPAT
    struct termios  tp;
#endif
    vec.sa_handler = SIG_DFL;
    sigemptyset(&vec.sa_mask);
    vec.sa_flags = 0;
    sigaction(SIGWINCH, &vec, (struct sigaction *) 0);

    /*
     * Become session leader, change process group of child
     * process (me at this point in code) so its signal stuff
     * doesn't affect the terminal emulator.
     */
    setsid();
    vec.sa_handler = SIG_IGN;
    sigemptyset(&vec.sa_mask);
    vec.sa_flags = 0;
    sigaction(SIGTTOU, &vec, &ovec);
 
    ttysw->tfd = open(ptsname(ttysw->pfd), O_RDWR);
    if (ttysw->tfd < 0)
        return -1;
 
    sigaction(SIGTTOU, &ovec, (struct sigaction *) 0);

    (void) close(ttysw->pfd);
    (void) dup2(ttysw->tfd, 0);
    (void) dup2(ttysw->tfd, 1);
    (void) dup2(ttysw->tfd, 2);
    (void) close(ttysw->tfd);

#ifdef BSD_TTY_COMPAT
    /*
     * ttcompat seems to leave things in a funny state and assumes
     * (seemingly) that login will fix things up.  Do it here.
     */
    if (ioctl (0, TCGETS, &tp) == -1)
        perror("ioctl TCGETS");
    else {
        tp.c_lflag |= ECHO;
        tp.c_oflag |= ONLCR;
        tp.c_iflag |= ICRNL;
    }
    if (ioctl (0, TCSETS, &tp) == -1)
        perror("ioctl TCSETS");
#endif /* BSD_TTY_COMPAT */

#else /* ~SVR4 */
    char           *tname = ttysw->tty;
    int             fd, maxfd;
    int             uid, pid;
    char           *loginname;

    /* some assumption that things are normal */
    uid = getuid();
    pid = getpid();
    loginname = getlogin();
    shell = getenv("SHELL");

    /* find the password entry whereever it lives.. */
    if (loginname == NULL)
	passwrd = getpwuid(uid);
    else
	passwrd = getpwnam(loginname);

    if (passwrd == NULL)
	tty2_slave_exit(TTY_ERR_GET_PASSWD);

    /* initialize those things needed for the connection then exec */

    /** detach from the control terminal */
    (void) setsid();

    /** close all the open file descriptors */
    maxfd = getdtablesize();
    for (fd = 0; fd < maxfd; fd++)
	close(fd);

    /** open the standard file descriptors */
    tty2_slave_open_fds(tname);

    /** setup the standard fds to zero */
    ttysw->tfd = 0;
    ttysw->pfd = 0;

    fd = NTTYDISC;
    tty2_ioctl(1, TIOCSETD, &fd);

    /** now we have the fun of dealing with the tty modes!!! */
    tty2_set_tty_mode(ttysw, pty_original);

    /* setup the process group stuff. */
    setpgrp(0, pid);
    tty2_ioctl(1, TIOCSPGRP, &pid);
#endif /* ~SVR4 */

    /*** insure that there is a shell, from environment or passwd */
    if (shell == NULL)
	shell = passwrd->pw_shell;

    if (shell == NULL)
	shell = DEF_EXEC_CMD;

    /*** setup the arguments */
    argv[0] = txt2_calloc(1, strlen(shell) + 2);
    strcat(argv[0], shell);

    argv[1] = NULL;

    /*** insure that the correct termcap entry is being used */
    tty2_setup_environment();

    /*** copy the environment to a local version */
    XV_BZERO(localenv, sizeof(localenv));
    for (i = 0; environ[i] != NULL; i++)
	localenv[i] = environ[i];
    localenv[i] = NULL;

    /*** reset signals */
    signal(SIGINT, SIG_DFL);
    signal(SIGHUP, SIG_DFL);
    signal(SIGCHLD, SIG_DFL);

    /*** Execute the shell command */
    errno = 0;
    execve(shell, argv, localenv);

    /**** if this gets back there is something wrong! */
    perror(shell);
    tty2_slave_exit(TTY_ERR_EXECVE);
}


static void
tty2_slave_open_fds(dev_name)
    char           *dev_name;
{
    int             fd;

    /* open the fds that we need and get things going */
    fd = open(dev_name, O_RDWR);

    if (fd != 0)
	tty2_slave_exit(TTY_ERR_OPEN_TTY);

    if (dup(0) != 1)
	tty2_slave_exit(TTY_ERR_DUP1);

    if (dup(0) != 2)
	tty2_slave_exit(TTY_ERR_DUP2);

}


/* Set up the environment variables needed by the slave (i.e., shell) process */
static void
tty2_setup_environment()
{
    char           *termcap;

    /* Set TERM to "sun-cmd" */
    putenv(cmd_term);

    /* Insure that there's a valid "sun-cmd" entry in TERMCAP */
    termcap = getenv("TERMCAP");
    if (!termcap || termcap[0] != '/')
	putenv(cmd_termcap);
}
