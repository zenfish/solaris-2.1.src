#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)tty2_misc.c 1.10 92/03/10";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * tty2_misc.c	-- misc routines needed for the tty code.
 */

#include <xview_private/txt2_impl.h>

extern void     setenv();
extern int      errno;
extern int      getpid();

#ifdef NOTUSED
/*
 * this routine is used to create/change anything that programmatically is
 * used by the external world in regard to the tty connection that we have
 * going. this will expand as I understand what is needed..
 */
tty2_set_external_world(ttyfo)
    Tty_info       *ttyfo;
{
    char            string[255];

    /* update external environment variable the describes the tty */
    XV_BZERO(string, sizeof(string));
    sprintf(string,		/* this is the expected format (!!) */
	    "%ld,%ld,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",
	    ttyfo->lined,
	    ttyfo->lmode,
	    ttyfo->tparam.sg_ispeed,
	    ttyfo->tparam.sg_ospeed,
	    ttyfo->tparam.sg_erase,
	    ttyfo->tparam.sg_kill,
	    ttyfo->tparam.sg_flags,
	    ttyfo->tchars.t_intrc,
	    ttyfo->tchars.t_quitc,
	    ttyfo->tchars.t_startc,
	    ttyfo->tchars.t_stopc,
	    ttyfo->tchars.t_eofc,
	    ttyfo->tchars.t_brkc,
	    ttyfo->ltchars.t_suspc,
	    ttyfo->ltchars.t_dsuspc,
	    ttyfo->ltchars.t_rprntc,
	    ttyfo->ltchars.t_flushc,
	    ttyfo->ltchars.t_werasc,
	    ttyfo->ltchars.t_lnextc);

    /* set the environment variable to the string that we have generated */
    /* setenv( "WINDOW_TTYPARAMS", string );  (error w/ link right now..) */
}


/*
 * this loads the external world understanding of the tty info a struct.
 */
tty2_get_external_world(ttyfo)
    Tty_info       *ttyfo;
{
    char           *string;

    /* get external environment variable the describes the tty */
    string = (char *) getenv("WINDOW_TTYPARAMS");

    sprintf(string,		/* this is the expected format (!!) */
	    "%ld,%ld,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",
	    &ttyfo->lined,
	    &ttyfo->lmode,
	    &ttyfo->tparam.sg_ispeed,
	    &ttyfo->tparam.sg_ospeed,
	    &ttyfo->tparam.sg_erase,
	    &ttyfo->tparam.sg_kill,
	    &ttyfo->tparam.sg_flags,
	    &ttyfo->tchars.t_intrc,
	    &ttyfo->tchars.t_quitc,
	    &ttyfo->tchars.t_startc,
	    &ttyfo->tchars.t_stopc,
	    &ttyfo->tchars.t_eofc,
	    &ttyfo->tchars.t_brkc,
	    &ttyfo->ltchars.t_suspc,
	    &ttyfo->ltchars.t_dsuspc,
	    &ttyfo->ltchars.t_rprntc,
	    &ttyfo->ltchars.t_flushc,
	    &ttyfo->ltchars.t_werasc,
	    &ttyfo->ltchars.t_lnextc);
}
#endif /* NOTUSED */

/*
 * === the following are routines that are used by the slave pty proc. ===
 */
/*
 * one of the error handling routines, this returns the string value that is
 * associated with the error that has occurred.
 */
static char    *
tty_convert_errnum(err_num)
    int             err_num;
{
    char           *p;

    switch (err_num) {
      case TTY_ERR_IOCTL:
	p = "TTY_ERR_IOCTL";
	break;
      case TTY_ERR_BAD_MODE:
	p = "TTY_ERR_BAD_MODE";
	break;
      case TTY_ERR_GET_PASSWD:
	p = "TTY_ERR_GET_PASSWD";
	break;
      case TTY_ERR_OPEN_CONTROL:
	p = "TTY_ERR_OPEN_CONTROL";
	break;
      case TTY_ERR_EXECVE:
	p = "TTY_ERR_EXECVE";
	break;
      case TTY_ERR_OPEN_TTY:
	p = "TTY_ERR_OPEN_TTY";
	break;
      case TTY_ERR_DUP1:
	p = "TTY_ERR_DUP1";
	break;
      case TTY_ERR_DUP2:
	p = "TTY_ERR_DUP2";
	break;
      default:
	p = "**Unknown slave error**";
	break;
    }

    return p;
}

/*
 * this is the routine that is called when there is an error getting the
 * initialization or the workings of the ttysw slave process.
 */
Pkg_private void
tty2_slave_exit(err_num)
    int             err_num;
{
    FILE           *file;

    /* output this to the console */
    file = fopen(DEF_ERR_OUTPUT, "a");

    if (file == NULL)
	file = fopen(DEF_ERR_OUTPUT2, "a");

    if (file != NULL) {
	fprintf(file, "ttysw: slave error `%s', errno(%d)\n",
		tty_convert_errnum(err_num), errno);
	fclose(file);
    }
    /* if there is debugger, time to use it */
    exit(err_num);
}


/*
 * this is the master place that all the ioctls happen. this is used because
 * we want to insure that the ioctl problems are trapped and there is error
 * output if problems occur.
 */
Pkg_private int
tty2_ioctl(fd, iotype, args)
    int             fd;
    int             iotype;
    void           *args;
{
    int             status;

    status = ioctl(fd, iotype, args);

    if (status == SYSERR)
	tty2_slave_exit(TTY_ERR_IOCTL);
    return status;
}

/*
 * this returns status as to if there are pending bytes in pty stream
 */
Pkg_private int
tty2_check_for_pending(ttysw)
    Ttysw          *ttysw;
{
    Tty_pty_buf    *tbuf = ttysw->cur_read;

    /* if it is unused currently see if there is more to read */
    if (tbuf->is_active == FALSE)
	(void) tty2_read_bytes(ttysw);

    return tbuf->is_active;
}

