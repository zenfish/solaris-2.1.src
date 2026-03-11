#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)tty2_mode.c 1.9 92/03/10";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * tty_mode.c	-- used to handle the modes of the tty connection
 * 
 * this contains the routines that deal with the modes that are understood in
 * the tty logic.
 */

#include <xview_private/txt2_impl.h>

/*
 * the following two routines set all the parameters of the tty connection
 * according to the Tty_info structure that is passed.
 */
Pkg_private void
tty2_get_current_modes(ttysw, ttyfo)
    Ttysw          *ttysw;
    Tty_info       *ttyfo;
{
    /* get the current values of everything */
#ifndef SVR4
    tty2_ioctl(ttysw->tfd, TIOCGETD, (char *) &ttyfo->lined);
    tty2_ioctl(ttysw->tfd, TIOCLGET, (char *) &ttyfo->lmode);
    tty2_ioctl(ttysw->tfd, TIOCGETP, (char *) &ttyfo->tparam);
    tty2_ioctl(ttysw->tfd, TIOCGETC, (char *) &ttyfo->tchars);
    tty2_ioctl(ttysw->tfd, TIOCGLTC, (char *) &ttyfo->ltchars);
#endif /* ~SVR4 */
}

Pkg_private void
tty2_set_current_modes(ttysw, ttyfo)
    Ttysw          *ttysw;
    Tty_info       *ttyfo;
{
    /* set the current values of everything */
#ifndef SVR4
    tty2_ioctl(ttysw->tfd, TIOCSETD, (char *) &ttyfo->lined);
    tty2_ioctl(ttysw->tfd, TIOCLSET, (char *) &ttyfo->lmode);
    tty2_ioctl(ttysw->tfd, TIOCSETP, (char *) &ttyfo->tparam);
    tty2_ioctl(ttysw->tfd, TIOCSETC, (char *) &ttyfo->tchars);
    tty2_ioctl(ttysw->tfd, TIOCSLTC, (char *) &ttyfo->ltchars);
#endif /* ~SVR4 */

    /* tty2_ioctl( ttysw->pfd, TIOCREMOTE, (char*)&ttyfo->remote 	); */
}


/*
 * this is used to set the major modes that are handled by the package. this
 * is intended (at the outset) to shield the actual code from getting nasty
 * all over the place..
 */
Pkg_private void
tty2_set_tty_mode(ttysw, mode)
    Ttysw          *ttysw;
    Tty_mode        mode;
{
    Tty_info       *tinfo = &ttysw->modes.cur;
    Tty_info       *dinfo = &ttysw->modes.def;
    short           set_all_modes = TRUE;

#define	RESET(var,val)	{if(var==0||((var&0377)==0377)) var = val;};

    /* if we are already in the desired mode, do nothing */
    if (ttysw->modes.tmode == mode)
	return;

    /* change to the specified mode (Unix hell here..) */
    switch (mode) {
      case pty_original:
	*tinfo = *dinfo;
	tinfo->remote = TRUE;
	break;
      case pty_normal:
	*tinfo = *dinfo;

#ifndef SVR4
	tinfo->tparam.sg_flags &= ~(RAW | CBREAK | VTDELAY | ALLDELAY);
	tinfo->tparam.sg_flags |= XTABS | ECHO | CRMOD | ANYP;

	tinfo->tparam.sg_ispeed = B38400;
	tinfo->tparam.sg_ospeed = B38400;

	RESET(tinfo->tparam.sg_erase, CERASE);
	RESET(tinfo->tparam.sg_kill, CKILL);

	RESET(tinfo->tchars.t_intrc, CINTR);
	RESET(tinfo->tchars.t_quitc, CQUIT);
	RESET(tinfo->tchars.t_startc, CSTART);
	RESET(tinfo->tchars.t_stopc, CSTOP);
	RESET(tinfo->tchars.t_eofc, CEOF);

	/* tinfo->tchars.t_brkc untouched as the virgin snow.. */

	RESET(tinfo->ltchars.t_suspc, CSUSP);
	RESET(tinfo->ltchars.t_dsuspc, CDSUSP);
	RESET(tinfo->ltchars.t_rprntc, CRPRNT);
	RESET(tinfo->ltchars.t_flushc, CFLUSH);
	RESET(tinfo->ltchars.t_werasc, CWERASE);
	RESET(tinfo->ltchars.t_lnextc, CLNEXT);

	tinfo->lined = NTTYDISC;
	tinfo->lmode = (LPENDIN | LCRTBS | LCRTERA |
			LCRTKIL | LCTLECH | LDECCTQ | LPASS8);
#endif /* ~SVR4 */

	tinfo->remote = TRUE;
	break;

      case pty_local:
#ifndef SVR4
	tinfo->tparam.sg_flags &= ~(CRMOD | ECHO | CBREAK);
	tinfo->tparam.sg_flags |= RAW;
#endif /* ~SVR4 */
	tinfo->remote = FALSE;
	set_all_modes = FALSE;
	break;
      case pty_remote:
#ifndef SVR4
	tinfo->tparam.sg_flags &= ~(CRMOD | ECHO | RAW);
	tinfo->tparam.sg_flags |= CBREAK;
#endif /* ~SVR4 */
	tinfo->remote = TRUE;
	set_all_modes = FALSE;
	break;
      default:			/* this should never happen!! */
	tty2_slave_exit(TTY_ERR_BAD_MODE);
    }

    /* update which current mode has been selected */
    ttysw->modes.tmode = mode;

    /* put into place whatever has been setup above */
    if (set_all_modes)
	tty2_set_current_modes(ttysw, tinfo);
    else {
	/* these seem to be unneeded for current time */
	/* tty2_ioctl( ttysw->pfd, TIOCREMOTE, &tinfo->remote );	 */
	/* tty2_ioctl( ttysw->tfd, TIOCSETP,   &tinfo->tparam );	 */
    }

    /* load whatever has been set with actual values */
    tty2_get_current_modes(ttysw, tinfo);
}
