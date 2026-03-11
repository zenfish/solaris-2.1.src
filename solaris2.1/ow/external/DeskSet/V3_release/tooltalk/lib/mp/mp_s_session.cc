/*
 *
 * mp_s_session.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include <mp/mp_global.h>
#include <mp/mp_message.h>
#include <mp/mp_mp.h>
#include <mp/mp_pattern.h>
#include <mp/mp_rpc.h>
#include <mp/mp_rpc_implement.h>
#include <mp/mp_session.h>
#include <mp/mp_desktop.h>
#include <mp/mp_xdr_functions.h>
#include <sysent.h>
#include <util/tt_global_env.h>
#include <util/tt_host.h>

#ifdef OPT_UNIX_SOCKET_RPC
#	include <sys/socket.h>
#	include <sys/un.h>
#endif // OPT_UNIX_SOCKET_RPC


int
_tt_xio_handler(Display * /* xdisp */)
{
	exit(0);
	return 0;
}


#ifdef OPT_UNIX_SOCKET_RPC
static int
s_open_unix_socket(char *socket_name)
{
	/* open a unix socket */
	int			sock;
	struct sockaddr_un	server_addr;

	sock = socket(AF_UNIX, SOCK_STREAM, 0);
	if (sock < 0) {
		return(-1);
	}
	server_addr.sun_family = AF_UNIX;
	(void)unlink(socket_name);
	strcpy(server_addr.sun_path, socket_name);
	if (bind(sock, (struct sockaddr *)&server_addr,
		 sizeof(struct sockaddr_un)) < 0) {
		return(-1);
	}
	if (listen(sock, 5) != 0) {
		return(-1);
	}

	return(sock);
}


/* XXX: UNIX_SOCKET */
void _Tt_session::
u_rpc_init()
{
	int			msgsock;
	_Tt_rpc_server_ptr	server_object;

	//  connection request came in for the unix socket
	msgsock = accept(_u_sock, (struct sockaddr *)0, 0);
	if (msgsock == -1) {
		return;
	}
	server_object = new _Tt_rpc_server(_rpc_program,
					   TT_RPC_VERSION,
					   msgsock);
	if (! server_object->init(_tt_service_rpc)) {
		fprintf(stderr, "u_rpc_init : can't init server_object\n");
	}	
}
#endif // OPT_UNIX_SOCKET_RPC


Tt_status _Tt_session::
s_init()
{
	_Tt_session		rsession;
	Tt_status		status;
	_Tt_string		h;

	// this is the server session for this session
	_is_server = 1;
	if (env() == _TT_ENV_X11) {
		if (_displayname.len() == 0) {
			_displayname = _tt_global->xdisplayname;
		}
		_desktop = new _Tt_desktop();
		if (! _desktop->init(_displayname, _TT_DESKTOP_X11)) {
			return(TT_ERR_SESSION);
		}
		_desktop->set_error_handler((_Tt_dt_errfn)_tt_xio_handler);
		_tt_s_mp->xfd = _desktop->notify_fd();
		if (check_for_live_session() != TT_OK) {
			return(TT_ERR_SESSION);
		}
		if (! _desktop->lock_prop(TT_XATOM_NAME)) {
			fprintf(stderr,
				"%s: Warning: couldn't acquire X selection\n",
				(char *)_tt_global->progname);
		}
	}
	_pid = getpid();
	_server_uid = getuid();
	_queued_messages = new _Tt_message_list();
	_properties = new _Tt_session_prop_list;
	
	// Create an RPC server managing object which will
	// invoke the appropiate dispatch function on any RPC
	// requests. This object also allocates an RPC program
	// number which is then used to compose the session id to
	// be advertised to potential clients.
	_rpc_server = new _Tt_rpc_server(-1,
					 TT_RPC_VERSION,
					 RPC_ANYSOCK); 
	
	if (! _rpc_server->init(_tt_service_rpc)) { 
		return(TT_ERR_NOMP);
	}
	_rpc_program = _rpc_server->program();
	_rpc_version = _rpc_server->version();
	if (! _tt_global->get_local_host(_host)) {
		fprintf(stderr,"ttsession: can't find out local hostname\n");
		return(TT_ERR_NOMP);
	}
	if (parsed_address(_address_string) != TT_OK) {
		fprintf(stderr,"ttsession: can't set server address\n");
		return(TT_ERR_NOMP);
	}
	if ((status = set_id()) == TT_OK) {
		if ((status = advertise_address()) == TT_OK) {
#ifdef OPT_UNIX_SOCKET_RPC
			_u_sock = s_open_unix_socket(local_socket_name());
			_tt_s_mp->unix_fd = _u_sock;
#endif	// OPT_UNIX_SOCKET_RPC
			return(TT_OK);
		} else {
			return(status);
		}
	} else {
		return(status);
	}
}





Tt_status _Tt_session::
check_for_live_session()
{
	_Tt_session		rsession;
	Tt_status		status;


	if (env() != _TT_ENV_X11) {
		return(TT_OK);
	}

	if (find_advertised_address(rsession._address_string) == TT_OK) {
		// found another server id, check
		// to see that it's running.
		
		rsession._desktop = _desktop;
		rsession._displayname = _displayname;
		status = rsession.client_session_init();
		switch (status) {
		      case TT_OK:
			if (rsession.ping()==TT_OK) {
				if (! _tt_global->silent) {
					fprintf(stderr,
						"%s:Found another session "
						"running (host=%s, pid=%d)\n",
						(char *)
						_tt_global->progname,
						(char *)
						(rsession.host()->name()),
						rsession._pid);
				}
				return(TT_ERR_SESSION);
			} // XXX Should handle other cases.
			break;
		      case TT_ERR_SESSION:
			if (! _tt_global->silent) {
				fprintf(stderr,
					"%s: Found another session (host=%s, "
					"pid=%d) named in (stale?) X window p"
					"roperty, but could not contact it.\n",
					(char *)_tt_global->progname,
					(char *)(rsession.host()->name()),
					rsession._pid);
			}
			return(TT_ERR_NOMP);
		      default:
			break;
		}
	}
	
	return(TT_OK);
}



