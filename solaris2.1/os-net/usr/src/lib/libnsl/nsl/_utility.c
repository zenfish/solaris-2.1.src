/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)_utility.c	1.10	92/09/11 SMI"	/* SVr4.0 1.11	*/
#include <sys/param.h>
#include <sys/types.h>
#include <rpc/trace.h>
#include <sys/errno.h>
#include <sys/stropts.h>
#include <sys/stream.h>
#include <sys/tihdr.h>
#include <sys/timod.h>
#include <sys/tiuser.h>
#include <sys/fcntl.h>
#include <sys/signal.h>
#include "_import.h"

#define	DEFSIZE 2048

extern struct _ti_user *_ti_user;
extern int t_errno;
extern int errno;
extern long openfiles;
extern char *calloc();
extern char *memcpy();
extern void free();
extern ioctl(), getmsg();
extern long ulimit();
extern int fcntl();
void _t_blocksigpoll();

/*
 * Checkfd - checks validity of file descriptor
 */

struct _ti_user *
_t_checkfd(fd)
int fd;
{
	extern int _t_restore_state();

	trace2(TR__t_checkfd, 0, fd);
	if (fd < 0) {
		t_errno = TBADF;
		trace2(TR__t_checkfd, 1, fd);
		return (NULL);
	}
	if ((fd > (openfiles -1)) || (_ti_user == NULL) ||
	    !(_ti_user[fd].ti_flags & USED)) {
		/*
		 * try to get state back.
		 * _t_restore_state sets t_errno.
		 */
		if (_t_restore_state(fd) < 0) {
			trace2(TR__t_checkfd, 1, fd);
			return (NULL);
		}
	}
	trace2(TR__t_checkfd, 1, fd);
	return (&_ti_user[fd]);
}

/*
 * copy data to output buffer and align it as in input buffer
 * This is to ensure that if the user wants to align a network
 * addr on a non-word boundry then it will happen.
 */
void
_t_aligned_copy(buf, len, init_offset, datap, rtn_offset)
char *buf;
char *datap;
long *rtn_offset;
{
	trace1(TR__t_aligned_copy, 0);
	*rtn_offset = ROUNDUP(init_offset) + ((unsigned int)datap&0x03);
	memcpy((char *)(buf + *rtn_offset), datap, (int)len);
	trace1(TR__t_aligned_copy, 1);
}


/*
 * Max - return max between two ints
 */
_t_max(x, y)
int x;
int y;
{
	trace3(TR__t_max, 0, x, y);
	if (x > y) {
		trace3(TR__t_max, 1, x, y);
		return (x);
	} else {
		trace3(TR__t_max, 1, x, y);
		return (y);
	}
}

/*
 * put data and control info in look buffer
 *
 * The only thing that can be in look buffer is a T_discon_ind,
 * T_ordrel_ind or a T_uderr_ind.
 */
void
_t_putback(tiptr, dptr, dsize, cptr, csize)
struct _ti_user *tiptr;
caddr_t dptr;
int dsize;
caddr_t cptr;
int csize;
{
	trace3(TR__t_putback, 0, dsize, csize);
	memcpy(tiptr->ti_lookdbuf, dptr, dsize);
	memcpy(tiptr->ti_lookcbuf, cptr, csize);
	tiptr->ti_lookdsize = dsize;
	tiptr->ti_lookcsize = csize;
	tiptr->ti_lookflg++;
	trace3(TR__t_putback, 1, dsize, csize);

}

/*
 * Is there something that needs attention?
 */

_t_is_event(fd, tiptr)
int fd;
struct _ti_user *tiptr;
{
	int size, retval;

	trace2(TR__t_is_event, 0, fd);
	if ((retval = ioctl(fd, I_NREAD, &size)) < 0) {
		int saved_errno = errno;
		t_errno = TSYSERR;
		trace2(TR__t_is_event, 1, fd);
		errno = saved_errno;
		return (1);
	}

	if (retval || tiptr->ti_lookflg) {
		t_errno = TLOOK;
		trace2(TR__t_is_event, 1, fd);
		return (1);
	}
	trace2(TR__t_is_event, 1, fd);
	return (0);
}

/*
 * wait for T_OK_ACK
 */
