/*
 *
 * tt_new_ptr.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include "util/tt_new_ptr.h"
#include <stdio.h>
#include <stdlib.h>
     
_Tt_new_ptr::
~_Tt_new_ptr()
{
	if (sb && !--sb->_refcount_) {
		delete sb;
	}
}

_Tt_new_ptr::
_Tt_new_ptr (_Tt_new *s)
{
     sb = (_Tt_new *)s;
     if (sb) {
	sb->_refcount_++;
     }
}

_Tt_new_ptr::
_Tt_new_ptr ()
{
	sb = (_Tt_new *)0;
}

_Tt_new_ptr::
_Tt_new_ptr (const _Tt_new_ptr &x)
{
       sb = x.sb;
       if (sb) {
		sb->_refcount_++;
	}
}

_Tt_new_ptr& _Tt_new_ptr::
operator=(const _Tt_new_ptr &x)
{
	/* be sure to increment before decrement in case argument is only
	 * pointer.
	 */
	if (x.sb) {
		x.sb->_refcount_++;
	}
	if (sb && 0==--sb->_refcount_) {
		delete sb;
	}

	sb = x.sb;

	return *this;
}

_Tt_new_ptr& _Tt_new_ptr::
operator=(_Tt_new *x)
{
	if (x) {
		x->_refcount_++;
	}
	if (sb && 0==--sb->_refcount_) {
		delete sb;
	}
	sb = x;
	return *this;
}


bool_t _Tt_new_ptr::
xdr(XDR *xdrs, _Tt_new_xdrfn xdrfn,  _Tt_new *(*make_new)())
{
	int		isnull;

	if (xdrs->x_op == XDR_ENCODE) {
		isnull = (sb == (_Tt_new *)0);
	}
	if (! xdr_int(xdrs, &isnull)) {
		return(0);
	}
	if (!isnull) {
		if (xdrs->x_op == XDR_DECODE) {
			if (sb == (_Tt_new *)0) {
				sb = (*make_new)();
				sb->_refcount_++;
			}
		}
		return((*xdrfn)(xdrs, sb));
	} else {
                if (sb && !--sb->_refcount_) {
			delete sb;
		}
                sb = (_Tt_new *)0;
		return(1);
	}
}
