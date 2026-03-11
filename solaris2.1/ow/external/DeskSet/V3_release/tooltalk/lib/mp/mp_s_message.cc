/*
 *
 * mp_s_message.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

/* 
 * Server-specific methods for the _Tt_message class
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
#include <util/tt_global_env.h>
#include <sysent.h>

_Tt_s_message::
_Tt_s_message()
{
	_tt_mp->active_messages++;
	_pattern_db_key = -1;
	_state_reported = 0;
}


_Tt_s_message::
~_Tt_s_message()
{
	_tt_mp->active_messages--;
}



/* 
 * Copies a message from another message. Note that only a top-level copy
 * is made.
 */
_Tt_s_message::
_Tt_s_message(_Tt_s_message *m, _Tt_observer_ptr &o)
{
	base_constructor();
	_pattern_db_key = -1;
	_state_reported = 0;
	_full_msg_guards = m->_full_msg_guards;
	if (o.is_null()) {
		_state		= m->_state;
		_scope		= m->_scope;
		_reliability	= m->_reliability;
		_opnum		= m->_opnum;
		_handler_ptype	= m->_handler_ptype;
	} else {
		_state		= m->_state;
		o->set_state(_state);
		set_scope(o->scope());
		set_reliability(o->reliability());
		set_opnum(o->opnum());
		set_handler_ptype(m->_handler_ptype);
		// note: _observer must be set after the above fields,
		// otherwise the set_* functions won't set the
		// appropiate flags in _full_msg_guards
		_observer	= o;
	}
	_status		= m->_status;
	_status_string	= m->_status_string;
	_args		= m->_args;
	_message_class	= m->_message_class;
	_paradigm	= m->_paradigm;
	_object		= m->_object;
	_file		= m->_file;
	_op		= m->_op;
	_otype		= m->_otype;
	_session	= m->_session;
	_sender		= m->_sender;
	_handler	= m->_handler;
	_sender_ptype	= m->_sender_ptype;
	_pattern_id	= m->_pattern_id;
	_id		= m->_id;
	_gid		= m->_gid;
	_uid		= m->_uid;
	_flags		= m->_flags;
	_rsessions	= m->_rsessions;
	_pattern_db_key = m->_pattern_db_key;
}

_Tt_s_message::
_Tt_s_message(_Tt_message &m) : _Tt_message(m)
{
	_tt_mp->active_messages++;
	_pattern_db_key = -1;
	_state_reported = 0;
}

/* 
 * Called by change_state when invoked with TT_REJECTED. Causes
 * re-delivery of the message to attempt to find another handler. The
 * deliver method will detect when all possible procids have been tried
 * and send the message status to the original message sender.
 */
Tt_status _Tt_s_message::
rejected()
{
	// add handler to list of tried procids for this message.
	// This list is never decremented so this insures that this
	// handler will never see this message again.
	// --> Should a procid be able to accept a message it had
	// previously rejected?

	if (!_handler.is_null()) {
		if (_tried.is_null()) {
			_tried = new _Tt_procid_list();
		}
		// explicitly clear this so that starting will be
		// properly handled if rejected.
		_state_reported &= ~(1<<TT_STARTED);
		_tried->push(_handler);
		set_handler_procid((_Tt_procid *)0);
	}

	// attempt re-delivery, but not to observers. The state gets
	// changed back to TT_SENT which is what a prospective handler
	// will be expecting as the state of an incoming request.
	set_state(TT_SENT);
	deliver(0);
	return(TT_OK);
}


/* 
 * Called by change_state when invoked with TT_QUEUED.  Causes
 * notification of the sender (if this message is a request). Also,
 * re-delivery is done to catch observers of this state and of
 * course the message is added to the appropiate queue.
 */
Tt_status _Tt_s_message::
queued()
{
	_Tt_ptype_ptr		ptype;

	if (! handler_ptype().len()) {
		return(TT_ERR_PTYPE);
	}
	ptype = _tt_s_mp->ptable->lookup(handler_ptype());
	if (ptype.is_null()) {
		return(TT_ERR_PTYPE);
	}

	_Tt_message_ptr		m = this;

	switch (scope()) {
	      case TT_SESSION:
	      case TT_FILE_IN_SESSION:
		_tt_mp->initial_session->queue_message(m);
		break;
	      case TT_FILE:
	      case TT_BOTH:
		set_status((int)TT_ERR_UNIMP);
		return(TT_ERR_UNIMP);
	      case TT_SCOPE_NONE:
	      default:
		return(TT_ERR_SCOPE);
	}

	report_state_change();
	if (_pattern_db_key == -1 ||
	    _flags&(1<<_TT_MSG_OBSERVERS_MATCH) ||
	    _pattern_db_key < _tt_s_mp->pattern_db_key) {
		(void)deliver();
	}
	return(TT_OK);
}