/* 
 * Advertises a session procid so that any clients that come up within
 * the appropiate domain will find the session id.
 * 
 * --> This method is correctly implemented for X11 environments.
 * However, for non-X11 environments (ie. NSE and SunView) things are
 * different. For Nse environments, the session should be advertised
 * in a file accessible to all activations (per user) of the
 * environment. For SunView sessions the session should be retrieved
 * from an environment variable rather than a file in the user's
 * home directory as is done here.
 */
Tt_status _Tt_session::
advertise_address()
{
	_Tt_string	s;
	_Tt_string	prop(TT_XATOM_NAME);
	_Tt_string	xdisp("DISPLAY");
	
	switch(env()) {
	      case _TT_ENV_NSE:
		return(TT_ERR_UNIMP);
	      case _TT_ENV_X11:
		if (_desktop->set_prop(prop, _address_string)) {
			s = xdisp.cat("=").cat(_displayname);
			// --> At this point we need to set the
			// DISPLAY environment variable so that
			// any tools started by the server will
			// be talking to the same X server. For
			// some reason the simple way of doing
			// this is failing so this feature is
			// disabled for now.
			//
			
			(void)putenv(strdup((char *)s));
			return(TT_OK);
		} else {
			return(TT_ERR_INTERNAL);
		}
		break;
	      case _TT_ENV_PROCESS_TREE:
		s = prop.cat("=").cat(_address_string);
		if (putenv(strdup((char *)s)) != 0) {
			return(TT_ERR_INTERNAL);
		} else {
			return(TT_OK);
		}
	      case _TT_ENV_LAST:
	      default:
		return(TT_ERR_INTERNAL);
	}
}




/* 
 * This function is called to notify the session object that a new
 * pattern has been registered by some procid. This means that for any
 * queued messages, there may now be a procid that is suitable to receive
 * the message so this function iterates through all the queued messages
 * attempting to deliver the message.
 * 
 * --> For efficiency, this method might take an argument which is the
 * new pattern and then delivery of the queued messages could be
 * restricted to just matching against the new pattern.
 */
void _Tt_session::
pattern_added()
{
	_Tt_message_list_cursor		qmsgs;
	_Tt_s_message			*sm;
	
	/* try to deliver session queued msgs */
	qmsgs.reset(_queued_messages);
	while (qmsgs.next()) {
		sm = (_Tt_s_message *)(*qmsgs).c_pointer();
		// set state to "sent"
		sm->set_state(TT_SENT);
		if (sm->deliver()) {
			qmsgs.remove();
		} else {
			// couldn't successfully deliver so revert
			// state to queued.
			sm->set_state(TT_QUEUED);
		}
	}
}

Tt_status _Tt_session::
s_join(_Tt_procid_ptr &procid)
{
	_Tt_s_procid		*sp = ((_Tt_s_procid *)procid.c_pointer());
	// update session-scoped handler patterns with session id
	mod_session_id_in_patterns(procid->patterns(), 1);
	sp->set_active(1);
	if (sp->is_active()) {
		// we've altered the patterns registered so we call
		// pattern_added() to attempt delivery of any
		// queued messages. 
		pattern_added();
	}
	return(TT_OK);
}



/* 
 * For each pattern in patterns that is session-scoped, this method will
 * add or delete (depending on add parameter) this session's id to the
 * session list for the pattern.
 */
void _Tt_session::
mod_session_id_in_patterns(_Tt_pattern_list_ptr &patterns, int add)
{
	_Tt_pattern_list_cursor		pcursor;
	int				scopes;
	
	pcursor.reset(patterns);
	while (pcursor.next()) {
		scopes = pcursor->scopes();
		if (scopes&(1<<TT_SESSION) ||
		    scopes&(1<<TT_FILE_IN_SESSION) ||
		    scopes&(1<<TT_BOTH)) {
			if (add) {
				pcursor->add_session(id());
				pcursor->set_in_session();
			} else {
				pcursor->del_session(id());
				pcursor->clr_in_session();
			}
		}
	}
}


Tt_status _Tt_session::
s_quit(_Tt_procid_ptr &procid)
{
	// delete session from handler patterns
	mod_session_id_in_patterns(procid->patterns(), 0);
		
	return(TT_OK);
}



/* 
 * Adds a message to the queue of session-queued messages.
 */
void _Tt_session::
queue_message(_Tt_message_ptr &m)
{
	if (! m->handler_ptype().len()) {
		// can't queue a message with no handler ptype
		return;
	}

	_Tt_message_list_cursor	qm;
	Tt_state		qm_state;
	_Tt_string		qm_ptype;
	
	// verify that only one message with m's id and handler_ptype
	// exists in the queue (in the same state as m)
	qm.reset(_queued_messages);
	while (qm.next()) {
		if (qm->is_equal(m)) {
			qm_state = qm->state();
			if (qm_state == m->state()) {
				qm_ptype = qm->handler_ptype();
				if (qm_ptype == m->handler_ptype()){
					return;
				}
			}
		}
	}

	_queued_messages->append(m);
}


/* 
 * Returns the list of queued messages.
 */
_Tt_message_list_ptr & _Tt_session::
queued_messages()
{
	return(_queued_messages);
}

