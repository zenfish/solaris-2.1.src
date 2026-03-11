/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)t_rcvconnect.c	1.6	92/07/14 SMI"	/* SVr4.0 1.3	*/

#include <sys/types.h>
#include <rpc/trace.h>
#include <sys/tiuser.h>
#include <sys/param.h>
#include <sys/timod.h>
#include "_import.h"

extern int t_errno;
extern rcv_conn_con();
extern struct _ti_user *_t_checkfd();


t_rcvconnect(fd, call)
int fd;
struct t_call *call;
{
	register struct _ti_user *tiptr;
	int retval;

	trace2(TR_t_rcvconnect, 0, fd);
	if ((tiptr = _t_checkfd(fd)) == NULL) {
		trace2(TR_t_rcvconnect, 1, fd);
		return (-1);
	}

	if (((retval = _rcv_conn_con(fd, call)) == 0) || (t_errno == TBUFOVFLW))
		tiptr->ti_state = TLI_NEXTSTATE(T_RCVCONNECT, tiptr->ti_state);
	trace2(TR_t_rcvconnect, 1, fd);
	return (retval);
}
