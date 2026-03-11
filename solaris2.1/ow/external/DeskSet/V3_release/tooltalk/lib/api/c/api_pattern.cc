/*
 *
 * api_pattern.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#include "mp/mp.h"
#include "dm/dm.h"
#include "dm/dm_oid.h"
#include "dm/dm_path.h"
#include "api/c/tt_c.h"
#include "api/c/api_api.h"
#include "api/c/api_mp.h"
#include "api/c/api_handle.h"

/* 
 * extern "C" { int _tt_x_pattern_match(Tt_pattern p, Tt_message m); }
 */

/***************************************************************************
  Patterns (FSpec A.9)
***************************************************************************/

Tt_status 
tt_pattern_arg_add(Tt_pattern p, Tt_mode n, const char *vtype,
		   const char *value)
{
	return _tt_pattern_arg_add(p, n, vtype, value);
}

Tt_status
tt_pattern_barg_add(Tt_pattern p, Tt_mode n, const char *vtype,
		    const unsigned char *val, int len)
{
	return _tt_pattern_barg_add(p, n, vtype, val, len);
}

Tt_status
tt_pattern_iarg_add(Tt_pattern p, Tt_mode n, const char *vtype,
		    int val)
{
	return _tt_pattern_iarg_add(p, n, vtype, val);
}

Tt_status
tt_pattern_callback_add(Tt_pattern p, Tt_message_callback f)
{
	return _tt_pattern_callback_add(p, f);
}

Tt_category 
tt_pattern_category(Tt_pattern p)
{
	return _tt_pattern_category(p);
}

Tt_status 
tt_pattern_category_set(Tt_pattern p, Tt_category c)
{
	return _tt_pattern_category_set(p, c);
}


Tt_status 
tt_pattern_class_add(Tt_pattern p, Tt_class c)
{
	return _tt_pattern_class_add(p, c);
}

Tt_pattern 
tt_pattern_create(void)
{
	return _tt_pattern_create();
}

Tt_status 
tt_pattern_destroy(Tt_pattern p)
{
	return _tt_pattern_destroy(p);
}

Tt_status 
tt_pattern_file_add(Tt_pattern p, const char *file)
{
	return _tt_pattern_file_add(p, file);
}

Tt_status 
tt_pattern_object_add(Tt_pattern p, const char *objid)
{
	return _tt_pattern_object_add(p, objid);
}

Tt_status 
tt_pattern_op_add(Tt_pattern p, const char *opname)
{
	return _tt_pattern_op_add(p, opname);
}

Tt_status 
tt_pattern_opnum_add(Tt_pattern p,int opnum)
{
	return _tt_pattern_opnum_add(p, opnum);
}

Tt_status 
tt_pattern_otype_add(Tt_pattern p, const char *otype)
{
	return _tt_pattern_otype_add(p, otype);
}

Tt_status 
tt_pattern_address_add(Tt_pattern p, Tt_address d)
{
	return _tt_pattern_address_add(p, d);
}

Tt_status 
tt_pattern_register(Tt_pattern p)
{
	return _tt_pattern_register(p);
}

Tt_status 
tt_pattern_unregister(Tt_pattern p)
{
	return _tt_pattern_unregister(p);
}

Tt_status 
tt_pattern_disposition_add(Tt_pattern p, Tt_disposition r)
{
	return _tt_pattern_disposition_add(p, r);
}

Tt_status 
tt_pattern_scope_add(Tt_pattern p, Tt_scope s)
{
	return _tt_pattern_scope_add(p, s);
}

Tt_status 
tt_pattern_sender_add(Tt_pattern p, const char *procid)
{
	return _tt_pattern_sender_add(p, procid);
}

Tt_status 
tt_pattern_sender_ptype_add(Tt_pattern p, const char *ptid)
{
	return _tt_pattern_sender_ptype_add(p, ptid);
}

Tt_status 
tt_pattern_session_add(Tt_pattern p, const char *sessid)
{
	return _tt_pattern_session_add(p, sessid);
}

Tt_status
tt_pattern_state_add(Tt_pattern p, Tt_state s)
{
	return _tt_pattern_state_add(p,s);
}

