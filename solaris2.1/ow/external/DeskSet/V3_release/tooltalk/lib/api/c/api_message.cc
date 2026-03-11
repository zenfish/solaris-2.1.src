/*
 *
 * api_message.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#include "mp/mp.h"
#include "dm/dm.h"
#include "dm/dm_oid.h"
#include "dm/dm_path.h"
#include "api/c/tt_c.h"
#include "api/c/api_api.h"
#include "api/c/api_mp.h"
#include "api/c/api_handle.h"

/************************************************************************
* Message Functions (FSpec A.6)						*
************************************************************************/
const uid_t uid_nobody = 65534;
const gid_t gid_nobody = 65534;




Tt_status 
tt_message_arg_add(Tt_message m, Tt_mode n, const char *vtype,
		   const char *value)
{
	return _tt_message_arg_add(m, n, vtype, value);
}

char *
tt_message_arg_val(Tt_message m, int n)
{
	return _tt_message_arg_val(m, n);
}

Tt_status 
tt_message_arg_val_set(Tt_message m, int n, const char *value)
{
	return _tt_message_arg_val_set(m, n, value);
}

Tt_status
tt_message_barg_add(Tt_message m, Tt_mode n, const char *vtype,
		    const unsigned char *val, int len)
{
	return _tt_message_barg_add(m, n, vtype, val, len);
}

Tt_status
tt_message_arg_bval(Tt_message m, int n, unsigned char **v, int *len){
	return _tt_message_arg_bval(m, n, v, len);
}

Tt_status
tt_message_arg_bval_set(Tt_message m, int n, const unsigned char *v, int len){
	return _tt_message_arg_bval_set(m, n, v, len);
}

Tt_status
tt_message_iarg_add(Tt_message m, Tt_mode n, const char *vtype,
		    int val)
{
	return _tt_message_iarg_add(m, n, vtype, val);
}

Tt_status
tt_message_arg_ival(Tt_message m, int n, int *v){
	return _tt_message_arg_ival(m, n, v);
}

Tt_status
tt_message_arg_ival_set(Tt_message m, int n, int v){
	return _tt_message_arg_ival_set(m, n, v);
}

Tt_mode 
tt_message_arg_mode(Tt_message m, int n)
{
	return _tt_message_arg_mode(m, n);
}

char *
tt_message_arg_type(Tt_message m, int n)
{
	return _tt_message_arg_type(m, n);
}

int 
tt_message_args_count(Tt_message m)
{
	return _tt_message_args_count(m);
}

Tt_status
tt_message_callback_add(Tt_message m, Tt_message_callback f)
{
	return _tt_message_callback_add(m, f);
}

Tt_class 
tt_message_class(Tt_message m)
{
	return _tt_message_class(m);
}

Tt_status 
tt_message_class_set(Tt_message m, Tt_class c)
{
	return _tt_message_class_set(m, c);
}

Tt_message 
tt_message_create(void)
{
	return _tt_message_create();
}

Tt_message
tt_message_create_super(Tt_message m)
{
	return _tt_message_create_super(m);
}

Tt_status 
tt_message_destroy(Tt_message m)
{
	return _tt_message_destroy(m);
}

char           *
tt_message_file(Tt_message m)
{
	return _tt_message_file(m);
}

Tt_status 
tt_message_file_set(Tt_message m, const char *file)
{
	return _tt_message_file_set(m, file);
}

char           *
tt_message_object(Tt_message m)
{
	return _tt_message_object(m);
}

Tt_status 
tt_message_object_set(Tt_message m, const char *objid)
{
	return _tt_message_object_set(m, objid);
}

char           *
tt_message_op(Tt_message m)
{
	return _tt_message_op(m);
}

Tt_status 
tt_message_op_set(Tt_message m, const char *opname)
{
	return _tt_message_op_set(m, opname);
}

int 
tt_message_opnum(Tt_message m)
{
	return _tt_message_opnum(m);
}

char           *
tt_message_otype(Tt_message m)
{
	return _tt_message_otype(m);
}

Tt_status 
tt_message_otype_set(Tt_message m, const char *otype)
{
	return _tt_message_otype_set(m, otype);
}

Tt_address 
tt_message_address(Tt_message m)
{
	return _tt_message_address(m);
}

Tt_status 
tt_message_address_set(Tt_message m, Tt_address p)
{
	return _tt_message_address_set(m, p);
}

Tt_pattern
tt_message_pattern(Tt_message m)
{
	return _tt_message_pattern(m);
}

Tt_message 
tt_message_receive(void)
{
	return _tt_message_receive();
}

char           *
tt_message_handler(Tt_message m)
{
	return _tt_message_handler(m);
}

Tt_status 
tt_message_handler_set(Tt_message m, const char *procid)
{
	return _tt_message_handler_set(m, procid);
}

char           *
tt_message_handler_ptype(Tt_message m)
{
	return _tt_message_handler_ptype(m);
}

Tt_status 
tt_message_handler_ptype_set(Tt_message m, const char *ptid)
{
	return _tt_message_handler_ptype_set(m, ptid);
}

Tt_disposition 
tt_message_disposition(Tt_message m)
{
	return _tt_message_disposition(m);
}

Tt_status 
tt_message_disposition_set(Tt_message m, Tt_disposition r)
{
	return _tt_message_disposition_set(m, r);
}

