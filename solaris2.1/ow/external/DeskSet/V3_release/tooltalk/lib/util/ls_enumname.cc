/*
 *
 * ls_enumname.cc
 *
 * Implementations of _ls_enumname() functions for each enumeration type.
 *
 * A "switch" statement is used for each function.  This is somewhat
 * harder to type than an array declaration or a chain of conditionals,
 * but it has the advantage that if the enums are reordered no change 
 * need be made here; also, cfront warns if there are fewer cases in 
 * a switch on an enum variable than there are elements in the enum;
 * therefore, we'll get a warning if we add a enum element but forget
 * to update this code.
 * 
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#if defined(LINK_MANAGER)

#include "util/tt_enumname.h"
#include "util/ls_enumname.h"
     
/* following macro saves a lot of typing */
/* following macro saves a lot of typing */
#if defined(__STDC__)
#define TTC(x) case x: return #x
#else
#define TTC(x) case x: return "x"
#endif

char *
_ls_enumname(Ls_status x)
{
	if (    (x > LS_OK) && (x < TT_WRN_APPFIRST)
	     || (x > TT_WRN_LAST) && (x < TT_ERR_APPFIRST))
	{
		return _tt_enumname((Tt_status)x);
	}
	switch(x) {
		TTC(LS_OK);
		TTC(LS_WRN_STOPPED);
		TTC(LS_WRN_APPFIRST);
		TTC(LS_ERR);
		TTC(LS_ERR_INVALID);
		TTC(LS_ERR_DB);
		TTC(LS_ERR_MSG);
		TTC(LS_ERR_HANDLE);
		TTC(LS_ERR_INIT);
		TTC(LS_ERR_UNIMP);
		TTC(LS_ERR_INTERNAL);
		TTC(LS_ERR_APPFIRST);
		TTC(LS_ERR_LAST);
		TTC(LS_STATUS_LAST);
	      default:
		return "**BAD Ls_status VALUE**";
	}
}

#else
// file with no symbols confuses some utilities.
int _Tt_ls_enumname_here;
#endif