void           *
tt_pattern_user(Tt_pattern p, int key)
{
	return _tt_pattern_user(p, key);
}

Tt_status 
tt_pattern_user_set(Tt_pattern p, int key, void *v)
{
	return _tt_pattern_user_set(p, key, v);
}


Tt_status 
tt_ptype_declare(const char *ptid)
{
	return _tt_ptype_declare(ptid);
}


/* 
 * Creation, alteration, and destruction (FSpec A.9.1)
 */

/* 
 * Create a new pattern object and returns a handle for it; use this
 * handle in future calls to manipulate the pattern object.
 */
Tt_pattern
_tt_pattern_create(void)
{
	Tt_pattern result;
	_Tt_pattern_ptr pat;

	PTR_INITCHECK(Tt_pattern);

	pat = new _Tt_pattern();
	result = _tt_htab->lookup_phandle(pat);
	return result;
}

/* 
 * Destroys a pattern object. Destroying a pattern object implicitly
 * unregisters the pattern.
 */
Tt_status
_tt_pattern_destroy(Tt_pattern p)
{
	_Tt_pattern_ptr pat;
	Tt_status	status;

	INITCHECK;

	if (TT_OK!=tt_ptr_error(p))
	  return TT_ERR_POINTER;
	pat = _tt_htab->lookup_pat(p);
	if (pat.is_null()) {
		return TT_ERR_POINTER;
	}

	PCOMMIT;

	status = _tt_mp->default_c_procid()->del_pattern(pat->id());
	_tt_htab->clear(p);

	return status;
}


/* 
 * Registers the pattern constructed in the pattern object with the
 * message server, so that the process will start receiving messages that
 * match the pattern. Once a pattern is registered, no further changes
 * can be made in the pattern (except for the implicit changes performed
 * by joining files and sessions)
 */
Tt_status
_tt_pattern_register(Tt_pattern p)
{

	_Tt_pattern_ptr pat;
	Tt_status	st;

	INITCHECK;

	if (TT_OK!=tt_ptr_error(p))
	  return TT_ERR_POINTER;
	pat = _tt_htab->lookup_pat(p);

	if (pat.is_null()) {
		return TT_ERR_POINTER;
	} else {
		if (pat->is_registered()) {
			return TT_ERR_INVALID;
		}
		PCOMMIT;
		st = _tt_mp->default_c_procid()->add_pattern(pat);
		if (st == TT_OK) {
			pat->set_registered();
		}
		return st;
	}

}


/* 
 * Unregisters the pattern so that the process stops receiving messages
 * that match it.
 */
Tt_status
_tt_pattern_unregister(Tt_pattern p)
{

	_Tt_pattern_ptr pat;
	Tt_status	st;

	INITCHECK;

	if (TT_OK!=tt_ptr_error(p))
	   return TT_ERR_POINTER;
	pat = _tt_htab->lookup_pat(p);

	if (pat.is_null()) {
		return(TT_ERR_POINTER);
	} else {
		if (! pat->is_registered()) {
			return TT_OK;
		}
		PCOMMIT;
		st = _tt_mp->default_c_procid()->del_pattern(pat->id());
		if (st == TT_OK) {
			pat->clr_registered();
		}
		return st;
	}

}


/* 
 * Sets a callback on messages retrieved through pattern p
 */
Tt_status
_tt_pattern_callback_add(Tt_pattern p, Tt_message_callback f)
{
	if (! _tt_mp) {
		return(TT_ERR_NOMP);
	}

	if (tt_ptr_error(p)!=TT_OK) return TT_ERR_POINTER;
	_tt_htab->add_callback(p,f);
	return TT_OK;
}

void *
_tt_pattern_user(Tt_pattern p, int key)
{
	if (! _tt_mp) {
		return((void *)error_pointer(TT_ERR_NOMP));
	}

	if (TT_OK!=tt_ptr_error(p))
	   return error_pointer(TT_ERR_POINTER);
	return _tt_htab->fetch(p,key);
}


Tt_status
_tt_pattern_user_set(Tt_pattern p,int key, void *v)
{
	if (! _tt_mp) {
		return(TT_ERR_NOMP);
	}

	if (TT_OK!=tt_ptr_error(p))
	   return TT_ERR_POINTER;
	_tt_htab->store(p,key,v);
	return TT_OK;
}

