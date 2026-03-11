/*
 *
 * mp_signature_utils.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include <mp/mp_signature.h>

_Tt_sigs_by_op::
_Tt_sigs_by_op()
{
}

_Tt_sigs_by_op::
~_Tt_sigs_by_op()
{
}

_Tt_sigs_by_op::
_Tt_sigs_by_op(_Tt_string o)
{
	_op = o;
}

_Tt_string
_tt_sigs_by_op_op(_Tt_object_ptr &o)
{
	return(((_Tt_sigs_by_op *)o.c_pointer())->op());
}

implement_list_of(_Tt_signature)
implement_list_of(_Tt_sigs_by_op)
implement_table_of(_Tt_sigs_by_op)