Tt_status _Tt_s_message::
started()
{
	if (! handler_ptype().len()) {
		return(TT_ERR_PTYPE);
	}


	_Tt_ptype_ptr		ptype;
	_Tt_procid_ptr		proc;
	_Tt_message_ptr		mptr = this;
	Tt_status		status;

	ptype = _tt_s_mp->ptable->lookup(handler_ptype());
	if (ptype.is_null()) {
		return(TT_ERR_PTYPE);
	}

	if ((status = ptype->start(mptr)) != TT_OK) {
		return(status);
	}

	report_state_change();
	if (_pattern_db_key == -1 ||
	    _flags&(1<<_TT_MSG_OBSERVERS_MATCH) ||
	    _pattern_db_key < _tt_s_mp->pattern_db_key) {
		(void)deliver();
	}
	return(TT_OK);
}


/* 
 * Called on to inform the sender of a message about a state change in
 * the message.  
 */
void _Tt_s_message::
report_state_change()
{
	if (_observer.is_null() && _message_class == TT_REQUEST) {
		_Tt_message_ptr		mptr = this;

		if (_flags&(1<<_TT_MSG_IS_LOCAL)) {
			((_Tt_s_procid *)_sender.c_pointer())->add_message(mptr);
		} else {
			_Tt_update_args		args;

			args.message = mptr;
			args.newstate = state();
			(void)_session->call(TT_RPC_HUPDATE_MSG,
					     (xdrproc_t)tt_xdr_update_args,
					     (char *)&args,
					     (xdrproc_t)xdr_void,
					     (char *)0);
		}
	}
}



/* 
 * Called to change the state of a message to s. In client mode, this
 * method will simply send the updated message to the server. In server
 * mode, the appropiate state handler is invoked.
 */
Tt_status _Tt_s_message::
change_state(Tt_state s)
{
	Tt_state		oldstate = state();

	set_state(s);
	if (s != TT_REJECTED) {
		if (_state_reported&(1<<s)) {
			return(TT_OK);
		} else {
			_state_reported |= (1<<s);
		}
	}

	_Tt_trace		t(_tt_global->tstream,
				  "* BEGIN CHANGE_STATE\n",
				  "* END CHANGE_STATE\n",
				  _tt_s_mp->trace_on);

	if (_tt_s_mp->trace_on) {
		fprintf(_tt_global->tstream,
			"Changing state from %s to %s\n",
			_tt_enumname(oldstate), _tt_enumname(s));
	}

	switch (s) {
	      case TT_HANDLED:
	      case TT_FAILED:
		report_state_change();
		if (scope() != TT_SCOPE_NONE) {
			if (_pattern_db_key == -1 ||
			    _flags&(1<<_TT_MSG_OBSERVERS_MATCH) ||
			    _pattern_db_key < _tt_s_mp->pattern_db_key) {
				/* attempt re-delivery of this message */
				deliver_to_observers_and_handlers();
			}
		}
		return(TT_OK);
	      case TT_REJECTED:
		return(rejected());
	      case TT_QUEUED:
		return(queued());
	      case TT_STARTED:
		return(started());
	      default:
		break;
	}
	// bad state
	return(TT_ERR_INTERNAL);
}




void _Tt_s_message::
set_send_handler_flags()
{
	_flags &= ~(1<<_TT_MSG_UPDATE_XDR_MODE);	
	_ptr_guards = _full_msg_guards;
	SET_PTR_GUARD(_state == TT_STARTED, _TT_MSK_STATE);
}



