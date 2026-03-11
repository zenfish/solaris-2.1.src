/*
 * Copyright (c) 1987 by Sun Microsystems, Inc.
 */

#ident	"@(#)tty_ptyconf.c	1.7	92/07/21 SMI"
		/* SunOS-4.1 1.2	*/

/*
 * Pseudo-terminal driver.
 *
 * Configuration dependent variables
 */

#include <sys/param.h>
#include <sys/termios.h>
#include <sys/stropts.h>
#include <sys/stream.h>
#include <sys/tty.h>
#include <sys/ptyvar.h>

#ifndef	NOLDPTY
#define	NOLDPTY	48		/* crude XXX */
#endif

int	npty = NOLDPTY;

struct	pty pty_softc[NOLDPTY];

struct pollhead ptcph;		/* poll head for ptcpoll() use */
