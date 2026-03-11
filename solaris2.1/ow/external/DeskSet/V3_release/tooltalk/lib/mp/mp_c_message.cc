/*
 *
 * mp_c_message.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include <mp/mp_global.h>
#include <mp/mp_arg.h>
#include <mp/mp_file.h>
#include <mp/mp_message.h>
#include <mp/mp_mp.h>
#include <mp/mp_node.h>
#include <mp/mp_observer.h>
#include <mp/mp_otype.h>
#include <mp/mp_pattern.h>
#include <mp/mp_procid.h>
#include <mp/mp_ptype.h>
#include <mp/mp_rpc_implement.h>
#include <mp/mp_session.h>
#include <util/tt_enumname.h>
#include <util/tt_trace.h>
#include <sysent.h>


_Tt_c_message::
_Tt_c_message()
{
}

_Tt_c_message::
~_Tt_c_message()
{
}

int _Tt_c_message::
is_a_diff()
{
	return(_flags&(1<<_TT_MSG_UPDATE_XDR_MODE));
}



/* 
 * In client mode, the message is sent to the server to be dispatched. 
 * 
 * In server mode calls the appropiate dispatch routine based on the
 * message paradigm.  If more paradigms are added then it might be
 * advisable to have different message classes inheriting from a common
 * _Tt_message class.
 */
Tt_status _Tt_c_message::
dispatch(int observers_only)
{
	Tt_status			status;
	Tt_status			resolve_status = TT_OK;
	Tt_status			rpc_status;
	_Tt_message_ptr			mptr;
	_Tt_file_ptr			fptr;
	_Tt_session_ptr			d_session;
	_Tt_procid_ptr			d_procid;
	_Tt_dispatch_reply_args		args;

	if (_message_class == TT_CLASS_UNDEFINED ||
	    _message_class == TT_CLASS_LAST) {
		return(TT_ERR_CLASS);
	}
	if (_state != TT_CREATED && _state != TT_QUEUED) {
		// we shouldn't be re-sending a message whose state
		// isn't created or queued
		return(TT_ERR_INVALID);
	}

	d_procid = _tt_mp->default_procid();
	d_session = ((_Tt_c_procid *)d_procid.c_pointer())->default_session();
		
	// take any necessary actions according to the message
	// paradigm (as well as check for legitimate paradigm
	// fields). 
	switch (_paradigm) {
	      case TT_PROCEDURE:
	      case TT_HANDLER:
		if (_scope == TT_SCOPE_NONE) {
			return(TT_ERR_SCOPE);
		}
		break;
	      case TT_OBJECT:
		if (_object.is_null()) {
			return TT_ERR_OBJID;
		}
		resolve_status = resolve();
		switch (resolve_status) {
		      case TT_OK:
		      case TT_WRN_STALE_OBJID:
			break;
		      default:
			return(resolve_status);
		}
		break;
	      case TT_OTYPE:
		if (_otype.is_null()) {
			return TT_ERR_OTYPE;
		}
		break;
	      case TT_ADDRESS_LAST:
	      default:
		return(TT_ERR_ADDRESS);
	}
	
	if (_file.len() &&
	    (_scope == TT_FILE || _scope == TT_BOTH ||
	     _paradigm==TT_OTYPE || _paradigm == TT_OBJECT)) {
		// If the message is file-scoped then we append the
		// list of remote sessions to send the message to. 
		
		// XXX: For object-oriented msgs we don't know the
		// scope yet so we append the sessions anyway if the
		// file attribute is filled in. Probably need to
		// refine the protocol so that we first ask if the
		// message is file-scoped (pure dispatch) and then we
		// deliver accordingly. This is mostly just
		// performance-tuning.
		if (_tt_mp->find_file(_file, fptr, 1)) {
			status = fptr->sessions(_rsessions,1);
			if (status != TT_OK) {
				_rsessions = (_Tt_string_list *)0;
				return(status);
			}
			SET_GUARD(_full_msg_guards,
				  (!_rsessions.is_null()),
				  _TT_MSK_RSESSIONS);
		} else {
			return(TT_ERR_FILE);
		}
	}
	
	if (! _rsessions.is_null() && _rsessions->count()) {
		// now we dispatch file scope notifications to remote
		// sessions, this is done here to minimize the amount
		// of inter-server communication done.
		if (_scope == TT_FILE || _scope == TT_BOTH) {
			_flags |= (1<<_TT_MSG_OBSERVERS_ONLY);
			(void)dispatch_file_scope_notification(fptr);
		}
	}
	
	// send the message to the default session
	if (!observers_only) {
		_flags &= ~(1<<_TT_MSG_OBSERVERS_ONLY);
	}
	mptr = this;
	args.status = TT_OK;
	args.qmsg_info = (_Tt_qmsg_info *)0;
	
	switch (d_session->server_rpc_version()) {
	      case 1:
		rpc_status = d_session->call(TT_RPC_DISPATCH,
					     (xdrproc_t)tt_xdr_message,
					     (char *)&mptr,
					     (xdrproc_t)tt_xdr_dispatch_reply_args,
					     (char *)&args);
		break;
	      case 2:
	      default:
		SET_GUARD(_full_msg_guards,
			  (_scope==TT_FILE || _scope==TT_BOTH),
			  _TT_MSK_SESSION);
		rpc_status = d_session->call(((_scope == TT_SESSION ||
					       _scope == TT_FILE_IN_SESSION ||
					       _state == TT_QUEUED) ?
					      TT_RPC_DISPATCH_2 :
					      TT_RPC_DISPATCH),
					     (xdrproc_t)tt_xdr_message,
					     (char *)&mptr,
					     (xdrproc_t)tt_xdr_dispatch_reply_args,
					     (char *)&args);
		break;
	}
	if (args.status == TT_ERR_FILE) {
		// TT_ERR_FILE is used to indicate that the session
		// doesn't contain any processes joined to the file
		// contained in the message. Therefore, the session
		// should be cleared from the list of interested
		// sessions. 
		if (! fptr.is_null()) {
			fptr->remove_session(d_session->process_tree_id());
		}
		args.status = TT_OK;
	}
	// queue the message if necessary.

	if (!(args.qmsg_info).is_null()) {
		if (_tt_mp->find_file(_file, fptr, 1)) {
			fptr->q_message(mptr, args.qmsg_info);
		}
	}

	if (rpc_status != TT_OK) {
		return rpc_status;
	} else {
		if (args.status != TT_OK) {
			return args.status;
		} else {
			return resolve_status;
		}
	}
}