_t_is_ok(fd, tiptr, type)
int fd;
register struct _ti_user *tiptr;
long type;
{

	struct strbuf ctlbuf;
	struct strbuf rcvbuf;
	register union T_primitives *pptr;
	int flags = 0;
	int retval, cntlflag;
	int size;

	trace2(TR__t_is_ok, 0, fd);
	cntlflag = fcntl(fd, F_GETFL, 0);
	fcntl(fd, F_SETFL, fcntl(fd, F_GETFL, 0) & ~(O_NDELAY | O_NONBLOCK));

	ctlbuf.len = 0;
	ctlbuf.buf = tiptr->ti_ctlbuf;
	ctlbuf.maxlen = tiptr->ti_ctlsize;
	rcvbuf.maxlen = tiptr->ti_rcvsize;
	rcvbuf.len = 0;
	rcvbuf.buf = tiptr->ti_rcvbuf;
	flags = RS_HIPRI;

	while ((retval = getmsg(fd, &ctlbuf, &rcvbuf, &flags)) < 0) {
		int saved_errno = errno;
		if (errno == EINTR)
			continue;
		t_errno = TSYSERR;
		trace2(TR__t_is_ok, 1, fd);
		errno = saved_errno;
		return (0);
	}

	/* did I get entire message */
	if (retval) {
		t_errno = TSYSERR;
		trace2(TR__t_is_ok, 1, fd);
		errno = EIO;
		return (0);
	}

	/*
	 * is ctl part large enough to determine type?
	 */
	if (ctlbuf.len < sizeof (long)) {
		t_errno = TSYSERR;
		trace2(TR__t_is_ok, 1, fd);
		errno = EPROTO;
		return (0);
	}

	fcntl(fd, F_SETFL, cntlflag);

	pptr = (union T_primitives *)ctlbuf.buf;

	switch (pptr->type) {
		case T_OK_ACK:
			if ((ctlbuf.len < sizeof (struct T_ok_ack)) ||
			    (pptr->ok_ack.CORRECT_prim != type)) {
				t_errno = TSYSERR;
				trace2(TR__t_is_ok, 1, fd);
				errno = EPROTO;
				return (0);
			}
			trace2(TR__t_is_ok, 1, fd);
			return (1);

		case T_ERROR_ACK:
			if ((ctlbuf.len < sizeof (struct T_error_ack)) ||
			    (pptr->error_ack.ERROR_prim != type)) {
				t_errno = TSYSERR;
				trace2(TR__t_is_ok, 1, fd);
				errno = EPROTO;
				return (0);
			}
			/*
			 * if error is out of state and there is something
			 * on read queue, then indicate to user that
			 * there is something that needs attention
			 */
			if (pptr->error_ack.TLI_error == TOUTSTATE) {
				if ((retval = ioctl(fd, I_NREAD, &size)) < 0) {
					int saved_errno = errno;
					t_errno = TSYSERR;
					trace2(TR__t_is_ok, 1, fd);
					errno = saved_errno;
					return (0);
				}
				if (retval)
					t_errno = TLOOK;
				else
					t_errno = TOUTSTATE;
				trace2(TR__t_is_ok, 1, fd);
			} else {
				t_errno = pptr->error_ack.TLI_error;
				trace2(TR__t_is_ok, 1, fd);
				if (t_errno == TSYSERR)
					errno = pptr->error_ack.UNIX_error;
			}
			return (0);

		default:
			t_errno = TSYSERR;
			trace2(TR__t_is_ok, 1, fd);
			errno = EPROTO;
			return (0);
	}
}

/*
 * timod ioctl
 */
_t_do_ioctl(fd, buf, size, cmd, retlen)
char *buf;
int *retlen;
{
	int retval;
	struct strioctl strioc;

	trace1(TR__t_do_ioctl, 0);
	strioc.ic_cmd = cmd;
	strioc.ic_timout = -1;
	strioc.ic_len = size;
	strioc.ic_dp = buf;

	if ((retval = ioctl(fd, I_STR, &strioc)) < 0) {
		int saved_errno = errno;
		t_errno = TSYSERR;
		trace1(TR__t_do_ioctl, 1);
		errno = saved_errno;
		return (0);
	}

	if (retval) {
		t_errno = retval&0xff;
		trace1(TR__t_do_ioctl, 1);
		if (t_errno == TSYSERR)
			errno = (retval >>  8)&0xff;
		return (0);
	}
	if (retlen)
		*retlen = strioc.ic_len;
	trace1(TR__t_do_ioctl, 1);
	return (1);
}

/*
 * alloc scratch buffers and look buffers
 */

/* ARGSUSED */
_t_alloc_bufs(fd, tiptr, info)
register struct _ti_user *tiptr;
struct T_info_ack info;
{
	unsigned size1, size2;
	unsigned csize, dsize, asize, osize;
	char *ctlbuf, *rcvbuf;
	char *lookdbuf, *lookcbuf;

	trace2(TR__t_alloc_bufs, 0, fd);
	csize = _t_setsize(info.CDATA_size);
	dsize = _t_setsize(info.DDATA_size);

	size1 = _t_max(csize, dsize);

