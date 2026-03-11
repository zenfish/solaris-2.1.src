/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)t_connect.c	1.8	92/07/14 SMI"	/* SVr4.0 1.7	*/

#include <sys/param.h>
#include <sys/types.h>
#include <rpc/trace.h>
#include <sys/stropts.h>
#include <sys/timod.h>
#include <sys/tiuser.h>
#include <sys/fcntl.h>
#include <sys/signal.h>
#include <sys/errno.h>
#include "_import.h"

extern snd_conn_req(), rcv_conn_con();
extern t_errno;
extern int errno;
extern struct _ti_user *_t_checkfd();
extern int fcntl();

t_connect(fd, sndcall, rcvcall)
int fd;
struct t_call *sndcall;
struct t_call *rcvcall;
{
	int fctlflg;
	register struct _ti_user *tiptr;

	trace2(TR_t_connect, 0, fd);
	if ((tiptr = _t_checkfd(fd)) == NULL) {
		trace2(TR_t_connect, 1, fd);
		return (-1);
	}

	if (_snd_conn_req(fd, sndcall) < 0) {
		trace2(TR_t_connect, 1, fd);
		return (-1);
	}

	if ((fctlflg = fcntl(fd, F_GETFL, 0)) < 0) {
		int saved_errno = errno;
		t_errno = TSYSERR;
		trace2(TR_t_connect, 1, fd);
		errno = saved_errno;
		return (-1);
	}

	if (fctlflg & (O_NDELAY | O_NONBLOCK)) {
		tiptr->ti_state = TLI_NEXTSTATE(T_CONNECT2, tiptr->ti_state);
		t_errno = TNODATA;
		trace2(TR_t_connect, 1, fd);
		return (-1);
	}

	if (_rcv_conn_con(fd, rcvcall) < 0) {
		if (t_errno == TLOOK)
			tiptr->ti_state = TLI_NEXTSTATE(T_CONNECT2, tiptr->ti_state);
		else if (t_errno == TBUFOVFLW)
			tiptr->ti_state = TLI_NEXTSTATE(T_CONNECT1, tiptr->ti_state);
		trace2(TR_t_connect, 1, fd);
		return (-1);
	}

	tiptr->ti_state = TLI_NEXTSTATE(T_CONNECT1, tiptr->ti_state);
	trace2(TR_t_connect, 1, fd);
	return (0);
}