void _Tt_c_message::
set_return_handler_flags()
{
	const int	req_fields = _TT_MSK_ID | 
	                             _TT_MSK_MESSAGE_CLASS |
				     _TT_MSK_SENDER |
				     _TT_MSK_STATUS |
				     _TT_MSK_FLAGS;


	_flags |= (1<<_TT_MSG_UPDATE_XDR_MODE);
	_ptr_guards = req_fields;
	if (is_start_message()) {
		SET_PTR_GUARD(_full_msg_guards&_TT_MSK_HANDLER_PTYPE,
			      _TT_MSK_HANDLER_PTYPE);
	}
	SET_GUARD(_full_msg_guards, 0, _TT_MSK_ARGS);
	if (_out_args.is_null() && !_args.is_null() && _args->count()) {
		_Tt_arg_list_cursor	argc(_args);

		_out_args = new _Tt_arg_list();
		while (argc.next()) {
			add_out_arg(*argc);
		}
	}
	SET_PTR_GUARD(_full_msg_guards&_TT_MSK_HANDLER, _TT_MSK_HANDLER);
	SET_PTR_GUARD(_full_msg_guards&_TT_MSK_STATUS_STRING,
		      _TT_MSK_STATUS_STRING);
	SET_PTR_GUARD(_full_msg_guards&_TT_MSK_FILE, _TT_MSK_FILE);
	SET_PTR_GUARD(_full_msg_guards&_TT_MSK_OBJECT, _TT_MSK_OBJECT);
	SET_PTR_GUARD(_full_msg_guards&_TT_MSK_ARGS, _TT_MSK_ARGS);
	SET_PTR_GUARD(_full_msg_guards&_TT_MSK_OPNUM, _TT_MSK_OPNUM);
}





/* 
 * Looks up the otype of the object field of the message. If the lookup
 * fails then an error code is returned. If the otype of the message is
 * already filled in then the resolve succeeds (issue: should it check to
 * make sure the otype is valid for this object id?)
 */
Tt_status _Tt_c_message::
resolve()
{
	if (_otype.len() == 0) {
		_Tt_node_ptr		node;
		_Tt_string		fresh_oid;
		Tt_status		val2return = TT_OK;
		
		// look up oid in object database;
		if (_object.len() == 0) {
			return(TT_ERR_OBJID);
		}
		switch (_tt_mp_node(_object, node)) {
		      case _MP_OK:
			val2return = TT_OK;
			break;
		      case _MP_STALE_NODEID:
			node->nodeid(fresh_oid);
			set_object(fresh_oid);
			val2return = TT_WRN_STALE_OBJID;
			break;
		      default:
			return(TT_ERR_OBJID);
		}
		// fill in otype and file field for oid;
		if (node->get_type(_otype) != _MP_OK) {
			return(TT_ERR_OBJID);
		}
		SET_GUARD(_full_msg_guards, _otype.len(), _TT_MSK_OTYPE);

		// fill in file field in message
		// --> what if get_path fails?
		if (node->path(_file) != _MP_OK) {
			_file = (char *)0;
		}
		SET_GUARD(_full_msg_guards, _file.len(), _TT_MSK_FILE);

		return(val2return);
	} else {
		return(TT_OK);
	}
}



// XXX: what is the status that should be returned from this function?
// Ideally one would want to know if every remote session got the
// message or all of them failed? What about partial failures?
Tt_status _Tt_c_message::
dispatch_file_scope_notification(_Tt_file_ptr &fp)
{
	_Tt_string			sid;
	_Tt_string_list_cursor		rc(_rsessions);
	_Tt_session_ptr			rs;
	_Tt_message_ptr			mptr = this;
	_Tt_dispatch_reply_args		args;
	
	while (rc.next()) {
		if (_session->has_id(*rc)) {
			rc.remove();
			continue;
		}
		if (! _tt_mp->find_session(*rc, rs, 1)) {
			/* stale session id on the file */
			fp->remove_session(*rc);
			rc.remove();
			continue;
		}
		// XXX: optimization: maybe we should have two
		// DISPATCH rpc calls, one that replies with just a
		// status and the other that replies with a
		// _Tt_dispatch_reply_args (which is only needed once
		// to know if the message needs to be queued).
		if (rs->call(TT_RPC_DISPATCH,
			     (xdrproc_t)tt_xdr_message, (char *)&mptr,
			     (xdrproc_t)tt_xdr_dispatch_reply_args,
			     (char *)&args) !=
		    TT_OK) {
			// remove this session from message list to
			// minimize the chances of the server doing
			// bad rpc calls when looking for handlers.
			rc.remove();
		}
		if (args.status == TT_ERR_FILE) {
			// indication from remote session that it
			// shouldn't be listed in this file's scope
			fp->remove_session(*rc);
			rc.remove();
		}
	}
	
	return(TT_OK);
}
