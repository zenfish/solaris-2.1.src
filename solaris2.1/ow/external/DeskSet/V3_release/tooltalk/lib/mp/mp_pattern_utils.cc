/*
 *
 * mp_pattern_utils.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include <mp/mp_pattern.h>

_Tt_patlist::
_Tt_patlist()
{
}

_Tt_patlist::
~_Tt_patlist()
{
}

_Tt_patlist::
_Tt_patlist(_Tt_string o)
{
	_op = o;
}

_Tt_string
_tt_patlist_op(_Tt_object_ptr &o)
{
	return(((_Tt_patlist *)o.c_pointer())->op());
}

implement_list_of(_Tt_pattern)
implement_list_of(_Tt_patlist);
implement_table_of(_Tt_patlist);
