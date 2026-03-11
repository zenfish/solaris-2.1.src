/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)t_getname.c	1.8	92/07/21 SMI"
		/* SVr4.0 1.1.1.1	*/

#include <sys/errno.h>
#include <sys/types.h>
#include <rpc/trace.h>
#include <sys/stream.h>
#include <sys/stropts.h>
#include <sys/tihdr.h>
#include <sys/tiuser.h>
#include <sys/timod.h>
#include <sys/signal.h>
#include "_import.h"


extern int t_errno;
extern int errno;
extern void _t_blocksigpoll();
extern int ioctl();

t_getname(fd, name, type)
int fd;
struct netbuf *name;
register int type;
{
	sigset_t mask;

	trace3(TR_t_getname, 0, fd, type);
	if (!name || ((type != LOCALNAME) && (type != REMOTENAME))) {
		errno = EINVAL;
		trace3(TR_t_getname, 1, fd, type);
		return (-1);
	}

	if (_t_checkfd(fd) == 0) {
		trace3(TR_t_getname, 1, fd, type);
		return (-1);
	}

	_t_blocksigpoll(&mask, SIG_BLOCK);

	if (type == LOCALNAME) {
		if (ioctl(fd, TI_GETMYNAME, name) < 0) {
			int saved_errno = errno;
			_t_blocksigpoll(&mask, SIG_SETMASK);
			t_errno = TSYSERR;
			trace3(TR_t_getname, 1, fd, type);
			errno = saved_errno;
			return (-1);
		}
	} else {	/* REMOTENAME */
		if (ioctl(fd, TI_GETPEERNAME, name) < 0) {
			int saved_errno = errno;
			_t_blocksigpoll(&mask, SIG_SETMASK);
			t_errno = TSYSERR;
			trace3(TR_t_getname, 1, fd, type);
			errno = saved_errno;
			return (-1);
		}
	}

	_t_blocksigpoll(&mask, SIG_SETMASK);

	trace3(TR_t_getname, 1, fd, type);
	return (0);
}
