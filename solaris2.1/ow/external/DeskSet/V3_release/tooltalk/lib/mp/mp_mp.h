/* 
 * mp_mp.h
 * 
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 * 
 * This file implements the _Tt_mp object which represents the global
 * information for the MP component. There should only be one instance of
 * a _Tt_mp object in either server or client mode. 
 */
#ifndef _MP_MP_H
#define _MP_MP_H

#include <tt_options.h>
#include <util/tt_table.h>
#include <util/tt_rpc_prologue.h>
#include <rpc/rpc.h>
#include <util/tt_rpc_epilogue.h>
#include <dm/dm_oid_utils.h>
#include <mp/mp_global.h>
#include <mp/mp_session_utils.h>
#include <mp/mp_file_utils.h>
#include <mp/mp_procid.h>
#include <mp/mp_procid_utils.h>
#include <mp/mp_pattern_utils.h>
#include <mp/mp_node_utils.h>
#include <mp/mp_ptype_utils.h>
#include <mp/mp_otype_utils.h>
#include <mp/mp_rpc_implement.h>
#include <mp/mp_signature_utils.h>
#include <util/tt_int_rec.h>

enum _Tt_mp_mode {
	_TT_MP_MODE_SERVER,
	_TT_MP_MODE_CLIENT
};

enum _Tt_mp_flags {
	_TT_MP_IN_SERVER,
	_TT_MP_INIT_DONE
};

class _Tt_mp : public _Tt_object {
      public:
	_Tt_mp(_Tt_mp_mode mp_mode = _TT_MP_MODE_CLIENT);
	virtual ~_Tt_mp();
	int				in_server() {
		return(_flags&(1<<_TT_MP_IN_SERVER));
	};
	int				procid_count();
	Tt_status			create_new_procid();
	Tt_status			s_init();
	Tt_status			c_init();
	_Tt_procid_ptr			&default_procid();
	_Tt_c_procid			*default_c_procid() {
		return _default_c_procid;
	}
	Tt_status			set_default_procid(_Tt_string id);
	int				find_file(_Tt_string path,
						  _Tt_file_ptr &f,
						  int create_ifnot);
	int				find_session(_Tt_string id,
						     _Tt_session_ptr &sp,
						     int create_ifnot,
						     int auto_start = 0);
	int				lookup_node(_Tt_oid_ptr &oid,
						    _Tt_node_ptr &node);
	_Tt_session_ptr			initial_session;
	Tt_status			s_remove_procid(_Tt_procid_ptr &proc);
	Tt_status			c_remove_procid(_Tt_procid_ptr &proc);
	void				remove_session(_Tt_string id);
	int				active_messages;
	_Tt_procid_table_ptr		active_procs;
	int				generate_pattern_id();
	int				generate_message_id();
      private:
	int				_current_message_id;
	int				_current_pattern_id;
	_Tt_procid_ptr			_default_procid;
	_Tt_c_procid			*_default_c_procid;
	_Tt_file_table_ptr		_file_cache;
	_Tt_session_table_ptr		_session_cache;	
	int				_flags;
};	
extern _Tt_mp	*_tt_mp;

class _Tt_s_mp : public _Tt_object {
      public:
	_Tt_s_mp();
	virtual ~_Tt_s_mp();
	Tt_status	init();
	void				main_loop();
	_Tt_string			alloc_procid_key();
	int				find_proc(_Tt_procid_ptr &procid,
						  _Tt_procid_ptr &p,
						  int create_ifnot);
	void				service_timeout(int timeout);
	void				set_timeout(int timeout);
	void			install_ptable(_Tt_ptype_table_ptr &p);
	void			install_otable(_Tt_otype_table_ptr &o);
	void			install_signatures(_Tt_signature_list_ptr &s);
	_Tt_ptype_table_ptr		ptable;
	_Tt_otype_table_ptr		otable;
	_Tt_sigs_by_op_table_ptr	sig_table;
	_Tt_patlist_table_ptr		pat_table;
	_Tt_pattern_list_ptr		pats_with_no_op;
	int				pattern_db_key;	
	_Tt_update_args			update_args;
	int				max_active_messages;
	_Tt_string			udb;
	_Tt_string			sdb;
	_Tt_string			ndb;
	int				map_ptypes;
	_Tt_pid_t_rec_list_ptr		failed_proc_starts;
	int				trace_on;
	int				exit_main_loop;
	int				xfd;
#ifdef OPT_UNIX_SOCKET_RPC
	int				unix_fd;
#endif
	int				fin;
	int				fout;
	int				in_file_scope(_Tt_string &f);
	void				mod_file_scope(_Tt_string &f,int add);
      private:
	int				_mp_start_time;
	int				_next_procid_key;
	_Tt_int_rec_list_ptr		_active_fds;
	_Tt_string_list_ptr		_active_fds_procids;
	_Tt_int_rec_list_ptr		_file_scope_refcounts;
	_Tt_string_list_ptr		_file_scope_paths;
	_Tt_procid_ptr			_last_proc_hit;
	int				_min_timeout;
	friend	_Tt_s_procid;
};
extern _Tt_s_mp		*_tt_s_mp;

#endif				/* _MP_MP_H */
