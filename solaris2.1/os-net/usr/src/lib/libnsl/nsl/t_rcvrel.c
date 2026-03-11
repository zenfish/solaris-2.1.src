/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)t_rcvrel.c	1.8	92/07/14 SMI"	/* SVr4.0 1.7.3.1	*/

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
extern int getmsg();
extern void _t_blocksigpoll();


t_rcvrel(fd)
int fd;
{
	struct strbuf ctlbuf;
	struct strbuf databuf;
	int retval;
	int flg = 0;
	union T_primitives *pptr;
	struct _ti_user *tiptr;
	sigset_t mask;

	trace2(TR_t_rcvrel, 0, fd);
	if ((tiptr = _t_checkfd(fd)) == 0) {
		trace2(TR_t_rcvrel, 1, fd);
		return (-1);
	}

	if (tiptr->ti_servtype != T_COTS_ORD) {
		t_errno = TNOTSUPPORT;
		trace2(TR_t_rcvrel, 1, fd);
		return (-1);
	}

	_t_blocksigpoll(&mask, SIG_BLOCK);
	if ((retval = t_look(fd)) < 0) {
		_t_blocksigpoll(&mask, SIG_SETMASK);
		trace2(TR_t_rcvrel, 1, fd);
		return (-1);
	}

	if (retval == T_DISCONNECT) {
		_t_blocksigpoll(&mask, SIG_SETMASK);
		t_errno = TLOOK;
		trace2(TR_t_rcvrel, 1, fd);
		return (-1);
	}

	if (tiptr->ti_lookflg && (*((long *)tiptr->ti_lookcbuf) == T_ORDREL_IND)) {
		tiptr->ti_lookflg = 0;
		_t_blocksigpoll(&mask, SIG_SETMASK);

		tiptr->ti_state = TLI_NEXTSTATE(T_RCVREL, tiptr->ti_state);
		trace2(TR_t_rcvrel, 1, fd);
		return (0);
	} else {
		if (retval != T_ORDREL) {
			_t_blocksigpoll(&mask, SIG_SETMASK);
			t_errno = TNOREL;
			trace2(TR_t_rcvrel, 1, fd);
			return (-1);
		}
	}

	/*
	 * get ordrel off read queue.
	 * use ctl and rcv buffers
	 */
	ctlbuf.maxlen = tiptr->ti_ctlsize;
	ctlbuf.len = 0;
	ctlbuf.buf = tiptr->ti_ctlbuf;
	databuf.maxlen = tiptr->ti_rcvsize;
	databuf.len = 0;
	databuf.buf = tiptr->ti_rcvbuf;

	if ((retval = getmsg(fd, &ctlbuf, &databuf, &flg)) < 0) {
		int saved_errno = errno;
		_t_blocksigpoll(&mask, SIG_SETMASK);
		t_errno = TSYSERR;
		trace2(TR_t_rcvrel, 1, fd);
		errno = saved_errno;
		return (-1);
	}

	_t_blocksigpoll(&mask, SIG_SETMASK);
	/*
	 * did I get entire message?
	 */
	if (retval) {
		t_errno = TSYSERR;
		trace2(TR_t_rcvrel, 1, fd);
		errno = EIO;
		return (-1);
	}
	pptr = (union T_primitives *)ctlbuf.buf;

	if ((ctlbuf.len < sizeof(struct T_ordrel_ind)) ||
	    (pptr->type != T_ORDREL_IND)) {
		t_errno = TSYSERR;
		trace2(TR_t_rcvrel, 1, fd);
		errno = EPROTO;
		return (-1);
	}

	tiptr->ti_state = TLI_NEXTSTATE(T_RCVREL, tiptr->ti_state);
	trace2(TR_t_rcvrel, 1, fd);
	return (0);
}