Tt_status 
tt_message_reply(Tt_message m)
{
	return _tt_message_reply(m);
}

Tt_status 
tt_message_fail(Tt_message m)
{
	return _tt_message_fail(m);
}

Tt_status 
tt_message_reject(Tt_message m)
{
	return _tt_message_reject(m);
}

Tt_scope 
tt_message_scope(Tt_message m)
{
	return _tt_message_scope(m);
}

Tt_status 
tt_message_scope_set(Tt_message m, Tt_scope s)
{
	return _tt_message_scope_set(m, s);
}

Tt_status 
tt_message_send(Tt_message m)
{
	return _tt_message_send(m);
}

char           *
tt_message_sender(Tt_message m)
{
	return _tt_message_sender(m);
}

char           *
tt_message_sender_ptype(Tt_message m)
{
	return _tt_message_sender_ptype(m);
}

Tt_status 
tt_message_sender_ptype_set(Tt_message m, const char *ptid)
{
	return _tt_message_sender_ptype_set(m, ptid);
}

char           *
tt_message_session(Tt_message m)
{
	return _tt_message_session(m);
}

Tt_status 
tt_message_session_set(Tt_message m, const char *sessid)
{
	return _tt_message_session_set(m, sessid);
}

Tt_state 
tt_message_state(Tt_message m)
{
	return _tt_message_state(m);
}

int
tt_message_status(Tt_message m)
{
	return _tt_message_status(m);
}

Tt_status
tt_message_status_set(Tt_message m,int status)
{
	return _tt_message_status_set(m,status);
}


char *
tt_message_status_string(Tt_message m)
{
	return _tt_message_status_string(m);
}

Tt_status
tt_message_status_string_set(Tt_message m,const char *status_str)
{
	return _tt_message_status_string_set(m,status_str);
}

uid_t
tt_message_uid(Tt_message m)
{
	return _tt_message_uid(m);
}

gid_t
tt_message_gid(Tt_message m)
{
	return _tt_message_gid(m);
}

void           *
tt_message_user(Tt_message m, int key)
{
	return _tt_message_user(m, key);
}

Tt_status 
tt_message_user_set(Tt_message m, int key, void *v)
{
	return _tt_message_user_set(m, key, v);
}


/* 
 * Creation and destruction (FSpec A.6.1)
 */
/* 
 * Creates a new message object and returns an opaque handle.
 */
Tt_message
_tt_message_create()
{
	Tt_message result;
	_Tt_message_ptr msg = new _Tt_message();

	PTR_INITCHECK(Tt_message);

	// NOTE: duplicate any changes in the message macro functions below

	msg->set_state(TT_CREATED);
	msg->set_id();

	// set defaults
	msg->set_file(_tt_mp->default_c_procid()->default_file());
	msg->set_session(_tt_mp->default_c_procid()->default_session());
	msg->set_sender_ptype(_tt_mp->default_c_procid()->default_ptype());

	result = _tt_htab->lookup_mhandle(msg);
	return result;
}

/* 
 * Creates a message to the parent of the otype for the given message
 */
Tt_message
_tt_message_create_super(Tt_message m)
{
	_Tt_message_ptr	msg;

	PTR_INITCHECK(Tt_message);

	if (tt_ptr_error(m)!=TT_OK) {
		return (Tt_message)error_pointer(TT_ERR_POINTER);
	}
	msg = _tt_htab->lookup_msg(m);
	if (msg.is_null()) {
		return (Tt_message)error_pointer(TT_ERR_POINTER);
	}
	Tt_address mode = msg->paradigm();
	if (mode != TT_OBJECT && mode != TT_OTYPE) {
		return (Tt_message)error_pointer(TT_ERR_ADDRESS);
	}
	if (mode == TT_OBJECT) {
		if (msg->object().len() == 0) {
			return (Tt_message)error_pointer(TT_ERR_OBJID);
		}
	}
	if (msg->otype().len() == 0) {
		return (Tt_message)error_pointer(TT_ERR_OTYPE);
	}

	_Tt_message_ptr	super_msg = new _Tt_message;
	super_msg->set_state(TT_CREATED);
	super_msg->set_id();
	super_msg->set_message_class(msg->message_class());
	super_msg->set_paradigm(msg->paradigm());
	super_msg->set_op(msg->op());
	if (mode == TT_OBJECT) {
		super_msg->set_object(msg->object());
	}
	super_msg->set_otype(msg->otype());
	if (! msg->args().is_null()) {
		_Tt_arg_list_cursor msg_argc(msg->args());
		_Tt_arg_ptr arg;
		while (msg_argc.next()) {
			arg = new _Tt_arg(*msg_argc);
			super_msg->add_arg(arg);
		}
	}
	super_msg->set_super();
	return _tt_htab->lookup_mhandle(super_msg);
}

/* 
 * Destroys the message object associated with the handle m.
 * (Really, all we do is clear the pointer from _tt_htab, and the
 * refcount mechanism takes care of deleting the underlying _Tt_message.)
 */
