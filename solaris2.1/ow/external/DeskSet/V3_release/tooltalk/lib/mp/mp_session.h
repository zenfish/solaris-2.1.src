/* 
 * mp_session.h
 * 
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 * 
 * This file contains the implementation of the _Tt_session object which
 * represents the minimal message-passing domain. The primary
 * responsibility of the _Tt_session is to advertise its presence in
 * whatever form is appropriate (ie. as an X atom for X11, in the root
 * directory of an NSE environment, etc.). When the _Tt_session object is
 * created as part of a client application it represents mostly a
 * connection to a _Tt_session object that is part of the message server.
 * This server instance is responsible for storing session-queued
 * messages, handling RPC requests to the server, and storing client
 * properties. When clients will be able to join multiple sessions the
 * server instance of _Tt_session will also be responsible for
 * forwarding messages to other sessions (ie. the clients still pass
 * messages through the same default session (to insure the proper
 * flowcontrol) but those messages are passed on to their respective
 * sessions. 
 */
#ifndef MP_SESSION_H
#define MP_SESSION_H
#include <tt_options.h>
#include <util/tt_host_utils.h>
#include <mp/mp_global.h>
#include <mp/mp_rpc.h>
#include <mp/mp_desktop_utils.h>
#include <mp/mp_rpc_server_utils.h>
#include <mp/mp_rpc_client_utils.h>
#include <mp/mp_session_utils.h>
#include <mp/mp_message_utils.h>
#include <mp/mp_pattern_utils.h>
#include <mp/mp_procid_utils.h>


/* 
 * string used to advertise a tt session in both the X and
 * process-tree sessions. Note that in X ICCCM compliance
 * dictates that the atom name be prefixed by the vendor
 * string. Since there's no good reason for them to be different,
 * the same name is used for process-tree sessions.
 */
#define		TT_XATOM_NAME		"_SUN_TT_SESSION"
#define		TT_START_TOKEN		"_SUN_TT_TOKEN"
#define		TT_FILE_HINT		"_SUN_TT_FILE"
#define		TT_START_SID		"_SUN_TT_SID"
enum _Tt_env {
	_TT_ENV_NSE,
	_TT_ENV_X11,
	_TT_ENV_PROCESS_TREE,
	_TT_ENV_LAST
};

declare_list_of(_Tt_session_prop)

class _Tt_session_prop : public _Tt_object {
      public:
	_Tt_session_prop();
	_Tt_session_prop(_Tt_string name, _Tt_string_list_ptr values);
	_Tt_session_prop(_Tt_string name, _Tt_string value);
	virtual ~_Tt_session_prop();
	_Tt_string		_name;
	_Tt_string_list_ptr	_values;
};


class _Tt_session : public _Tt_object {
      public:
	_Tt_session();
	virtual ~_Tt_session();
	Tt_status		s_addprop(_Tt_string prop, _Tt_string val);
	Tt_status		c_addprop(_Tt_string prop, _Tt_string val);
	_Tt_string		address_string();
	_Tt_auth_level		auth_level() {
		return _auth_level;
	}
	Tt_status		call(int rpc_proc,
				     xdrproc_t xdr_arg_fn, char *arg,
				     xdrproc_t xdr_res_fn, char *res,
				     int timeout = -1, int rebind = 0);
	_Tt_env			env();
	Tt_status		s_getprop(_Tt_string prop, int i,
					  _Tt_string &value);
	Tt_status		c_getprop(_Tt_string prop, int i,
					  _Tt_string &value);
	_Tt_host_ptr		&host() {
		return _host;
	}
	_Tt_string		&id();

	Tt_status		s_init();
	Tt_status		c_init();
	Tt_status		init(_Tt_string session_id);
	Tt_status		s_join(_Tt_procid_ptr &procid);
	Tt_status		c_join(_Tt_procid_ptr &procid);
	void			pattern_added();
	Tt_status		ping();
	void			print(FILE *fs = stdout) const;
	Tt_status		s_propcount(_Tt_string prop, int &cnt);
	Tt_status		c_propcount(_Tt_string prop, int &cnt);
	Tt_status		s_propname(int i, _Tt_string &prop);
	Tt_status		c_propname(int i, _Tt_string &prop);
	Tt_status		s_propnames_count(int &cnt);
	Tt_status		c_propnames_count(int &cnt);
	void			queue_message(_Tt_message_ptr &m);
	_Tt_message_list_ptr	&queued_messages();
	Tt_status		s_quit(_Tt_procid_ptr &procid);
	Tt_status		c_quit(_Tt_procid_ptr &procid);
	int			rpc_program() {
		return _rpc_program;
	}
	int			rpc_version() {
		return _rpc_version;
	}
	int			server_rpc_version() {
		return _server_rpc_version;
	}
	Tt_status		set_auth_level(_Tt_auth_level l) {
		_auth_level = l;
		return(TT_OK);
	}
	void			set_env(_Tt_env env, _Tt_string arg);
	Tt_status		s_setprop(_Tt_string prop, _Tt_string val);
	Tt_status		c_setprop(_Tt_string prop, _Tt_string val);
	_Tt_string		Xid(_Tt_string xdisp);
        bool_t			xdr(XDR *xdrs);
	void			desktop_event_callback();
	_Tt_string		displayname();
	Tt_status		set_id(char *sid = (char *)0);
	Tt_status		client_session_init();
	_Tt_string 		process_tree_id();
	int			has_id(_Tt_string &id);
      private:
	Tt_status		advertise_address();
	Tt_status		check_for_live_session();
	Tt_status		auto_start_init();
	Tt_status		client_session_init_byid(_Tt_string sid); 
	Tt_status		find_advertised_address(_Tt_string &addr);
	void			mod_session_id_in_patterns(_Tt_pattern_list_ptr
							   &patterns,
							   int add);
	Tt_status		parsed_address(_Tt_string &session_addr);

	void			u_rpc_init();

	//
	// state variables
	//
	_Tt_string			_address_string;
	_Tt_auth_level			_auth_level;
	_Tt_string			_displayname;
	_Tt_env				_env;
	_Tt_host_ptr			_host;
	_Tt_string			_hostaddr;
	_Tt_string			_id;
	int				_is_server;
	pid_t				_pid;
	_Tt_session_prop_list_ptr 	_properties;
	_Tt_message_list_ptr		_queued_messages;
	_Tt_rpc_server			*_rpc_server;
	_Tt_rpc_client_ptr		_rpc_client;
	int				_rpc_program;
	int				_rpc_version;
	int				_server_rpc_version;
	pid_t				_server_num;
	uid_t				_server_uid;
	_Tt_string			_type;
	_Tt_desktop_ptr			_desktop;
#ifdef OPT_UNIX_SOCKET_RPC
	int				_u_sock;
	char				*local_socket_name();
	_Tt_string			_socket_name;
#endif 			/* OPT_UNIX_SOCKET_RPC */
	friend class _Tt_s_mp;
};

_Tt_string _tt_session_id(_Tt_object_ptr &o);
#endif				/*  MP_SESSION_H */
