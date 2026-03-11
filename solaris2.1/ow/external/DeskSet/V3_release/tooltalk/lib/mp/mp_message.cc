/*
 * mp_message.cc
 * 
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include <util/tt_global_env.h>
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

	
/* 
 * Base constructor for a message.
 */
void _Tt_message::
base_constructor()
{
	_flags = 0;
	_ptr_guards = 0;
	_full_msg_guards = (_TT_MSK_ID |
			    _TT_MSK_MESSAGE_CLASS |
			    _TT_MSK_STATE |
			    _TT_MSK_PARADIGM |
			    _TT_MSK_SCOPE |
			    _TT_MSK_UID |
			    _TT_MSK_GID |
			    _TT_MSK_STATUS |
			    _TT_MSK_FLAGS);
	_state = TT_CREATED;
	_scope = TT_SCOPE_NONE;
	_reliability = TT_DISCARD;
	_gid = _tt_global->gid;
	_uid = _tt_global->uid;
	_status = (int)TT_OK;
	_opnum = -1;
}



/* 
 * Default constructor.
 */
_Tt_message::
_Tt_message()
{
	base_constructor();
}



/* 
 * Destroys a message object.
 */
_Tt_message::
~_Tt_message()
{
	// note _sender and _handler may be circular references
	// so we explicitly set them to 0 to produce any garbage
	// collection.
	_sender = (_Tt_procid *)0;
	_handler = (_Tt_procid *)0;
	_session = (_Tt_session *)0;
}


/* 
 * Returns 1 if m is equal to this message. Message equality can be
 * determined by logically concatenating the message sender with the
 * message id. 
 */
int _Tt_message::
is_equal(const _Tt_message_ptr &m)
{
	if (m->_id != _id) {
		return(0);
	}
	if (m->_sender.is_null() && _sender.is_null()) {
		return(1);
	} else if (m->_sender.is_null() || _sender.is_null()) {
		return(0);
	} else {
		return(m->_sender->id() == _sender->id());
	}
}


/* 
 * m represents the same message as this but perhaps with updated
 * information. This method handles updating this message with the
 * appropiate values in m. 
 */
void _Tt_message::
update_message(_Tt_message_ptr &m)
{
	int	margc;
	register int	mguards = m->_full_msg_guards;

	_full_msg_guards |= mguards;
	if (!_tt_mp->in_server()) {
		if (mguards&_TT_MSK_STATE) {
			set_state(m->_state);
		}
		if (mguards&_TT_MSK_RELIABILITY) {
			set_reliability(m->_reliability);
		}
		switch (_paradigm) {
		      case TT_OBJECT:
		      case TT_OTYPE:
			if (mguards&_TT_MSK_SCOPE) {
				_scope = m->_scope;
			}
			break;
		      default:
			break;
		}
		if (mguards&_TT_MSK_PATTERN_ID) {
			if (m->_pattern_id.len()) {
				_pattern_id = m->_pattern_id;
			}
		}
		if (mguards&_TT_MSK_HANDLER) {
			_handler = m->_handler;
		}
		if (mguards&_TT_MSK_HANDLER_PTYPE) {
			_handler_ptype = m->_handler_ptype;
		}
	}
	if (mguards&_TT_MSK_STATUS) {
		_status = m->_status;
	}
	if (mguards & _TT_MSK_STATUS_STRING) {
		set_status_string(m->_status_string);
	}
	if (m->_state == TT_HANDLED || m->_state == TT_FAILED) {
		// update object and file
		if (mguards&_TT_MSK_OBJECT) {
			_object = m->_object;
		}
		if (mguards&_TT_MSK_FILE) {
			_file = m->_file;
		}
		if (mguards&_TT_MSK_ARGS) {
			if (! _args.is_null()) {
				margc = _args->count();
			} else {
				margc = 0;
			}
			if (margc && !m->_args.is_null() &&
			    m->_args->count()) { 
				// update arguments with new values
				_Tt_arg_list_cursor	argc;
				_Tt_arg_list_cursor	nargc;

				argc.reset(_args);
				nargc.reset(m->_args);
				while (argc.next()) {
					switch (argc->mode()) {
					      case TT_OUT:
					      case TT_INOUT:
						if (nargc.next()) {
							argc->update_value(*nargc);
							nargc.remove();
						}
						break;
					      default:
						if (!_tt_mp->in_server() &&
						    _message_class==TT_NOTICE &&
						    !nargc.next()) { 
							m->_full_msg_guards = 0;
							m->_args = 0;
							return;
						}
						break;
					}
				}
			}
		}
	}
	m->_full_msg_guards = 0;
	m->_args = 0;
}