void _Tt_s_message::
set_return_sender_flags()
{
	const int	req_fields = _TT_MSK_ID |
	                             _TT_MSK_STATE |
				     _TT_MSK_STATUS |
				     _TT_MSK_FLAGS;


	_flags |= (1<<_TT_MSG_UPDATE_XDR_MODE);
	_ptr_guards = req_fields;
	switch (_paradigm) {
	      case TT_OTYPE:
	      case TT_OBJECT:
		_ptr_guards |= _TT_MSK_SCOPE;
		// fall into
	      case TT_PROCEDURE:
		SET_PTR_GUARD(_reliability != TT_DISCARD, _TT_MSK_RELIABILITY);
		break;
	      default:
		break;
	}
	if (_out_args.is_null() && !_args.is_null() && _args->count()) {
		_Tt_arg_list_cursor	argc(_args);

		_out_args = new _Tt_arg_list();
		while (argc.next()) {
			add_out_arg(*argc);
		}
	}
	SET_PTR_GUARD(_full_msg_guards&_TT_MSK_SCOPE, _TT_MSK_SCOPE);
	SET_PTR_GUARD(_full_msg_guards&_TT_MSK_STATUS_STRING,
		      _TT_MSK_STATUS_STRING);
	SET_PTR_GUARD(_full_msg_guards&_TT_MSK_FILE, _TT_MSK_FILE);
	SET_PTR_GUARD(_full_msg_guards&_TT_MSK_OBJECT, _TT_MSK_OBJECT);
	SET_PTR_GUARD(_full_msg_guards&_TT_MSK_ARGS, _TT_MSK_ARGS);
	SET_PTR_GUARD(_full_msg_guards&_TT_MSK_HANDLER_PTYPE,
		      _TT_MSK_HANDLER_PTYPE);
	SET_PTR_GUARD(_full_msg_guards&_TT_MSK_HANDLER, _TT_MSK_HANDLER);
	SET_PTR_GUARD(_full_msg_guards&_TT_MSK_PATTERN_ID,_TT_MSK_PATTERN_ID);
	SET_PTR_GUARD(_full_msg_guards&_TT_MSK_OPNUM, _TT_MSK_OPNUM);
}


Tt_status _Tt_s_message::
dispatch()
{
	_Tt_trace	t(_tt_global->tstream,
			  "* BEGIN DISPATCH\n",
			  "* END DISPATCH\n",
			  _tt_s_mp->trace_on);
	_Tt_string	init_id;
		
	set_state(TT_SENT);
	if (_sender.is_null()) {
		fprintf(stderr,"%s: NULL sender in message\n",
			(char *)(_tt_global->progname));
		set_status((int)TT_ERR_PROCID);
		(void)change_state(TT_FAILED);
		return(TT_ERR_PROCID);
	}
	if (! _tt_s_mp->find_proc(_sender, _sender, 1)) {
		set_status((int)TT_ERR_PROCID);
		(void)change_state(TT_FAILED);
		return(TT_ERR_PROCID);
	}
	init_id = _tt_mp->initial_session->id();
	if (_session->id() == init_id) {
		_flags |= (1<<_TT_MSG_IS_LOCAL);
	} else {
		_flags &= ~(1<<_TT_MSG_IS_LOCAL);
		if (!_tt_mp->find_session(_session->id(),_session,1)){
			set_status((int)TT_ERR_SESSION);
			(void)change_state(TT_FAILED);
			return(TT_ERR_SESSION);
		}
	}
	if (_tt_s_mp->trace_on) {
		print(_tt_global->tstream);
	}
	switch (paradigm()) {
	      case TT_PROCEDURE:
		return(procedural_dispatch());
	      case TT_OBJECT:
	      case TT_OTYPE:
		return(object_oriented_dispatch());
	      case TT_HANDLER:
		return(handler_dispatch());
	      case TT_ADDRESS_LAST:
	      default:
		return(TT_ERR_ADDRESS);
	}
}


//
// XXX: just adds a message to a specific handler. Note that no
// pattern-matching is done (even to observers??).
//
Tt_status _Tt_s_message::
handler_dispatch()
{
	_Tt_message_ptr	mptr = this;
	if (_tt_s_mp->find_proc(_handler, _handler, 0)) {
		if (((_Tt_s_procid *)_handler.c_pointer())->add_message(mptr)) {
			return(TT_OK);
		}
	}
	// message send failed.
	set_status((int)TT_ERR_PROCID);
	(void)change_state(TT_FAILED);
	return(TT_ERR_PROCID);
}



