/*
 * Tool Talk Message Passer (MP) - mp_file.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * Declaration of the _Tt_file & _Tt_file_list classes.
 */

#ifndef _MP_FILE_H
#define _MP_FILE_H

#include <mp/mp_global.h>
#include <mp/mp_file_utils.h>
#include <mp/mp_node_utils.h>
#include <mp/mp_procid_utils.h>
#include <mp/mp_lock_utils.h>
#include <mp/mp_message_utils.h>
#include <mp/mp_session_utils.h>
#include <dm/dm_dbref.h>
#include <dm/dm_key.h>
#include <dm/dm_oid.h>
#include <dm/dm_db.h>
#include <util/tt_int_rec.h>

#define TT_QMSG_INFO_VERSION	1
#define TT_FSCOPE_INFO_VERSION	1

enum _Tt_file_flags {
	_TT_FILE_JOINED		// session info written to database
};

typedef Tt_filter_action (*_Tt_file_callback)(Tt_filter_function fn,
					      _Tt_string nodeid,
					      void *context,
					      void *accumulator);

class _Tt_qmsg_info : public _Tt_object {
      public:
	_Tt_qmsg_info();
	virtual ~_Tt_qmsg_info();
	int			id;
	int			nparts;
	int			size;
	_Tt_int_rec_list_ptr	categories;
	_Tt_string_list_ptr	ptypes;
	bool_t			xdr(XDR *xdrs);
	int			version;
	int			m_id;		// message id
	_Tt_string		sender;		// message sender procid
};

	
class _Tt_file : public _Tt_object {
      public:
	_Tt_file();
	_Tt_file(_Tt_string path);
	virtual ~_Tt_file();
	Tt_status		create();
	Tt_status		open();
	_Tt_key_ptr		doc_key();
	Tt_status		oids(_Tt_oid_list_ptr &oids);
	Tt_status		s_join(_Tt_procid_ptr &p);
	Tt_status		s_quit(_Tt_procid_ptr &p);
	Tt_status		c_join(_Tt_procid_ptr &p);
	Tt_status		c_quit(_Tt_procid_ptr &p);
	Tt_status		remove_session(_Tt_string &id);
	Tt_status		sessions(_Tt_string_list_ptr &slist,
					 int lock = 1);
	Tt_status		query(_Tt_file_callback fn,
				      Tt_filter_function filter,
				      void *context, void *accumulator);
	Tt_status		move(_Tt_string fullpath,
				     _Tt_oid_ptr &new_oid); 
	Tt_status		destroy_recursive();
	Tt_status		destroy();
	Tt_status		q_message(_Tt_message_ptr &m,
					  _Tt_qmsg_info_ptr &qmi);
	Tt_status		dq_message(_Tt_qmsg_info_ptr &qmi);
	void			process_message_queue(int dispatch = 1);
	_Tt_string		path();
      private:
	Tt_status		xfer_q_message(_Tt_qmsg_info_ptr &qmi,
					       _Tt_message_ptr &m,
					       int delete_msg = 0);
	void			process_queued_msg(_Tt_qmsg_info_ptr &qmi,
						   int dispatch_msgs,
						   int delmsg);
	Tt_status		qmsg_info(_Tt_qmsg_info_list_ptr &list,
					  int lock_first);
	Tt_status		set_qmsg_info(_Tt_qmsg_info_list_ptr &qm);
	_Tt_mp_status		lock(_Tt_mp_lock_ptr &lock);
	int			procs_joined();

	_Tt_node_ptr		_node;
	_Tt_oid_list_ptr	_oids;
	_Tt_string		_path;
	int			_flags;
};

_Tt_string _tt_file_path(_Tt_object_ptr &o);
#endif				/* _MP_FILE_H */
