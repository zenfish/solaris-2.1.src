/*
 *
 * mp_s_procid.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include <sysent.h>
#include <fcntl.h>
#include <tt_options.h>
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
#include <util/tt_xdr_version.h>
#include <util/tt_host.h>
#include <arpa/inet.h>

_Tt_s_procid::
_Tt_s_procid(_Tt_procid_ptr &p)
{

	_proc_host_ipaddr = p->proc_host_ipaddr();
	_pid = p->pid();
	_id = p->id();
	_itimeout = -1;
}

_Tt_s_procid::
~_Tt_s_procid()
{
}


/* 
 * Adds a message to the undelivered queue of a procid. This will signal
 * the process and then if successful add the message to the queue.
 */
int _Tt_s_procid::
add_message(_Tt_message_ptr &m)
{
	_Tt_trace			t(_tt_global->tstream,
					  "* BEGIN ADD_MESSAGE\n",
					  "* END ADD_MESSAGE\n",
					  _tt_s_mp->trace_on);
	_Tt_xdr_version			xvers(_version);

	if (_tt_s_mp->trace_on) {
		fprintf(_tt_global->tstream,"Procid=%s\n",(char *)id());
	}

#ifdef OPT_ADDMSG_DIRECT
	if (_version > 1) {
		if (signal_new_message(m) == TT_OK) {
			if (_tt_s_mp->trace_on) {
				fprintf(_tt_global->tstream, "message added\n");
			}
			return(1);
		} else {
			if (_tt_s_mp->trace_on) {
				fprintf(_tt_global->tstream,
					"signal new message failed\n");
			}
			set_active(0);
			return(0);
		}
	}
#endif				// OPT_ADDMSG_DIRECT

	if (_flags&(1<<_TT_PROC_ACTIVE)) {
		if (_undelivered.is_null()) {
			_undelivered = new _Tt_message_list();
		} else if (_undelivered->count() > 0) {
			_Tt_message_list_cursor	mc(_undelivered);
			int			in_queue = 0;

			while (mc.next()) {
				if ((*mc).is_eq(m)) {
					// message already in queue.
					// remove message from its
					// current position to
					// preserve message ordering
					mc.remove();
					in_queue = 1;
				}
			}
			if (in_queue) {
				_undelivered->append(m);
				if (_tt_s_mp->trace_on) {
					fprintf(_tt_global->tstream,
						"message added\n");
				}

				return(1);
			}
		}


		if  (signal_new_message() == TT_OK) {
			set_timeout_for_message(m);
			_undelivered->append(m);
			if (_tt_s_mp->trace_on) {
				fprintf(_tt_global->tstream, "message added\n");
			}
			return(1);
		} else {
			if (_tt_s_mp->trace_on) {
				fprintf(_tt_global->tstream,
					"signal new message failed\n");
			}
			set_active(0);
			return(0);
		}
	} else {
		return(0);
	}
}

Tt_status _Tt_s_procid::
add_pattern(_Tt_pattern_ptr &p)
{
	_Tt_string_list_cursor		sessions(p->sessions());
	while (sessions.next()) {
		if ((*sessions) == _tt_mp->initial_session->id()) {
			p->set_in_session();
			break;
		}
	}

	if (! _patterns.is_null()) {
		_Tt_pattern_list_cursor	patc(_patterns);

		while (patc.next()) {
			if (p->id() == patc->id()) {
				return TT_ERR_INVALID;
			}
		}
	}
	
	_Tt_patlist_ptr		po;
	_Tt_procid_ptr		pr(this);

	if (_patterns.is_null()) {
		_patterns = new _Tt_pattern_list();
	}
	if (p->category() == TT_OBSERVE) {
		_tt_s_mp->pattern_db_key++;
	}
	set_active(1);
	p->set_procid(pr);


	if (p->ops()->count() == 0) {
		_tt_s_mp->pats_with_no_op->push(p);
		_patterns->push(p);
		return(TT_OK);
	} 

	_Tt_string_list_cursor	ops(p->ops());
	while (ops.next()) {
		po = (_Tt_patlist *)0;
		po = _tt_s_mp->pat_table->lookup(*ops);
		if (po.is_null()) {
			po = new _Tt_patlist();
			po->set_op(*ops);
			po->patterns = new _Tt_pattern_list();
			_tt_s_mp->pat_table->insert(po);
		}
		po->patterns->push(p);
	}

	_patterns->push(p);

	// if the pattern we're adding will cause the current
	// session to be written in the file scope record for this
	// file then we add it to the cache of files.
	int scopes = p->scopes();

	if (scopes&(1<<TT_FILE) || scopes&(1<<TT_BOTH)) {
		_Tt_string_list_cursor	files(p->files());

		while (files.next()) {
			_tt_s_mp->mod_file_scope(*files, 1);
		}
	}
	return(TT_OK);
}