Tt_status
_tt_message_destroy(Tt_message m)
{
	_Tt_message_ptr	msg;
	Tt_state	mstate;

	INITCHECK;

	if (tt_ptr_error(m)!=TT_OK) return TT_ERR_POINTER;
	msg = _tt_htab->lookup_msg(m);
	if (msg.is_null()) {
		return TT_ERR_POINTER;
	}

	// we only destroy the message if it's a request in a final
	// state or a notification. This is done because message
	// transmission is optimized if the server thinks that a
	// client has seen a message before. In this case only the
	// parts of the message that have changed are sent as an
	// update so if we destroy a request in a non-final state then
	// we would lose the non-changing parts of the message when
	// the update comes back.

	mstate = msg->state();
	if (msg->message_class() == TT_NOTICE
	    || mstate == TT_HANDLED || mstate == TT_FAILED) {
		_tt_htab->clear(m);
	}
	return TT_OK;
}

/* 
 * Sending and receiving (FSpec A.6.2)
 */
/* 
 * Sends the message pointed to by the message handle m.
 */
Tt_status
_tt_message_send(Tt_message m)
{
	_Tt_message_ptr	msg;

	INITCHECK;

	if (tt_ptr_error(m)!=TT_OK) return TT_ERR_POINTER;
	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null() || msg->state() != TT_CREATED) {
		return TT_ERR_POINTER;
	}
	if (msg->session().is_null()) {
		msg->set_session(_tt_mp->default_c_procid()->default_session());
	}
	PCOMMIT;

	return ((_Tt_c_message *)msg.c_pointer())->dispatch();
}

/* 
* If there is a message for this process, then a handle to the message
* is returned. If the message is a reply to a message sent by this
* process then the handle will be the same as the one used to send the
* message. If there are no message, 0 is returned. The argument
* more_waiting indicates that in addition to the message returned, there
* are other messages for the process. This can be used to retrieve all
* the pending messages.
*/
Tt_message
_tt_message_receive(void)
{
	Tt_message 	result;
	Tt_pattern	pat_matched;
	_Tt_message_ptr	m;
	Tt_status	status;
	
	PTR_INITCHECK(Tt_message);

	status = _tt_mp->default_c_procid()->next_message(m);
	
	if (status != TT_OK) {
		return (Tt_message)error_pointer(status);
	}
	if (m.is_null()) {
		return 0;
	}
	result = _tt_htab->lookup_mhandle(m);
	if (result == (Tt_message)0) {
		return 0;
	}
	pat_matched = _tt_message_pattern(result);
	
	if (TT_CALLBACK_PROCESSED==
	    _tt_htab->run_message_callbacks(result, pat_matched)) {
		return 0;
	}
	
	if (TT_CALLBACK_PROCESSED==
	    _tt_htab->run_pattern_callbacks(pat_matched, result)) {
		return 0;
	}
	
	// No callback volunteered to swallow the message, so
	// return it to the caller of tt_message_receive.
	return result;
}

/* 
 * Sets a callback on message m. 
 */
Tt_status
_tt_message_callback_add(Tt_message m, Tt_message_callback f)
{
	INITCHECK;

	if (tt_ptr_error(m)!=TT_OK) return TT_ERR_POINTER;
	_tt_htab->add_callback(m,f);
	return TT_OK;
}
/* 
 * Informs the message server that this process is not willing to handle
 * the computation associated with this message. This causes the message
 * server to find another handler process for the message.
 */
Tt_status
_tt_message_reject(Tt_message m)
{
	_Tt_message_ptr msg;

	INITCHECK;

	if (tt_ptr_error(m)!=TT_OK) return TT_ERR_POINTER;
	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return TT_ERR_POINTER;
	} else if (msg->handler().is_null()) {
		return TT_ERR_NOTHANDLER;
	} else if (!msg->handler()->is_equal(_tt_mp->default_procid())) {
		return TT_ERR_NOTHANDLER;
	} else {
		return _tt_mp->default_c_procid()->update_message(msg,TT_REJECTED);
	}

}

/* 
 * When the process has returned any results in the message args it uses
 * this function to return the results to the sender.
 */
Tt_status
_tt_message_reply(Tt_message m)
{
	_Tt_message_ptr msg;

	INITCHECK;

	if (tt_ptr_error(m)!=TT_OK) return TT_ERR_POINTER;
	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return TT_ERR_POINTER;
	}
	if (! msg->is_start_message()) {
		if (msg->message_class() != TT_REQUEST) {
			return TT_ERR_CLASS;
		} else if (msg->handler().is_null()) {
			return TT_ERR_NOTHANDLER;
		} else if (!msg->handler()->is_equal(_tt_mp->default_procid())) {
			return TT_ERR_NOTHANDLER;
		}
	}

	return _tt_mp->default_c_procid()->update_message(msg, TT_HANDLED);
}

/* 
 * Informs the message server that the computation associated with a message
 * could not be completed even though an accept was done on the message.
 */
Tt_status
_tt_message_fail(Tt_message m)
{
	_Tt_message_ptr msg;

	INITCHECK;

	if (tt_ptr_error(m)!=TT_OK) return TT_ERR_POINTER;
	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null() || msg->message_class() != TT_REQUEST) {
		return TT_ERR_POINTER;
	} else if (msg->handler().is_null()) {
		return TT_ERR_NOTHANDLER;
	} else if (!msg->handler()->is_equal(_tt_mp->default_procid())) {
		return TT_ERR_NOTHANDLER;
	} else {
		return _tt_mp->default_c_procid()->update_message(msg,
								  TT_FAILED);
	}

}

/* 
 * Returns a handle for the registered pattern that matched message m or 0
 * if either the message hasn't matched a pattern (e.g. it's in SENT state)
 * or if the pattern isn't in the API pattern handle table (this occurs if
 * the pattern it matched was generated as a result of joining a file or
 * declaring a ptype.)
 */