/* 
 * The scope, message class, op and args are compared against all
 * signatures in each ptype. When a match is found, action depends on the
 * pattern class specified:
 * 
 * Handle signatures:
 * 
 * At most one ptype should contain a signature that matches the op and
 * args and specifies a handler signature. This should be enforced at
 * type compile time.
 * 
 * If a handler ptype is found, then fill in opnum, handler_ptype, and
 * reliability from the signature.
 * 
 * Note that if the message was specifically addressed to a procid (ie.
 * is_pt_to_pt() returns 1), then a handle signature is not searched for.
 * Similarly, if a handler_ptype is already supplied then the
 * signatures for that specific ptype are used rather than searching
 * through all the ptypes. 
 * 
 * Observe signatures:
 * 
 * If the signature specifies queue or start, attach a "observer promise"
 * record to the message, specifying the ptype and reliability options.
 * This is done for all ptype that contain a matching observe signature.
 */
Tt_status _Tt_s_message::
procedural_dispatch()
{
	int				matched_handler = 0;
	
	
	if (handler_ptype().len() != 0) {
		_Tt_ptype_ptr	pt(_tt_s_mp->ptable->lookup(handler_ptype()));
		
		if (pt.is_null()) {
			if (_tt_s_mp->trace_on) {
				fprintf(_tt_global->tstream,
					"[Unknown handler_ptype]\n");
			}
			//
			// notify sender if necessary of failed request.
			//
			set_status((int)TT_ERR_PTYPE);
			(void)change_state(TT_FAILED);
			return(TT_ERR_PTYPE);
		}
	}
	
	if (_op.len()) {
		_Tt_sigs_by_op_ptr		so;
		
		so = _tt_s_mp->sig_table->lookup(_op);
		if (! so.is_null()) {
			(void)match_signatures(so->sigs);
		}
	}
	
	if (scope() == TT_SCOPE_NONE) {
		// dispatch hasn't set the scope of this
		// message to a valid scope so return
		// this message to sender in an undeliverable
		// state. (if it's a request)
		if (_message_class == TT_REQUEST) {
			set_status((int)TT_ERR_SCOPE);
			change_state(TT_FAILED);
		}
		return(TT_ERR_SCOPE);
	}
	
	return(TT_OK);
}


/* 
 * Resolves & Dispatches a message to an object. The resolve does the job
 * of finding the otype that corresponds to the object id. The dispatch
 * then proceeds to find the right type of process that should get the
 * message.
 * 
 * This process is divided into Handle signatures and Observer signatures.
 * 
 * Handle signatures:
 * 
 * The message class, op, and args are compared against all Handle
 * signatures in the otype. When a match is found, fill in scope, opnum,
 * handler_ptype, and reliability from the signature.
 * 
 * Observe signatures:
 * 
 * Compare message class, op, and args against all observer signatures in
 * the otype.  When a match is found, if the signature specifies queueing
 * or start, attach a "promise record" to the message, specifying the
 * ptype and the reliability options.
 * 
 * Ptype observe signatures:
 * 
 * Continue to match message class, op, and args against all observe
 * signatures in all ptypes (as in procedural_dispatch). When a match is
 * found, if the signature specifies queueing or start, attach a "promise
 * record", as described above.
 */
Tt_status _Tt_s_message::
object_oriented_dispatch()
{
	_Tt_otype_ptr		ot;
	
	ot = _tt_s_mp->otable->lookup(_otype);
	if (ot.is_null()) {
		// can't find otype def for this otype. This could
		// happen if the otype databases are not installed
		// properly.
		set_status((int)TT_ERR_OTYPE);
		change_state(TT_FAILED);
		return(TT_ERR_OTYPE);
	}
	
	// if this is a send super call, we need to replace the otype
	if (_flags&(1<<_TT_MSG_IS_SUPER)) {
		_Tt_signature_ptr sig;
		if (!match_super_sig(ot, sig)) {
			set_status((int)TT_ERR_OTYPE);
			change_state(TT_FAILED);
			return(TT_ERR_OTYPE);
		}
		if (sig->super_otid().is_null()) {
			set_status((int)TT_ERR_OTYPE);
			change_state(TT_FAILED);
			return(TT_ERR_OTYPE);
		}
		_otype = sig->super_otid();
		_flags &= ~(1<<_TT_MSG_IS_SUPER);
	}
	
	// procedural dispatch will now match against the correct
	// handler and observer signatures for this  message. Matching
	// can't be done in this function because it would cause
	// duplicate observer signatures to be matched for this otype.
	return(procedural_dispatch());
}