Tt_status _Tt_s_procid::
declare_ptype(_Tt_string ptid)
{
	Tt_status		status;
	_Tt_ptype_ptr			ptype;

	ptype = _tt_s_mp->ptable->lookup(ptid);
	if (ptype.is_null()) {
		return(TT_ERR_PTYPE);
	}
	status = add_signature_patterns(ptype, TT_HANDLE);
	if (status ==  TT_OK) {
		status = add_signature_patterns(ptype, TT_OBSERVE);
	}
	if (status == TT_OK) {
		if (_declared_ptypes.is_null()) {
			_declared_ptypes = new _Tt_string_list();
		}
		_declared_ptypes->push(ptid);
		_tt_mp->initial_session->pattern_added();
	}
	return(status);
}



Tt_status _Tt_s_procid::
del_pattern(_Tt_string id)
{
	if (! _patterns.is_null()) {
		_Tt_pattern_list_cursor		patc(_patterns);

		while (patc.next()) {
			if (patc->id() == id) {
				del_pattern(*patc);
				patc.remove();
				return(TT_OK);
			}
		}
	}
		
	return(TT_WRN_NOTFOUND);
}



Tt_status _Tt_s_procid::
init()
{
	_Tt_host	*phost;
		
	if (! _tt_global->find_host(_proc_host_ipaddr, _proc_host, 1)) {
		// we got contacted by a procid on a host
		// address that we can't decode.
		return(TT_ERR_PROCID);
	}
/* 
 * 	phost = _proc_host.c_pointer();
 * 	if (phost == _tt_mp->initial_session->host().c_pointer()) {
 * 		_flags |= (1<<_TT_PROC_IS_LOCAL);
 * 	}
 */
	_version = _tt_global->xdr_version();
	return(TT_OK);
}


Tt_status _Tt_s_procid::
update_message(_Tt_message_ptr &m, Tt_state newstate)
{
	// if message was a start message then we notify the
	// handler ptype that this procid is done registering
	// any patterns in response to the starting message.
	if (m->is_start_message()) {
		_Tt_ptype_ptr pt(_tt_s_mp->ptable->lookup(m->handler_ptype()));
			
		if (!pt.is_null()) {
			pt->proc_replied();
		}
		m->set_start_message(0);
	}
	if (!_delivered.is_null() && _delivered->count()) {
		_Tt_message_list_cursor		mcursor(_delivered);
		_Tt_s_message_ptr		dm;
				
		while (mcursor.next()) {
			if (mcursor->is_equal(m)) {
				dm = (_Tt_s_message *)(*mcursor).c_pointer();
				mcursor.remove();
				m->set_state(newstate);
				dm->update_message(m);
				(void)dm->change_state(newstate);
				break;
			}
		}
	}

	return(TT_OK);
}



/* 
 * Returns the next undelivered message for this procid. This method is
 * assumed to be invoked by a client process wanting to know what the
 * next message is for it. If there is a message for the process then it
 * is returned after having placed it on the delivered queue (but only if
 * it is a request because notifications don't need to be kept around
 * anymore once they're delivered). In client mode, an RPC call is
 * done to get the next message for this procid.
 */ 
