/*
 *
 * mp_procid.cc -- methods for communicating with active processes
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include <errno.h>
#include <sysent.h>
#include <fcntl.h>
#include <util/tt_host.h>
#include <mp/mp_file.h>
#include <mp/mp_message.h>
#include <mp/mp_mp.h>
#include <mp/mp_pattern.h>
#include <mp/mp_procid.h>
#include <mp/mp_ptype.h>
#include <mp/mp_rpc_implement.h>
#include <mp/mp_session.h>
#include <mp/mp_stream_socket.h>
#include <util/tt_trace.h>
#include <util/tt_int_rec.h>
#include <util/tt_global_env.h>
#include <arpa/inet.h>

#ifdef SVR4
extern "C" { int select(int, fd_set *, fd_set *, fd_set *, timeval *); }
#endif
#if defined(sgi)
#include <CC/libc.h>
#endif

/* 
 * Null constructor. 
 */
_Tt_procid::
_Tt_procid()
{
	_fd = -1;
	_pid = 0;
	_version = 0;
	_flags = 0;
	_mxdr_stream = (XDR *)0;
}

     
/* 
 * Destroys a procid. Makes sure that any signalling channels are
 * removed and any message lists or pattern lists are set to 0 so
 * that reference counting can free them if possible.
 */
_Tt_procid::
~_Tt_procid()
{
}


/* 
 * Returns the fd which will be used to signal this procid if there are
 * new messages for it. -1 means error. This method is only used in
 * client mode. 
 */ 
int _Tt_procid::
fd()
{
	if (_socket.is_null()) {
		return(-1);
	} else if (_fd == -1) {
		_fd = _socket->fd();
	}
	
	return(_fd);
}


/* 
 * Returns the string version of the id for this procid. See set_id for a
 * description of the format for this id.
 */
/*
  XXX: Warning! Do not inline the following. Causes weirdness with the
  table package.
  */
_Tt_string & _Tt_procid::
id()
{
	// return string representation
	return(_id);
}


/* 
 * Returns 1 if this procid's id is the same as the one given or if
 * the id should correspond to this procid (ie. the host + pid is the same). 
 */
int _Tt_procid::
is_equal(_Tt_string &i)
{
	if (_id.len()) {
		return(_id == i);
	} else  {
		return(0);
	}
}


/* 
 * Returns the TCP port to connect to to signal a procid for a new
 * message. This method is only used in server mode.
 */
int _Tt_procid::
port() const
{
	if (_socket.is_null()) {
		return(-1);
	} else {
		return(_socket->port());
	}
}


/* 
 * XDR encodes/decodes a procid by transmitting it's string id.
 */
bool_t _Tt_procid::
xdr(XDR *xdrs)
{
	long localpid;
	
	if (! _id.xdr(xdrs)) {
		return 0;
	}
	
	if (xdrs->x_op == XDR_ENCODE) {
		localpid = _pid;
	}
	if (! xdr_long(xdrs, &localpid)) {
		return 0;
	}
	if (xdrs->x_op == XDR_DECODE) {
		_pid = (pid_t)localpid;
	}
	
	return(_proc_host_ipaddr.xdr(xdrs));
}


void _Tt_procid::
print(FILE *fs) const
{
	fprintf(fs,"_Tt_procid:\nid=%s\n", (char *)_id);
	fprintf(fs,"pid=%d\n", _pid);
}


/* 
 * Returns 1 if this procid is handling the message m.
 */
int _Tt_procid::
handling(_Tt_message_ptr &m)
{
	switch (m->state()) {
	      case TT_FAILED:
	      case TT_HANDLED:
		return(0);
	      default:
		break;
	}
	if (!m->handler().is_null()) {
		_Tt_procid_ptr		pptr = this;
		
		return(m->handler()->is_equal(pptr));
	} else {
		return(0);
	}
}


bool_t
tt_xdr_procid(XDR *xdrs, _Tt_procid_ptr *patp)
{
	return((*patp).xdr(xdrs));
}

bool_t
tt_xdr_message_list(XDR *xdrs, _Tt_message_list_ptr *mptr)
{
	return((*mptr).xdr(xdrs));
}


void _Tt_procid::
add_joined_file(_Tt_string fpath)
{
	if (joined_to_file(fpath)) {
		return;
	}
	if (_joined_files.is_null()) {
		_joined_files = new _Tt_string_list();
	}
	_joined_files->push(fpath);
}


void _Tt_procid::
del_joined_file(_Tt_string fpath)
{
	if (_joined_files.is_null()) {
		return;
	}
	_Tt_string_list_cursor	jc(_joined_files);
	
	while (jc.next()) {
		if (*jc == fpath) {
			jc.remove();
		}
	}
}


int _Tt_procid::
joined_to_file(_Tt_string fpath)
{
	if (_joined_files.is_null()) {
		return(0);
	}
	
	_Tt_string_list_cursor	jc(_joined_files);
	
	while (jc.next()) {
		if (*jc == fpath) {
			return(1);
		}
	}
	return(0);
}


_Tt_string
_tt_procid_id(_Tt_object_ptr &o)
{
	return(((_Tt_procid *)o.c_pointer())->id());
}


int
_tt_xdr_readit(char *iohandle, char *buf, int nbytes)
{
	int			rval;
	fd_set			readfds;
	timeval			tmout;
	int			fd;
	_Tt_stream_socket	*sptr = (_Tt_stream_socket *)iohandle;

	fd = sptr->fd();
	FD_ZERO(&readfds);
	FD_SET(fd,&readfds);
	tmout.tv_sec = 0;
	tmout.tv_usec = 0;
	if (select(_tt_global->maxfds(),
		   &readfds,(fd_set *)0, (fd_set *)0, &tmout) <= 0) {
		if (errno == EBADF) {
			printf("_tt_xdr_readit : fatal read error\n");
			return(-1);
		}
	}
	if (!FD_ISSET(fd, &readfds)) {
		printf("_tt_xdr_readit : no input\n");
		return(0);
	}
	rval = sptr->recv(buf, nbytes);
	return((rval) ? rval : -1);
}


int
_tt_xdr_writeit(char *iohandle, char *buf, int nbytes)
{
	return(((_Tt_stream_socket *)iohandle)->send(buf,nbytes));
}
