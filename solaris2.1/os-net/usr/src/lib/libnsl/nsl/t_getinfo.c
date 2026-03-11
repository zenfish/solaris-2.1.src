/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)t_getinfo.c	1.8	92/07/14 SMI"	/* SVr4.0 1.5	*/
#include <sys/errno.h>
#include <sys/types.h>
#include <rpc/trace.h>
#include <sys/stream.h>
#include <sys/stropts.h>
#include <sys/tihdr.h>
#include <sys/timod.h>
#include <sys/tiuser.h>
#include <sys/signal.h>
#include "_import.h"


extern int t_errno;
extern int errno;
extern void _t_blocksigpoll();

t_getinfo(fd, info)
int fd;
register struct t_info *info;
{
	struct T_info_ack inforeq;
	int retlen;
	sigset_t mask;

	trace2(TR_t_getinfo, 0, fd);
	if (_t_checkfd(fd) == 0) {
		trace2(TR_t_getinfo, 1, fd);
		return (-1);
	}

	_t_blocksigpoll(&mask, SIG_BLOCK);
	inforeq.PRIM_type = T_INFO_REQ;

	if (!_t_do_ioctl(fd, (caddr_t)&inforeq, sizeof(struct T_info_req), TI_GETINFO, &retlen)) {
		_t_blocksigpoll(&mask, SIG_SETMASK);
		trace2(TR_t_getinfo, 1, fd);
		return (-1);
	}
		
	_t_blocksigpoll(&mask, SIG_SETMASK);
	if (retlen != sizeof(struct T_info_ack)) {
		t_errno = TSYSERR;
		trace2(TR_t_getinfo, 1, fd);
		errno = EIO;
		return (-1);
	}

	info->addr = inforeq.ADDR_size;
	info->options = inforeq.OPT_size;
	info->tsdu = inforeq.TSDU_size;
	info->etsdu = inforeq.ETSDU_size;
	info->connect = inforeq.CDATA_size;
	info->discon = inforeq.DDATA_size;
	info->servtype = inforeq.SERV_type;

	trace2(TR_t_getinfo, 1, fd);
	return (0);
}
