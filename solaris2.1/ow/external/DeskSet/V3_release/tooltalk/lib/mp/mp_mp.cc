/*
 *
 * mp_mp.cc -- Server and client state object for the Message Passer
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#include <mp/mp_global.h>
#include <mp/mp_file.h>
#include <util/tt_host.h>
#include <mp/mp_mp.h>
#include <mp/mp_node.h>
#include <mp/mp_procid.h>
#include <mp/mp_rpc_implement.h>
#include <mp/mp_rpc.h>
#include <mp/mp_session.h>
#include <mp/mp_xdr_functions.h>
#include <mp/mp_ptype.h>
#include <mp/mp_otype.h>
#include <mp/mp_signature.h>
#include <mp/mp_message.h>
#include <dm/dm_path.h>
#include <util/tt_base64.h>
#include <errno.h>
#include <sysent.h>
#include <sys/resource.h>


_Tt_mp		*_tt_mp = (_Tt_mp *)0;

/* 
 * Constructs a _Tt_mp object in the indicated mode.
 */
_Tt_mp::
_Tt_mp(_Tt_mp_mode mp_mode)
{
	_flags = 0;
	if (mp_mode == _TT_MP_MODE_SERVER) {
		_flags |= (1<<_TT_MP_IN_SERVER);
	}
	_session_cache = new _Tt_session_table(_tt_session_id);
	active_messages = 0;
	active_procs = new _Tt_procid_table(_tt_procid_id, 250);
	initial_session = new _Tt_session();
	_current_message_id = _current_pattern_id = 0;
}


/* 
 * Initializes the mp object which causes the session object to be
 * initialized. 
 * 
 * In client mode initialization accomplishes the following steps:
 *      1. initializes data structures
 *      2. sets default session to initial session
 */
Tt_status _Tt_mp::
c_init()
{
	Tt_status		status;
	

	if (_flags&(1<<_TT_MP_INIT_DONE)) {
		return(TT_OK);
	}

	_file_cache = new _Tt_file_table(_tt_file_path);
	// Initialize the node cache
	_tt_mp_node_init();
	
	// initialize "initial" session which is the server session in
	// server mode and the "default" session in client mode.
	
	status = initial_session->c_init();


	if (status == TT_OK && !in_server()) {
		// enter session object in session table
		_session_cache->insert(initial_session);
	}
	if (status == TT_OK) {
		_flags |= (1<<_TT_MP_INIT_DONE);
	}
	return(status);
	
}	


int _Tt_mp::
procid_count()
{
	if (active_procs.is_null()) {
		return(0);
	} else {
		return(active_procs->count());
	}
}


Tt_status _Tt_mp::
c_remove_procid(_Tt_procid_ptr &proc)
{
	_Tt_session_ptr			d_session;
	Tt_status			rstatus;
	Tt_status			status = TT_OK;
	_Tt_procid_table_cursor		procs;
	int				remove_session;
	_Tt_c_procid			*cp;
	
	if (proc.is_null()) {
		return(TT_ERR_INVALID);
	}
	cp = (_Tt_c_procid *)proc.c_pointer();
	cp->close();
	// remove from list of active procs
	active_procs->remove(proc->id());
		
	d_session = cp->default_session();
	if (d_session.is_null()) {
		return(TT_ERR_SESSION);
	}
	rstatus = d_session->call(TT_RPC_CLOSE_PROCID,
				  (xdrproc_t)tt_xdr_procid,
				  (char *)&proc,
				  (xdrproc_t)xdr_int,
				  (char *)&status);
		
	if (d_session.c_pointer() != initial_session.c_pointer()) { 
		
		// check to see if this is the last procid to
		// reference this session (this could be done quicker
		// by just checking the _refcount_ on the session but
		// then we'd have to be careful not to have any other
		// references to this session or else we'd fail to
		// remove it from the session cache)
			
		procs.reset(active_procs);
		remove_session = 1;
		while (procs.next()) {
			cp = (_Tt_c_procid *)(*procs).c_pointer();
			if (cp->default_session()->id() == d_session->id()) {
				remove_session = 0;
				break;
			}
		}
		// unlink d_session and remove from session cache if
		// this is the last procid to be using it.
		if (remove_session) {
			_session_cache->remove(d_session->id());
		}
	}
		
	// this should cause the session to be disconnected if
	// remove_session is set since the last remaining
	// pointer to the session should be _default_session.
	// unless it's the initial session in which case it
	// should stay around.
	_default_c_procid->set_default_session((char *)0);

        // set the default procid to the first one in the
        // active procs list (if one exists).
        procs.reset(active_procs);
        if (procs.next()) {
          set_default_procid(procs->id());
	}
	else { 
	  _default_procid = (_Tt_procid *)0;
	  _default_c_procid = (_Tt_c_procid *)0;
	}

	if (rstatus != TT_OK) {
		status = rstatus;
	}

	return(status);
}




