/*
 *
 * api_spec.cc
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

static Tt_status _tt_nodeid_to_node(const char *, _Tt_node_ptr &);
static Tt_status _tt_node_to_nodeid(_Tt_node_ptr &, _Tt_string &);

/************************************************************************
* Node Functions (FSpec A.7)						*
************************************************************************/

Tt_status 
tt_spec_bprop(const char *nodeid, const char *propname, int i,
	      unsigned char **value, int *length)
{
	return _tt_spec_bprop(nodeid, propname, i, value, length);
}

Tt_status 
tt_spec_bprop_add(const char *nodeid, const char *propname,
		  const unsigned char *value, int length)
{
	return _tt_spec_bprop_add(nodeid, propname, value, length);
}

Tt_status 
tt_spec_bprop_set(const char *nodeid, const char *propname,
		  const unsigned char *value, int length)
{
	return _tt_spec_bprop_set(nodeid, propname, value, length);
}

char           *
tt_spec_create(const char *filepath)
{
	return _tt_spec_create(filepath);
}

Tt_status 
tt_spec_destroy(const char *nodeid)
{
	return _tt_spec_destroy(nodeid);
}

char           *
tt_spec_file(const char *nodeid)
{
	return _tt_spec_file(nodeid);
}

char           *
tt_spec_move(const char *nodeid, const char *newfilepath)
{
	return _tt_spec_move(nodeid, newfilepath);
}

Tt_status
tt_spec_type_set(const char * nodeid, const char * otid)
{
	return _tt_spec_type_set(nodeid, otid);
}

char *
tt_spec_type(const char * nodeid)
{
	return _tt_spec_type(nodeid);
}

char           *
tt_spec_prop(const char *nodeid, const char *propname, int i)
{
	return _tt_spec_prop(nodeid, propname, i);
}

Tt_status 
tt_spec_prop_add(const char *nodeid, const char *propname, const char *value)
{
	return _tt_spec_prop_add(nodeid, propname, value);
}

int 
tt_spec_prop_count(const char *nodeid, const char *propname)
{
	return _tt_spec_prop_count(nodeid, propname);
}

Tt_status 
tt_spec_prop_set(const char *nodeid, const char *propname, const char *value)
{
	return _tt_spec_prop_set(nodeid, propname, value);
}

char           *
tt_spec_propname(const char *nodeid, int n)
{
	return _tt_spec_propname(nodeid, n);
}

int 
tt_spec_propnames_count(const char *nodeid)
{
	return _tt_spec_propnames_count(nodeid);
}

Tt_status 
tt_spec_write(const char *nodeid)
{
	return _tt_spec_write(nodeid);
}


int 
tt_objid_equal(const char *nodeid1, const char *nodeid2)
{
	return _tt_objid_equal(nodeid1, nodeid2);
}

char           *
tt_objid_objkey(const char *nodeid)
{
	return _tt_objid_objkey(nodeid);
}


Tt_status
_tt_spec_bprop(const char * nodeid, const char * propname, int i,
	       unsigned char ** value, int * length)
{
	Tt_status rc;
	_Tt_mp_status err;
	_Tt_node_ptr node_ptr;
	_Tt_string bvalue;

	INITCHECK;
	PROPNAME_CHECK(propname);

	if (TT_WRN_LAST < (rc = _tt_nodeid_to_node(nodeid, node_ptr))) {
		return rc;
	}
	err = node_ptr->get_propval(propname, i, bvalue);
	switch (err) {
	      case _MP_OK:
	      case _MP_STALE_NODEID:
		break;
	      default:
		//HACK: error codes not broken out.
		//Currently the _Tt_node method returns _MP_ERR on everything,
		//even the simple case where the property name doesn't
		//exist. So we assume things are generally OK and just
		//return a null property value.
		*length = 0;
		*value = 0;
		return rc;
	}
	*length = bvalue.len();
	*value = (unsigned char *)_tt_strdup(bvalue, *length);
	return rc;
}


