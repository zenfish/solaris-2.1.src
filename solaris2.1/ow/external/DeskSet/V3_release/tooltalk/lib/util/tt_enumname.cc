/*
 *
 * tt_enumname.cc
 *
 * Implementations of _tt_enumname() functions for each enumeration type.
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

#include "util/tt_enumname.h"
     
/* following macro saves a lot of typing */
#if defined(__STDC__)
#define TTC(x) case x: return #x
#else
#define TTC(x) case x: return "x"
#endif

const char *
_tt_enumname(Tt_status x)
{
	switch(x) {
		TTC(TT_OK);
		TTC(TT_WRN_NOTFOUND);
		TTC(TT_WRN_STALE_OBJID);
		TTC(TT_WRN_STOPPED);
		TTC(TT_WRN_SAME_OBJID);
		TTC(TT_WRN_START_MESSAGE);
		TTC(TT_ERR_CLASS);
		TTC(TT_ERR_DBAVAIL);
		TTC(TT_ERR_DBEXIST);
		TTC(TT_ERR_FILE);
		TTC(TT_ERR_INVALID);
		TTC(TT_ERR_LTYPE);
		TTC(TT_ERR_MODE);
		TTC(TT_ERR_ACCESS);
		TTC(TT_ERR_NOMP);
		TTC(TT_ERR_NOTHANDLER);
		TTC(TT_ERR_NUM);
		TTC(TT_ERR_OBJID);
		TTC(TT_ERR_OP);
		TTC(TT_ERR_OTYPE);
		TTC(TT_ERR_ADDRESS);
		TTC(TT_ERR_PATH);
		TTC(TT_ERR_POINTER);
		TTC(TT_ERR_PROCID);
		TTC(TT_ERR_PROPLEN);
		TTC(TT_ERR_PROPNAME);
		TTC(TT_ERR_PTYPE);
		TTC(TT_ERR_DISPOSITION);
		TTC(TT_ERR_SCOPE);
		TTC(TT_ERR_SESSION);
		TTC(TT_ERR_VTYPE);
		TTC(TT_ERR_NO_VALUE);
		TTC(TT_ERR_INTERNAL);
		TTC(TT_ERR_READONLY);
		TTC(TT_ERR_NO_MATCH);
		TTC(TT_ERR_UNIMP);
		TTC(TT_ERR_OVERFLOW);
		TTC(TT_ERR_PTYPE_START);
		TTC(TT_ERR_CATEGORY);
  	      case TT_WRN_APPFIRST:
	      case TT_WRN_LAST:
  	      case TT_ERR_APPFIRST:
	      case TT_ERR_LAST:
	      case TT_STATUS_LAST:
	      default:
		return "**BAD Tt_status VALUE**";
	}
}



const char *
_tt_enumname(Tt_filter_action x) {
      switch (x) {
	      TTC(TT_FILTER_CONTINUE); 
	      TTC(TT_FILTER_STOP); 
	    case TT_FILTER_LAST:
	    default:
	      return "**BAD Tt_filter_action VALUE**";
      }
}

const char *
_tt_enumname(Tt_mode x) {
	switch (x) {
		TTC(TT_MODE_UNDEFINED);
		TTC(TT_IN);
		TTC(TT_OUT);
		TTC(TT_INOUT);
	      case TT_MODE_LAST:
	      default:
	      return "**BAD Tt_mode VALUE**";	
	}
}

const char *
_tt_enumname(Tt_scope x) {
	switch (x) {
		TTC(TT_SCOPE_NONE);
		TTC(TT_SESSION);
		TTC(TT_FILE);
		TTC(TT_BOTH);
		TTC(TT_FILE_IN_SESSION);
	      default:
		return "**BAD Tt_scope VALUE**";	
	}
}

const char *
_tt_enumname(Tt_class x) {
	switch (x) {
		TTC(TT_CLASS_UNDEFINED);
		TTC(TT_NOTICE);
		TTC(TT_REQUEST);
	      case TT_CLASS_LAST:
	      default:
		return "**BAD Tt_class VALUE**";
	}
}

const char *
_tt_enumname(Tt_category x) {
	switch (x) {
		TTC(TT_CATEGORY_UNDEFINED);
		TTC(TT_OBSERVE);
		TTC(TT_HANDLE);
	      case TT_CATEGORY_LAST:
	      default:
		return "**BAD Tt_category VALUE**";
	}
}

const char *
_tt_enumname(Tt_address x) {
	switch (x) {
		TTC(TT_PROCEDURE);
		TTC(TT_OBJECT);
		TTC(TT_HANDLER);
		TTC(TT_OTYPE);
	      case TT_ADDRESS_LAST:
	      default:
		return "**BAD Tt_address VALUE**";
	}
}

const char *
_tt_enumname(Tt_disposition x) {
	switch ((int)x) {
		/* 
		 * Flag bits, not enumerated values. Cast to int to avoid 
		 * warnings from cfront.
		 */
	      case (int)TT_DISCARD:
		return "TT_DISCARD";
	      case (int)TT_QUEUE:
		return "TT_QUEUE";
	      case (int)TT_START:
		return "TT_START";
	      case (int)TT_QUEUE+(int)TT_START:
		return "TT_QUEUE+TT_START";
	      default:
		return "**BAD Tt_disposition VALUE**";
	}
}

const char *
_tt_enumname(Tt_state x) {
	switch (x) {
		TTC(TT_CREATED);
		TTC(TT_SENT);
		TTC(TT_HANDLED);
		TTC(TT_FAILED);
		TTC(TT_QUEUED);
		TTC(TT_STARTED);
		TTC(TT_REJECTED);
	      case TT_STATE_LAST:
	      default:
		return "**BAD Tt_state VALUE**";
	}
}
