/*
 *
 * api_default.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include "mp/mp.h"
#include "dm/dm_path.h"
#include "api/c/tt_c.h"
#include "api/c/api_api.h"
#include "api/c/api_mp.h"


char           *
tt_default_ptype(void)
{
	return _tt_default_ptype();
}

Tt_status 
tt_default_ptype_set(const char *ptid)
{
	return _tt_default_ptype_set(ptid);
}

char           *
tt_default_file(void)
{
	return _tt_default_file();
}

Tt_status 
tt_default_file_set(const char *docid)
{
	return _tt_default_file_set(docid);
}



char           *
tt_default_session(void)
{
	return _tt_default_session();
}

Tt_status
tt_default_session_set(const char *sessid)
{
	return _tt_default_session_set(sessid);
}

char           *
tt_default_procid(void)
{
	return _tt_default_procid();
}

Tt_status
tt_default_procid_set(const char *procid)
{
	return _tt_default_procid_set(procid);
}


/* 
 * Return the default ptype for the current proc or NULL if none has been
 * declared. 
 */
char *
_tt_default_ptype(void)
{
	PTR_INITCHECK(char_ptr);
	return _tt_strdup(_tt_mp->default_c_procid()->default_ptype());
}

/* 
 * Sets the default ptype to ptid.
 */
Tt_status
_tt_default_ptype_set(const char * ptid)
{
	_Tt_string p = ptid;

	INITCHECK;

	_tt_mp->default_c_procid()->set_default_ptype(p);

	return TT_OK;
}

/* 
 * Returns the default file or NULL if none has been declared.
 */
char *
_tt_default_file(void)
{
	PTR_INITCHECK(char_ptr);
	return _tt_rel_path_dup(_tt_mp->default_c_procid()->default_file());
}


/* 
 * Sets the default file 
 */
Tt_status
_tt_default_file_set(const char *filepath)
{
	INITCHECK;
	if (TT_OK!=tt_ptr_error(filepath))
	  return TT_ERR_POINTER;
	_Tt_string abspath;
	_Tt_dm_status dmerr;
	dmerr = _tt_abs_path_of(filepath, abspath);
	switch (dmerr) {
	      case DM_OK:
		break;
	      default:
		return TT_ERR_FILE;
	}
	_tt_mp->default_c_procid()->set_default_file(abspath);
	return TT_OK;
}

/* 
 * Returns the id of the default session.
 */
char *
_tt_default_session()
{
	PTR_INITCHECK(char_ptr);

	return _tt_strdup(_tt_mp->default_c_procid()->default_session()->id());
}


/* 
 * Sets the id of the default session.
 */
Tt_status
_tt_default_session_set(const char *sessid)
{
	if (tt_is_err(tt_pointer_error((void *)sessid))) {
		return(tt_pointer_error((void *)sessid));
	}

	_Tt_procid_ptr		p;

	_tt_internal_init();

	p = _tt_mp->default_procid();
	if (p.is_null()) {
		// we haven't created a procid yet, just set sessid to
		// be the default initial session id.
		return(_tt_mp->initial_session->set_id((char *)sessid));
	}

	// change the default session for the current procid. 
	return(((_Tt_c_procid *)p.c_pointer())->set_default_session(sessid));
}


/* 
 * Returns the id of the default procid
 */
char *
_tt_default_procid()
{
	PTR_INITCHECK(char_ptr);

	return _tt_strdup(_tt_mp->default_procid()->id());
}


/* 
 * Sets the id of the default procid
 */
Tt_status
_tt_default_procid_set(const char *procid)
{
	if (tt_is_err(tt_pointer_error((void *)procid))) {
		return(tt_pointer_error((void *)procid));
	}
 
	return _tt_mp->set_default_procid(procid);
}
