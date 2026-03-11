/*
 *
 * mp_c_procid.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include <sysent.h>
#include <fcntl.h>
#include <tt_options.h>
#include <util/tt_global_env.h>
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
#include <arpa/inet.h>


_Tt_c_procid::
_Tt_c_procid()
{
}

_Tt_c_procid::
~_Tt_c_procid()
{
}


_Tt_c_procid::
_Tt_c_procid(_Tt_string &id)
{
	_id = id;
}


/* 
 * Adds a pattern to a procid. This is done when a client procid has
 * registered a pattern. The patterns registered with a procid are kept
 * on the server instance of the procid.
 */
Tt_status _Tt_c_procid::
add_pattern(_Tt_pattern_ptr &p)
{
	Tt_status			status;
	Tt_status			rstatus;
	_Tt_add_pattern_args		args;

		
	if (p->category() == TT_CATEGORY_LAST) {
		// category needs to be set
		return(TT_ERR_CATEGORY);
	}
	
	args.procid = this;
	args.pattern = p;
	
	rstatus = _default_session->call(TT_RPC_ADD_PATTERN,
					 (xdrproc_t)tt_xdr_add_pattern_args,
					 (char *)&args,
					 (xdrproc_t)xdr_int,
					 (char *)&status);
	return((rstatus == TT_OK) ? status : rstatus);
}



/* 
 * Causes procid to be identified as being of the given ptype. In the
 * server this causes patterns to be generated for each signature in the
 * ptype. 
 */
Tt_status _Tt_c_procid::
declare_ptype(_Tt_string &ptid)
{
	Tt_status		status;
	Tt_status		rstatus;
	_Tt_declare_ptype_args	args;
		
	args.procid = this;
	args.ptid = ptid;
		
	rstatus = _default_session->call(TT_RPC_DECLARE_PTYPE,
					 (xdrproc_t)tt_xdr_declare_ptype_args,
					 (char *)&args,
					 (xdrproc_t)xdr_int,
					 (char *)&status);
	if (rstatus == TT_OK && status == TT_OK) {
		if (_declared_ptypes.is_null()) {
			_declared_ptypes = new _Tt_string_list();
		}
		_declared_ptypes->push(ptid);
	}
	return((rstatus == TT_OK) ? status : rstatus);
}


Tt_status _Tt_c_procid::
del_pattern(_Tt_string &id)
{
	Tt_status			status;
	Tt_status			rstatus;
	_Tt_del_pattern_args		args;
		
	if (id.len() == 0) {
		return(TT_ERR_INVALID);
	}
		
	args.procid = this;
	args.pattern_id = id;
		
	rstatus = _default_session->call(TT_RPC_DEL_PATTERN,
					 (xdrproc_t)tt_xdr_del_pattern_args,
					 (char *)&args,
					 (xdrproc_t)xdr_int,
					 (char *)&status);
	return((rstatus == TT_OK) ? status : rstatus);
}		


Tt_status _Tt_c_procid::
commit()
{
	if (_default_session.is_null()) {
		return(TT_ERR_NOMP);
	}
	_flags |= (1<<_TT_PROC_COMMITTED);
	return(TT_OK);
}



/* 
 * Used to initialize a procid in client mode. The following actions are
 * required to do this:
 * 1. Get an id from the initial tt session.
 * 2. Set the default session to the initial tt session (but don't commit
 *    to this session yet.)
 */
Tt_status _Tt_c_procid::
init()
{
	int			rpc_version = TT_RPC_VERSION;	
	Tt_status		status;
			
	if (_default_session.is_null()) {
			
		// set the default session to the initial
		// session. Note: assumes _tt_mp->init was
		// called successfully.
			
		_default_session = _tt_mp->initial_session;
	}
		
	_version = TT_RPC_VERSION;
	_pid = getpid();
	if (! _tt_global->get_local_host(_proc_host)) {
		return(TT_ERR_NOMP);
	}
	_proc_host_ipaddr = _proc_host->addr();
		
	status = _default_session->call(TT_RPC_ALLOC_PROCID_KEY,
					(xdrproc_t)xdr_void, 0,
					(xdrproc_t)tt_xdr_string,
					(char *)&_idkey);
		
	
	if (status != TT_OK) {
		return(status);
	}
	status = set_id();
	if (status != TT_OK) {
		return(status);
	}
		
	// now set up an fd channel which is used by the
	// server side to notify this procid of new messages
	// as well as a notification mechanism of this procid
	// going away (by breaking the fd channel).
	
	if (set_fd_channel() && fd() != -1) {
		return(TT_OK);
	} else {
		return(TT_ERR_PROCID);
	}
}