Tt_pattern
_tt_message_pattern(Tt_message m)
{
	_Tt_message_ptr msg;
	Tt_pattern result;

	PTR_INITCHECK(Tt_pattern);

	if (tt_ptr_error(m)!=TT_OK)
	  return (Tt_pattern)error_pointer(TT_ERR_POINTER);
	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		result = (Tt_pattern)error_pointer(TT_ERR_POINTER);
	} else {
		_Tt_string pat_id;
		_Tt_pattern_ptr pat;

		pat_id = msg->pattern_id();
		pat = _tt_htab->lookup_pat_by_id(pat_id);
		if (pat.is_null()) {
			result =  0;
		} else {
			result = _tt_htab->lookup_phandle(pat);
		}
	}
	return result;
}

/* 
 * Returns user data cell identified with key for the message handle m.
 * (void *)0 is returned if there is no data cell associated with key.
 */
void *
_tt_message_user(Tt_message m, int key)
{
	PTR_INITCHECK(char_ptr);

	if (tt_ptr_error(m)!=TT_OK)
	  return error_pointer(TT_ERR_POINTER);
	return _tt_htab->fetch(m,key);
}

/* 
 * Sets the user data cell identified with key in message handle m to v.
 */
Tt_status
_tt_message_user_set(Tt_message m,int key, void *v)
{
	INITCHECK;

	if (tt_ptr_error(m)!=TT_OK) return TT_ERR_POINTER;
	_tt_htab->store(m,key,v);
	return TT_OK;
}

/* 
 * Message Arguments (FSpec A.6.3)
 */


/* 
 * Adds a new argument to a message object. vtype is the name of a valid
 * value type. Use NULL for values of mode out.
 */
Tt_status
_tt_message_arg_add(Tt_message m, Tt_mode n, const char *vt, const char *value)
{
	_Tt_message_ptr msg;
	_Tt_arg_ptr arg;
	_Tt_string vtype;

	INITCHECK;

	if (tt_ptr_error(m)!=TT_OK) return TT_ERR_POINTER;
	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return TT_ERR_POINTER;
	}

	vtype = vt;
	arg = new _Tt_arg(n, vtype);

	// Temporary compatibility: if the vtype is "int", the value is
	// the actual integer cast to a char*. Otherwise value is 
	// treated as a pointer to a null-terminated character string.
	if (vtype == "int") {	
		arg->set_data_int((int)value);
	} else {
		arg->set_data_string(value);
	}
	return msg->add_arg(arg);
}

/* 
 * Adds a new bytestring argument to a message object. vtype is the name of
 * a valid value type. Use NULL for values of mode out.
 */
Tt_status
_tt_message_barg_add(Tt_message m, Tt_mode n, const char *vtype, 
		     const unsigned char *value, int len)
{
	_Tt_message_ptr msg;
	_Tt_arg_ptr arg;
	_Tt_string s(value, len);

	INITCHECK;

	if (tt_ptr_error(m)!=TT_OK) return TT_ERR_POINTER;
	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return TT_ERR_POINTER;
	}
	arg = new _Tt_arg(n, vtype);
	arg->set_data_string(s);
	return msg->add_arg(arg);
}


/* 
 * Returns the value of the nth message argument as a bytestring
 */
Tt_status
_tt_message_arg_bval(Tt_message m, int n, unsigned char **v, int *l)
{
	_Tt_message_ptr	msg;
	_Tt_arg_ptr	arg;
	_Tt_string	val;
	Tt_status	ttrc;

	INITCHECK;

	if (tt_ptr_error(m)!=TT_OK) {
		return TT_ERR_POINTER;
	}
	msg = _tt_htab->lookup_msg(m);
	if (msg.is_null()) {
		return TT_ERR_POINTER;
	}

	_Tt_arg_list_ptr	msg_args(msg->args());

	if (n<0 || msg_args.is_null() || msg_args->count()<=n) {
		return TT_ERR_NUM;
	}
	arg = (*msg->args())[n];
	ttrc = arg->data_string(val);
	if (ttrc!=TT_OK) return ttrc;
	*l = val.len();
	*v = (unsigned char *)_tt_strdup(val, *l);
	return TT_OK;
}

/* 
 * Sets the bytestring value of the nth message argument.
 */
Tt_status
_tt_message_arg_bval_set(Tt_message m, int n, const unsigned char *v, int l)
{
	_Tt_message_ptr msg;
	_Tt_arg_ptr	arg;
	_Tt_string	val(v,l);

	INITCHECK;

	if (tt_ptr_error(m)!=TT_OK) {
		return TT_ERR_POINTER;
	}
	msg = _tt_htab->lookup_msg(m);
	if (msg.is_null()) {
		return TT_ERR_POINTER;
	}
	_Tt_arg_list_ptr	msg_args(msg->args());

	if (n<0 || msg_args.is_null() || msg_args->count()<=n) {
		return TT_ERR_NUM;
	}
	arg = (*msg->args())[n];
	return arg->set_data_string(val);
}


/* 
 * Adds a new integer argument to a message object. vtype is the name of
 * a valid value type. 
 */
