/*
 *
 * tt_new_ptr.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#if !defined(_TT_NEW_PTR_H)
#define _TT_NEW_PTR_H
#include <generic.h>
#include <util/tt_new.h>
#include <util/tt_rpc_prologue.h>
#include <rpc/rpc.h>
#include <util/tt_rpc_epilogue.h>

class _Tt_new_ptr : public _Tt_new {
      protected:
	_Tt_new *sb;
      public:
	_Tt_new_ptr(_Tt_new *s);
	_Tt_new_ptr();
	_Tt_new_ptr(const _Tt_new_ptr &x);
	virtual ~_Tt_new_ptr() ;
	_Tt_new_ptr & operator=(const _Tt_new_ptr &x);
	_Tt_new_ptr & operator=(_Tt_new *x);
	bool_t	       xdr(XDR *xdrs,
			   _Tt_new_xdrfn xdrfn,
			   _Tt_new *(*make_new)());
};

#endif				// !_TT_NEW_PTR_H