Tt_status _Tt_c_procid::
next_message(_Tt_message_ptr &m)
{
	_Tt_procid_ptr		proc = this;

#ifdef OPT_ADDMSG_DIRECT
	if (_default_session->server_rpc_version() > 1) {
		if (_mxdr_stream == (XDR *)0) {
			_mxdr_stream = (XDR *)malloc(sizeof(XDR));
			xdrrec_create(_mxdr_stream, 0, 0,
				      (char *)_socket.c_pointer(),
#ifdef SVR4
				      (int (*)(...))_tt_xdr_readit,
				      (int (*)(...))_tt_xdr_writeit
#else
				      (int (*)())_tt_xdr_readit,
				      (int (*)())_tt_xdr_writeit
#endif
				      );
			_mxdr_stream->x_op = XDR_DECODE;
		}
		m = (_Tt_message *)0;
		(void)xdrrec_skiprecord(_mxdr_stream);
		if (! m.xdr(_mxdr_stream)) {
			m = (_Tt_message *)0;
			if (_flags&(1<<_TT_PROC_FD_CHANNEL_ON)) {
				dup2(_socket->sock(), _socket->fd());
				_flags &= ~(1<<_TT_PROC_FD_CHANNEL_ON);
			}
			return(TT_ERR_NOMP);
		}
		if (! m.is_null()) {
			if (m->state() == TT_STARTED && handling(m)) {
				m->set_state(TT_SENT);
				m->set_start_message();
			}
		
			// We need to notify the server that we've
			// read the message. Otherwise, it would never
			// know that it should send us messages
			// through the fd again. This notification
			// also tells the server to reset the timer
			// for this message.
			
			// XXX: it would be nice to find a protocol
			// that didn't need this extra rpc call.
			
			_default_session->call(TT_RPC_MSGREAD_2,
					       (xdrproc_t)tt_xdr_procid,
					       (char *)&proc,
					       (xdrproc_t)xdr_void,
					       (char *)0);
			return(TT_OK);
		}
	}
#endif				// OPT_ADDMSG_DIRECT

	// We're here if we're talking to a version 1 server or if a
	// null message ptr was sent down the signalling fd. This
	// means that we are to use an rpc call to get the message for
	// us. 

	Tt_status		rstatus = TT_OK;

	if (_undelivered.is_null() || _undelivered->count() == 0) {
		_Tt_next_message_args	args;

		rstatus = _default_session->call(TT_RPC_NEXT_MESSAGE,
						 (xdrproc_t)tt_xdr_procid,
						 (char *)&proc,
						 (xdrproc_t)tt_xdr_next_message_args,
						 (char *)&args);
		switch (rstatus) {
		      case TT_OK:
			_undelivered = args.msgs;
			// set the signalled flag to tell us whether we should
			// clear the new message signal when all messages have
			// been retrieved from the local _undelivered queue.
			if (args.clear_signal) {
				_flags &= ~(1<<_TT_PROC_SIGNALLED);
			} else {
				_flags |= (1<<_TT_PROC_SIGNALLED);
			}
			break;
		      case TT_ERR_NOMP:
			// server got disconnected either because it
			// was killed or because of network errors.
			// We now dup the previous fd so that it won't
			// stay active.
			if (_flags&(1<<_TT_PROC_FD_CHANNEL_ON)) {
				dup2(_socket->sock(), _socket->fd());
				_flags &= ~(1<<_TT_PROC_FD_CHANNEL_ON);
			}
			break;
		      default:
			break;
		}
	}

	switch (rstatus) {
	      case TT_OK:
	      case TT_WRN_NOTFOUND:
		break;
	      default:
		return(rstatus);
	}

	if (_undelivered.is_null() || _undelivered->count() == 0) {
		m = (_Tt_message *)0;
	} else {
		m = _undelivered->bot();
		_undelivered->dequeue();
			
		if (m->queue() && m->scope() == TT_FILE) {
			_Tt_file_ptr	fptr;
			
			if (_tt_mp->find_file(m->file(), fptr, 1)) {
				fptr->process_message_queue(0);
			}
		}
		if (m->state() == TT_STARTED && handling(m)) {
			m->set_state(TT_SENT);
			m->set_start_message();
		}
		

#ifdef OPT_ADDMSG_DIRECT
		if (_default_session->server_rpc_version() > 1) {
			return(rstatus);
		}
#endif
		// unless we're getting messages through the
		// signalling fd, we have to clear the input from the
		// fd if there are no more messages.

		if ((! (_flags&(1<<_TT_PROC_SIGNALLED))) &&
		    (_undelivered.is_null()
		     || _undelivered->count() == 0)) {
			clear_signal();
		}
	}
	
	return(rstatus);
}


void _Tt_c_procid::
close()
{
	// quit out of any joined files

	_Tt_string_list_cursor	filec(_joined_files);
	_Tt_file_ptr		fp;
	_Tt_procid_ptr		pptr = this;
		
	while (filec.next()) {
		if (_tt_mp->find_file(*filec, fp, 0)) {
			(void)fp->c_quit(pptr);
		}
		filec.remove();
	}
}


Tt_status _Tt_c_procid::
set_default_session(_Tt_string &sid)
{
	_Tt_session_ptr		session;
	
	if (sid.len() == 0) { // detach from default session
		_default_session = (_Tt_session *)0;
		_flags &= ~(1<<_TT_PROC_COMMITTED);
		
		return(TT_OK);
	} else {		// set default session
		// can only join one session for now. If a session is
		// "committed" then we can't switch sessions for this procid. 
		if (_flags&(1<<_TT_PROC_COMMITTED)) {
			if (sid != _default_session->id()) {
				return(TT_ERR_SESSION);
			}
		}
		
		// initialize session from sid
		if (! _tt_mp->find_session(sid, _default_session, 1, 1)) {
			return(TT_ERR_SESSION);
		} else {
			return(TT_OK);
		}
	}
}