Tt_status
_tt_message_iarg_add(Tt_message m, Tt_mode n, const char *vtype, 
		     int value)
{
	_Tt_message_ptr msg;
	_Tt_arg_ptr arg;

	if (tt_ptr_error(m)!=TT_OK) return TT_ERR_POINTER;
	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return TT_ERR_POINTER;
	}
	arg = new _Tt_arg(n, vtype);
	arg->set_data_int(value);
	return msg->add_arg(arg);
}

/* 
 * Returns the value of the nth message argument as an integer
 */
Tt_status
_tt_message_arg_ival(Tt_message m, int n, int *v)
{
	_Tt_message_ptr	msg;
	_Tt_arg_ptr	arg;
	_Tt_string	val;

	if (tt_ptr_error(m)!=TT_OK) {
		return TT_ERR_POINTER;
	}
	msg = _tt_htab->lookup_msg(m);
	if (msg.is_null()) {
		return TT_ERR_POINTER;
	}

	_Tt_arg_list_ptr	msg_args(msg->args());

	if (n<0 || msg_args.is_null() || msg_args->count()<=n) {
		return TT_ERR_NUM;
	}

	arg = (*msg->args())[n];
	return arg->data_int(*v);
}

/* 
 * Sets the integer value of the nth message argument.
 */
Tt_status
_tt_message_arg_ival_set(Tt_message m, int n, int v)
{
	_Tt_message_ptr msg;
	_Tt_arg_ptr	arg;

	if (tt_ptr_error(m)!=TT_OK) {
		return TT_ERR_POINTER;
	}
	msg = _tt_htab->lookup_msg(m);
	if (msg.is_null()) {
		return TT_ERR_POINTER;
	}
	_Tt_arg_list_ptr	msg_args(msg->args());

	if (n<0 || msg_args.is_null() || msg_args->count()<=n) {
		return TT_ERR_NUM;
	}

	arg = (*msg->args())[n];
	return arg->set_data_int(v);
}

/* 
 * Returns the mode of the nth message argument.
 */
Tt_mode
_tt_message_arg_mode(Tt_message m, int n)
{
	_Tt_message_ptr	msg;
	_Tt_arg_ptr	arg;

	if (tt_ptr_error(m)!=TT_OK)
	  return (Tt_mode)error_int(TT_ERR_POINTER);
	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return (Tt_mode)error_int(TT_ERR_POINTER);
	}
	_Tt_arg_list_ptr	msg_args(msg->args());

	if (n<0 || msg_args.is_null() || msg_args->count()<=n) {
		return (Tt_mode)error_int(TT_ERR_NUM);
	}

	arg = (*msg->args())[n];
	return arg->mode();

}

/* 
 * Returns the type of the nth message argument.
 */
char *
_tt_message_arg_type(Tt_message m, int n)
{
	_Tt_message_ptr	msg;
	_Tt_arg_ptr	arg;

	PTR_INITCHECK(char_ptr);

	msg = _tt_htab->lookup_msg(m);
	if (tt_ptr_error(m)!=TT_OK)
	  return (char *)error_pointer(TT_ERR_POINTER);
	if (msg.is_null()) {
		return (char *)error_pointer(TT_ERR_POINTER);
	}

	_Tt_arg_list_ptr	msg_args(msg->args());

	if (n<0 || msg_args.is_null() || msg_args->count()<=n) {
		return (char *)error_pointer(TT_ERR_NUM);

	}

	arg = (*msg->args())[n];
	return _tt_strdup(arg->type());

}

/* 
 * Returns the value of the nth message argument as a character string.
 */
char *
_tt_message_arg_val(Tt_message m, int n)
{
	_Tt_message_ptr	msg;
	_Tt_arg_ptr	arg;
	_Tt_string	v;
	int		iv;

	PTR_INITCHECK(char_ptr);

	if (tt_ptr_error(m)!=TT_OK)
	  return (char *)error_pointer(TT_ERR_POINTER);
	msg = _tt_htab->lookup_msg(m);
	if (msg.is_null()) {
		return (char *)error_pointer(TT_ERR_POINTER);
	}

	_Tt_arg_list_ptr	msg_args(msg->args());

	if (n<0 || msg_args.is_null() || msg_args->count()<=n) {
		return (char *)error_pointer(TT_ERR_NUM);

	}

	arg = (*msg_args)[n];
	//For compatibility,, if the type of the arg is "int", return
	//the integer value cast to a char *.
	if (arg->type()=="int") {
		if (TT_OK!=arg->data_int(iv)) {
			return (char *)error_pointer(TT_ERR_POINTER);
		} else {
			return (char *)iv;
		}
	} else {
		if (TT_OK!=arg->data_string(v)) {
			return (char *)error_pointer(TT_ERR_POINTER);
		} else {
			return (char *)_tt_strdup(v);
		}
	}
}

/* 
 * Sets the value of the nth message argument as a character string
 * for compatibility, if the type of the arg is "int", the value
 * is the actual int cast to a void*.
 */
Tt_status
_tt_message_arg_val_set(Tt_message m, int n, const char *value)
{
	_Tt_message_ptr msg;
	_Tt_arg_ptr	arg;

	INITCHECK;

	if (tt_ptr_error(m)!=TT_OK) return TT_ERR_POINTER;
	msg = _tt_htab->lookup_msg(m);
	if (msg.is_null()) {
		return TT_ERR_POINTER;
	}
	_Tt_arg_list_ptr	msg_args(msg->args());

	if (n<0 || msg_args.is_null() || msg_args->count()<=n) {
		return TT_ERR_NUM;

	}

	arg = (*msg_args)[n];
	if (arg->type()=="int") {
		return arg->set_data_int((int)value);
	} else {
		return arg->set_data_string((char *)value);
	}
}