/* 
 * Tt_status _Tt_s_procid::
 * next_message(_Tt_next_message_args &args)
 * {
 * 	if (!_undelivered.is_null() && _undelivered->count() > 0) {
 * 		args.msgs = new _Tt_message_list();
 * 		if (_undelivered->count() == 1) {
 * 			_Tt_s_message_ptr	nm((_Tt_s_message *)(_undelivered->top().c_pointer()));
 * 			
 * 			args.msgs->push((_Tt_message *)nm.c_pointer());
 * 			if (nm->message_class() == TT_REQUEST) {
 * 				if (handling(nm)) {
 * 					nm->set_send_handler_flags();
 * 					if (_delivered.is_null()) {
 * 						_delivered = new _Tt_message_list();
 * 					}
 * 					_delivered->push(nm);
 * 				} else if (nm->sender()->id() == _id) {
 * 					nm->set_return_sender_flags();
 * 				}
 * 			}
 * 			(void)_undelivered->pop();
 * 		} else {
 * 			_Tt_message_list_cursor		mc(_undelivered);
 * 			_Tt_s_message			*nm;
 * 			int				mcounter;
 * 			int				request_seen;
 * 			
 * 			for (mcounter = 0, request_seen = 0; mcounter < 10 && mc.prev();
 * 			     mcounter++, mc.remove()) {
 * 				// A message will be updated if the message is
 * 				// a request or if this procid is handling the
 * 				// message as opposed to just observing the
 * 				// message.
 * 				nm = (_Tt_s_message *)(*mc).c_pointer();
 * 				if (mc->message_class() == TT_REQUEST) {
 * 					if (handling(*mc)) {
 * 						// for requests we need to
 * 						// ensure that two requests
 * 						// are not sent to the receiver.
 * 						if (! request_seen) {
 * 							nm->set_send_handler_flags();
 * 							if (_delivered.is_null()) {
 * 								_delivered = new _Tt_message_list();
 * 							}
 * 							_delivered->push(*mc);
 * 							request_seen = 1;
 * 						} else {
 * 							// exit out of for
 * 							// loop (and don't
 * 							// execute the
 * 							// statement to push
 * 							// this message onto
 * 							// the list of
 * 							// messages sent back
 * 							// to the sender.)
 * 							break;
 * 						}
 * 					}
 * 					if (!request_seen) {
 * 						if (nm->sender()->id() == _id) {
 * 							nm->set_return_sender_flags();
 * 						}
 * 					}
 * 				}
 * 				args.msgs->push(*mc);
 * 			}
 * 		}
 * 		
 * 		if (_undelivered->count() == 0) {
 * 			args.clear_signal = (_flags&(1<<_TT_PROC_SIGNALLED));
 * 			_flags &= ~(1<<_TT_PROC_SIGNALLED);
 * 			_itimeout = -1;
 * 		} else {
 * 			args.clear_signal = 0;
 * 		}
 * 		
 * 		return(TT_OK);
 * 	} else {
 * 		args.clear_signal = (_flags&(1<<_TT_PROC_SIGNALLED));
 * 		_flags &= ~(1<<_TT_PROC_SIGNALLED);
 * 		args.msgs = (_Tt_message_list *)0;
 * 		
 * 		return(TT_WRN_NOTFOUND);
 * 	}
 * }
 */


Tt_status _Tt_s_procid::
next_message(_Tt_next_message_args &args)
{
	if (_undelivered.is_null() || _undelivered->count() == 0) {
		args.clear_signal = (_flags&(1<<_TT_PROC_SIGNALLED));
		_flags &= ~(1<<_TT_PROC_SIGNALLED);
		args.msgs = (_Tt_message_list *)0;
		
		return(TT_WRN_NOTFOUND);
	}

	args.msgs = new _Tt_message_list();
	_Tt_s_message	*nm;

	nm = (_Tt_s_message *)(_undelivered->top().c_pointer());
	args.msgs->push(_undelivered->top());
	if (nm->message_class() == TT_REQUEST) {
		if (handling(_undelivered->top())) {
			nm->set_send_handler_flags();
			if (_delivered.is_null()) {
				_delivered = new _Tt_message_list();
			}
			_delivered->push(_undelivered->top());
		} else if (nm->sender()->id() == _id) {
			nm->set_return_sender_flags();
		}
	}
	(void)_undelivered->pop();

	if (_undelivered->count() == 0) {
		args.clear_signal = (_flags&(1<<_TT_PROC_SIGNALLED));
#ifdef OPT_ADDMSG_DIRECT
		_flags &= ~((1<<_TT_PROC_SIGNALLED)|(1<<_TT_PROC_MSGSENT));
#else
		_flags &= ~(1<<_TT_PROC_SIGNALLED);
#endif				// OPT_ADDMSG_DIRECT
		_itimeout = -1;
	} else {
		args.clear_signal = 0;
	}

	return(TT_OK);
}