Tt_status
_tt_spec_bprop_add(const char * nodeid, const char * propname,
		   unsigned const char * value, int length)
{
	Tt_status rc;
	_Tt_mp_status err;
	_Tt_node_ptr node_ptr;
	_Tt_string bvalue(value, length);

	INITCHECK;
	PROPNAME_CHECK(propname);

	if (TT_WRN_LAST < (rc = _tt_nodeid_to_node(nodeid, node_ptr))) {
		return rc;
	}
	err = node_ptr->add_propval(propname, bvalue);
	switch (err) {
	      case _MP_OK:
	      case _MP_STALE_NODEID:
		break;
	      default:
		return TT_ERR_INTERNAL;	// HACK: need to break out codes
	}
	return rc;
}




Tt_status
_tt_spec_bprop_set(const char * nodeid, const char * propname,
		   unsigned const char * value, int length)
{
	Tt_status rc;
	_Tt_mp_status err;
	_Tt_node_ptr node_ptr;
	_Tt_string bvalue(value, length);

	INITCHECK;
	PROPNAME_CHECK(propname);

	if (TT_WRN_LAST < (rc = _tt_nodeid_to_node(nodeid, node_ptr))) {
		return rc;
	}
	if (value == (unsigned char *)0) {
		err = node_ptr->set_propval(propname, (_Tt_string)0);
	} else {
		err = node_ptr->set_propval(propname, bvalue);
	}
	switch (err) {
	      case _MP_OK:
	      case _MP_STALE_NODEID:
		break;
	      default:
		return TT_ERR_INTERNAL;	// HACK: need to break out codes
	}
	return rc;
}


char *
_tt_spec_create(const char * filepath)
{
	Tt_status	rc;
	_Tt_mp_status	err;
	_Tt_node_ptr	node_ptr = new _Tt_node();
	_Tt_string	nodeid;

	PTR_INITCHECK(char_ptr);

	if (TT_OK!=tt_ptr_error(filepath))
	  return (char *)error_pointer(TT_ERR_PATH);
	_Tt_string abspath;
	_Tt_dm_status dmerr;
	dmerr = _tt_abs_path_of(filepath, abspath);
	switch (dmerr) {
	      case DM_OK:
		break;
	      default:
		return (char *)error_pointer(TT_ERR_FILE);
	}
	err = node_ptr->create(abspath);
	switch (err) {
	      case _MP_OK:
		break;
	      default:
		return (char *)error_pointer(TT_ERR_PATH); // HACK
	}
	
	if (TT_OK != (rc = _tt_node_to_nodeid(node_ptr, nodeid))) {
		return (char *)error_pointer(rc);
	}

	return _tt_strdup(nodeid);
}



Tt_status
_tt_spec_destroy(const char * nodeid)
{
	Tt_status	rc;
	_Tt_mp_status err;
	_Tt_node_ptr node_ptr;

	INITCHECK;

	if (TT_WRN_LAST < (rc = _tt_nodeid_to_node(nodeid, node_ptr))) {
		return rc;
	}
	err = node_ptr->destroy();
	switch (err) {
	      case _MP_OK:
	      case _MP_STALE_NODEID:
		break;
	      case _MP_NO_NODE:
		return TT_ERR_OBJID;
	      case _MP_ERR:
	      case _MP_ERR_DBOPEN:
		return TT_ERR_DBAVAIL;
	      default:
		return TT_ERR_INTERNAL;
	}
	return TT_OK;
}



char *
_tt_spec_file(const char * nodeid)
{
	Tt_status	rc;
	_Tt_mp_status	err;
	_Tt_node_ptr	node_ptr;
	_Tt_string	abspath;

	PTR_INITCHECK(char_ptr);

	if (TT_WRN_LAST < (rc = _tt_nodeid_to_node(nodeid, node_ptr))) {
		return (char *)error_pointer(rc);
	}
	err = node_ptr->path(abspath);
	switch (err) {
	      case _MP_OK:
	      case _MP_STALE_NODEID:
		break;
	      default:
		return (char *)error_pointer(TT_ERR_INTERNAL); // HACK
	}
	return _tt_rel_path_dup(abspath);
}

