/*
 * Tool Talk Message Passer (MP) - mp_signature.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * Declaration of the _Tt_signature & _Tt_signature_list classes.
 */

#ifndef _MP_SIGNATURE_H
#define _MP_SIGNATURE_H
#include <mp/mp_global.h>
#include <mp/mp_arg_utils.h>
#include <mp/mp_signature_utils.h>
/*
 * _Tt_signature is used to represent the signature of a method or
 * procedure. 
 */



class _Tt_signature : public _Tt_object {
      public:
	_Tt_signature();
	_Tt_signature(_Tt_signature_ptr sig);
	virtual ~_Tt_signature();
	Tt_scope		scope() const;
	_Tt_arg_list_ptr	&args();
	Tt_class		message_class() const;
	Tt_category		category() const;
	_Tt_string		op();
	int			opnum() const;
	Tt_disposition		reliability() const;
	_Tt_string		ptid();

	/* only relevant for otype signatures */
	_Tt_string		otid();
	_Tt_string		super_otid();

	void			set_scope(Tt_scope scope);
	void			set_args(_Tt_arg_list_ptr &args);
	void			set_message_class(Tt_class mclass);
	void			set_pattern_category(Tt_category kind);
	void			set_op(_Tt_string op);
	void			set_opnum(int opnum);
	void			set_reliability(Tt_disposition r);
	void			set_ptid(_Tt_string ptid);
	void			set_otid(_Tt_string otid);
	void			set_super_otid(_Tt_string otid);
	int			match(Tt_scope s, Tt_class c,
				      _Tt_string op,
				      _Tt_arg_list_ptr &args,
				      _Tt_string otype);
	int			match(_Tt_signature_ptr s);
	int			match_op_args(_Tt_string op,
					      _Tt_arg_list_ptr args);
	int			match_op_args(_Tt_signature_ptr s);
	void			append_arg(_Tt_arg_ptr &arg);
	void			print(FILE *fs = stdout) const;
	void			pretty_print(FILE *fs = stdout) const;
	bool_t			xdr(XDR *xdrs);
	int			is_equal(_Tt_signature_ptr &st);
	void			*ce_entry;
      private:
	friend class _Tt_typedb;
	_Tt_string		_mangled_args;
	Tt_scope		_scope;
	_Tt_arg_list_ptr	_args;
	Tt_class		_message_class;
	Tt_category		_pattern_category;
	_Tt_string		_op;
	Tt_disposition		_reliability;
	int			_opnum;
	_Tt_string		_ptid;
	_Tt_string		_otid;
	_Tt_string		_super_otid;
};


#endif				/* _MP_SIGNATURE_H */