/* 
 * signal_new_message -- signal the arrival of a message to a procid. Also,
 * if the signalling fails and the failure is "severe" then unset the active
 * flag on this procid which will prevent it from getting any new messages.
 */
Tt_status _Tt_s_procid::
signal_new_message()
{
	int		signal_succeeded = 0;
	
	if (_flags&(1<<_TT_PROC_FD_CHANNEL_ON)) {
		if (! _socket.is_null()) {
			if (_flags&(1<<_TT_PROC_SIGNALLED)) {
				signal_succeeded++;
			} else {
				if (_socket->send("s", 1)) {
					signal_succeeded++;
				}
				_flags |= (1<<_TT_PROC_SIGNALLED);
			}
		}
	}
	if (! signal_succeeded) {
		set_active(0);
	}
	
	return((signal_succeeded > 0) ? TT_OK : TT_ERR_NOMP);
}



Tt_status _Tt_s_procid::
signal_new_message(_Tt_message_ptr &m)
{
#if defined(sun) && defined(SVR4)
	typedef int (*Xdrrec_reader)(...);
	typedef int (*Xdrrec_writer)(...);
#elif defined(sun) & !defined(SVR4)
	typedef int (*Xdrrec_reader)();
	typedef int (*Xdrrec_writer)();
#elif defined(sgi)
	typedef int (*Xdrrec_reader)(void *, void *, u_int);
	typedef int (*Xdrrec_writer)(void *, void *, u_int);
#endif
	if (! (_flags&(1<<_TT_PROC_FD_CHANNEL_ON))) {
		return(TT_ERR_NOMP);
	}

	/* send the message down the signalling socket */
	if (_mxdr_stream == (XDR *)0) {
		_mxdr_stream = (XDR *)malloc(sizeof(XDR));
		xdrrec_create(_mxdr_stream, 0, 0,
			      (char *)_socket.c_pointer(),
			      (Xdrrec_reader)_tt_xdr_readit,
			      (Xdrrec_writer)_tt_xdr_writeit);
		_mxdr_stream->x_op = XDR_ENCODE;
	}

	if (_flags&(1<<_TT_PROC_MSGSENT)) {
		// we've already sent a message down the socket. Can't
		// send another one because that might overflow the
		// client. Instead we send a null message ptr. This
		// will indicate to the client to use an rpc call to
		// retrieve the message.
		_Tt_message_ptr	nomsg;
		if (nomsg.xdr(_mxdr_stream)) {
			xdrrec_endofrecord(_mxdr_stream, TRUE);
			return(TT_OK);
		}
		return(TT_ERR_NOMP);
	} 

	_Tt_s_message	*n = (_Tt_s_message *)m.c_pointer();

	if (handling(m)) {
		n->set_send_handler_flags();
		if (_undelivered.is_null()) {
			_undelivered = new _Tt_message_list();
		}
		_undelivered->append(m);
	} else if (m->sender()->id() == _id) {
		n->set_return_sender_flags();
	}
	if (m.xdr(_mxdr_stream)) {
		xdrrec_endofrecord(_mxdr_stream, TRUE);
		_flags |= (1<<_TT_PROC_MSGSENT);
		if (handling(m)) {

		}
		return(TT_OK);
	} else {
		return(TT_ERR_NOMP);
	}
}


/* 
 * This function sets the internal timeout for this procid based on the
 * message argument given. For messages which are to be handled by this
 * procid a standard timeout value is used. Otherwise, the timeout value
 * is unaltered.
 */
void _Tt_s_procid::
set_timeout_for_message(_Tt_message_ptr &m)
{
	if (_itimeout == -1 && handling(m)) {
		_itimeout = _TT_MESSAGE_TIMEOUT;
	}
}


void _Tt_s_procid::
msgread()
{
	_flags &= ~(1<<_TT_PROC_MSGSENT);
	if (!_undelivered.is_null() &&
	    _undelivered->count() &&
	    handling(_undelivered->top())) {
		if (_delivered.is_null()) {
			_delivered = new _Tt_message_list();
		}
		_delivered->push(_undelivered->top());
		_undelivered->pop();
	}
}


