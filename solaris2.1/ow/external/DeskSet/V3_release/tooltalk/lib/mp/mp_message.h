/* 
 * mp_message.h
 * 
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 * 
 * This file implements the _Tt_message object which represents the
 * message that is being sent and received by a process. The message
 * object in server mode implements the methods that are responsible for
 * delivering the message. Thus this is the heart of the message server. 
 */
#ifndef _MP_MESSAGE_H
#define _MP_MESSAGE_H
#include <sys/types.h>
#include <mp/mp_global.h>
#include <mp/mp_arg_utils.h>
#include <mp/mp_file_utils.h>
#include <mp/mp_message_utils.h>
#include <mp/mp_observer_utils.h>
#include <mp/mp_otype_utils.h>
#include <mp/mp_pattern_utils.h>
#include <mp/mp_procid_utils.h>
#include <mp/mp_session_utils.h>
#include <mp/mp_signature_utils.h>


/* 
 * The following enum defines bit masks used in xdr'ing a _Tt_message
 * structure. Since there are important cases where less fields need
 * to be transmitted (for example, whenever it is known that the
 * recipient has seen the message before, the entire structure need
 * not be transmitted) these bit fields control whether the relevant
 * piece of the _Tt_message struct is xdr'ed or not. For example, if
 * _TT_MSK_ID is off then the _id field of the _Tt_message isn't
 * transmitted. 
 */
enum _Tt_message_ptr_masks {
	_TT_MSK_ID		= (1<<0),
	_TT_MSK_MESSAGE_CLASS	= (1<<1),
	_TT_MSK_STATE		= (1<<2),
	_TT_MSK_PARADIGM	= (1<<3),
	_TT_MSK_SCOPE		= (1<<4),
	_TT_MSK_RELIABILITY	= (1<<5),
	_TT_MSK_OPNUM		= (1<<6),
	_TT_MSK_UID		= (1<<7),
	_TT_MSK_GID		= (1<<8),
	_TT_MSK_STATUS		= (1<<9),
	_TT_MSK_FLAGS		= (1<<10),
	_TT_MSK_SESSION		= (1<<11),
	_TT_MSK_SENDER		= (1<<12),
	_TT_MSK_HANDLER		= (1<<13),
	_TT_MSK_FILE		= (1<<14),
	_TT_MSK_OBJECT		= (1<<15),
	_TT_MSK_OP		= (1<<16),
	_TT_MSK_ARGS		= (1<<17),
	_TT_MSK_OTYPE		= (1<<18),
	_TT_MSK_SENDER_PTYPE	= (1<<19),
	_TT_MSK_HANDLER_PTYPE	= (1<<20),
	_TT_MSK_PATTERN_ID	= (1<<21),
	_TT_MSK_RSESSIONS	= (1<<22),
	_TT_MSK_STATUS_STRING	= (1<<23)
};

	

#define	SET_PTR_GUARD(test, msk)\
if (test) (_ptr_guards) |= msk; else (_ptr_guards) &= ~(msk)

#define	SET_GUARD(guard, test, msk)\
if (test) (guard) |= msk; else (guard) &= ~(msk)

enum _Tt_message_flagbits {
	_TT_MSG_IS_LOCAL,	/* message sender in current session */
	_TT_MSG_OBSERVERS_ONLY,	/* only attempt observer patterns */
	_TT_MSG_IS_SUPER,	/* method invocation to parent class */
	_TT_MSG_UPDATE_XDR_MODE, /* message is being sent as an update */
	                         /* (used by the xdr method) */
	_TT_MSG_OBSERVERS_MATCH,
	_TT_MSG_IS_START_MSG,
	_TT_MSG_OBSERVER
};


class _Tt_message : public _Tt_object {
      public:
	void			base_constructor();
	_Tt_message();
	virtual ~_Tt_message();
	/* getting message fields */

	Tt_class		message_class() const {
		return _message_class;
	}
	Tt_state		state() const {
		return _state;
	}

	Tt_scope		scope() const {
		return _scope;
	}
	int			opnum() const {
		return _opnum;
	}
	_Tt_string		&handler_ptype() {
		return _handler_ptype;
	}
	Tt_disposition		reliability() const {
		return _reliability;
	}

	Tt_address		paradigm() const {
		return _paradigm;
	}
	_Tt_string 		&file() {
		return _file;
	}
	_Tt_session_ptr		&session() {
		return _session;
	}
	_Tt_string		&op() {
		return _op;
	}
	_Tt_arg_list_ptr	&args() {
		return _args;
	}
	_Tt_string		&object() {
		return _object;
	}
	_Tt_string		&otype() {
		return _otype;
	}
	_Tt_procid_ptr 		&sender() {
		return _sender;
	}
	_Tt_procid_ptr		&handler() {
		return _handler;
	}
	_Tt_string		&sender_ptype() {
		return _sender_ptype;
	}
	int			queue() const {
		return reliability() & TT_QUEUE;
	}
	int			start() const {
		return reliability() & TT_START;
	}
	int			id() const;
	uid_t			uid() const;
	gid_t			gid() const;
	int			status() const {
		return _status;
	}
	_Tt_string		&status_string();

