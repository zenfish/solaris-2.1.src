/*
 *
 * mp_ce_attrs.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include <mp/mp_ce_attrs.h>

const char * _tt_ce_attr_string(_Tt_ce_attr x)
{
	switch (x) {
	      case _TYPE_NAME:
		return "TYPE_NAME";
	      case _TT_OP:
		return "TT_OP";
	      case _TT_ARG:
		return "TT_ARG";
	      case _TT_SCOPE:
		return "TT_SCOPE";
	      case _TT_MSET_SCOPE:
		return "TT_MSET_SCOPE";
	      case _TT_DISPOSITION:
		return "TT_DISPOSITION";
	      case _TT_MSET_DISPOSITION:
		return "TT_MSET_DISPOSITION";
	      case _TT_MSET_OPNUM:
		return "TT_MSET_OPNUM";
	      case _TT_OPNUM:
		return "TT_OPNUM";
	      case _TT_MSET_HANDLER_PTYPE:
		return "TT_MSET_HANDLER_PTYPE";
	      case _TT_HANDLER_PTYPE:
		return "TT_HANDLER_PTYPE";
	      case _TT_MSET_OTYPE:
		return "TT_MSET_OTYPE";
	      case _TT_OTYPE:
		return "TT_OTYPE";
	      case _TT_PARENT:
		return "TT_PARENT";
	      case _TT_OUT:
		return "TT_OUT";
	      case _TT_IN:
		return "TT_IN";
	      case _TT_INOUT:
		return "TT_INOUT";
	      case _TT_SESSION:
		return "TT_SESSION";
	      case _TT_FILE:
		return "TT_FILE";
	      case _TT_BOTH:
		return "TT_BOTH";
	      case _TT_FILE_IN_SESSION:
		return "TT_FILE_IN_SESSION";
	      case _TT_DISCARD:
		return "TT_DISCARD";
	      case _TT_QUEUE:
		return "TT_QUEUE";
	      case _TT_START:
		return "TT_START";
	      case _TT_CATEGORY:
		return "TT_CATEGORY";
	      case _TT_OBSERVE:
		return "TT_OBSERVE";
	      case _TT_HANDLE:
		return "TT_HANDLE";
	      case _TT_CLASS:
		return "TT_CLASS";
	      case _TT_REQUEST:
		return "TT_REQUEST";
	      case _TT_NOTICE:
		return "TT_NOTICE";
	      case _TT_TOOLTALK_TYPE:
		return "SUN_TOOLTALK_TYPE";
	      case _TT_TOOLTALK_PTYPE:
		return "SUN_TOOLTALK_PTYPE";
	      case _TT_TOOLTALK_OTYPE:
		return "SUN_TOOLTALK_OTYPE";
	      case _TT_TOOLTALK_SIGNATURE:
		return "SUN_TOOLTALK_SIGNATURE";
	      case _TT_CE_ATTR_LAST:
	      default:
		return "** Bad ce attr **";
	}
}
