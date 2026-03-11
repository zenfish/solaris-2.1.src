/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)t_look.c	1.7	92/07/14 SMI"	/* SVr4.0 1.2	*/

#include <sys/param.h>
#include <sys/types.h>
#include <rpc/trace.h>
#include <sys/errno.h>
#include <sys/stream.h>
#include <sys/stropts.h>
#include <sys/tihdr.h>
#include <sys/timod.h>
#include <sys/tiuser.h>
#include "_import.h"


extern int t_errno;
extern int errno;
extern struct _ti_user *_t_checkfd();
extern int ioctl();


t_look(fd)
int fd;
{
	struct strpeek strpeek;
	int retval;
	union T_primitives *pptr;
	register struct _ti_user *tiptr;
	long type;

	trace2(TR_t_look, 0, fd);
	if ((tiptr = _t_checkfd(fd)) == NULL) {
		trace2(TR_t_look, 1, fd);
		return (-1);
	}

	strpeek.ctlbuf.maxlen = sizeof(long);
	strpeek.ctlbuf.len = 0;
	strpeek.ctlbuf.buf = tiptr->ti_ctlbuf;
	strpeek.databuf.maxlen = 0;
	strpeek.databuf.len = 0;
	strpeek.databuf.buf = NULL;
	strpeek.flags = 0;

	if ((retval = ioctl(fd, I_PEEK, &strpeek)) < 0) {
		trace2(TR_t_look, 1, fd);
		return (T_ERROR);
	}

	/*
	 * if something there and cnt part also there
	 */
	if (tiptr->ti_lookflg || (retval && (strpeek.ctlbuf.len >= sizeof(long)))) {
		pptr = (union T_primitives *)strpeek.ctlbuf.buf;
		if (tiptr->ti_lookflg) {
			if (((type = *((long *)tiptr->ti_lookcbuf)) != T_DISCON_IND) &&
		    	    (retval && (pptr->type == T_DISCON_IND))) {
				type = pptr->type;
				tiptr->ti_lookflg = 0;
			}
		} else
			type = pptr->type;

		switch(type) {

		case T_CONN_IND:
			trace2(TR_t_look, 1, fd);
			return (T_LISTEN);

		case T_CONN_CON:
			trace2(TR_t_look, 1, fd);
			return (T_CONNECT);

		case T_DISCON_IND:
			trace2(TR_t_look, 1, fd);
			return (T_DISCONNECT);

		case T_DATA_IND:
		case T_UNITDATA_IND:
			trace2(TR_t_look, 1, fd);
			return (T_DATA);

		case T_EXDATA_IND:
			trace2(TR_t_look, 1, fd);
			return (T_EXDATA);

		case T_UDERROR_IND:
			trace2(TR_t_look, 1, fd);
			return (T_UDERR);

		case T_ORDREL_IND:
			trace2(TR_t_look, 1, fd);
			return (T_ORDREL);

		default:
			t_errno = TSYSERR;
			trace2(TR_t_look, 1, fd);
			errno = EPROTO;
			return (-1);
		}
	}

	/*
	 * if something there put no control part
	 * it must be data
	 */
	if (retval && (strpeek.ctlbuf.len <= 0)) {
		trace2(TR_t_look, 1, fd);
		return (T_DATA);
	}

	/*
	 * if msg there and control
	 * part not large enough to determine type?
	 * it must be illegal TLI message
	 */
	if (retval && (strpeek.ctlbuf.len > 0)) {
		t_errno = TSYSERR;
		trace2(TR_t_look, 1, fd);
		errno = EPROTO;
		return (-1);
	}
	trace2(TR_t_look, 1, fd);
	return (0);
}