/* 
 * Returns the number of arguments in the message.
 */
int
_tt_message_args_count(Tt_message m)
{
	_Tt_message_ptr msg;
	_Tt_arg_ptr	arg;

	INT_INITCHECK;

	if (tt_ptr_error(m)!=TT_OK) return error_int(TT_ERR_POINTER);
	msg = _tt_htab->lookup_msg(m);
	if (msg.is_null()) {
		return error_int(TT_ERR_POINTER);
	}
	if (msg->args().is_null()) {
		return 0;
	} else {
		return msg->args()->count();
	}
}

/* 
 * Attributes (FSpec A.6.4)
 */

/* 
 * Returns the message class associated with m.
 */
Tt_class
_tt_message_class(Tt_message m)
{
	_Tt_message_ptr	msg;
	if (tt_ptr_error(m)!=TT_OK)
	  return (Tt_class)error_int(TT_ERR_POINTER);
	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return (Tt_class)error_int(TT_ERR_POINTER);
	}
	return msg->message_class();

}

/* 
 * Sets the class of message pointed to by m.
 */
Tt_status
_tt_message_class_set(Tt_message m, Tt_class c)
{
	_Tt_message_ptr	msg;

	INITCHECK;

	if (tt_ptr_error(m)!=TT_OK)
	  return TT_ERR_POINTER;

	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return TT_ERR_POINTER;
	} else {
		return msg->set_message_class(c);
	}

}

/* 
 * Returns the file field of message m.
 */
char *
_tt_message_file(Tt_message m)
{
	_Tt_message_ptr	msg;

	PTR_INITCHECK(char_ptr);

	if (tt_ptr_error(m)!=TT_OK)
	  return (char *)error_pointer(TT_ERR_POINTER);

	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return (char *)error_pointer(TT_ERR_POINTER);
	} else {
		return _tt_rel_path_dup(msg->file());
	}

}

/* 
 * Sets the file field of message m.
 */
Tt_status
_tt_message_file_set(Tt_message m, const char *filepath)
{
	_Tt_message_ptr msg;

	INITCHECK;

	if (tt_ptr_error(m)!=TT_OK)
	  return TT_ERR_POINTER;

	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return TT_ERR_POINTER;
	}
	_Tt_string abspath;
	_Tt_dm_status dmerr;
	dmerr = _tt_abs_path_of(filepath, abspath);
	switch (dmerr) {
	      case DM_OK:
		break;
	      default:
		return TT_ERR_FILE;
	}
	return msg->set_file(abspath);
}

/* 
 * Returns the object field for message m
 */
char *
_tt_message_object(Tt_message m)
{
	_Tt_message_ptr msg;

	PTR_INITCHECK(char_ptr);

	if (tt_ptr_error(m)!=TT_OK)
	  return (char *)error_pointer(TT_ERR_POINTER);

	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return (char *)error_pointer(TT_ERR_POINTER);
	} else {
		_Tt_string obj = msg->object();
		if (obj.len() == 0) {
			return (char *)error_pointer(TT_ERR_OBJID);
		}
		return _tt_strdup(obj.quote_nulls());
	}
}

/* 
 * Sets the object field for message m
 */
Tt_status
_tt_message_object_set(Tt_message m, const char * objid)
{
	_Tt_message_ptr	msg;
	_Tt_string	oid;

	INITCHECK;

	if (tt_ptr_error(m)!=TT_OK) return TT_ERR_POINTER;
	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return TT_ERR_POINTER;
	} else {
		oid = objid;
		return(msg->set_object(oid.unquote_nulls()));
	}
}

/* 
 * Returns the ptype of the observer for m. 
 */
char *
_tt_message_observer_ptype(Tt_message m)
{
	_Tt_message_ptr	msg;

	PTR_INITCHECK(char_ptr);

	if (tt_ptr_error(m)!=TT_OK)
	  return (char *)error_pointer(TT_ERR_POINTER);
	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return (char *)error_pointer(TT_ERR_POINTER);
	} else {
		return _tt_strdup(msg->sender_ptype());
	}

}

/* 
 * Returns the op associated with m.
 */
char *
_tt_message_op(Tt_message m)
{
	_Tt_message_ptr	msg;

	PTR_INITCHECK(char_ptr);

	if (tt_ptr_error(m)!=TT_OK)
	  return (char *)error_pointer(TT_ERR_POINTER);

	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return (char *)error_pointer(TT_ERR_POINTER);
	} else {
		return _tt_strdup(msg->op());
	}

}

/* 
 * Set the message op to op.
 */
Tt_status
_tt_message_op_set(Tt_message m, const char *opname)
{
	_Tt_message_ptr	msg;

	INITCHECK;

	if (tt_ptr_error(m)!=TT_OK) return TT_ERR_POINTER;

	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return TT_ERR_POINTER;
	} else {
		return(msg->set_op(opname));
	}

}

/* 
 * Return the opnum associated with m.
 */
int
_tt_message_opnum(Tt_message m)
{
	_Tt_message_ptr	msg;

	INT_INITCHECK;

	if (tt_ptr_error(m)!=TT_OK) return error_int(TT_ERR_POINTER);
	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return error_int(TT_ERR_POINTER);
	} else {
		return(msg->opnum());
	}
}

