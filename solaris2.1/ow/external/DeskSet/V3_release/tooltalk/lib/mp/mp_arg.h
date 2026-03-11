/* -*-C++-*-
 * Tool Talk Message Passer (MP) - mp_arg.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * 
 * _Tt_arg is an object that represents an argument in a _Tt_message.
 * This object implements methods to do the XDR encoding and decoding of
 * value types (which may be user-defined). This module also implements
 * XDR encoding and decoding of _Tt_arg_list objects but this will
 * eventually be integrated into the list package.
 */

#ifndef _MP_ARG_H
#define _MP_ARG_H
#include <mp/mp_global.h>
#include <mp/mp_arg_utils.h>
#include <util/tt_rpc_prologue.h>
#include <rpc/rpc.h>
#include <util/tt_rpc_epilogue.h>

class _Tt_message;
class _Tt_arg : public _Tt_object {
      public:
	enum stored_data_type {UNSET,INT,STRING};
	_Tt_arg();
	_Tt_arg(_Tt_arg &a);
	_Tt_arg(_Tt_arg_ptr &p);
	_Tt_arg(_Tt_string &t);
	_Tt_arg(Tt_mode m, _Tt_string &type);
	virtual ~_Tt_arg();
	int			is_match(_Tt_arg_ptr &arg);
	Tt_status		set_data_int(int i);
	Tt_status		set_data_string(_Tt_string &s);
	Tt_status		set_mode(Tt_mode m) {
		_mode = m;
		return TT_OK;
	}
	Tt_status		set_type(_Tt_string &type) {
		_type = type;
		return TT_OK;
	}
	Tt_status		set_name(_Tt_string &name) {
		_name = name;
		return TT_OK;
	}
	Tt_mode			mode() const {
		return _mode;
	}
	_Tt_string		&type();
	_Tt_string		&original_type();
	_Tt_string		&matched_type();
	_Tt_string		&name() {
		return _name;
	}
	Tt_status		data_int(int &i);
	Tt_status		data_string(_Tt_string &s);
	void			print(FILE *fs = stdout) const;
	bool_t			xdr(XDR *xdrs);
	Tt_status		update_value(_Tt_arg_ptr &x);
      private:
	Tt_mode			_mode;
	_Tt_string		_type;	
	
	// The following differs from _type only in a message arg, and then
	// only if _type is "ALL".  In that case, the matching type from the
	// message is stored here, and returned as the value of
	// _Tt_arg::type() so the receiver sees the matching type.  Since
	// this attribute is only in message args, we ought to use
	// inheritance here and have _Tt_pattern_arg and _Tt_message_arg
	// derived from _Tt_arg. RFM 10/25/90.
	
	_Tt_string		_matched_type; 
	_Tt_string		_name;
	
	stored_data_type	_data_type;
	// Only one of the following two values will be set. This could
	// be a union, with _data_type as the discriminant, but it's
	// not worth the trouble.
	int			_data_int;
	_Tt_string		_data_string;
};
void _tt_arg_print(FILE *fs, const _Tt_object *obj);
bool_t tt_xdr_arg(XDR *xdrs, _Tt_arg_ptr *ptr);
bool_t tt_xdr_arg_list(XDR *xdrs, _Tt_arg_list_ptr *lptr);
#endif				/* _MP_ARG_H */
