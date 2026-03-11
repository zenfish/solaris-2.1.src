/*
 *
 * api_session_prop.cc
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



char *
tt_session_prop(const char *sessid, const char *propname, int i)
{
	return _tt_session_prop(sessid, propname, i);
}

Tt_status
tt_session_prop_add(const char *sessid, const char *propname,
		     const char *value)
{
	return _tt_session_prop_add(sessid, propname, value);
}

int
tt_session_prop_count(const char *sessid, const char *propname)
{
	return _tt_session_prop_count(sessid, propname);
}

Tt_status
tt_session_prop_set(const char *sessid, const char *propname,
		     const char *value)
{
	return _tt_session_prop_set(sessid, propname, value);
}

Tt_status
tt_session_bprop(const char *sessid, const char *propname, int i,
		 unsigned char **value, int *length)
{
	return _tt_session_bprop(sessid, propname, i, value, length);
}

Tt_status
tt_session_bprop_add(const char *sessid, const char *propname,
		     const unsigned char *value, int length)
{
	return _tt_session_bprop_add(sessid, propname, value, length);
}

Tt_status
tt_session_bprop_set(const char *sessid, const char *propname,
		     const unsigned char *value, int length)
{
	return _tt_session_bprop_set(sessid, propname, value, length);
}

char *
tt_session_propname(const char *sessid, int n)
{
	return _tt_session_propname(sessid, n);
}

int
tt_session_propnames_count(const char *sessid)
{
	return _tt_session_propnames_count(sessid);
}


/*
 * return the character string value of the specified property on the session
 */
char *
_tt_session_prop(const char *sessid, const char *propname, int i)
{
	unsigned char *v;
	int junk;
	Tt_status rc;

	rc = _tt_session_bprop(sessid,propname,i, &v, &junk);
	if (rc==TT_OK) {
		return (char *)v;
	} else {
		return (char *)error_pointer(rc);
	}
}

/* 
 * Return the ith value of the specified property on the session
 */
Tt_status
_tt_session_bprop(const char *sessid, const char *propname,
		  int i, unsigned char **value,  int *length)
{
	_Tt_string val;
	Tt_status err;
	_Tt_session_ptr	d_session;

	INITCHECK;


	if (TT_OK!=tt_ptr_error(sessid)) {
		return TT_ERR_POINTER;
	}

	PCOMMIT;

	d_session = _tt_mp->default_c_procid()->default_session();
	if (!strcmp(sessid,(char *)(d_session->id()))) {
		err = d_session->c_getprop(propname, i, val);
		if (err != TT_OK) {
			return err;
		}
		if (val.len() == 0) {
			*value = (unsigned char *)tt_malloc(1);
			**value = '\0';
			*length = 0;
		} else {
			*length = val.len();
			*value = (unsigned char *)_tt_strdup(val, *length);
		}
		return TT_OK;
	} else {
		return TT_ERR_POINTER;
	}
}

/*
 * Add the character string value to the property for the session
 */
Tt_status
_tt_session_prop_add(const char *sessid, const char *propname,
		     const char *value)
{
	return _tt_session_bprop_add(sessid, propname,
				     (unsigned char *)value,
				     (char *)0==value?0:strlen(value));
}

/* 
 * Add the value to the property for the session
 */
Tt_status
_tt_session_bprop_add(const char *sessid, const char *propname,
		      unsigned const char *value, int length)
{
	_Tt_session_ptr			d_session;
	_Tt_string val(value, length);

	INITCHECK;

	if (TT_OK!=tt_ptr_error(sessid)) {
		return TT_ERR_POINTER;
	}

	PCOMMIT;

	d_session = _tt_mp->default_c_procid()->default_session();
	if (!strcmp(sessid, (char *)(d_session->id()))) {
		return d_session->c_addprop(propname, val);
	} else {
		return TT_ERR_POINTER;
	}
}

/* 
 * Return the number of values for the property on the session
 */
int
_tt_session_prop_count(const char *sessid, const char *propname)
{
	int cnt;
	Tt_status err;
	_Tt_session_ptr			d_session;

	INT_INITCHECK;

	if (TT_OK!=tt_ptr_error(sessid)) {
		return TT_ERR_POINTER;
	}

	PCOMMIT;

	d_session = _tt_mp->default_c_procid()->default_session();
	if (!strcmp(sessid,(char *)(d_session->id()))) {
		err = d_session->c_propcount(propname, cnt);
		if (err != TT_OK) {
			return error_int(err);
		} else {
			return cnt;
		}
	} else {
		return error_int(TT_ERR_POINTER);
	}
}


/*
 * Replace all the values of the property of the session with the
 * supplied character string value
 */
Tt_status
_tt_session_prop_set(const char *sessid, const char *propname,
		     const char *value)
{
	return _tt_session_bprop_set(sessid, propname,
				     (unsigned char *)value,
				     (char *)0==value?0:strlen(value));
}

/* 
 * Replace all of the values of the property of the session
 */
Tt_status
_tt_session_bprop_set(const char *sessid, const char *propname,
		      unsigned const char *value, int length)
{
	_Tt_string			val(value, length);
	_Tt_session_ptr			d_session;

	INITCHECK;

	if (TT_OK!=tt_ptr_error(sessid)) {
		return TT_ERR_POINTER;
	}

	PCOMMIT;

	d_session = _tt_mp->default_c_procid()->default_session();
	if (!strcmp(sessid,(char *)(d_session->id()))) {
		return(d_session->c_setprop(propname, val));
	} else {
		return TT_ERR_POINTER;
	}
}

/* 
 * Return the nth propname of the session
 */
char *
_tt_session_propname(const char *sessid, int n)
{
	_Tt_string			prop;
	Tt_status			err;
	_Tt_session_ptr			d_session;

	PTR_INITCHECK(char_ptr);

	if (TT_OK!=tt_ptr_error(sessid)) {
		return (char *)error_pointer(TT_ERR_POINTER);
	}

	PTR_PCOMMIT(char_ptr);

	d_session = _tt_mp->default_c_procid()->default_session();
	if (!strcmp(sessid,(char *)(d_session->id()))) {
		err =  d_session->c_propname(n, prop);
		if (err != TT_OK) {
			return (char *)error_pointer(err);
		}
		return _tt_strdup(prop);
	} else {
		return (char *)error_pointer(TT_ERR_POINTER);
	}
}

/* 
 * Return the number of properties on the session
 */
int
_tt_session_propnames_count(const char *sessid)
{
	int				cnt;
	Tt_status			err;
	_Tt_session_ptr			d_session;

	INT_INITCHECK;

	if (TT_OK!=tt_ptr_error(sessid)) {
		return error_int(TT_ERR_POINTER);
	}

	PCOMMIT;

	d_session = _tt_mp->default_c_procid()->default_session();
	if (!strcmp(sessid,(char *)(d_session->id()))) {
		err = d_session->c_propnames_count(cnt);
		if (err != TT_OK) {
			return error_int(err);
		} else {
			return cnt;
		}
	} else {
		return error_int(TT_ERR_POINTER);
	}
}
