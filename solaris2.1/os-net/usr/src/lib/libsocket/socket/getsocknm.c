/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T */
/*	  All Rights Reserved   */

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)getsocknm.c	1.5	92/07/14 SMI"   /* SVr4.0 1.6   */

/*
 * +++++++++++++++++++++++++++++++++++++++++++++++++++++++++
 *		PROPRIETARY NOTICE (Combined)
 *
 * This source code is unpublished proprietary information
 * constituting, or derived under license from AT&T's UNIX(r) System V.
 * In addition, portions of such source code were derived from Berkeley
 * 4.3 BSD under license from the Regents of the University of
 * California.
 *
 *
 *
 *		Copyright Notice
 *
 * Notice of copyright on this source code product does not indicate
 * publication.
 *
 *	(c) 1986,1987,1988.1989  Sun Microsystems, Inc
 *	(c) 1983,1984,1985,1986,1987,1988,1989  AT&T.
 *		  All rights reserved.
 *
 */

#include <sys/param.h>
#include <sys/types.h>
#include <sys/errno.h>
#include <sys/stream.h>
#include <sys/ioctl.h>
#include <sys/stropts.h>
#include <sys/tihdr.h>
#include <sys/timod.h>
#include <sys/socketvar.h>
#include <sys/socket.h>
#include <sys/tiuser.h>
#include <sys/sockmod.h>
#include <sys/signal.h>

extern int	errno;

#pragma weak getsockname = _getsockname

int
_getsockname(s, name, namelen)
	register int			s;
	register struct sockaddr	*name;
	register int			*namelen;
{
	register struct _si_user	*siptr;

	if ((siptr = _s_checkfd(s)) == NULL)
		return (-1);

	if (name == NULL || namelen == NULL) {
		errno = EINVAL;
		return (-1);
	}

	return (__getsockname(siptr, name, namelen));
}

int
__getsockname(siptr, name, namelen)
	register struct _si_user	*siptr;
	register struct sockaddr	*name;
	register int			*namelen;
{
	sigset_t			mask;
	struct netbuf			netbuf;

	netbuf.len = 0;
	netbuf.maxlen = siptr->ctlsize;
	netbuf.buf = siptr->ctlbuf;

	/*
	 * Get it from sockmod.
	 */
	_s_blocksigpoll(&mask, SIG_BLOCK);
	if (_ioctl(siptr->fd, TI_GETMYNAME, (caddr_t)&netbuf) < 0) {
		switch (errno) {
			case ENXIO:
			case EPIPE:
				errno = 0;
				break;

			case ENOTTY:
			case ENODEV:
			case EINVAL:
				errno = ENOTSOCK;
				break;
		}
		if (errno) {
			_s_blocksigpoll(&mask, SIG_SETMASK);
			return (-1);
		}
	}
	_s_blocksigpoll(&mask, SIG_SETMASK);

	errno = 0;
	*namelen = _s_cpaddr(siptr, name, *namelen, netbuf.buf, netbuf.len);
	return (0);
}