/* 
 * Returns the id of the pattern that matched this message (ie. that
 * caused it to be delivered) 
 */
_Tt_string & _Tt_message::
pattern_id()
{
	return(_pattern_id);
}


void _Tt_message::
set_pattern_id(_Tt_string id)
{
	_pattern_id = id;
	SET_GUARD(_full_msg_guards, _pattern_id.len(), _TT_MSK_PATTERN_ID);

}




/* 
 * XDR encodes/decodes a message.
 */
bool_t _Tt_message::
xdr(XDR *xdrs)
{
	if (xdrs->x_op == XDR_ENCODE && _ptr_guards==0) {
		_flags &= ~(1<<_TT_MSG_UPDATE_XDR_MODE);	
 		_ptr_guards = _full_msg_guards;
 	}

	
	if (! xdr_int(xdrs, &_ptr_guards)) {
		return(0);
	}
	if (_ptr_guards&_TT_MSK_ID) {
		if (! xdr_int(xdrs, &_id)) {
			return(0);
		}
	}
	if (_ptr_guards&_TT_MSK_MESSAGE_CLASS) {
		if (! xdr_int(xdrs, (int *)&_message_class)) {
			return(0);
		}
	}
	if (_ptr_guards&_TT_MSK_STATE) {
		if (! xdr_int(xdrs, (int *)&_state)) {
			return(0);
		}
	} else {
		_state = TT_SENT;
	}
	if (_ptr_guards&_TT_MSK_PARADIGM) {
		if (! xdr_int(xdrs, (int *)&_paradigm)) {
			return(0);
		}
	}
	if (_ptr_guards&_TT_MSK_SCOPE) {
		if (! xdr_int(xdrs, (int *)&_scope)) {
			return(0);
		}
	} else if (_tt_global->xdr_version() > 1) {
		_scope = TT_SESSION;
	}
	if (_ptr_guards&_TT_MSK_RELIABILITY) {
		if (! xdr_int(xdrs, (int *)&_reliability)) {
			return(0);
		}
	}
	if (_ptr_guards&_TT_MSK_OPNUM) {
		if (! xdr_int(xdrs, &_opnum)) {
			return(0);
		}
	}
	if (_ptr_guards&_TT_MSK_STATUS) {
		if (! xdr_int(xdrs,&_status)) {
			return(0);
		}
	}
	// must coerce an unsigned short to a short to use xdr_short
	// because the header file in C++ 2.1 beta
	// incorrectly defines xdr_u_short  (10/31/90 - Halloween)
	if (_ptr_guards&_TT_MSK_UID) {
		if (! xdr_short(xdrs,(short *)&_uid)) {
			return(0);
		}
	}
	if (_ptr_guards&_TT_MSK_GID) {
		if (! xdr_short(xdrs,(short *)&_gid)) {
			return(0);
		}
	}

 	if (_ptr_guards&_TT_MSK_SESSION) {
 		if (xdrs->x_op == XDR_DECODE) {
 			_session = new _Tt_session();
 		}
 		if (! _session->xdr(xdrs)) {
 			return(0);
 		}
 	} else if (xdrs->x_op == XDR_DECODE) {
		_session = _tt_mp->initial_session;
	}

 	if (_ptr_guards&_TT_MSK_SENDER) {
 		if (xdrs->x_op == XDR_DECODE) {
 			_sender = new _Tt_procid();
 		}
 		if (! _sender->xdr(xdrs)) {
 			return(0);
 		}
 	} else if (! _tt_mp->in_server()) {
 		_sender = _tt_mp->default_procid();
 	}
 	
	
	switch (_tt_global->xdr_version()) {
	      case 1:
		if (! _handler.xdr(xdrs)) {
			return(0);
		}
		break;
	      case 2:
	      default:
		if (_ptr_guards&_TT_MSK_HANDLER) {
			if (xdrs->x_op == XDR_DECODE) {
				_handler = new _Tt_procid();
			}
			if (! _handler->xdr(xdrs)) {
				return(0);
			}
		}
		break;
	}
	if (_ptr_guards&_TT_MSK_FILE) {
		if (! _file->xdr(xdrs)) {
			return(0);
		}
	}

	if (_ptr_guards&_TT_MSK_OBJECT) {
		if (! _object->xdr(xdrs)) {
			return(0);
		}
	}

	if (_ptr_guards&_TT_MSK_OP) {
		if (! _op->xdr(xdrs)) {
			return(0);
		}
	}

	if (_ptr_guards&_TT_MSK_ARGS) {
		if (xdrs->x_op == XDR_ENCODE) {
			if (_flags&(1<<_TT_MSG_UPDATE_XDR_MODE)) {
				if (_out_args.is_null()) {
					_out_args = new _Tt_arg_list();
				}
				if (! _out_args->xdr(xdrs)) {
					return(0);
				}
			} else {
				if (! _args->xdr(xdrs)) {
					return(0);
				}
			}
		} else {
			_args = new _Tt_arg_list();
			SET_GUARD(_full_msg_guards, 0, _TT_MSK_ARGS);

			if (! _args->xdr(xdrs)) {
				return(0);
			}
		}
	}
	if (_ptr_guards&_TT_MSK_FLAGS) {
		if (! xdr_int(xdrs, &_flags)) {
			return(0);
		}
	}
	if (_ptr_guards&_TT_MSK_OTYPE) {
		if (! _otype->xdr(xdrs)) {
			return(0);
		}
	}

	if (_ptr_guards&_TT_MSK_SENDER_PTYPE) {
		if (! _sender_ptype->xdr(xdrs)) {
			return(0);
		}
	}
	if (_ptr_guards&_TT_MSK_HANDLER_PTYPE) {
		if (! _handler_ptype->xdr(xdrs)) {
			return(0);
		}
	}
	if (_ptr_guards&_TT_MSK_PATTERN_ID) {
		if (! _pattern_id->xdr(xdrs)) {
			return(0);
		}
	}
	if (_ptr_guards&_TT_MSK_RSESSIONS) {
		if (xdrs->x_op == XDR_DECODE) {
			_rsessions = new _Tt_string_list();
		}
		if (! _rsessions->xdr(xdrs)) {
			return(0);
		}
	}
	if (_ptr_guards&_TT_MSK_STATUS_STRING) {
		if (! _status_string->xdr(xdrs)) {
			return(0);
		}
	}
	
	if (xdrs->x_op == XDR_DECODE) {
		if (_ptr_guards&(_TT_MSK_PARADIGM|_TT_MSK_STATE)) {
			_full_msg_guards = _ptr_guards;
		} else {
			_full_msg_guards |= _ptr_guards;
		}
	}
	
	_ptr_guards = 0;
	return(1);
}