/* 
 * Return the otype of the object field associated with m.
 */
char *
_tt_message_otype(Tt_message m)
{
	_Tt_message_ptr	msg;

	PTR_INITCHECK(char_ptr);

	if (tt_ptr_error(m)!=TT_OK)
	  return (char *)error_pointer(TT_ERR_POINTER);
	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return (char *)error_pointer(TT_ERR_POINTER);
	} else if (msg->otype().len() == 0) {
		return((char *)0);
	} else {
		return _tt_strdup(msg->otype());
	}
}

/* 
 * Set the otype of message m.
 */
Tt_status
_tt_message_otype_set(Tt_message m, const char * otype)
{
	_Tt_message_ptr	msg;
	Tt_status rc;

	INITCHECK;

	if (tt_ptr_error(m)!=TT_OK) return TT_ERR_POINTER;

	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return(TT_ERR_POINTER);
	} else {
		if (TT_WRN_LAST < (rc = _tt_valid_otype(otype))) {
			return rc;
		}
		return(msg->set_otype(otype));
	}
}

/* 
 * Return the paradigm of a message.
 */
Tt_address
_tt_message_address(Tt_message m)
{
	_Tt_message_ptr	msg;

	if (tt_ptr_error(m)!=TT_OK)
	  return (Tt_address)error_int(TT_ERR_POINTER);

	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return (Tt_address)error_int(TT_ERR_POINTER);
	} else {
		return(msg->paradigm());
	}

}

/* 
 * Set the paradigm of a message.
 */
Tt_status
_tt_message_address_set(Tt_message m, Tt_address p)
{
	_Tt_message_ptr	msg;

	INITCHECK;

	if (tt_ptr_error(m)!=TT_OK) return TT_ERR_POINTER;

	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return(TT_ERR_POINTER);
	} else {
		return(msg->set_paradigm(p));
	}

}


/* 
 * Return the handler of message m
 */
char *
_tt_message_handler(Tt_message m)
{
	_Tt_message_ptr	msg;

	PTR_INITCHECK(char_ptr);

	if (tt_ptr_error(m)!=TT_OK)
	  return (char *)error_pointer(TT_ERR_POINTER);

	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return (char *)error_pointer(TT_ERR_POINTER);
	} else if (msg->handler().is_null()) {
		return((char *)0);
	} else {
		return _tt_strdup(msg->handler()->id());
	}

}


/* 
 * Set the handler procid for message m.
 */
Tt_status
_tt_message_handler_set(Tt_message m,const char * procid)
{
	_Tt_message_ptr	msg;

	INITCHECK;

	if (tt_ptr_error(m)!=TT_OK) return TT_ERR_POINTER;

 	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return TT_ERR_POINTER;
	}
	_Tt_procid_ptr	p = new _Tt_c_procid(procid);

	return(msg->set_handler_procid(p));
}

/* 
 * Return the handler ptype for message m.
 */
char *
_tt_message_handler_ptype(Tt_message m)
{
	_Tt_message_ptr	msg;

	PTR_INITCHECK(char_ptr);

	if (tt_ptr_error(m)!=TT_OK)
	  return (char *)error_pointer(TT_ERR_POINTER);
	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return (char *)error_pointer(TT_ERR_POINTER);
	} else {
		return _tt_strdup(msg->handler_ptype());
	}
}

/* 
 * Set the handler ptype for message m.
 */
Tt_status
_tt_message_handler_ptype_set(Tt_message m, const char * ptid)
{
	_Tt_message_ptr	msg;

	INITCHECK;

	if (tt_ptr_error(m)!=TT_OK) return TT_ERR_POINTER;

	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return(TT_ERR_POINTER);
	} else {
		return msg->set_handler_ptype(ptid);
	}
}

/* 
 * Return the reliability flags for message m.
 */
Tt_disposition
_tt_message_disposition(Tt_message m)
{
	_Tt_message_ptr	msg;

	if (tt_ptr_error(m)!=TT_OK)
	  return (Tt_disposition)error_int(TT_ERR_POINTER);

	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return (Tt_disposition)error_int(TT_ERR_POINTER);
	} else {
		return(msg->reliability());
	}
	
}


/* 
 * Set the reliability flags for message m.
 */
Tt_status
_tt_message_disposition_set(Tt_message m,Tt_disposition r)
{
	_Tt_message_ptr	msg;

	INITCHECK;

	if (tt_ptr_error(m)!=TT_OK) return TT_ERR_POINTER;
	msg = _tt_htab->lookup_msg(m);
	if (msg.is_null()) {
		return(TT_ERR_POINTER);
	} else {
		return(msg->set_reliability(r));
	}
}



/* 
 * Return the scope field for message m.
 */
Tt_scope
_tt_message_scope(Tt_message m)
{
	_Tt_message_ptr	msg;

	if (tt_ptr_error(m)!=TT_OK)
	  return (Tt_scope)error_int(TT_ERR_POINTER);
	msg = _tt_htab->lookup_msg(m);
	if (msg.is_null()) {
		return (Tt_scope)error_int(TT_ERR_POINTER);
	} else {
		return(msg->scope());
	}
}


/* 
 * Set the scope for message m.
 */
