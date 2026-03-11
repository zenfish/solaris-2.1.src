/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)t_sync.c	1.9	92/08/14 SMI"	/* SVr4.0 1.4.4.1	*/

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


extern struct _ti_user *_ti_user;
extern int t_errno;
extern int errno;
extern long openfiles;
extern struct _ti_user *_t_checkfd();
extern void free();
extern char *calloc();
extern void _t_blocksigpoll();
extern int ioctl();
extern long ulimit();
extern _null_tiptr();


t_sync(fd)
int fd;
{
	register struct _ti_user *tiptr;

	/*
	 * Initialize "openfiles" - global variable
  	 * containing number of open files allowed
	 * per process.
	 */
	trace2(TR_t_sync, 0, fd);
	openfiles = OPENFILES;

	/*
	 * In case of fork/exec'd servers, _t_checkfd() has all
	 * the code to synchronize the tli data structures.
	 * the code in t_checkfd/t_restore_state was previously part of
	 * t_sync() itself
	 *
	 */

	if ((tiptr = _t_checkfd(fd)) == NULL) {
		trace2(TR_t_sync, 1, fd);
		return(-1);
	}
	trace2(TR_t_sync, 1, fd);
	return(tiptr->ti_state);
}