	if (size1 > 0) {
		if ((rcvbuf = calloc(1, size1)) == NULL) {
			trace2(TR__t_alloc_bufs, 1, fd);
			return (-1);
		}
		if ((lookdbuf = calloc(1, size1)) == NULL) {
			(void) free(rcvbuf);
			trace2(TR__t_alloc_bufs, 1, fd);
			return (-1);
		}
	} else {
		rcvbuf = NULL;
		lookdbuf = NULL;
	}

	asize = _t_setsize(info.ADDR_size);
	osize = _t_setsize(info.OPT_size);

	size2 = sizeof (union T_primitives) + asize + sizeof (long) + osize
		+ sizeof (long);

	if ((ctlbuf = calloc(1, size2)) == NULL) {
		if (size1 > 0) {
			(void) free(rcvbuf);
			(void) free(lookdbuf);
		}
		trace2(TR__t_alloc_bufs, 1, fd);
		return (-1);
	}

	if ((lookcbuf = calloc(1, size2)) == NULL) {
		if (size1 > 0) {
			(void) free(rcvbuf);
			(void) free(lookdbuf);
		}
		(void) free(ctlbuf);
		trace2(TR__t_alloc_bufs, 1, fd);
		return (-1);
	}


	tiptr->ti_rcvsize = size1;
	tiptr->ti_rcvbuf = rcvbuf;
	tiptr->ti_ctlsize = size2;
	tiptr->ti_ctlbuf = ctlbuf;
	tiptr->ti_lookcbuf = lookcbuf;
	tiptr->ti_lookdbuf = lookdbuf;
	tiptr->ti_lookcsize = 0;
	tiptr->ti_lookdsize = 0;
	tiptr->ti_lookflg = 0;
	tiptr->ti_flags = USED | info.PROVIDER_flag;
	tiptr->ti_maxpsz = info.TIDU_size;
	tiptr->ti_tsdusize = info.TSDU_size;
	tiptr->ti_servtype = info.SERV_type;
	tiptr->ti_state = T_UNINIT;
	tiptr->ti_ocnt = 0;
	trace2(TR__t_alloc_bufs, 1, fd);
	return (0);
}

/*
 * set sizes of buffers
 */

_t_setsize(infosize)
long infosize;
{
	trace2(TR__t_setsize, 0, infosize);
	switch (infosize)
	{
		case -1:
			trace2(TR__t_setsize, 1, infosize);
			return (DEFSIZE);
		case -2:
			trace2(TR__t_setsize, 1, infosize);
			return (0);
		default:
			trace2(TR__t_setsize, 1, infosize);
			return (infosize);
	}
}

void
_null_tiptr(tiptr)
struct _ti_user *tiptr;
{
	trace1(TR__null_tiptr, 0);
	tiptr->ti_flags = 0;
	tiptr->ti_rcvsize = 0;
	tiptr->ti_rcvbuf = NULL;
	tiptr->ti_ctlsize = 0;
	tiptr->ti_ctlbuf = NULL;
	tiptr->ti_lookdbuf = NULL;
	tiptr->ti_lookcbuf = NULL;
	tiptr->ti_lookdsize = 0;
	tiptr->ti_lookcsize = 0;
	tiptr->ti_maxpsz = 0;
	tiptr->ti_tsdusize = 0;
	tiptr->ti_servtype = 0;
	tiptr->ti_lookflg = 0;
	tiptr->ti_state = 0;
	tiptr->ti_ocnt = 0;
	trace1(TR__null_tiptr, 1);
}

/*
 * _t_restore_state - try to restore the state of the library
 * after an exec to avoid users needing to do a t_sync.  Code
 * was stolen from t_sync.c of old.
 */