/* 
 * Function wrapper used to invoke the xdr method on a message when
 * interfacing to the C RPC routines.
 */
bool_t
tt_xdr_message(XDR *xdrs, _Tt_message_ptr *msgp)
{
	return((*msgp).xdr(xdrs));
}








/***************************************************************************
  Message field access functions 
  ***************************************************************************/

uid_t _Tt_message::
uid() const
{
	return _uid;
}

gid_t _Tt_message::
gid() const
{
	return _gid;
}



int _Tt_message::
id() const
{
	return(_id);
}


Tt_status _Tt_message::
set_message_class(Tt_class mclass)
{
	_message_class = mclass;
	return(TT_OK);
}


Tt_status _Tt_message::
set_state(Tt_state state)
{
	_state = state;

	return(TT_OK);
}


Tt_status _Tt_message::
set_paradigm(Tt_address p)
{
	_paradigm = p;
	
	return(TT_OK);
}


Tt_status _Tt_message::
set_scope(Tt_scope s)
{
	_scope = s;
	if (_tt_global->xdr_version() > 1) {
		SET_GUARD(_full_msg_guards,_scope != TT_SESSION,_TT_MSK_SCOPE);
	}
	return(TT_OK);
}


Tt_status _Tt_message::
set_file(_Tt_string f)
{
	if (f.len() == 0) {
		return(TT_OK);
	}
	_file = f;
	SET_GUARD(_full_msg_guards, 1, _TT_MSK_FILE);
	return(TT_OK);
}


Tt_status _Tt_message::
set_session(_Tt_session_ptr &s)
{
	_session = s;
	SET_GUARD(_full_msg_guards,(! _session.is_null()), _TT_MSK_SESSION);
	
	return(TT_OK);
}