Tt_status
_tt_message_scope_set(Tt_message m, Tt_scope s)
{
	_Tt_message_ptr	msg;

	INITCHECK;

	if (tt_ptr_error(m)!=TT_OK) return TT_ERR_POINTER;
	msg = _tt_htab->lookup_msg(m);
	if (msg.is_null()) {
		return TT_ERR_POINTER;
	} else {
		return msg->set_scope(s);
	}
}



/* 
 * Return the sender procid for message m.
 */
char *
_tt_message_sender(Tt_message m)
{
	_Tt_message_ptr	msg;

	PTR_INITCHECK(char_ptr);

	if (tt_ptr_error(m)!=TT_OK)
	  return (char *)error_pointer(TT_ERR_POINTER);

	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return (char *)error_pointer(TT_ERR_POINTER);
	} else {
		return _tt_strdup(msg->sender()->id());
	}
}


/* 
 * Return the sender ptype for message m.
 */
char *
_tt_message_sender_ptype(Tt_message m)
{
	_Tt_message_ptr	msg;

	PTR_INITCHECK(char_ptr);

	if (tt_ptr_error(m)!=TT_OK)
	  return (char *)error_pointer(TT_ERR_POINTER);
	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return (char *)error_pointer(TT_ERR_POINTER);
	} else {
		return _tt_strdup(msg->sender_ptype());
	}
}

/* 
 * Set the sender ptype for message m.
 */
Tt_status
_tt_message_sender_ptype_set(Tt_message m, const char *ptid)
{
	_Tt_message_ptr	msg;

	INITCHECK;

	if (tt_ptr_error(m)!=TT_OK) return TT_ERR_POINTER;
	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return TT_ERR_POINTER;
	} else {
		return msg->set_sender_ptype(ptid);
	}
	
}

/* 
 * Return the session procid for message m.
 */
char *
_tt_message_session(Tt_message m)
{
	_Tt_message_ptr	msg;

	PTR_INITCHECK(char_ptr);

	if (tt_ptr_error(m)!=TT_OK)
	  return (char *)error_pointer(TT_ERR_POINTER);
	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return (char *)error_pointer(TT_ERR_POINTER);
	} else {
		return _tt_strdup(msg->session()->id());
	}
	
}

/* 
 * Set the session procid for message m.
 */
Tt_status
_tt_message_session_set(Tt_message m, const char *sessid)
{
	_Tt_message_ptr	msg;
	_Tt_session_ptr	sptr;

	INITCHECK;

	if (tt_ptr_error(m)!=TT_OK) return TT_ERR_POINTER;
	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return(TT_ERR_POINTER);
	} else {
		if (! _tt_mp->find_session(sessid, sptr, 1)) {
			return TT_ERR_SESSION;
		}
		return(msg->set_session(sptr));
	}
}


/* 
 * Return the state of message m.
 */
Tt_state
_tt_message_state(Tt_message m)
{
	_Tt_message_ptr	msg;
	if (tt_ptr_error(m)!=TT_OK)
	  return (Tt_state)error_int(TT_ERR_POINTER);
	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return (Tt_state)error_int(TT_ERR_POINTER);
	} else {
		return(msg->state());
	}
	
}


/* 
 * Return the status of message m.
 */
char *
_tt_message_status_string(Tt_message m)
{
	_Tt_message_ptr	msg;
	if (tt_ptr_error(m)!=TT_OK) {
		return (char *)error_pointer(TT_ERR_POINTER);
	}
	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return (char *)error_pointer(TT_ERR_POINTER);
	} else {
		return(_tt_strdup(msg->status_string()));
	}
	
}

/* 
 * Set the status for message m.
 */
Tt_status
_tt_message_status_string_set(Tt_message m, const char *status_str)
{
	_Tt_message_ptr	msg;
	if (tt_ptr_error(m)!=TT_OK) return TT_ERR_POINTER;
	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return TT_ERR_POINTER;
	} else {
		return msg->set_status_string(status_str);
	}
	
}

/* 
 * Return the status of message m.
 */
int
_tt_message_status(Tt_message m)
{
	_Tt_message_ptr	msg;
	if (tt_ptr_error(m)!=TT_OK)
	  return error_int(TT_ERR_POINTER);
	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return error_int(TT_ERR_POINTER);
	} else {
		return(msg->status());
	}
	
}

/* 
 * Set the status for message m.
 */
Tt_status
_tt_message_status_set(Tt_message m, int status)
{
	_Tt_message_ptr	msg;
	if (tt_ptr_error(m)!=TT_OK) return TT_ERR_POINTER;
	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return TT_ERR_POINTER;
	} else {
		return msg->set_status(status);
	}
	
}


/* 
 * Return the uid of the sender of message m, or "nobody" if error.
 */
uid_t
_tt_message_uid(Tt_message m)
{
	_Tt_message_ptr	msg;
	if (tt_ptr_error(m)!=TT_OK)
	  return uid_nobody;
	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return uid_nobody;
	} else {
		return(msg->uid());
	}
	
}

/* 
 * Return the gid of the sender of message m, or "nobody" if error.
 */
gid_t
_tt_message_gid(Tt_message m)
{
	_Tt_message_ptr	msg;
	if (tt_ptr_error(m)!=TT_OK)
	  return gid_nobody;
	msg = _tt_htab->lookup_msg(m);

	if (msg.is_null()) {
		return gid_nobody;
	} else {
		return(msg->gid());
	}
	
}