/* 
 * Called to change the active status of a procid. A procid is active if
 * it has a signalling channel which hasn't failed so far and if the
 * procid hasn't timed out on any request. This method checks to see if
 * the active status is being changed from what it already is set to.
 * Particularly, if the status changes from 0 to 1 then pattern_added is
 * called to redeliver any queued messages. If the status changes from 1
 * to 0 then any undelivered messages are re-delivered. This method
 * is called any time that a procid initiates contact with the server
 * which indicates that if it had been ruled out because of a timeout, it
 * should be considered active again. However, the procid is active only
 * if signalling is turned on.
 * 
 * --> What should happend with any delivered messages? Should they
 * automatically get bounced back to sender?
 */
void _Tt_s_procid::
set_active(int on)
{
	int				i;
	int				remove_fds = 1;
	_Tt_procid_ptr			pptr = this;
	
	// XXX: temporary hack to disable removing this procid's fd
	// from the mp _active_procid_fds list (used by
	// _Tt_mp::main_loop). 
	if (on < 0) {
		remove_fds = 0;
		on = 0;
	}
	if (on) {
		if (!is_active() && _flags&(1<<_TT_PROC_FD_CHANNEL_ON)) {
			if (!is_active()) {
				_flags |= (1<<_TT_PROC_ACTIVE);
				if (!_patterns.is_null()) {
					_tt_mp->initial_session->pattern_added();
				}
				// re-signal any undelivered messages.
				if (! _undelivered.is_null()) {
					for (i = _undelivered->count(); i > 0; i--) {
						if (signal_new_message() != TT_OK) {
							set_active(0);
							return;
						}
					}
				}
			}
			// if start_token is set, then we notify
			// the appropiate ptype (which is named by the
			// start token).
			if (_start_token.len() != 0) {
				_Tt_ptype_ptr	pt = _tt_s_mp->ptable->lookup(_start_token);
				
				if (! pt.is_null()) {
					pt->proc_started(pptr);
				}
				// set _start_token to 0 since it's
				// incorrect to notify a ptype more
				// than once about the same procid.
				_start_token = (char *)0;
			}
		}
	} else {
		if (is_active()) {
			_flags &= ~(1<<_TT_PROC_ACTIVE);
			
			if (_flags&(1<<_TT_PROC_FD_CHANNEL_ON)) {
				_flags &=
				~(1<<_TT_PROC_FD_CHANNEL_ON);
				if (remove_fds) {
					_Tt_int_rec_list_cursor	fd_list(_tt_s_mp->_active_fds);
					_Tt_string_list_cursor	fd_procid_list(_tt_s_mp->_active_fds_procids);
					
					while (fd_list.next() &&
					       fd_procid_list.next()) {
						if (*fd_procid_list == _id) {
							fd_list.remove();
							fd_procid_list.remove();
							break;
						}
					}
				}
				// XXX: explicitly clear socket
				_socket = (_Tt_stream_socket *)0;
			}
			
			_Tt_message_list_cursor		msgs;
			_Tt_s_message			*nm;
			
			if (! _undelivered.is_null()) {
				// It's safe to redeliver undelivered
				// messages because it is known that
				// the receiving procid couldn't have
				// partially acted on the message.
				msgs.reset(_undelivered);
				while (msgs.next()) {
					nm = (_Tt_s_message *)(*msgs).c_pointer();
					if (handling(*msgs)) {
						nm->deliver(0);
					}
					// remove references to this procid
					nm->remove_procid(pptr);
					msgs.remove();
				}
			}
			if (! _delivered.is_null()) {
				// Fail all messages that have been
				// delivered to the procid that is
				// exiting. The reason for doing this
				// is that if we redelivered the
				// messages then if the procid
				// partially did the computation
				// associated with the request the
				// sender would have no way of
				// knowing. Therefore, here the sender
				// knows the message request failed or
				// was perhaps partially completed.
				// Now they can easily implement
				// whatever recovery they want (like
				// resubmitting the request).
				msgs.reset(_delivered);
				while (msgs.next()) {
					nm = (_Tt_s_message *)(*msgs).c_pointer();
					nm->set_status(TT_ERR_PROCID);
					nm->change_state(TT_FAILED);
					nm->remove_procid(pptr);
					msgs.remove();
				}
			}
			if (! _patterns.is_null()) {
				_Tt_pattern_list_cursor		pc(_patterns);
				
				while (pc.next()) {
					del_pattern(*pc);
					pc.remove();
				}
			}
		}
	}
}


