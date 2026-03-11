/*-*-C++-*-
 *
 * tt_new.h - defines the new and delete operators for all TT classes
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 */

#if !defined(_NEW_H)
#define _NEW_H

#if defined(SYSV)
#include <malloc.h>
#include <sys/types.h>
#else
#include <sys/stdtypes.h>  /* for size_t definition */
#endif /* SYSV */
#include <malloc.h>
#include <util/tt_rpc_prologue.h>
#include <rpc/rpc.h>
#include <util/tt_rpc_epilogue.h>

class _Tt_allocated {
      public:
	void		*operator new(size_t s);
	void		operator  delete(void *p);
};

class _Tt_new : public _Tt_allocated {
      public:
	_Tt_new();
	virtual ~_Tt_new();
	bool_t		xdr(XDR *xdrs);
	int	_refcount_;
};

typedef bool_t (*_Tt_new_xdrfn)(XDR *xdrs, _Tt_new *obj);
#endif