char *
_tt_spec_move(const char * nodeid, const char * newfilepath)
{
	Tt_status	rc;
	_Tt_mp_status	err;
	_Tt_node_ptr	node_ptr;
	_Tt_string	new_nodeid;

	PTR_INITCHECK(char_ptr);

	if (TT_WRN_LAST < (rc = _tt_nodeid_to_node(nodeid, node_ptr))) {
		return (char *)error_pointer(rc);
	}
	
	_Tt_string abspath;
	_Tt_dm_status dmerr;
	dmerr = _tt_abs_path_of(newfilepath, abspath);
	switch (dmerr) {
	      case DM_OK:
		break;
	      default:
		return (char *)error_pointer(TT_ERR_FILE);
	}
	err = node_ptr->move(abspath, new_nodeid);
	switch (err) {
	      case _MP_OK:
	      case _MP_STALE_NODEID:	// Sorry, can't tell caller
		break;
	      case _MP_ERR_ACCESS:
		return (char *)error_pointer(TT_ERR_ACCESS);
	      default:
		return (char *)error_pointer(TT_ERR_INTERNAL); // HACK
	}
	if (new_nodeid == nodeid) {
		return (char *)error_pointer(TT_WRN_SAME_OBJID);
	}
	return _tt_strdup(new_nodeid.quote_nulls());
}


Tt_status
_tt_spec_type_set(const char * nodeid, const char * otid)
{
	Tt_status	rc;
	_Tt_node_ptr	node_ptr;

	INITCHECK;

	if (TT_WRN_LAST < (rc = _tt_nodeid_to_node(nodeid, node_ptr))) {
		return rc;
	}
	if (TT_WRN_LAST < (rc = _tt_valid_otype(otid))) {
		return rc;
	}
	return (Tt_status)node_ptr->set_type(otid);
}

char *
_tt_spec_type(const char * nodeid)
{
	Tt_status	rc;
	_Tt_mp_status err;
	_Tt_node_ptr node_ptr;
	_Tt_string type;

	PTR_INITCHECK(char_ptr);

	if (TT_WRN_LAST < (rc = _tt_nodeid_to_node(nodeid, node_ptr))) {
		return (char *)error_pointer(rc);
	}
	err = node_ptr->get_type(type);
	switch (err) {
	      case _MP_OK:
	      case _MP_STALE_NODEID:
		break;
	      default:
		return (char *)error_pointer(TT_ERR_INTERNAL); // HACK
	}	
	return _tt_strdup(type);
}



char *
_tt_spec_prop(const char * nodeid, const char * propname, int i)
{
	Tt_status err;
	unsigned char *value;
	int len;

	PTR_INITCHECK(char_ptr);
	PTR_PROPNAME_CHECK(propname, char_ptr);

	err = _tt_spec_bprop(nodeid, propname, i, &value, &len);
	switch (err) {
	      case TT_OK:
	      case TT_WRN_STALE_OBJID:
		break;
	      default:
		return (char *)error_pointer(err);
	}	
	return (char *)value;
}



Tt_status
_tt_spec_prop_add(const char * nodeid, const char * propname, const char * value)
{
	INITCHECK;
	PROPNAME_CHECK(propname);

	return _tt_spec_bprop_add(nodeid, propname, (unsigned char *)value,
				  (char *)0==value?0:strlen(value));
}




int
_tt_spec_prop_count(const char * nodeid, const char * propname)
{
	Tt_status	rc;
	_Tt_mp_status err;
	_Tt_node_ptr node_ptr;
	int cnt;
	
	INT_INITCHECK;
	PROPNAME_CHECK(propname);

	if (TT_WRN_LAST < (rc = _tt_nodeid_to_node(nodeid, node_ptr))) {
		return rc;
	}
	
	err = node_ptr->prop_count(propname, cnt);
	switch (err) {
	      case _MP_OK:
	      case _MP_STALE_NODEID:
		break;
	      default:
		return error_int(TT_ERR_INTERNAL); // HACK
	}
	
	return cnt;
}



Tt_status
_tt_spec_prop_set(const char * nodeid, const char * propname, const char * value)
{
	INITCHECK;
	PROPNAME_CHECK(propname);

	return _tt_spec_bprop_set(nodeid, propname, (unsigned char *)value,
				  (char *)0==value?0:strlen(value));
}