/* 
 * match_signatures
 * 
 * Given a set of signatures, this method iterates through the signatures
 * until one is found that matches the message. If a match is found, then
 * the relevant fields in the signature are copied into the message.
 */
Tt_status _Tt_s_message::
match_signatures(_Tt_signature_list_ptr &siglist)
{
	int				matched_signature = 0;
	int				matched_handler = 0;
	_Tt_signature_list_cursor	sigs(siglist);
	Tt_disposition			sr;
	Tt_scope			sc;
	int				so;
	
	while (sigs.next()) {
		if (sigs->match(scope(), _message_class, _op, _args, _otype)) {
			matched_signature = 1;
			if (sigs->category() == TT_HANDLE) {
				if (!matched_handler) {
					set_opnum(sigs->opnum());
					set_handler_ptype(sigs->ptid());
					set_reliability(sigs->reliability());
					if (sigs->otid().len() > 0) {
						// for obj-oriented methods,
						// fill in scope as well as
						// other fields. 
						set_scope(sigs->scope());
					}
					matched_handler = 1;
				}
			} else {
				// -> add an observer promise to this message
				if (_observers.is_null()) {
					_observers = new _Tt_observer_list();
				}
				so = sigs->opnum();
				sr = sigs->reliability();
				sc = sigs->scope();
				_flags |= (1<<_TT_MSG_OBSERVERS_MATCH);
				_observers->push(new _Tt_observer(sigs->ptid(),
								  so,
								  sr,
								  sc));
			}
		}
	}
	return((matched_signature) ? TT_OK : TT_ERR_PTYPE);
}


int _Tt_s_message::
match_super_sig(_Tt_otype_ptr ot, _Tt_signature_ptr &sig)
{
	_Tt_signature_list_cursor	sigs;
	
	sigs.reset(ot->hsigs());
	while (sigs.next()) {
		if (sigs->match(scope(), _message_class,
				_op, _args, _otype)) {
			sig = *sigs;
			return 1;
		}
	}
	sigs.reset(ot->osigs());
	while (sigs.next()) {
		if (sigs->match(scope(), _message_class,
				_op, _args, _otype)) {
			sig = *sigs;
			return 1;
		}
	}
	return 0;
}


/* 
 * already_tried
 * 
 * Returns 1 if the given procid has already been attempted as a recipient
 * of this message.
 */
int _Tt_s_message::
already_tried(_Tt_procid_ptr &proc)
{
	_Tt_procid_list_cursor		pcursor(_tried);
	
	while (pcursor.next()) {
		if (proc->is_equal(*pcursor)) {
			return(1);
		}
	}
	
	return(0);
}


/***************************************************************************
  Message delivery methods
  ***************************************************************************/


/* 
 * Deliver the message to a handler and make a copy to deliver to each
 * observer.
 */
void _Tt_s_message::
deliver_to_observers_and_handlers()
{
	// deliver copies of the message to any static observers. Note
	// that this is done first before invoking deliver on the
	// original message since the process of delivering the
	// message to a handler may change its state.

	if (!_observers.is_null() && _observers->count()) {
		_Tt_observer_list_cursor	observers(_observers);
		_Tt_s_message_ptr		m;
		
		while (observers.next()) {
			// make a copy of this message taking any
			// relevant fields from this observer.

			m = new _Tt_s_message(this, *observers);

			// deliver the message
			(void)m->deliver(1);
		}
	}
	
	// Now invoke deliver on the original message to locate any
	// handlers and deal with any state transitions to this
	// message. 

	(void)deliver(1);
}


/* 
 * deliver
 * 
 * Delivers a message to its intended recipients. This method is repeatedly
 * invoked until the message is replied to or rejected in the case of
 * a request or sent in the case of a notification.
 * 
 * This method returns 1 if the message was processed without queueing.
 */
