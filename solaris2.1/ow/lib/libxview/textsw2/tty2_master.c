#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)tty2_master.c 1.13 92/01/27";
#endif
#endif

/*
 * (c) Copyright 1991 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * tty2_master.c	-- used to handle the master process started.
 * 
 * this is used for the major routines that comprise the master process logic in
 * the ttysw. it includes those routines that are used to perform the major
 * tasks of dumping through the date input and pty filtered `output' in the
 * context of the current architecture.
 */

#include <fcntl.h>
#ifdef SVR4
#include <sys/filio.h>
#endif /* SVR4 */
#include <xview_private/txt2_impl.h>

#ifdef NOTUSED
static void     tty_exit_quick();
static void     tty_handle_death();
#endif /* NOTUSED */

static void	tty2_reapchild();

/*
 * this is the guy that does the interaction with the slave upon fork()
 */
Pkg_private int
tty2_start_master_process(ttysw)
    Ttysw          *ttysw;
{
    int             flags;
    int             mode = 1;
    int             status = TTY_SUCCESS;

    tty2_ioctl(ttysw->pfd, FIONBIO, &mode);

    /* add the fact that we don't want to delay if there is no data */
    flags = fcntl(ttysw->pfd, F_GETFL, 0);

    if (flags == SYSERR)
	status = TTY_FAILURE;
    else {
	flags |= FNDELAY;

	status = fcntl(ttysw->pfd, F_SETFL, flags);

	if (status == SYSERR)
	    status = TTY_FAILURE;
	else
	    status = TTY_SUCCESS;
    }

    if (status != TTY_SUCCESS)
	return status;

    /* set to the normal mode of operation */
    tty2_set_tty_mode(ttysw, pty_normal);

    /* allocate the buffers needed */
    status = tty2_buffer_init(ttysw);

    /* setup the signals we are interested in getting */

    /* any of this stuff has to go thru the notifier	 */
    /*
     * signal(SIGINT,  tty_exit_quick ); signal(SIGQUIT, tty_exit_quick );
     * signal(SIGTERM, tty_exit_quick ); signal(SIGHUP,  SIG_DFL);
     * signal(SIGCHLD, tty2_reapchild );
     */
    (void) notify_set_wait3_func(TEXTSW_PUBLIC(ttysw->parent_textsw),
				 (Notify_func) tty2_reapchild,
    /*
     * (Notify_func) (ttysw->quit_on_child_death ? tty2_reapchild :
     * tty_handle_death),
				  */ ttysw->slave_pid);

    return status;
}

#ifdef NOTUSED
/*
 * these close the connection, which will make the next read() fail
 */
static void
tty_exit_quick()
{
    tty2_exit_signalled = TRUE;
}
#endif /* NOTUSED */

/*ARGSUSED*/
static void
tty2_reapchild(client, pid, status, rusage)
    Textsw          client;
    int             pid;
#ifndef SVR4
    union wait     *status;
#else	/* SVR4 */
    int            *status;
#endif	/* SVR4 */
    struct rusage  *rusage;
{
    Textob         *textsw = TEXTSW_PRIVATE(client);

    if (!(WIFSTOPPED(*status))) {
	if (WTERMSIG(*status) || WEXITSTATUS(*status) || WCOREDUMP(*status)) {
	    (void) fprintf(stderr,
		       "A %s window has exited because its child exited.\n",
			   textsw->is_tty_mode ? "command" : "tty");

	    (void) fprintf(stderr, "Its child's process id was %d and it", pid);
	    if (WTERMSIG(*status)) {
		(void) fprintf(stderr, " died due to signal %d",
			       WTERMSIG(*status));
	    } else if (WEXITSTATUS(*status)) {
		(void) fprintf(stderr, " exited with return code %d",
			       WEXITSTATUS(*status));
	    }
	    if (WCOREDUMP(*status)) {
		(void) fprintf(stderr, " and left a core dump.\n");
	    } else {
		(void) fprintf(stderr, ".\n");
	    }
	}
	(void) xv_set(textsw->frame, FRAME_NO_CONFIRM, TRUE, 0);

	xv_destroy(textsw->frame);
    }
}

#ifdef NOTUSED
/*ARGSUSED*/
static void
tty_handle_death(client, pid, status, rusage)
    caddr_t         client;
    int             pid;
#ifndef SVR4
    union wait     *status;
#else	/* SVR4 */
    int            *status;
#endif	/* SVR4 */
    struct rusage  *rusage;
{
    fprintf(stderr, "tty_handle_death\n");

    if (!(WIFSTOPPED(*status))) {
	fprintf(stderr, "child exit with status %d\n", status->w_retcode);
	tty2_exit_signalled = TRUE;
    }
}
#endif /* NOTUSED */