/* 
 * Updates the message with the same id as m that is presumed to be in
 * the queue of delivered message to this procid. If the message is found
 * then the _Tt_message::update_message method is found to update the
 * state of the message with the information in m. Then the message is
 * removed from the queue because updating the state of the message will
 * handle requeueing the message wherever appropiate. See
 * _Tt_message::update_message for more details.
 */
Tt_status _Tt_c_procid::
update_message(_Tt_message_ptr &m, Tt_state newstate)
{
	Tt_status		rstatus;
	_Tt_update_args		args;
	_Tt_c_message		*nm;
	int			clr_obs = 0;
		
	// if this message is already in a "final" state then
	// don't allow the state change
	nm = (_Tt_c_message *)m.c_pointer();
	switch (nm->state()) {
	      case TT_FAILED:
	      case TT_HANDLED:
		return(TT_ERR_INVALID);
	      default:
		break;
	}
		
	nm->set_return_handler_flags();
	args.message = m;
	args.newstate = newstate;
		
	switch (_default_session->server_rpc_version()) {
	      case 1:
		Tt_status		status;

		rstatus = _default_session->call(TT_RPC_UPDATE_MSG,
						 (xdrproc_t)tt_xdr_update_args,
						 (char *)&args,
						 (xdrproc_t)xdr_int,
						 (char *)&status);
		nm->set_state(newstate);
		return((rstatus == TT_OK) ? status : rstatus);
	      case 2:
	      default:
		if (m->is_start_message() && m->handler().is_null()) {
			_Tt_procid_ptr	pptr(this);

			m->set_observer_procid(pptr);
			clr_obs = 1;
		}
		rstatus = _default_session->call(TT_RPC_UPDATE_MSG_2,
						 (xdrproc_t)tt_xdr_update_args,
						 (char *)&args,
						 (xdrproc_t)xdr_void,
						 (char *)0);
		if (clr_obs) {
			m->clr_observer_procid();
		}
		nm->set_state(newstate);
		return(rstatus);
	}
}



/* 
 * Sets the signalling channel for this procid to an fd which is
 * implemented here by opening a TCP socket so signal the procid. It is
 * desirable to use a TCP socket because it is "reliable" which means
 * that when signalling the procid fails, it's a good bet the procid has
 * gone away.
 * 
 * --> How good a bet is it that failing to write to a socket means the
 * procid died?
 */
int _Tt_c_procid::
set_fd_channel(int p)
{
	_Tt_fd_args		fd_args;
	Tt_status		rstatus;
	Tt_status		status;
		
	if (_flags&(1<<_TT_PROC_FD_CHANNEL_ON)) {
		return(1);
	}
	_socket = new _Tt_stream_socket(_proc_host, p);
	if (! _socket->init(1)) {
		_socket = (_Tt_stream_socket *)0;
		return(-1);
	}
	
	fd_args.procid = this;
	fd_args.start_token = _start_token;
	fd_args.fd = port();
	rstatus = _default_session->call(TT_RPC_SET_FD_CHANNEL,
					 (xdrproc_t)tt_xdr_fd_args,
					 (char *)&fd_args,
					 (xdrproc_t)xdr_int,
					 (char *)&status);
	if (rstatus != TT_OK || status != TT_OK) {
		return(0);
	}
	// clear the start token so the server won't attempt
	// to issue a proc_started event on the ptype each
	// time we contact it.
	_start_token = (char *)0;
	
	_flags |= (1<<_TT_PROC_FD_CHANNEL_ON);
	return(1);
}




/* 
 * Clears the new message signal for a procid. Currently only does
 * anything if the signalling mechanism is through an fd. The action
 * taken here is to read the byte that was sent so that the fd will no
 * longer be active (unless there's another byte following it). Reading
 * only one byte is important because the number of bytes sent serves as
 * a "reference count" of how many times this procid was signalled with a
 * new message which indicates that there were that many messages waiting
 * for it. 
 */
void _Tt_c_procid::
clear_signal()
{
	char		sig[2];
	
	if (_flags&(1<<_TT_PROC_FD_CHANNEL_ON)) {
		sig[1] = 0;
		if (_socket->read_would_block() != 1) {
			return;
		}
		if (_socket->recv(sig, 1) < 0) {
		}
	}
}


/* 
 * Sets the id of a procid.
 */
Tt_status _Tt_c_procid::
set_id()
{
	if (!_idkey.len()) {
		return(TT_ERR_INTERNAL);
	}
	_id = _idkey.cat(" ").cat(_default_session->id());
	
	return(TT_OK);
}



void _Tt_c_procid::
set_default_ptype(_Tt_string &ptid)
{
	_default_ptype = ptid;
}


void _Tt_c_procid::
set_default_file(_Tt_string &file)
{
	_default_file = file;
}