	/* setting message fields */
	Tt_status		set_message_class(Tt_class mclass);
	Tt_status		set_state(Tt_state state);
	Tt_status		set_paradigm(Tt_address p);
	Tt_status		set_scope(Tt_scope s);
	Tt_status		set_file(_Tt_string file);
	Tt_status		set_session(_Tt_session_ptr &s);
	Tt_status		set_session(_Tt_string sessid);
	Tt_status		set_op(_Tt_string op);
	Tt_status		set_opnum(int o);
	Tt_status		add_arg(_Tt_arg_ptr &arg);
	Tt_status		set_object(_Tt_string oid);
	Tt_status		set_otype(_Tt_string ot);
	Tt_status		set_sender(_Tt_procid_ptr &s);
	Tt_status		set_handler_procid(_Tt_procid_ptr &h);
	Tt_status		set_sender_ptype(_Tt_string s);
	Tt_status		set_handler_ptype(_Tt_string h);
	Tt_status		set_reliability(Tt_disposition r);
	void			set_super();
	Tt_status		set_status(int st);
	Tt_status		set_status_string(_Tt_string st);
	void			set_start_message(int flag = 1);
	int			is_start_message();
	void			print(FILE *fs = stdout) const;
	void			update_message(_Tt_message_ptr &m);
	int			is_equal(const _Tt_message_ptr &m);
	void			set_observer_procid(_Tt_procid_ptr &h);
	void			clr_observer_procid();
	int			is_observer() {
		return(_flags&(1<<_TT_MSG_OBSERVER));
	}
	bool_t			xdr(XDR *xdrs);
	_Tt_string		&pattern_id();
	void			set_pattern_id(_Tt_string id);
	Tt_status		set_id();
      protected:
	void			add_out_arg(_Tt_arg_ptr &arg);

	_Tt_string		_pattern_id;
	Tt_state		_state;
	int			_status;
	_Tt_string		_status_string;
	Tt_class		_message_class;
	Tt_address		_paradigm;
	Tt_scope		_scope;
	Tt_disposition		_reliability;
	int			_opnum;
	_Tt_string		_object;
	_Tt_string		_file;
	_Tt_string		_op;
	_Tt_string		_otype;
	_Tt_session_ptr		_session;
	_Tt_procid_ptr		_sender;
	_Tt_procid_ptr		_handler;
	_Tt_string		_sender_ptype;
	_Tt_string		_handler_ptype;
	_Tt_string_list_ptr	_rsessions;
	int			_id;
	_Tt_arg_list_ptr	_args;
	_Tt_arg_list_ptr	_out_args;
	int			_flags;
	int			_ptr_guards;
	uid_t			_uid;
	gid_t			_gid;
	int			_full_msg_guards;
};


class _Tt_c_message : public _Tt_message {
      public:
	_Tt_c_message();
	~_Tt_c_message();
	void			set_return_handler_flags();
	Tt_status		dispatch(int observers_only = 0);
	int			is_a_diff();
      private:
	Tt_status	dispatch_file_scope_notification(_Tt_file_ptr &f);
	Tt_status		resolve();
};


class _Tt_s_message : public _Tt_message {
      public:
	_Tt_s_message();
	virtual ~_Tt_s_message();
	_Tt_s_message(_Tt_s_message *m, _Tt_observer_ptr &o);
	_Tt_s_message(_Tt_message &m);
	Tt_scope		scope() const;
	int			opnum() const;
	Tt_state		state() const;
	_Tt_string		&handler_ptype();
	Tt_disposition		reliability() const;
	void			qmsg_info(_Tt_qmsg_info_ptr &qm);
	Tt_status		dispatch();
	int			deliver(int deliver_to_observers = 1);
	void			deliver_to_observers_and_handlers();
	void			set_return_sender_flags();
	void			set_send_handler_flags();
	Tt_status		change_state(Tt_state s);
	void			remove_procid(_Tt_procid_ptr &p);
	int			is_handler_copy() const {
		return(_observer.is_null());
	}
	Tt_status		set_state(Tt_state state);
	Tt_status		set_scope(Tt_scope s);
	Tt_status		set_reliability(Tt_disposition r);
      private:
	int			already_tried(_Tt_procid_ptr &proc);
	Tt_status		started();
	void			handle_no_recipients();
	Tt_status		handler_dispatch();
	int			match_handler(_Tt_pattern_ptr &pat,
					      int &best_match);
	int			match_observer(_Tt_pattern_ptr &pat,
					       _Tt_procid_ptr &proc);
	int			match_patterns(_Tt_pattern_list_ptr &patterns,
					       int &best_match,
					       _Tt_pattern_ptr &best_pattern,
					       _Tt_procid_ptr &handler_procid,
					       int deliver_to_observers);
	Tt_status		match_signatures(_Tt_signature_list_ptr &s);
	int			match_super_sig(_Tt_otype_ptr ot,
						_Tt_signature_ptr &sig);
	Tt_status		object_oriented_dispatch();
	Tt_status		procedural_dispatch();
	Tt_status		queued();
	Tt_status		rejected();
	void			report_state_change();

	int			_pattern_db_key;
	_Tt_procid_list_ptr	_tried;
	int			_state_reported;
	_Tt_observer_list_ptr	_observers;
	_Tt_observer_ptr	_observer;
};
	

bool_t	tt_xdr_message(XDR *xdrs, _Tt_message_ptr *msgp);
#endif				/* _MP_MESSAGE_H */