Tt_status _Tt_message::
set_op(_Tt_string o)
{
	_op = o;
	SET_GUARD(_full_msg_guards, _op.len(), _TT_MSK_OP);
	
	return(TT_OK);
}


Tt_status _Tt_message::
set_opnum(int o)
{
	_opnum = o;
	SET_GUARD(_full_msg_guards, _opnum != -1, _TT_MSK_OPNUM);
	
	return(TT_OK);
}


Tt_status _Tt_message::
add_arg(_Tt_arg_ptr &arg)
{
	if (_args.is_null()) {
		_args = new _Tt_arg_list();
	}
	_args->append(arg);
	
	SET_GUARD(_full_msg_guards, 1, _TT_MSK_ARGS);
	return(TT_OK);
}

void _Tt_message::
add_out_arg(_Tt_arg_ptr &arg)
{
	if (_out_args.is_null()) {
		_out_args = new _Tt_arg_list();
	}
	switch (arg->mode()) {
	      case TT_OUT:
	      case TT_INOUT:
		// a parallel list of just out arguments is kept since
		// whenever it is known that the receiver of a message
		// is only seeing an update of the message, only the
		// out arguments need to be sent.
		_out_args->append(arg);
		SET_GUARD(_full_msg_guards, 1, _TT_MSK_ARGS);
		break;
	      case TT_IN:
	      default:
		break;
	}
}

Tt_status _Tt_message::
set_object(_Tt_string oid)
{
	/*
	 * Since we can't uniformly give eager TT_WRN_STALE_OBJID's
	 * (because things like tt_orequest_create() can't return warnings),
	 * we won't resolve stale objid's until the message is dispatched.
	 *
	 _Tt_node_ptr	node;
	 Tt_status	status;
	 
	 switch (_tt_mp_node(oid, node)) {
	 case _MP_OK:
	 status = TT_OK;
	 break;
	 case _MP_STALE_NODEID:
	 status = TT_WRN_STALE_OBJID;
	 break;
	 default:
	 return(TT_ERR_OBJID);
	 }
	 node->nodeid(_object);
	 
	 return(status);
	 */
	_object = oid;
	SET_GUARD(_full_msg_guards, _object.len(), _TT_MSK_OBJECT);
	return(TT_OK);
}


Tt_status _Tt_message::
set_otype(_Tt_string ot)
{
	_otype = ot;
	SET_GUARD(_full_msg_guards, _otype.len(), _TT_MSK_OTYPE);
	
	return(TT_OK);
}


Tt_status _Tt_message::
set_sender(_Tt_procid_ptr &s)
{
	_sender = s;
	SET_GUARD(_full_msg_guards, (! _sender.is_null()), _TT_MSK_SENDER);
	
	return(TT_OK);
}


Tt_status _Tt_message::
set_handler_procid(_Tt_procid_ptr &h)
{
	_handler = h;
	SET_GUARD(_full_msg_guards, (! _handler.is_null()), _TT_MSK_HANDLER);
	
	return(TT_OK);
}


Tt_status _Tt_message::
set_sender_ptype(_Tt_string s)
{
	_sender_ptype = s;
	SET_GUARD(_full_msg_guards,_sender_ptype.len(), _TT_MSK_SENDER_PTYPE);
	
	return(TT_OK);
}


Tt_status _Tt_message::
set_handler_ptype(_Tt_string h)
{
	_handler_ptype = h;
	SET_GUARD(_full_msg_guards,_handler_ptype.len(),_TT_MSK_HANDLER_PTYPE);
	
	return(TT_OK);
}


Tt_status _Tt_message::
set_reliability(Tt_disposition r)
{
	_reliability = r;
	SET_GUARD(_full_msg_guards, _reliability != TT_DISCARD,
		  _TT_MSK_RELIABILITY);		
	
	return(TT_OK);
}


/* 
 * Sets the id of a message which is used to uniquely identify the
 * message within the sending process. The id is also used when queueing
 * the message.  This implies that the message contains enough
 * information that is unique so that the queued message will never be
 * misinterpreted to be another message. This uniqueness is achieved by
 * combining the sender procid with the message id. This works because
 * the prefix of the sender procid is unique and the message id then
 * distinguishes the message among other messages the process has sent.
 */