int _Tt_s_message::
deliver(int deliver_to_observers)
{
	_Tt_trace			t(_tt_global->tstream,
					  "* BEGIN DELIVER\n",
					  "* END DELIVER\n",
					  _tt_s_mp->trace_on);
	
	if (_tt_s_mp->trace_on) {
		print(_tt_global->tstream);
	}

	if (deliver_to_observers) {
		_pattern_db_key = _tt_s_mp->pattern_db_key;
	}

	// Match the message against all relevant patterns, which
	// means, all the patterns that contain an op field that
	// matches the op field for this message or else patterns that
	// don't specify an op field. If most patterns do contain an
	// op field then we don't incur a linear scan of all the
	// patterns.
	
	_Tt_patlist_ptr			po = _tt_s_mp->pat_table->lookup(_op);
	_Tt_pattern_ptr			best_pattern;
	_Tt_procid_ptr			handler_procid;
	int				found_recipient = 0;
	int				found_recipient2;
	int				best_match = 0;
	
	
	if (! po.is_null()) {
		found_recipient = match_patterns(po->patterns, best_match,
						 best_pattern, handler_procid,
						 deliver_to_observers);
	}
	// now match patterns with no op field specified
	if (_tt_s_mp->pats_with_no_op->count()) {
		found_recipient2 = match_patterns(_tt_s_mp->pats_with_no_op,
						  best_match,
						  best_pattern, handler_procid,
						  deliver_to_observers);
		found_recipient = (found_recipient || found_recipient2);
	}
	
	
	// now we're done pattern matching so we try to deliver the
	// message to any handlers or deal with the case where nobody
	// handled the message (in the case of requests) or observed
	// the message (in the case of notifications).
	
	if (!_observer.is_null()) {
		// message is dispatched for a static observer
		if (found_recipient) {
			return(1);
		} else {
			// don't honor reliability options for
			// observers unless this isn't a file scope
			// message or it is the observers_only version
			// of it. This is to prevent duplicate
			// deliveries. 
			if (scope() != TT_FILE ||
			    _flags&(1<<_TT_MSG_OBSERVERS_ONLY)) {
				handle_no_recipients();
			}
			return(0);
		}
	}  else if (! handler_procid.is_null()) {
		_Tt_message_ptr		mptr(this);

		// a handler was found for the message
		// deliver to handler
		set_handler_procid(handler_procid);
		// always give requests to handlers in
		// TT_SENT state.
		set_state(TT_SENT);
		if (! ((_Tt_s_procid *)handler_procid.c_pointer())->add_message(mptr)) {
			// rematch because this
			// procid can't receive messages
			//
			// XXX: rather than doing a recursive
			// call, keep a list of the best matches
			// in sorted order and just go down the list
			// until one of them succeeds.
			return(deliver(0));
		} else {
			return(1);
		}
	} else if ((_message_class == TT_REQUEST &&
		    (_state == TT_SENT || _state == TT_CREATED))
		   ||
		   (_message_class == TT_NOTICE &&
		    (start() || queue()))) {

		// Either this message is a request in a non-final
		// state or it is a notice that needs to be queued or
		// started for a static handler.

		if (! (_flags&(1<<_TT_MSG_OBSERVERS_ONLY))) {
			handle_no_recipients();
		}
		return(0);
	}

	return(1);
}


int _Tt_s_message::
match_patterns(_Tt_pattern_list_ptr &patterns, int &best_match,
	       _Tt_pattern_ptr &best_pattern, _Tt_procid_ptr &handler_procid,
	       int deliver_to_observers)
{
	int			found_observer = 0;
	_Tt_pattern_list_cursor	pcursor(patterns);
	
	while (pcursor.next()) {
		if (pcursor->procid().is_null()) {
			return(0);
		}
		if (!((_Tt_s_procid *)pcursor->procid().c_pointer())->is_active()) {
			return(0);
		}
		switch (pcursor->category()) {
		      case TT_HANDLE:
			// if this message is being delivered to a
			// static observer, don't bother matching any
			// handlers.
			if (! _observer.is_null()) {
				continue;
			}
			//
			// if message is a request and the state indicates
			// searching for a handler is still needed then
			// match against handler patterns.
			//
			if (!(_flags&(1<<_TT_MSG_OBSERVERS_ONLY)) &&
			    state() == TT_SENT &&
			    _observer.is_null()) {
				if ((_tried.is_null() ||
				     _tried->count() == 0
				     || !already_tried(pcursor->procid())) &&
				    match_handler(*pcursor, best_match)) {
					best_pattern = *pcursor;
					handler_procid = pcursor->procid();
				}
			}
			break;
		      case TT_OBSERVE:
			if (deliver_to_observers) {
				// XXX: duplicates might get delivered in the
				// case of file-scope messages. This needs to
				// be fixed!
				found_observer +=
				match_observer(*pcursor, pcursor->procid()); 
			}
			break;
		      default:
			continue;
		}
	}
	
	return(found_observer);
}


