/*
 *
 * api_mp.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 * 
 * This file contains API functions related to the MP. For
 * each API function named tt_<name> there is a _tt_<name> function in
 * some file named api_mp_*.cc.
 */

#include "mp/mp.h"
#include "dm/dm.h"
#include "dm/dm_path.h"
#include "api/c/tt_c.h"
#include "api/c/api_api.h"
#include "api/c/api_mp.h"
#include "api/c/api_handle.h"
#include <util/tt_global_env.h>

//HACK: The following variable needs to be moved to the procid structure;
//handles should be procid-dependent. RFM 11/12/90
_Tt_api_handle_table *_tt_htab;


char	       *
tt_open(void)
{
	return _tt_open();
}

Tt_status
tt_close(void)
{
	return _tt_close();
}


int 
tt_fd(void)
{
	return _tt_fd();
}


Tt_status 
tt_session_join(const char *sessid)
{
	return _tt_session_join(sessid);
}

Tt_status 
tt_session_quit(const char *sessid)
{
	return _tt_session_quit(sessid);
}


char           *
tt_X_session(const char *d)
{
	return _tt_X_session(d);
}


char           *
tt_initial_session(void)
{
	return _tt_initial_session();
}


/* 
 * Allocates a procid which is a ToolTalk message port. Can be called
 * multiple times if a process wants to have multiple procids.
 * Also initialize all the needed data structures. This function will set
 * the default procid and the default session (if not set).
 */
char *
_tt_open()
{
	Tt_status ttrc;

	
	_tt_internal_init();

	if ((TT_OK != (ttrc=_tt_mp->c_init()))) {
		return (char *)error_pointer(ttrc);
	}
	if (TT_OK != (ttrc=_tt_mp->create_new_procid())) {
		return (char *)error_pointer(ttrc);
	}
	return _tt_strdup(_tt_mp->default_procid()->id());
}


void
_tt_internal_init()
{
	if (! _tt_mp) {
		if (! _tt_global) {
			_tt_global = new _Tt_global();
		}
		_tt_mp = new _Tt_mp();
		if (! _tt_htab) {
			_tt_htab = new _Tt_api_handle_table;
		}
		_tt_dm_init();
	}
}


/* 
 * Destroys any open connections for the current default procid. If this
 * is the last procid for this process then all mp resources will be
 * destroyed. 
 */
Tt_status
_tt_close()
{
	
	INITCHECK;

	// destroy any state related to the current procid
	// and set the default procid to the next available
	// procid
	_tt_mp->c_remove_procid(_tt_mp->default_procid());

	// if there are no more procids, then we go ahead and destroy
	// everything else.
	if (_tt_mp->procid_count() == 0) {
		_tt_mp->initial_session = (_Tt_session *)0;
		delete _tt_htab;
		delete _tt_mp;
		delete _tt_global;
		_tt_mp = 0;
		_tt_htab = 0;
		_tt_mp_node_close();
		_tt_dm_close();
		_tt_global = 0;
	}

	return TT_OK;
}


/* 
 * Returns the id of the initial session (the process tree session if
 * specified, else the session associated with the X display named in
 * the DISPLAY environment variable.
 */
char *
_tt_initial_session()
{
	if (! _tt_mp) {
		return((char *)error_pointer(TT_ERR_NOMP));
	}
	return _tt_strdup(_tt_mp->initial_session->id());
}


char *
_tt_X_session(const char *display_name)
{
	_Tt_string	id;

	_tt_internal_init();

	id = _tt_mp->initial_session->Xid(display_name);

	if (id.len() == 0) {
		return((char *)error_pointer(TT_ERR_SESSION));
	}

	return _tt_strdup(id);
}

/* 
 * Session functions (FSpec A.11)
 */
Tt_status
_tt_session_join(const char * sessid)
{
	Tt_status 	status;
	_Tt_procid_ptr	d_procid;

	INITCHECK;

	if (TT_OK!=tt_ptr_error(sessid))
	   return TT_ERR_POINTER;

	d_procid = _tt_mp->default_procid();

	if ((status = _tt_mp->default_c_procid()->set_default_session(sessid)) != TT_OK) {
		return(status);
	}

	PCOMMIT;

	return(_tt_mp->default_c_procid()->default_session()->c_join(d_procid));
}


Tt_status
_tt_session_quit(const char * sessid)
{
	Tt_status		status;
	
	INITCHECK;

	if (TT_OK!=tt_ptr_error(sessid))
	   return TT_ERR_POINTER;

	if (_tt_mp->default_c_procid()->default_session()->id() != sessid) {
		return(TT_ERR_SESSION);
	}
	status = _tt_mp->default_c_procid()->default_session()->c_quit(_tt_mp->default_procid());

	return(status);
}




/* 
 * Message arrival notification methods (FSpec A.13)
 */



/* 
 * Returns a file descriptor that will become active for input whenever a
 * message arrives for the process, and will stay active until the
 * message is received.
 */
int
_tt_fd(void)
{
	INT_INITCHECK;

	PCOMMIT;

	if (_tt_mp->default_c_procid()->set_fd_channel()) {
		return _tt_mp->default_c_procid()->fd();
	} else {
		return error_int(TT_ERR_NOMP);
	}
}




/* 
 * The following are "macros" which provide a simpler high level
 * interface to the above low level calls.
 */


/* 
 * Create a procedural notification with the given scope and op
 */
