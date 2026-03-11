/* 
 * mp_procid.h
 * 
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 * 
 * This file contains the implementation of _Tt_procid which is an object
 * that represents an active process communicating with a message server.
 * There are two instances of this object depending on whether the object
 * is in client or server mode. The client instance is basically just a
 * handle on it's id. The server instance maintains information such as
 * what patterns are registered for a process, what signalling channel is
 * used, and also what messages are waiting to be delivered to the client
 * instance of the procid. 
 */
#ifndef MP_PROCID_H
#define MP_PROCID_H

#include <util/tt_table.h>
#include <util/tt_host_utils.h>
#include <mp/mp_global.h>
#include <mp/mp_stream_socket_utils.h>
#include <mp/mp_session_utils.h>
#include <mp/mp_message_utils.h>
#include <mp/mp_pattern_utils.h>
#include <mp/mp_procid_utils.h>
#include <mp/mp_ptype_utils.h>
#include <mp/mp_xdr_functions.h>

#define  _TT_MESSAGE_TIMEOUT	300 /* default message timeout in seconds */

enum _Tt_procid_flagbits {
	_TT_PROC_ACTIVE,	/* is an active proc */
	_TT_PROC_FD_CHANNEL_ON,	/* fd channel is valid */
	_TT_PROC_COMMITTED,	/* committed to default session */
	_TT_PROC_IS_LOCAL,	/* is local to server's machine */
	_TT_PROC_SIGNALLED,	/* has been signalled about new msgs */
	_TT_PROC_MSGSENT	/* msg sent directly to proc */
};

class _Tt_procid : public _Tt_object {
      public:
	_Tt_procid();
	virtual ~_Tt_procid();
	void			add_joined_file(_Tt_string fpath);
	void			del_joined_file(_Tt_string fpath);
	int			fd();
	_Tt_string		&id();
	int			is_equal(_Tt_procid_ptr &p) {
		return(_id == p->_id);
	}
	int			is_equal(_Tt_string &id);
	int			joined_to_file(_Tt_string fpath);
	_Tt_pattern_list_ptr	&patterns() {
		return _patterns;
	}
	pid_t			pid() const {
		return _pid;
	}
	int			port() const;
	void			print(FILE *fs = stdout) const;
	_Tt_host_ptr		&proc_host() {
		return _proc_host;
	}
	int			program() const {
		return _program;
	}
	void			set_start_token(_Tt_string &token) {
		_start_token = token;
	}
	_Tt_string		&start_token() {
		return _start_token;
	}
	int			version() const {
		return _version;
	}
	_Tt_string		&proc_host_ipaddr() {
		return _proc_host_ipaddr;
	}
	_Tt_string_list_ptr	&ptypes() {
		return _declared_ptypes;
	}
	bool_t			xdr(XDR *xdrs);
      protected:
	int			handling(_Tt_message_ptr &m);

	int			_fd;
	int			_flags;
	int			_program;
	int			_version;
	pid_t			_pid;
	_Tt_string		_id;
	_Tt_string		_start_token;
	_Tt_string		_idkey;
	_Tt_string		_proc_host_ipaddr;
	_Tt_string_list_ptr	_joined_files;
	_Tt_string_list_ptr	_declared_ptypes;
	_Tt_pattern_list_ptr	_patterns;
	_Tt_host_ptr		_proc_host;
	_Tt_stream_socket_ptr	_socket;
	XDR			*_mxdr_stream;
};

class _Tt_s_procid : public _Tt_procid {
      public:
	_Tt_s_procid(_Tt_procid_ptr &p);
	~_Tt_s_procid();
	int			add_message(_Tt_message_ptr &m);
	Tt_status		add_pattern(_Tt_pattern_ptr &p);
	Tt_status		add_signature_patterns(_Tt_ptype_ptr &ptype,
						       Tt_category category);
	Tt_status		declare_ptype(_Tt_string ptid);
	Tt_status		del_pattern(_Tt_string id);
	void			del_pattern(_Tt_pattern_ptr &p);
	Tt_status		init();
	int			is_active() const {
		return(_flags&(1<<_TT_PROC_ACTIVE));
	}
	int			is_ptype(_Tt_string ptid);
	Tt_status		next_message(_Tt_next_message_args &args);
	int			service_timeout(int timeout);
	void			set_active(int on);
	int			set_fd_channel(int port = 0);
	void			set_timeout_for_message(_Tt_message_ptr &m);
	Tt_status		signal_new_message();
	Tt_status		signal_new_message(_Tt_message_ptr &m);
	int			timeout() {
		return _itimeout;
	}
	Tt_status		update_message(_Tt_message_ptr &m,
					       Tt_state newstate);
	void			msgread();
      private:
	int			_itimeout;
	_Tt_message_list_ptr	_undelivered;
	_Tt_message_list_ptr	_delivered;
};


class _Tt_c_procid : public _Tt_procid {
      public:
	_Tt_c_procid();
	~_Tt_c_procid();
	_Tt_c_procid(_Tt_string &id);
	Tt_status		add_pattern(_Tt_pattern_ptr &p);
	Tt_status		api_in(_Tt_string &s);
	_Tt_string		api_out();
	void			clear_signal();
	void			close();
	Tt_status		commit();
	Tt_status		declare_ptype(_Tt_string &ptid);
	_Tt_string 		&default_file() {
		return _default_file;
	}
	_Tt_string		&default_ptype() {
		return _default_ptype;
	}
	_Tt_session_ptr		&default_session() {
		return _default_session;
	}
	Tt_status		del_pattern(_Tt_string &id);
	Tt_status		init();
	Tt_status		next_message(_Tt_message_ptr &m);
	void			set_default_ptype(_Tt_string &ptid);
	void			set_default_file(_Tt_string &file);
	Tt_status		set_default_session(_Tt_string &id);
	int			set_fd_channel(int port = 0);
	Tt_status		update_message(_Tt_message_ptr &m,
					       Tt_state newstate);
	Tt_status		set_id();
      private:
	_Tt_string		_default_file; 
	_Tt_string		_default_ptype;
	_Tt_session_ptr		_default_session;
	_Tt_message_list_ptr	_undelivered;
};

_Tt_string _tt_procid_id(_Tt_object_ptr &o);
bool_t tt_xdr_procid(XDR *xdrs, _Tt_procid_ptr *patp);
bool_t tt_xdr_message_list(XDR *xdrs, _Tt_message_list_ptr *mptr);

int _tt_xdr_readit(char *iohandle, char *buf, int nbytes);
int _tt_xdr_writeit(char *iohandle, char *buf, int nbytes);
#endif				/* MP_PROCID_H */
