/*
 *  Tool Talk Message Passer (MP) - mp_ptype.h
 *
 *  Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 *  Declaration of the _Tt_ptype class representing an in-memory process type
 *  definition.
 */

#ifndef _MP_PTYPE_H
#define _MP_PTYPE_H

#include <mp/mp_global.h>
#include <mp/mp_message_utils.h>
#include <mp/mp_procid_utils.h>
#include <mp/mp_signature_utils.h>
#include <util/tt_table.h>


/*
 * _Tt_ptype is an in-memory representation of a process type
 * definition in a ptype database.
 */

declare_list_of(_Tt_ptype_prop)

class _Tt_ptype_prop : public _Tt_object {
      public:
	_Tt_ptype_prop();
	_Tt_ptype_prop(_Tt_string name, _Tt_string value);
	virtual ~_Tt_ptype_prop();
	_Tt_string		name();
	_Tt_string		value();
	void			print(FILE *fs = stdout) const;
	void			pretty_print(FILE *fs = stdout) const;
	bool_t			xdr(XDR *xdrs);
      private:
	_Tt_string		_name;
	_Tt_string		_value;
};

class _Tt_ptype_ptr;
class _Tt_ptype : public _Tt_object {
      public:
	_Tt_ptype();
	virtual ~_Tt_ptype();
	_Tt_signature_list_ptr	&osigs();
	_Tt_signature_list_ptr	&hsigs();
	void			proc_replied();
	void			proc_started(_Tt_procid_ptr &pr);
	_Tt_string		ptid();
	int			getprop(_Tt_string propname,
					_Tt_string &value);
	Tt_status		start(_Tt_message_ptr &m);
	void			set_ptid(_Tt_string ptid);
	void			append_osigs(_Tt_signature_list_ptr &sigs);
	void			append_hsigs(_Tt_signature_list_ptr &sigs);
	void			append_osig(_Tt_signature_ptr sig);
	void			append_hsig(_Tt_signature_ptr sig);
	void			appendprop(_Tt_string name, _Tt_string value);
	void			print(FILE *fs = stdout) const;
	void			pretty_print(FILE *fs = stdout) const;
	int			check_semantics();
	bool_t			xdr(XDR *xdrs);
	pid_t			start_pid() const;
	int			launching() const;
	void			launch_failed();
	void			merge_with(_Tt_ptype_ptr &pt);
	void			*ce_entry;
      private:
	friend class  _Tt_typedb;
	Tt_status		launch(_Tt_message_ptr &m);
	int			_launching;
	pid_t			_start_pid;
	_Tt_string		_ptid;
	_Tt_ptype_prop_list_ptr	_props;
	_Tt_message_list_ptr	_queued_messages;
	_Tt_message_ptr		_startmsg;
	_Tt_signature_list_ptr	_osigs;
	_Tt_signature_list_ptr	_hsigs;
	_Tt_string		_token;
	_Tt_string		_fhint;
	_Tt_string		_start_a;
	_Tt_string		_start_s;
	_Tt_string		_display;
};

_Tt_string _tt_ptype_ptid(_Tt_object_ptr &o);
void _tt_otype_print(FILE *fs, const _Tt_object *obj);
#endif				/* _MP_PTYPE_H */