int _Tt_s_message::
match_handler(_Tt_pattern_ptr &pat, int &best_match)
{
	int				current_match = 0;
	int				tm = 0;
	_Tt_trace			t(_tt_global->tstream,
					  "* BEGIN MATCH_HANDLER\n",
					  "* END MATCH_HANDLER\n",
					  _tt_s_mp->trace_on);
	
	if (_tt_s_mp->trace_on) {
		fprintf(_tt_global->tstream,"Procid=%s\n",
			(char *)pat->procid()->id());
	}
	current_match = pat->match(this);
	if (current_match > best_match) {
		best_match = current_match;
		set_pattern_id(pat->id());
		
		return(1);
	}
	
	return(0);
}




int _Tt_s_message::
match_observer(_Tt_pattern_ptr &pat, _Tt_procid_ptr &proc)
{
	_Tt_trace			t(_tt_global->tstream,
					  "* BEGIN MATCH_OBSERVER\n",
					  "* END MATCH_OBSERVER\n",
					  _tt_s_mp->trace_on);
	
	if (_tt_s_mp->trace_on) {
		fputs("Procid=", _tt_global->tstream);
		proc->id().print(_tt_global->tstream);
		fputs("\n", _tt_global->tstream);
	}
	// match against observer patterns
	if (pat->match(this) > 0) {
		_Tt_message_ptr			mcopy;
		
		// if there is no observer field
		// then we have to create a copy.
		// otherwise this already is a copy 
		if (_observer.is_null()) {
			mcopy = new _Tt_s_message(this, _observer);
		} else {
			mcopy = this;
		}
		if (((_Tt_s_procid *)proc.c_pointer())->add_message(mcopy)) {
			_flags |= (1<<_TT_MSG_OBSERVERS_MATCH);
			mcopy->set_pattern_id(pat->id());
			return(1);
		}
	}
	
	return(0);
}


/* 
 * Handle the case in which no recipients were found in the current
 * session. The first option is to deliver the message to other sessions
 * (if it is file scoped). The next option is to start a new process.
 * Note that the message isn't immediately delivered in this case. Rather
 * when the process registers then the message will be delivered if it
 * matches the new process's patterns. (What if they don't? Should start
 * be re-attempted?) If start is not an option and the message is a
 * request then it's status is returned to the sender.
 */
void _Tt_s_message::
handle_no_recipients()
{
	_Tt_message_ptr			m = this;
	_Tt_dispatch_reply_args		args;
	
	if (scope()==TT_FILE) {
		if (_flags&(1<<_TT_MSG_IS_LOCAL)) {
			// we send out the message to the first
			// remote session in rsessions to try to find a
			// handler and mark the session appropiately so we
			// don't try to deliver to it again.
			_Tt_string_list_cursor	rc;
			_Tt_session_ptr		rs;
			
			rc.reset(_rsessions);
			while (rc.next()) {
				if (_tt_mp->initial_session->id() == *rc) {
					rc.remove();
					continue;
				}
				if (! _tt_mp->find_session(*rc,rs,1)) {
					continue;
				}
				if (rs->call(TT_RPC_HDISPATCH,
					     (xdrproc_t)tt_xdr_message,
					     (char *)&m,
					     (xdrproc_t)xdr_void,
					     (char *)0) == TT_OK) {
					// message succesfully
					// dispatched to remote
					// session, remove this
					// session from the list so we
					// don't try to send this
					// message to it again.
					rc.remove();
					return;
				}
				
			}
		} else	if (_observer.is_null()) {
			// if the message's primary session is
			// remote then we just forward the
			// message to the remote session in 
			// TT_FAILED state.
			set_status((int)TT_ERR_NO_MATCH);
			change_state(TT_FAILED);
			
			return;
		}
	}
	if (start() || queue()) {
		int	reliability_attempted = 0;

		if (start() && !(_state_reported&(1<<TT_STARTED))) {
			if (change_state(TT_STARTED) != TT_OK) {
				// now set reliability to TT_DISCARD
				// because starting can't succeed
				// for this message.
				set_reliability(TT_DISCARD);
				set_status((int)TT_ERR_PTYPE_START);
				change_state(TT_FAILED);
				return;
			} else {
				reliability_attempted = 1;
			}
		}
		if (queue() && !(_state_reported&(1<<TT_QUEUED))) {
			if (change_state(TT_QUEUED) != TT_OK) {
				change_state(TT_FAILED);
				return;
			} else {
				reliability_attempted = 1;
			}
		}
		if (! reliability_attempted) {
			set_status((int)TT_ERR_NO_MATCH);
			change_state(TT_FAILED);
		}
	} else if (_observer.is_null()) {
		set_status((int)TT_ERR_NO_MATCH);
		change_state(TT_FAILED);
	}
}