/* 
 * Category (FSpec A.9.3)
 */

/* 
 * Returns the category of the pattern object associated with p.
 */
Tt_category
_tt_pattern_category(Tt_pattern p)
{
	_Tt_pattern_ptr pat;

	if (!_tt_mp) {
		return((Tt_category)error_pointer(TT_ERR_NOMP));
	}
	if (TT_OK!=tt_ptr_error(p))
	   return (Tt_category)error_int(TT_ERR_POINTER);
	pat = _tt_htab->lookup_pat(p);

	if (pat.is_null()) {
		return (Tt_category)error_pointer(TT_ERR_POINTER);
	} else {
		// _Tt_pattern::category seems not to exist.
		return pat->category();
	}
}


/* 
 * Sets the category of the pattern object associated with p.
 */
Tt_status
_tt_pattern_category_set(Tt_pattern p, Tt_category c)
{
	_Tt_pattern_ptr pat;

	if (!_tt_mp) {
		return(TT_ERR_NOMP);
	}
	if (TT_OK!=tt_ptr_error(p))
	   return TT_ERR_POINTER;
	pat = _tt_htab->lookup_pat(p);

	if (pat.is_null()) {
		return TT_ERR_POINTER;
	} else {
		return(pat->set_category(c));
	}
}


/* 
 * Pattern Attributes (FSpec A.9.4)
 */


/* 
 * Adds a new argument to a message object. vtype is the name of a valid
 * value type. Use NULL for values of mode out.
 */
Tt_status
_tt_pattern_arg_add(Tt_pattern p, Tt_mode n,
		    const char *vtype, const char *value)
{
	_Tt_pattern_ptr pat;
	_Tt_arg_ptr arg;

	if (!_tt_mp) {
		return(TT_ERR_NOMP);
	}
	if (tt_ptr_error(p)!=TT_OK) return TT_ERR_POINTER;
	pat = _tt_htab->lookup_pat(p);

	if (pat.is_null()) {
		return TT_ERR_POINTER;
	}

	arg = new _Tt_arg(n, vtype);
	// NULL arg value means leave value unset (which matches everything)
	if (value != (char *)0) {
		if (arg->type()=="int") {
			arg->set_data_int((int)value);
		} else {
			arg->set_data_string(value);
		}
	}
	return pat->add_arg(arg);
}

/* 
 * Adds a new opaque argument to a pattern.
 */
Tt_status
_tt_pattern_barg_add(Tt_pattern p, Tt_mode n, const char *vtype, 
		     const unsigned char *value, int len)
{
	_Tt_pattern_ptr pat;
	_Tt_arg_ptr arg;
	_Tt_string s(value, len);

	if (!_tt_mp) {
		return(TT_ERR_NOMP);
	}
	if (tt_ptr_error(p)!=TT_OK) return TT_ERR_POINTER;
	pat = _tt_htab->lookup_pat(p);

	if (pat.is_null()) {
		return TT_ERR_POINTER;
	}
	arg = new _Tt_arg(n, vtype);
	if (!s.is_null()) {
		arg->set_data_string(s);
	}
	return pat->add_arg(arg);
}

/* 
 * Adds a new integer argument to a pattern object. vtype is the name of
 * a valid value type. 
 */
Tt_status
_tt_pattern_iarg_add(Tt_pattern p, Tt_mode n, const char *vtype, 
		     int value)
{
	_Tt_pattern_ptr pat;
	_Tt_arg_ptr arg;

	if (tt_ptr_error(p)!=TT_OK) return TT_ERR_POINTER;
	pat = _tt_htab->lookup_pat(p);

	if (pat.is_null()) {
		return TT_ERR_POINTER;
	}
	arg = new _Tt_arg(n, vtype);
	arg->set_data_int(value);
	return pat->add_arg(arg);
}


