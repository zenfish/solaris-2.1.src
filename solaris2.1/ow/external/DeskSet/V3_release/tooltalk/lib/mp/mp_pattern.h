/* 
 * mp_pattern.h
 * 
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 * 
 * This file implements the _Tt_pattern object which represents the
 * pattern that a process can register in order to receive messages. The
 * fundamental method on a _Tt_pattern object add and return pattern
 * fields and match a pattern to a message.
 */
#ifndef _MP_PATTERN_H
#define _MP_PATTERN_H
#include <mp/mp_global.h>
#include <mp/mp_message.h>
#include <mp/mp_pattern_utils.h>
#include <mp/mp_mp.h>
#include <mp/mp_xdr_functions.h>
#include <mp/mp_procid.h>
#include <mp/mp_signature.h>
#include <util/tt_int_rec.h>

enum _Tt_pattern_flags {
	_TT_PATTERN_IS_REGISTERED,
	_TT_PATTERN_IN_SESSION
};

class _Tt_pattern : public _Tt_object {
      public:
	void			base_constructor();
	_Tt_pattern();
	_Tt_pattern(_Tt_signature_ptr &sig);
	virtual ~_Tt_pattern();
	void			print(FILE *fs = stdout) const;
	Tt_category		category() {
		return _category;
	}
	Tt_status		set_category(Tt_category c) {
		_category = c;
		return(TT_OK);
	}
	void			set_procid(const _Tt_procid_ptr &pid) {
		_procid = pid;
	}
	int			classes() {
		return _classes;
	}
	int			states() {
		return _states;
	}
	int			paradigms() {
		return _paradigms;
	}
	int			scopes() {
		return _scopes;
	}
	int			reliabilities() {
		return _reliabilities;
	}
	_Tt_string_list_ptr	&files() {
		return _files;
	}
	_Tt_string_list_ptr	&sessions() {
		return _sessions;
	}
	_Tt_string_list_ptr	&ops() {
		return _ops;
	}
	_Tt_int_rec_list_ptr	&opnums() {
		return _opnums;
	}
	_Tt_string_list_ptr	&objects() {
		return _objects;
	}
	_Tt_string_list_ptr	&otypes() {
		return _otypes;
	}
	_Tt_string_list_ptr	&senders() {
		return _senders;
	}
	_Tt_string_list_ptr	&handlers() {
		return _handlers;
	}
	_Tt_string_list_ptr	&sender_ptypes() {
		return _sender_ptypes;
	}
	_Tt_string_list_ptr	&handler_ptypes() {
		return _handler_ptypes;
	}
	_Tt_arg_list_ptr	&args() {
		return _args;
	}
	Tt_status		add_message_class(Tt_class mclass) {
		_classes |= (1<<mclass);
		return(TT_OK);
	}
	Tt_status		add_paradigm(Tt_address p) {
		_paradigms |= (1<<p);
		return(TT_OK);
	}
	Tt_status		add_scope(Tt_scope s) {
		_scopes |= (1<<s);
		return(TT_OK);
	}
	Tt_status		add_file(const _Tt_string &file) {
		add_field(file, _files);
		return(TT_OK);
	}
	Tt_status		del_file(const _Tt_string &file);
	Tt_status		add_session(const _Tt_string &s) {
		add_field(s, _sessions);
		return(TT_OK);
	}
	Tt_status		del_session(const _Tt_string &s);
	Tt_status		add_op(const _Tt_string &op) {
		add_field(op, _ops);
		return(TT_OK);
	}
	Tt_status		add_opnum(int o) {
		add_field(o, _opnums);
		return(TT_OK);
	}
	Tt_status		add_object(const _Tt_string &oid);
	Tt_status		add_otype(const _Tt_string &ot) {
		add_field(ot, _otypes);
		return(TT_OK);
	}
	Tt_status		add_sender(const _Tt_string &s) {
		add_field(s, _senders);
		return(TT_OK);
	}
	Tt_status		add_handler(const _Tt_string &h) {
		add_field(h, _handlers);
		return(TT_OK);
	}
	Tt_status		add_sender_ptype(const _Tt_string &s) {
		add_field(s, _sender_ptypes);
		return(TT_OK);
	}
	Tt_status		add_state(Tt_state s) {
		_states |= (1<<s);
		return(TT_OK);
	}
	Tt_status		add_handler_ptype(const _Tt_string &h) {
		add_field(h, _handler_ptypes);
		return(TT_OK);
	}
	Tt_status		add_observer_ptype(const _Tt_string &o);
	Tt_status		add_reliability(Tt_disposition r) {
		_reliabilities |= (1<<r);
		return(TT_OK);
	}
	Tt_status		add_arg(const _Tt_arg_ptr &arg) {
		_args->append(arg);
		return(TT_OK);
	}
	int			match(const _Tt_message_ptr &m);
	bool_t			xdr(XDR *xdrs);
	void			set_id(_Tt_string &sender);
	_Tt_string		&id();
	_Tt_procid_ptr		&procid() {
		return _procid;
	}
	_Tt_string		&sender();	
	int			is_registered() {
		return _flags&(1<<_TT_PATTERN_IS_REGISTERED);
	}
	void			set_registered() {
		_flags |= (1<<_TT_PATTERN_IS_REGISTERED);
	}
	void			clr_registered() {
		_flags &= ~(1<<_TT_PATTERN_IS_REGISTERED);
	}
	void			set_in_session() {
		_flags |= (1<<_TT_PATTERN_IN_SESSION);
	}
	void			clr_in_session() {
		_flags &= ~(1<<_TT_PATTERN_IN_SESSION);
	}
	int			in_session() {
		return(_flags&(1<<_TT_PATTERN_IN_SESSION));
	}
      private:
	_Tt_procid_ptr		_procid;
	_Tt_string		_pattern_id;
	void			add_field(int val,
					  _Tt_int_rec_list_ptr &vlist);
	void			add_field(const _Tt_string &val,
					  _Tt_string_list_ptr &vlist);
	int			match_field(_Tt_string &val,
					    _Tt_string_list_ptr &pvals,
					    int &tm, int trace_on,
					    const char *ts);
	int			match_field(int val,
					    _Tt_int_rec_list_ptr &pvals,
					    int &tm, int trace_on,
					    const char *ts);
	int			match_scopes(const _Tt_message_ptr &m,
					     int &tm, int trace_on);
	int			match_args(const _Tt_message_ptr &m,
					   int &tm, int trace_on);
	Tt_category		_category;
	int			_classes;
	int			_paradigms;
	int			_reliabilities;
	int			_scopes;
	int			_states;
	_Tt_int_rec_list_ptr	_opnums;
	_Tt_arg_list_ptr	_args;
	_Tt_string_list_ptr	_files;
	_Tt_string_list_ptr	_handler_ptypes;
	_Tt_string_list_ptr	_handlers;
	_Tt_string_list_ptr	_objects;
	_Tt_string_list_ptr	_observer_ptypes;
	_Tt_string_list_ptr	_ops;
	_Tt_string_list_ptr	_otypes;
	_Tt_string_list_ptr	_sender_ptypes;
	_Tt_string_list_ptr	_senders;
	_Tt_string_list_ptr	_sessions;
	int			_flags;
	friend class		_Tt_mp;
	friend class		_Tt_message;
};

bool_t tt_xdr_pattern(XDR *xdrs, _Tt_pattern_ptr *pat);
#endif				/* _MP_PATTERN_H */
