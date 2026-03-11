/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)t_unbind.c	1.8	92/07/14 SMI"	/* SVr4.0 1.3.4.1	*/

#include <sys/param.h>
#include <sys/types.h>
#include <rpc/trace.h>
#include <sys/errno.h>
#include <sys/stream.h>
#include <sys/stropts.h>
#include <sys/tihdr.h>
#include <sys/timod.h>
#include <sys/tiuser.h>
#include <sys/signal.h>
#include "_import.h"

extern int t_errno;
extern int errno;
extern struct _ti_user *_t_checkfd();
extern void _t_blocksigpoll();
extern int ioctl();

t_unbind(fd)
int fd;
{
	register struct _ti_user *tiptr;
	struct T_unbind_req *unbind_req;
	sigset_t mask;

	trace2(TR_t_unbind, 0, fd);
	if ((tiptr = _t_checkfd(fd)) == NULL) {
		trace2(TR_t_unbind, 1, fd);
		return (-1);
	}


	_t_blocksigpoll(&mask, SIG_BLOCK);
	if (_t_is_event(fd, tiptr)) {
		_t_blocksigpoll(&mask, SIG_SETMASK);
		trace2(TR_t_unbind, 1, fd);
		return (-1);
	}

	unbind_req = (struct T_unbind_req *)tiptr->ti_ctlbuf;
	unbind_req->PRIM_type = T_UNBIND_REQ;

	if (!_t_do_ioctl(fd, (caddr_t)unbind_req, sizeof(struct T_unbind_req), TI_UNBIND, NULL)) {
		_t_blocksigpoll(&mask, SIG_SETMASK);
		trace2(TR_t_unbind, 1, fd);
		return (-1);
	}
	_t_blocksigpoll(&mask, SIG_SETMASK);

	if (ioctl(fd, I_FLUSH, FLUSHRW) < 0) {
		int saved_errno = errno;
		t_errno = TSYSERR;
		trace2(TR_t_unbind, 1, fd);
		errno = saved_errno;
		return (-1);
	}

	/*
	 * clear more data in TSDU bit
	 */
	tiptr->ti_flags &= ~MORE;

	tiptr->ti_state = TLI_NEXTSTATE(T_UNBIND, tiptr->ti_state);
	trace2(TR_t_unbind, 1, fd);
	return (0);
}
