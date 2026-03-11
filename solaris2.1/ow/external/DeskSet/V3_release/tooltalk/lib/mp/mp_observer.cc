/*
 *
 * mp_observer.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include <mp/mp_observer.h>


_Tt_observer::
_Tt_observer()
{
	_ptid = (char *)0;
	_reliability = TT_DISCARD;
	_opnum = -1;
}


_Tt_observer::
_Tt_observer(_Tt_string ptid, int opnum,
	     Tt_disposition reliability, Tt_scope s)
{
	_ptid = ptid;
	_reliability = reliability;
	_opnum = opnum;
	_scope = s;
}


_Tt_observer::
~_Tt_observer()
{
}