Tt_status
_tt_pattern_class_add(Tt_pattern p, Tt_class c)
{
	_Tt_pattern_ptr pat;

	if (!_tt_mp) {
		return(TT_ERR_NOMP);
	}
	if (TT_OK!=tt_ptr_error(p))
	   return TT_ERR_POINTER;
	pat = _tt_htab->lookup_pat(p);

	if (pat.is_null()) {
		return(TT_ERR_POINTER);
	} else {
		return(pat->add_message_class(c));
	}

}

Tt_status
_tt_pattern_file_add(Tt_pattern p, const char *filepath)
{
	_Tt_pattern_ptr pat;

	if (!_tt_mp) {
		return(TT_ERR_NOMP);
	}
	if (TT_OK!=tt_ptr_error(p))
	   return TT_ERR_POINTER;
	pat = _tt_htab->lookup_pat(p);

	if (pat.is_null()) {
		return(TT_ERR_POINTER);
	}
	_Tt_string abspath;
	_Tt_dm_status dmerr;
	dmerr = _tt_abs_path_of(filepath, abspath);
	switch (dmerr) {
	      case DM_OK:
		break;
	      default:
		return TT_ERR_FILE;
	}
	return(pat->add_file(abspath));
}


Tt_status
_tt_pattern_object_add(Tt_pattern  p, const char * objid)
{
	_Tt_string	oid;
	_Tt_pattern_ptr pat;

	if (!_tt_mp) {
		return(TT_ERR_NOMP);
	}
	if (TT_OK!=tt_ptr_error(p))
	   return TT_ERR_POINTER;
	pat = _tt_htab->lookup_pat(p);

	if (pat.is_null()) {
		return(TT_ERR_POINTER);
	} else {
		oid = objid;
		return(pat->add_object(oid.unquote_nulls()));
	}
}

Tt_status
_tt_pattern_op_add(Tt_pattern p, const char *opname)
{
	_Tt_pattern_ptr pat;

	if (!_tt_mp) {
		return(TT_ERR_NOMP);
	}
	if (TT_OK!=tt_ptr_error(p))
	   return TT_ERR_POINTER;
	pat = _tt_htab->lookup_pat(p);

	if (pat.is_null()) {
		return(TT_ERR_POINTER);
	} else {
		return(pat->add_op(opname));
	}

}

Tt_status
_tt_pattern_opnum_add(Tt_pattern p, int opnum)
{

	_Tt_pattern_ptr pat;

	if (!_tt_mp) {
		return(TT_ERR_NOMP);
	}
	if (TT_OK!=tt_ptr_error(p))
	   return TT_ERR_POINTER;
	pat = _tt_htab->lookup_pat(p);

	if (pat.is_null()) {
		return(TT_ERR_POINTER);
	} else {
		return(pat->add_opnum(opnum));
	}

}

Tt_status
_tt_pattern_otype_add(Tt_pattern  p, const char * otype)
{

	_Tt_pattern_ptr pat;
	Tt_status rc;

	if (!_tt_mp) {
		return(TT_ERR_NOMP);
	}
	if (TT_OK!=tt_ptr_error(p))
	   return TT_ERR_POINTER;
	pat = _tt_htab->lookup_pat(p);

	if (pat.is_null()) {
		return(TT_ERR_POINTER);
	} else {
		if (TT_WRN_LAST < (rc = _tt_valid_otype(otype))) {
			return rc;
		}
		return(pat->add_otype(otype));
	}
}

Tt_status
_tt_pattern_address_add(Tt_pattern p, Tt_address d)
{

	_Tt_pattern_ptr pat;

	if (!_tt_mp) {
		return(TT_ERR_NOMP);
	}
	if (TT_OK!=tt_ptr_error(p))
	   return TT_ERR_POINTER;
	pat = _tt_htab->lookup_pat(p);

	if (pat.is_null()) {
		return(TT_ERR_POINTER);
	} else {
		return(pat->add_paradigm(d));
	}
}

Tt_status
_tt_pattern_disposition_add(Tt_pattern p,Tt_disposition r)
{

	_Tt_pattern_ptr pat;

	if (!_tt_mp) {
		return(TT_ERR_NOMP);
	}
	if (TT_OK!=tt_ptr_error(p))
	   return TT_ERR_POINTER;
	pat = _tt_htab->lookup_pat(p);

	if (pat.is_null()) {
		return(TT_ERR_POINTER);
	} else {
		return(pat->add_reliability(r));
	}
}


