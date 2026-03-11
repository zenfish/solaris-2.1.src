/*
 *
 * api_mp_oi.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * Functions for changing mp objects like procids, oids, etc. to and from
 * character strings, for presentation at the API level
 */

#include "mp/mp.h"

//
// output procid as string
//
_Tt_string _Tt_c_procid::
api_out()
{
	return id();
}


Tt_status _Tt_c_procid::
api_in(_Tt_string &id)
{
	_id = id;
	return(TT_OK);
}
