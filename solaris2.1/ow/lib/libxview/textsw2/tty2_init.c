#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)tty2_init.c 1.13 92/03/10";
#endif
#endif

/*
 * (c) Copyright 1991 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * tty2_init.c	-- used to handle the creation and destruction of that
 * dealing with the pty interaction.
 * 
 * this contains the routines that deal with the creation and setup of the slave
 * process that is used to function as the tty emulator.
 */

#include <fcntl.h>
#ifdef SVR4
#include <sys/stropts.h>
#endif
#include <xview_private/txt2_impl.h>

/* these declarations are Sun specific in understanding pty naming	 */
#define	MAXPTYS		64
#define	CLUSTER		16


/*
 * This guy is used by the signal handlers if there is an interrupt from the
 * user in the form of ^C or reapchild. It is polled when in the input loop.
 */
short           tty2_exit_signalled;

/*
 * this looks for the next available pty slot by appempting to open slots
 * that exist until there is one for which both the pty and the tty can be
 * successfully opened. if there are problems then SYSERR is returned.
 */

static int
tty2_find_free_pty(ttysw)
    Ttysw          *ttysw;
{
    char            pname[PNAME_LEN];
    char            tname[PNAME_LEN];
    int             letter, digit;
    int             pfd, tfd;
    int             index;
    short           gotone = FALSE;


    /* this is needed for POSIX compliance */
#ifdef POSIX
    (void) setsid();
#endif

    for (index = 0; index < MAXPTYS && !gotone; index++) {

	/*
	 * name is a combination of letter for the set of sixteen and digit
	 * for the element in the current set.
	 */
	letter = (int) ('p') + index / CLUSTER;
	digit = index % CLUSTER;

	sprintf(pname, "/dev/pty%c%1x", letter, digit);
	sprintf(tname, "/dev/tty%c%1x", letter, digit);

	/* see if we can open both of these.. */
	pfd = open(pname, O_RDWR);

	if (pfd != SYSERR) {
	    tfd = open(tname, O_RDWR);

	    if (tfd != SYSERR)
		gotone = TRUE;
	}
    }


    /* if found then copy the stats back to the caller */
    if (gotone) {
	strcpy(ttysw->pty, pname);
	strcpy(ttysw->tty, tname);

	ttysw->tfd = tfd;
	ttysw->pfd = pfd;
    }
    return (gotone ? TTY_SUCCESS : TTY_FAILURE);
}





/*
 * this section of code does the creation and initialization of the
 * master/slave relationship of the slave pty process.
 */

Pkg_private int
tty2_init_ttysw(textsw, create_ttysw, command)
    Textob         *textsw;
    Ttysw         **create_ttysw;
    char           *command;
{
    Ttysw          *ttysw;
    int             slave_process;
    int             status = TTY_SUCCESS;
#ifdef SVR4
    extern char	   *ptsname();
#endif

    /* calloc() and initialize the tty object	 */
    ttysw = txt2_alloc(Ttysw);

    if (ttysw == NULL) {
	status = TTY_ERR_NO_MEMORY;
	goto error_clean;
    }
    /* determine if there is a defined program to run */
    if (command == NULL)
	command = DEF_EXEC_CMD;

    /* see if there is a slot that we can use for the connection */
    if (tty2_find_free_pty(ttysw) != TTY_SUCCESS) {
	status = TTY_ERR_NO_SLOTS;
	goto error_clean;
    }
    /* get the defaults for the tty parameters */
    tty2_get_current_modes(ttysw, &ttysw->modes.def);

    /* define the initial state of the modes */
    ttysw->modes.tmode = None;
    ttysw->modes.cur = ttysw->modes.def;
    ttysw->is_alive = TRUE;
    ttysw->parent_textsw = textsw;

#ifdef SVR4
    /*                      
     * Open /dev/ptmx to get master clone device, go through the
     * ritual to get a slave device and set it up as a tty.
     */
    if ((ttysw->pfd = open("/dev/ptmx", O_RDWR)) < 0)
        return -1;
    if (grantpt(ttysw->pfd) == -1)
        perror("grantpt");
    if (unlockpt(ttysw->pfd) == -1)
        perror("unlockpt");
    if (ioctl(ttysw->pfd, I_PUSH, "pckt") == -1) /* must use getmsg for read */
        perror("push pckt");
 
    if ((ttysw->tfd = open(ptsname(ttysw->pfd), O_RDWR))<0)
        return -1;
    if (ioctl(ttysw->tfd, I_PUSH, "ptem") == -1)
        perror("push ptem");
    if (ioctl(ttysw->tfd, I_PUSH, "ldterm") == -1)
        perror("push ldterm");
#ifdef BSD_TTY_COMPAT
    if (ioctl(ttysw->tfd, I_PUSH, "ttcompat") == -1) /* for csh */
        perror("push ttcompat");
#endif
#endif /* SVR4 */

    /* create the slave child and initialize connections.. */
    slave_process = fork();

    if (slave_process == SYSERR) {
	status = TTY_ERR_CANT_FORK;
	goto error_clean;
    }
    /* save the pid of the slave process */
    ttysw->slave_pid = slave_process;

    /* branch depending on which fork we are taking */
    if (slave_process == 0)
	/* this should never return... */
	status = tty2_start_slave_process(ttysw, command);
    else
	status = tty2_start_master_process(ttysw);

    /* load the rc file */
    status = tty2_load_rc_file(ttysw);

error_clean:

    /* this destroys whatever resources have been allocated for the tty */
    if (status != TTY_SUCCESS) {

	/* unwind whatever was created above */
	tty2_term_ttysw(ttysw);
    } else {
	/* success, return a pointer to the ttysw object */
	*create_ttysw = ttysw;

	tty2_exit_signalled = FALSE;
    }

    return status;
}

/*
 * this will terminate the connection with the pty and release memory
 */

Pkg_private void
tty2_term_ttysw(ttysw)
    Ttysw          *ttysw;
{
    /* assume that calling with a NULL pointer is handled */
    if (ttysw == NULL)
	return;

    /* reset the mode back to original */
    if (ttysw->is_alive)
	tty2_set_tty_mode(ttysw, pty_original);

    /* since this is called on the master side, zero is an unused value */
    if (ttysw->tfd != 0)
	close(ttysw->tfd);

    if (ttysw->pfd != 0)
	close(ttysw->pfd);

    /* kill off the slave process */
    if (ttysw->slave_pid != 0)
	kill(ttysw->slave_pid, SIGKILL);

    /* terminate any buffers that have been allocated */
    tty2_buffer_terminate(ttysw);

    /* delete the object */
    xv_free(ttysw);
}