void _Tt_s_message::
qmsg_info(_Tt_qmsg_info_ptr &qm)
{
	
	if (_scope == TT_FILE && queue() && _handler_ptype.len()) {
		// XXX: return null list since file-scope queued
		// requests are not implemented.

		qm = (_Tt_qmsg_info *)0;
		return;
	}
	if (!_observers.is_null() && _observers->count() > 0) {
		_Tt_observer_list_cursor	observers(_observers);
		
		while (observers.next()) {
			if (observers->scope() == TT_FILE &&
			    observers->reliability() & TT_QUEUE) {
				if (qm.is_null()) {
					qm = new _Tt_qmsg_info;
					qm->m_id = _id;
					qm->sender = _sender->id();
				}
				qm->categories->push(new _Tt_int_rec((int)TT_OBSERVE));
				qm->ptypes->push(observers->ptid());
			}
		}
	}
}


void _Tt_s_message::
remove_procid(_Tt_procid_ptr &p)
{
	if (! _tried.is_null() && _tried->count()) {
		_Tt_procid_list_cursor		procs;
		
		procs.reset(_tried);
		while (procs.next()) {
			if (procs->is_equal(p)) {
				procs.remove();
				break;
			}
		}
	}
}


Tt_scope _Tt_s_message::
scope() const
{
	if (_observer.is_null()) {
		return(_scope);
	} else {
		return(_observer->scope());
	}
}

int _Tt_s_message::
opnum() const
{
	if (_observer.is_null()) {
		return(_opnum);
	} else {
		return(_observer->opnum());
	}
}

/* 
 * If there is no observer field in the message then the normal
 * handler_ptype is returned. Otherwise, the ptype of the observer is
 * returned instead. This assumes that a message with an observer field
 * has already been delivered to a handler. (In any case, it's a copy of
 * the message so we can't affect it.)
 */
_Tt_string & _Tt_s_message::
handler_ptype()
{
	if (_observer.is_null()) {
		return(_handler_ptype);
	} else {
		return(_observer->ptid());
	}
}


/* 
 * If there is no observer field in the message then the normal
 * reliability is returned. Otherwise, the reliability of the observer is
 * returned. 
 */
Tt_disposition _Tt_s_message::
reliability() const
{
	if (_observer.is_null()) {
		return(_reliability);
	} else {
		return(_observer->reliability());
	}
}




Tt_status _Tt_s_message::
set_state(Tt_state state)
{
	if (_observer.is_null()) {
		_state = state;
		SET_GUARD(_full_msg_guards,_state != TT_SENT,_TT_MSK_STATE);
	} else {
		_observer->set_state(state);
	}
	
	return(TT_OK);
}



Tt_status _Tt_s_message::
set_scope(Tt_scope s)
{
	if (_observer.is_null()) {
		_scope = s;
		if (_tt_global->xdr_version() > 1) {
			SET_GUARD(_full_msg_guards,
				  _scope != TT_SESSION,_TT_MSK_SCOPE);
		}
	} else {
		_observer->set_scope(s);
	}
	
	return(TT_OK);
}


Tt_status _Tt_s_message::
set_reliability(Tt_disposition r)
{
	if (_observer.is_null()) {
		_reliability = r;
		SET_GUARD(_full_msg_guards,
			  _reliability != TT_DISCARD, _TT_MSK_RELIABILITY);
	} else {
		_observer->set_reliability(r);
	}
	
	return(TT_OK);
}


Tt_state _Tt_s_message::
state() const
{
	if (_observer.is_null()) {
		return(_state);
	} else {
		return(_observer->state());
	}
}

implement_derived_ptr_to(_Tt_s_message,_Tt_message)