Tt_status _Tt_message::
set_id()
{
	_id = _tt_mp->generate_message_id();
	set_sender(_tt_mp->default_procid());
	
	return(TT_OK);
}

/* 
 * Sets this to be a super message (send to parent type)
 */
void _Tt_message::
set_super()
{
	_flags |= (1<<_TT_MSG_IS_SUPER);
}

_Tt_string & _Tt_message::
status_string()
{
	return(_status_string);
}


Tt_status _Tt_message::
set_status_string(_Tt_string st)
{
	_status_string = st;
	SET_GUARD(_full_msg_guards,_status_string.len(),_TT_MSK_STATUS_STRING);
	
	return(TT_OK);
}

void _Tt_message::
set_start_message(int flag)
{
	if (flag) {
		set_status((int)TT_WRN_START_MESSAGE);
		_flags |= (1<<_TT_MSG_IS_START_MSG);
	} else {
		if (_status == (int)TT_WRN_START_MESSAGE) {
			SET_GUARD(_full_msg_guards,1,_TT_MSK_STATUS);
			_status = TT_OK;
		}
		_flags &= ~(1<<_TT_MSG_IS_START_MSG);
	}
}



int _Tt_message::
is_start_message()
{
	return(_status == TT_WRN_START_MESSAGE ||
	       (_flags&(1<<_TT_MSG_IS_START_MSG)));
}


Tt_status _Tt_message::
set_status(int st)
{
	// _status is used in the special case of a start message
	if (st == (int)TT_OK && _status == TT_WRN_START_MESSAGE) {
		return(TT_OK);
	}
	_status = st;
	SET_GUARD(_full_msg_guards,1,_TT_MSK_STATUS);
	return(TT_OK);
}

void _Tt_message::
set_observer_procid(_Tt_procid_ptr &p)
{
	_flags |= (1<<_TT_MSG_OBSERVER);
	_handler = p;
}

void _Tt_message::
clr_observer_procid()
{
	_flags &= ~(1<<_TT_MSG_OBSERVER);
	_handler = (_Tt_procid *)0;
}


/* 
 * Prints out a message to fs. 
 */
void _Tt_message::
print(FILE *fs) const
{
	_Tt_arg_list_cursor		arg_cursor;

	fprintf(fs,"_Tt_message:\n");
	fprintf(fs,"\tid:\t\t%d\n", _id);
	fprintf(fs,"\tpattern:\t"); _pattern_id.print(fs);
	fprintf(fs,"\n\tclass:\t\t%s\n",_tt_enumname(_message_class));
	fprintf(fs,"\treliability:\t%s\n",_tt_enumname(reliability()));
	fprintf(fs,"\tstate:\t\t%s\n",_tt_enumname(state()));
	if (_status >= TT_OK && _status < TT_ERR_LAST) {
		fprintf(fs,"\tstatus:\t\t%s\n",
			_tt_enumname((Tt_status)_status));
	} else {
		fprintf(fs,"\tstatus:\t\t%d\n",_status);
	}
	fprintf(fs,"\tparadigm:\t%s\n",_tt_enumname(_paradigm));
	fprintf(fs,"\tscope:\t\t%s\n",_tt_enumname(scope()));
	fprintf(fs,"\tfile:\t\t"); _file.print(fs);
	fprintf(fs,"\n\top:\t\t"); _op.print(fs);
	fprintf(fs,"\n\targs:\n");
	if (! _args.is_null()) {
		_args->print(_tt_arg_print, fs);
	}
	fprintf(fs,"\n");
	fprintf(fs,"\topnum:\t\t%d\n", opnum());
	fprintf(fs,"\totype:\t\t"); _otype.print(fs);
	fprintf(fs,"\n");
	if (! _session.is_null()) {
		fprintf(fs,"\tsession:\t"); _session->id().print(fs);
		fprintf(fs,"\n");
	}
	if (! _sender.is_null()) {
		fprintf(fs,"\tsender:\t\t"); _sender->id().print(fs);
		fprintf(fs,"\n");
	}
	if (! _handler.is_null()) {
		fprintf(fs,"\thandler:\t"); _handler->id().print(fs);
		fprintf(fs,"\n");
	}
	fprintf(fs,"\tsender_ptype:\t"); _sender_ptype.print(fs);
	fprintf(fs,"\n\thandler_ptype:\t");
	_handler_ptype.print(fs);
	fprintf(fs,"\n");
}