int
_t_restore_state(fd)
int fd;
{
	int retval;
	struct T_info_ack info;
	register struct _ti_user *tiptr;
	int retlen;
	sigset_t mask;
	int arg, rval;
	int didalloc = 0;

	trace2(TR__t_restore_state, 0, fd);

	openfiles = OPENFILES;
	if (fd > (openfiles - 1)) {
		t_errno = TBADF;
		trace2(TR__t_restore_state, 1, fd);
		return (-1);
	}
	if (!_ti_user) {
		if ((_ti_user = (struct _ti_user *)calloc(1,
				(unsigned)(openfiles*sizeof (struct _ti_user))))
			== NULL) {
			int saved_errno = errno;
			t_errno = TSYSERR;
			trace2(TR__t_restore_state, 1, fd);
			errno = saved_errno;
			return (-1);
		}
		didalloc = 1;
	}

	_t_blocksigpoll(&mask, SIG_BLOCK);
	info.PRIM_type = T_INFO_REQ;
	if ((retval = ioctl(fd, I_FIND, "timod")) < 0) {
		_t_blocksigpoll(&mask, SIG_SETMASK);
		if (didalloc) {
			(void) free(_ti_user);
			_ti_user = NULL;
		}
		t_errno = TBADF;
		trace2(TR__t_restore_state, 1, fd);
		return (-1);
	}
	if (!retval) {
		_t_blocksigpoll(&mask, SIG_SETMASK);
		if (didalloc) {
			(void) free(_ti_user);
			_ti_user = NULL;
		}
		t_errno = TBADF;
		trace2(TR__t_restore_state, 1, fd);
		return (-1);
	}
	if (!_t_do_ioctl(fd, (caddr_t)&info, sizeof (struct T_info_req),
			TI_GETINFO, &retlen) < 0) {
		_t_blocksigpoll(&mask, SIG_SETMASK);
		if (didalloc) {
			(void) free(_ti_user);
			_ti_user = NULL;
		}
		trace2(TR__t_restore_state, 1, fd);
		return (-1);
	}
	_t_blocksigpoll(&mask, SIG_SETMASK);
	if (retlen != sizeof (struct T_info_ack)) {
		if (didalloc) {
			(void) free(_ti_user);
			_ti_user = NULL;
		}
		t_errno = TSYSERR;
		trace2(TR__t_restore_state, 1, fd);
		errno = EIO;
		return (-1);
	}
	tiptr = &_ti_user[fd];
	if (_t_alloc_bufs(fd, tiptr, info) < 0) {
		int saved_errno = errno;

		_null_tiptr(tiptr);
		if (didalloc) {
			(void) free(_ti_user);
			_ti_user = NULL;
		}
		t_errno = TSYSERR;
		trace2(TR__t_restore_state, 1, fd);
		errno = saved_errno;
		return (-1);
	}

	switch (info.CURRENT_state) {

	case TS_UNBND:
		tiptr->ti_state = T_UNBND;
		break;

	case TS_IDLE:
		if ((rval = ioctl(fd, I_NREAD, &arg)) < 0)  {
			int saved_errno = errno;
			if (didalloc) {
				(void) free(_ti_user);
				_ti_user = NULL;
			}
			t_errno = TSYSERR;
			trace2(TR__t_restore_state, 1, fd);
			errno = saved_errno;
			return (-1);
		}
		if (rval == 0)
			tiptr->ti_state = T_IDLE;
		else {
			/*
			 * this is set to handle data ahead of T_DISCON_IND
			 * indications that might be at the stream head waiting
			 * to be read
			 */
			tiptr->ti_state = T_DATAXFER;
		}
		break;
	case TS_WRES_CIND:
		tiptr->ti_state = T_INCON;
		break;

	case TS_WCON_CREQ:
		tiptr->ti_state = T_OUTCON;
		break;

	case TS_DATA_XFER:
		tiptr->ti_state = T_DATAXFER;
		break;

	case TS_WIND_ORDREL:
		tiptr->ti_state = T_OUTREL;
		break;

	case TS_WREQ_ORDREL:
		if ((rval = ioctl(fd, I_NREAD, &arg)) < 0)  {
			int saved_errno = errno;
			if (didalloc) {
				(void) free(_ti_user);
				_ti_user = NULL;
			}
			t_errno = TSYSERR;
			trace2(TR__t_restore_state, 1, fd);
			errno = saved_errno;
			return (-1);
		}
		if (rval == 0)
			tiptr->ti_state = T_INREL;
		else {
			/*
			 * this is set to handle data ahead of T_ORDREL_IND
			 * indications that might be at the stream head waiting
			 * to be read
			 */
			tiptr->ti_state = T_DATAXFER;
		}
		break;
	default:
		tiptr->ti_state = T_FAKE;
		t_errno = TSTATECHNG;
		trace2(TR__t_restore_state, 1, fd);
		return (-1);
	}
	trace2(TR__t_restore_state, 1, fd);
	return (0);
}

/*
 * If `action' == SIG_BLOCK we block SIGPOLL and return
 * the original mask in `mask'.
 * Otherwise we restore the set of blocked signals to `mask'.
 */
void
_t_blocksigpoll(mask, action)
	sigset_t	*mask;
	int		action;
{
	sigset_t	new;

	trace2(TR__t_blocksigpoll, 0, action);
	if (action == SIG_BLOCK) {
		sigemptyset(&new);
		sigaddset(&new, SIGPOLL);
		(void) sigprocmask(SIG_BLOCK, &new, mask);
	} else	{
		(void) sigprocmask(SIG_SETMASK, mask, (sigset_t *)NULL);
	}
	trace2(TR__t_blocksigpoll, 1, action);
}