int _Tt_s_procid::
set_fd_channel(int p)
{
	_socket = new _Tt_stream_socket(_proc_host, p);
	if (! _socket->init(0)) {
		_socket = (_Tt_stream_socket *)0;
		return(0);
	}
	_flags |= (1<<_TT_PROC_FD_CHANNEL_ON);
	_Tt_int_rec_list_cursor	fd_list(_tt_s_mp->_active_fds);
	_Tt_string_list_cursor	fd_procid_list(_tt_s_mp->_active_fds_procids);
	while (fd_list.next() && fd_procid_list.next()) {
		if (*fd_procid_list == _id) {
			fd_list->val = _socket->fd();
			break;
		}
	}
	set_active(1);
	return(1);
}



/* 
 * Called by _Tt_mp::service_timeout when a timeout event happend with
 * the given timeout. This function checks to see whether the timeout is
 * equal to or greater than the internal timeout (which is only set if we
 * signalled the client procid for a new message). If the timeout exceeds
 * the internal timeout then this procid is turned into an inactive
 * procid.
 */
int _Tt_s_procid::
service_timeout(int timeout)
{
	if (_itimeout == -1) { // timeout not set, return exception value
		return(-1);
	}
	_itimeout -= timeout;
	if (_itimeout > 0) { // still haven't timed out
		return(_itimeout);
	} else {		// timeout!
		set_active(0);
		
		return(-1);
	}
}



/* 
 * Returns the list of ptypes that this procid has are registered as
 * (should be clear from the minimal code given here).
 */
int _Tt_s_procid::
is_ptype(_Tt_string ptid)
{
	if (! _declared_ptypes.is_null() && _declared_ptypes->count()) {
		_Tt_string_list_cursor	pt(_declared_ptypes);
		
		while (pt.next()) {
			if (*pt == ptid) {
				return(1);
			}
		}
	}
	return(0);
}



void _Tt_s_procid::
del_pattern(_Tt_pattern_ptr &p)
{
	_Tt_pattern_list_cursor		pc;
	_Tt_patlist_ptr			po;
	_Tt_string_list_cursor		ops;
	
	if (p->ops()->count() == 0) {
		pc.reset(_tt_s_mp->pats_with_no_op);
		while (pc.next()) {
			if (pc->id() == p->id()) {
				pc.remove();
			}
		}
	} 
	
	ops.reset(p->ops());
	while (ops.next()) {
		po = (_Tt_patlist *)0;
		po = _tt_s_mp->pat_table->lookup(*ops);
		if (! po.is_null()) {
			pc.reset(po->patterns);
			while (pc.next()) {
				if (pc->id() == p->id()) {
					pc.remove();
				}
			}
			if (0==po->patterns->count()) {
				_tt_s_mp->pat_table->remove(*ops);
			}
		}
	}

	// if the pattern we're deleting would have caused the current
	// session to be written in the file scope record for this
	// file then we delete it from the cache of files.
	int scopes = p->scopes();

	if (scopes&(1<<TT_FILE) || scopes&(1<<TT_BOTH)) {
		_Tt_string_list_cursor	files(p->files());

		while (files.next()) {
			_tt_s_mp->mod_file_scope(*files, 0);
		}
	}
}



/* 
 * Adds patterns corresponding to the handler or observe signatures in
 * ptype. category determines which category of signatures is being
 * considered. 
 */
Tt_status _Tt_s_procid::
add_signature_patterns(_Tt_ptype_ptr &ptype, Tt_category category)
{
	_Tt_pattern_ptr			pat;
	_Tt_signature_list_cursor	signatures;
	Tt_status			status;
	
	signatures.reset((category == TT_HANDLE) ?
			 ptype->hsigs() : ptype->osigs());
	while (signatures.next()) {
		pat = new _Tt_pattern(*signatures);
		pat->set_category(category);
		if ((status = add_pattern(pat)) != TT_OK) {
			return(status);
		}
	}
	return(TT_OK);
}
