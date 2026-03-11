/*
 *
 * tt_object.h
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#ifndef _TT_OBJECT_H
#define _TT_OBJECT_H
#include "util/tt_rpc_prologue.h"
#include <rpc/rpc.h>
#include "util/tt_rpc_epilogue.h"
#include "util/tt_ptr.h"
#include <stdio.h>

class _Tt_object: public _Tt_new {
      public:
	_Tt_object();
	virtual ~_Tt_object();
      public:
	include_ref_counts(_Tt_object);
};
typedef void (*_Tt_object_printfn)(FILE *fs, const _Tt_object *obj);
declare_ptr_to(_Tt_object)

#endif				/* _TT_OBJECT_H */