/* 
 * Creates a new default procid.
 */
Tt_status _Tt_mp::
create_new_procid()
{
	Tt_status		status;
	_Tt_string		start_token;
	_Tt_c_procid		*cp = new _Tt_c_procid();
	char			*cl;
	
	// initialize default procid
	_default_procid = cp;
	_default_c_procid = cp;
	if (active_procs->count() == 0) {
		// this is the first procid to be inited. Set the
		// start token from the environment.
		start_token = getenv(TT_START_TOKEN);
		cp->set_start_token(start_token);
		// now clear the value of this environment variable so
		// that subsequent children of this process don't get
		// confused.
		cl = (char *)malloc(strlen(TT_START_TOKEN)+3);
		sprintf(cl,"%s=", TT_START_TOKEN);
		if (putenv(cl) != 0) {
			printf("putenv failed\n");
		}
	}
	status = cp->init();
	if (start_token.len()) {
		// we should check for TT_START_TOKEN to be set. If
		// so then we commit this procid which is required to
		// join the session which caused this process to be
		// started.

		(void)cp->commit();
	}
	if (status != TT_OK) {
		_default_procid = (_Tt_procid *)0;
		_default_c_procid = (_Tt_c_procid *)0;
		return(status);
	}
	active_procs->insert(_default_procid);
	
	return(TT_OK);
}


/* 
 * ~_Tt_mp() -- destroys any global state for the MP and breaks off
 *                    any IPC connections
 */     
_Tt_mp::
~_Tt_mp()
{
}


/* 
 * Returns the value of a counter and then increments the counter. Used
 * to make different messages sent by the same sender unique.
 */
int _Tt_mp::
generate_message_id()
{
	return(_current_message_id++);
}

/* 
 * Returns the value of a counter and then increments the counter. Used
 * to make different patterns registered by the same sender unique.
 */
int _Tt_mp::
generate_pattern_id()
{
	return(_current_pattern_id++);
}





_Tt_procid_ptr & _Tt_mp::
default_procid()
{
	// --> for clients using multi-threading, this function
	// should index the default procid off the current thread
	// id so that there are no conflicts with other threads.
	
	return(_default_procid);
}


Tt_status _Tt_mp::
set_default_procid(_Tt_string id)
{
	_Tt_procid_ptr	p;
	
	if (id.len() == 0) {
		return(TT_ERR_PROCID);
	}
	p = active_procs->lookup(id);
	if (p.is_null()) {
		return(TT_ERR_PROCID);
	}
	_default_procid = p;
	_default_c_procid = (_Tt_c_procid *)p.c_pointer();
	return(TT_OK);
}



int _Tt_mp::
find_file(_Tt_string p, _Tt_file_ptr &fp, int create_ifnot)
{
	_Tt_file_ptr			f;
	
	f = _file_cache->lookup(p);
	
	if (!f.is_null()) {
		fp = f;
		return 1;
	}
	
	if (create_ifnot) {
		Tt_status tterr;
		fp = new _Tt_file(p);
		tterr = fp->create();
		if (tterr != TT_OK) {
			return 0;
		}
		_file_cache->insert(fp);
	} else {
		return 0;
	}
	return 1;
}


void _Tt_mp::
remove_session(_Tt_string id)
{
	_session_cache->remove(id);
}


int _Tt_mp::
find_session(_Tt_string id, _Tt_session_ptr &sp,
	     int create_ifnot, int auto_start)
{
	_Tt_session_ptr		s;
	
	s = _session_cache->lookup(id);
	if (!s.is_null()) {
		sp = s;
		return(1);
	}
	if (create_ifnot && id.len() > 0) {
		s = new _Tt_session();
		if (s->set_id(id) != TT_OK) {
			return(0);
		}
		if (auto_start) {
			if (s->c_init() != TT_OK) {
				return(0);
			}
		} else if (s->client_session_init() != TT_OK) {
			return(0);
		}
		if (s->ping() == TT_OK) {
			_session_cache->insert(s);
			sp = s;
			return(1);
		} else {
			return(0);
		}
	} else {
		return(0);
	}
}


/* 
 * Returns 1 if a node is found to correspond to the given oid. This
 * method will cache the node for each oid so that multiple references to
 * an object won't involve redundant database accesses.
 * 
 * --> If another process does a node_write on this node how can this
 * process get notified that it should update it's cache? For some
 * properties such as otype this isn't a problem but what about other props?
 */
int _Tt_mp::
lookup_node(_Tt_oid_ptr &oid, _Tt_node_ptr &node)
{
	_Tt_mp_status err;
	
	err = _tt_mp_node(*oid, node);
	if (err != _MP_OK) {
		return 0;
	}
	return 1;
}