char *
_tt_spec_propname(const char * nodeid, int  n)
{
	Tt_status rc;
	_Tt_mp_status err;
	_Tt_node_ptr node_ptr;
	_Tt_string propname;

	PTR_INITCHECK(char_ptr);

	if (TT_WRN_LAST < (rc = _tt_nodeid_to_node(nodeid, node_ptr))) {
		return (char *)error_pointer(rc);
	}
	err = node_ptr->get_propname(n, propname);
	switch (err) {
	      case _MP_OK:
	      case _MP_STALE_NODEID:
		break;
	      default:
		return (char *)error_pointer(TT_ERR_INTERNAL); // HACK
	}
	return _tt_strdup(propname);
}

int
_tt_spec_propnames_count(const char * nodeid)
{
	Tt_status rc;
	_Tt_mp_status err;
	_Tt_node_ptr node_ptr;
	int cnt;

	INT_INITCHECK;

	if (TT_WRN_LAST < (rc = _tt_nodeid_to_node(nodeid, node_ptr))) {
		return rc;
	}
	err = node_ptr->propnames_count(cnt);
	switch (err) {
	      case _MP_OK:
	      case _MP_STALE_NODEID:
		break;
	      default:
		return error_int(TT_ERR_INTERNAL); // HACK
	}

	return cnt;
}



Tt_status
_tt_spec_write(const char * nodeid)
{
	Tt_status rc;
	_Tt_mp_status err;
	_Tt_node_ptr node_ptr;

	INITCHECK;

	if (TT_WRN_LAST < (rc = _tt_nodeid_to_node(nodeid, node_ptr))) {
		return rc;
	}

	err = node_ptr->close();
	switch (err) {
	      case _MP_OK:
	      case _MP_STALE_NODEID:
		break;
	      case _MP_ERR_TYPE:
		return TT_ERR_OTYPE;
	      case _MP_ERR_DB:
		return TT_ERR_DBAVAIL;
	      case _MP_ERR_ACCESS:
		return TT_ERR_READONLY; // XXX why not TT_ERR_ACCESS?
	      default:
		return TT_ERR_INTERNAL;
	}

	return rc;
}


int
_tt_objid_equal(const char *nodeid1, const char *nodeid2)
{
	Tt_status	tterr;
	_Tt_node_ptr	node1, node2;
	_Tt_key		*n1_key;

	INT_INITCHECK;

	if (TT_WRN_LAST < (tterr = _tt_nodeid_to_node(nodeid1, node1))) {
		return tt_error_int(tterr);
	}
	if (TT_WRN_LAST < (tterr = _tt_nodeid_to_node(nodeid2, node2))) {
		return tt_error_int(tterr);
	}
	n1_key = (node1->key()).c_pointer();
	return *n1_key == *(node2->key());
}

char *
_tt_objid_objkey(const char *nodeid)
{
	_Tt_oid		oid;
	_Tt_key_ptr	oidkey;
	_Tt_string	oidkeystring;

	if (oid.open(nodeid) != DM_OK) {
		return (char *)error_pointer(TT_ERR_OBJID);
	}
	oidkey = oid.key();
	oidkeystring = (_Tt_string)(*oidkey);
	return  _tt_strdup(oidkeystring);
}



/*
 * Following service functions take care of changing from externally
 * visible nodeids to internal node structure pointers and back.
 * This isn't really the right place for it, since the external
 * form is not specific to the C api, but it's not clear where
 * the code should really be; it doesn't really belong to 
 * _Tt_node either.
 */

static Tt_status
_tt_nodeid_to_node(const char *nodeid, _Tt_node_ptr &node_ptr)
{
	_Tt_string n;

	INITCHECK;

	if (TT_OK!=tt_ptr_error(nodeid))
	  return TT_ERR_POINTER;
	n = nodeid;
	switch (_tt_mp_node(n.unquote_nulls(), node_ptr)) {
	      case _MP_OK:
		return TT_OK;
	      case _MP_STALE_NODEID:
		return TT_WRN_STALE_OBJID;
	      default:
		return TT_ERR_INTERNAL;	// HACK: need to break out codes
	}
	
}

static Tt_status
_tt_node_to_nodeid(_Tt_node_ptr &node_ptr, _Tt_string &nodeid)
{
	_Tt_string n;
	switch(node_ptr->nodeid(n)) {
	      case _MP_OK:
		nodeid = n.quote_nulls();
		return TT_OK;
	      default:
		return TT_ERR_INTERNAL; // HACK: need to break out codes
	}
}
