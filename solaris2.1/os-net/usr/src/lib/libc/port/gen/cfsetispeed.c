/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)cfsetispeed.c	1.6	92/07/14 SMI"	/* SVr4.0 1.1	*/

#ifdef __STDC__
	#pragma weak cfsetispeed = _cfsetispeed
#endif
#include "synonyms.h"
#include <sys/termios.h>

/*
 *sets the input baud rate stored in c_cflag to speed
 */

int cfsetispeed(termios_p, speed)
struct termios *termios_p;
speed_t speed;
{
	/*
	 * If the input speed is zero, set it to output speed
	 */
	if (speed == 0)
		speed = termios_p->c_cflag & CBAUD;
	termios_p->c_cflag =
	    (termios_p->c_cflag & ~CIBAUD) | ((speed << 16) & CIBAUD);
	return(0);
}