Tt_status
_tt_pattern_scope_add(Tt_pattern p, Tt_scope s)
{
	_Tt_pattern_ptr pat;

	if (!_tt_mp) {
		return(TT_ERR_NOMP);
	}
	if (TT_OK!=tt_ptr_error(p))
	   return TT_ERR_POINTER;
	pat = _tt_htab->lookup_pat(p);

	if (pat.is_null()) {
		return(TT_ERR_POINTER);
	} else {
		return(pat->add_scope(s));
	}

}


Tt_status
_tt_pattern_sender_add(Tt_pattern p, const char *procid)
{
	_Tt_pattern_ptr pat;
	
	if (!_tt_mp) {
		return(TT_ERR_NOMP);
	}
	if (TT_OK!=tt_ptr_error(p))
	   return TT_ERR_POINTER;
	pat = _tt_htab->lookup_pat(p);
	if (pat.is_null()) {
		return TT_ERR_POINTER;
	} else {
		return(pat->add_sender(procid));
	}
}



Tt_status
_tt_pattern_sender_ptype_add(Tt_pattern p, const char *ptid)
{

	_Tt_pattern_ptr pat;

	if (!_tt_mp) {
		return(TT_ERR_NOMP);
	}
	if (TT_OK!=tt_ptr_error(p))
	   return TT_ERR_POINTER;
	pat = _tt_htab->lookup_pat(p);

	if (pat.is_null()) {
		return(TT_ERR_POINTER);
	} else {
		return(pat->add_sender_ptype(ptid));
	}

}

Tt_status
_tt_pattern_session_add(Tt_pattern p, const char *sessid)
{

	_Tt_pattern_ptr pat;
	_Tt_session_ptr sptr;

	if (!_tt_mp) {
		return(TT_ERR_NOMP);
	}
	if (TT_OK!=tt_ptr_error(p)) {
		return TT_ERR_POINTER;
	}

	pat = _tt_htab->lookup_pat(p);

	if (pat.is_null()) {
		return(TT_ERR_POINTER);
	} else {
		if (! _tt_mp->find_session(sessid, sptr, 1)) {
			return TT_ERR_SESSION;
		}
		return(pat->add_session(sptr->id()));
	}
}


Tt_status
_tt_pattern_state_add(Tt_pattern p, Tt_state s)
{
	_Tt_pattern_ptr pat;

	if (!_tt_mp) {
		return(TT_ERR_NOMP);
	}
	if (TT_OK!=tt_ptr_error(p))
	   return TT_ERR_POINTER;
	pat = _tt_htab->lookup_pat(p);

	if (pat.is_null()) {
		return(TT_ERR_POINTER);
	} else {
		return(pat->add_state(s));
	}

}

/* 
 * --> Experimental function for PE internal dispatch. Not to be advertised
 * in the header files yet.
 */
/* 
 * int
 * _tt_x_pattern_match(Tt_pattern p, Tt_message m)
 * {
 * 	_Tt_message_ptr	msg;
 * 	_Tt_pattern_ptr pat;
 * 
 * 	if (tt_ptr_error(m) != TT_OK || tt_ptr_error(p) != TT_OK) {
 * 		return(0);
 * 	}
 * 	msg = _tt_htab->lookup_msg(m);
 * 	pat = _tt_htab->lookup_pat(p);
 * 	if (msg.is_null() || pat.is_null()) {
 * 		return(0);
 * 	}
 * 	return(pat->match(msg));
 * }
 */

/* 
 * Ptype functions (FSpec A.10)
 */


/* 
 * Used to declare a ptype for a process.
 */
Tt_status
_tt_ptype_declare(const char * ptid)
{
	Tt_status	status;

	INITCHECK;

	if (TT_OK!=tt_ptr_error(ptid))
	   return TT_ERR_POINTER;
	
	PCOMMIT;
	status = _tt_mp->default_c_procid()->declare_ptype(ptid);
	if (status < TT_WRN_LAST) {
		_tt_mp->default_c_procid()->set_default_ptype(ptid);
	}

	return status;
}