Tt_message
_tt_pnotice_create(Tt_scope scope, const char *op)
{
	Tt_message result;
	Tt_status err;

	PTR_INITCHECK(Tt_message);

	// tt_message_create
	_Tt_message_ptr msg = new _Tt_message();
	msg->set_state(TT_CREATED);
	msg->set_id();
	msg->set_file(_tt_mp->default_c_procid()->default_file());
	msg->set_session(_tt_mp->default_c_procid()->default_session());
	msg->set_sender_ptype(_tt_mp->default_c_procid()->default_ptype());
	// tt_message_address_set
	err = msg->set_paradigm(TT_PROCEDURE);
	if (err != TT_OK) {
		return (Tt_message)error_pointer(err);
	}
	// tt_message_class_set
	err = msg->set_message_class(TT_NOTICE);
	if (err != TT_OK) {
		return (Tt_message)error_pointer(err);
	}
	// tt_message_op_set
	err = msg->set_op(op);
	if (err != TT_OK) {
		return (Tt_message)error_pointer(err);
	}
	// tt_message_scope_set
	err = msg->set_scope(scope);
	if (err != TT_OK) {
		return (Tt_message)error_pointer(err);
	}
	result = _tt_htab->lookup_mhandle(msg);
	return result;
}

/* 
 * Create a procedural request with the given scope and op
 */
Tt_message
_tt_prequest_create(Tt_scope scope, const char *op)
{
	Tt_message result;
	Tt_status err;

	PTR_INITCHECK(Tt_message);

	// tt_message_create
	_Tt_message_ptr msg = new _Tt_message();
	msg->set_state(TT_CREATED);
	msg->set_id();
	msg->set_file(_tt_mp->default_c_procid()->default_file());
	msg->set_session(_tt_mp->default_c_procid()->default_session());
	msg->set_sender_ptype(_tt_mp->default_c_procid()->default_ptype());
	// tt_message_address_set
	err = msg->set_paradigm(TT_PROCEDURE);
	if (err != TT_OK) {
		return (Tt_message)error_pointer(err);
	}
	// tt_message_class_set
	err = msg->set_message_class(TT_REQUEST);
	if (err != TT_OK) {
		return (Tt_message)error_pointer(err);
	}
	// tt_message_op_set
	err = msg->set_op(op);
	if (err != TT_OK) {
		return (Tt_message)error_pointer(err);
	}
	// tt_message_scope_set
	err = msg->set_scope(scope);
	if (err != TT_OK) {
		return (Tt_message)error_pointer(err);
	}
	result = _tt_htab->lookup_mhandle(msg);
	return result;
}

/* 
 * Create an object oriented notification with the given node and op
 */
Tt_message
_tt_onotice_create(const char *objid, const char *op)
{
	Tt_message result;
	Tt_status err;

	PTR_INITCHECK(Tt_message);

	// tt_message_create
	_Tt_message_ptr msg = new _Tt_message();
	msg->set_state(TT_CREATED);
	msg->set_id();
	msg->set_file(_tt_mp->default_c_procid()->default_file());
	msg->set_session(_tt_mp->default_c_procid()->default_session());
	msg->set_sender_ptype(_tt_mp->default_c_procid()->default_ptype());
	// tt_message_address_set
	err = msg->set_paradigm(TT_OBJECT);
	if (err != TT_OK) {
		return (Tt_message)error_pointer(err);
	}
	// tt_message_class_set
	err = msg->set_message_class(TT_NOTICE);
	if (err != TT_OK) {
		return (Tt_message)error_pointer(err);
	}
	// tt_message_op_set
	err = msg->set_op(op);
	if (err != TT_OK) {
		return (Tt_message)error_pointer(err);
	}
	// tt_message_object_set
	_Tt_string oid(objid);
	err = msg->set_object(oid.unquote_nulls());
	if (err != TT_OK) {
		return (Tt_message)error_pointer(err);
	}
	result = _tt_htab->lookup_mhandle(msg);
	return result;
}

/* 
 * Create an object oriented request with the given node and op
 */
Tt_message
_tt_orequest_create(const char *objid, const char *op)
{
	Tt_message result;
	Tt_status err;

	PTR_INITCHECK(Tt_message);

	// tt_message_create
	_Tt_message_ptr msg = new _Tt_message();
	msg->set_state(TT_CREATED);
	msg->set_id();
	msg->set_file(_tt_mp->default_c_procid()->default_file());
	msg->set_session(_tt_mp->default_c_procid()->default_session());
	msg->set_sender_ptype(_tt_mp->default_c_procid()->default_ptype());
	// tt_message_address_set
	err = msg->set_paradigm(TT_OBJECT);
	if (err != TT_OK) {
		return (Tt_message)error_pointer(err);
	}
	// tt_message_class_set
	err = msg->set_message_class(TT_REQUEST);
	if (err != TT_OK) {
		return (Tt_message)error_pointer(err);
	}
	// tt_message_op_set
	err = msg->set_op(op);
	if (err != TT_OK) {
		return (Tt_message)error_pointer(err);
	}
	// tt_message_object_set
	_Tt_string oid(objid);
	err = msg->set_object(oid.unquote_nulls());
	if (err != TT_OK) {
		return (Tt_message)error_pointer(err);
	}
	result = _tt_htab->lookup_mhandle(msg);
	return result;
}

char *
_tt_rel_path_dup(_Tt_string abspath)
{
	if (abspath.len() == 0) {
		return (char *)0;
	}
	_Tt_string rel_path;
	_Tt_dm_status dmerr;
	dmerr = _tt_rel_path_of(abspath, rel_path);
	if (dmerr != DM_OK) {
		// what to do?
		return (char *)0;
	}
	return _tt_strdup(rel_path);
}

