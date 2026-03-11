/*
 *
 * api_ls.cc - API interface for link operations
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 * 
 * These functions correspond to all of the link API operations.
 */

#include <string.h>
#include "api/c/api_ls.h"
#include "api/c/api_api.h"
#include "api/c/api_xdr.h"
#include "api/c/api_handle.h"
#include "lm/link.h"
#include "lm/node.h"
#include "lm/lm_link_filter.h"
#include "util/tt_xdr_utils.h"

// These are for _ls_query_filter
struct _Ls_query_accum {
	void *accumulator;
	_Tt_string_list_ptr links;
};

struct _Ls_query_context {
	void *context;
	Ls_filter_function filter;
	Ls_status err;
};

//HACK: The following variable needs to be moved to the procid structure;
//handles should be procid-dependent. RFM 11/12/90
extern _Tt_api_handle_table *_tt_htab;

static Tt_filter_action
_ls_query_filter(const char *nodeid, void *context, void *accumulator);

/* 
 * These functions directly correspond to the API C functions which pertain
 * to links.  For every function in the API of the form "ls_link_create",
 * there is a corresponding function in some apl_ls*.cc file called
 * "_ls_link_create".  These
 * functions will be dynamically loaded by the API functions.
 * 
 * These functions, in most cases, call the appropriate functions in the
 * classes which implement the LM (_Ls_link, _Ls_node).
 */

// Allows us to control and check initializations
int _lm_inited = 0;

/* 
 * Initialize the link service
 */
Ls_status
_ls_open()
{
	_Ls_lm_status err;

	if (_lm_inited) {
		return LS_OK;
	}
	err = _lm_init();
	switch (err) {
	      case _LS_OK:
		_lm_inited = 1;
		return LS_OK;
	      default:
		return LS_ERR_INTERNAL;
	}
}

/* 
 * Flush the link service internal data structures
 */
Ls_status
_ls_close()
{
	_Ls_lm_status err;

	if (! _lm_inited) {
		return LS_OK;
	}
	err = _lm_fini();
	switch (err) {
	      case _LS_OK:
		_lm_inited = 0;
		return LS_OK;
	      default:
		return LS_ERR_INTERNAL;
	}
}

/* 
 * Obtain the ith value of the property for the specified length. The
 * returned value is binary, so a length is returned too.
 */
Ls_status
_ls_link_bprop(Ls_link lhandle, const char *propname,
	       int i, unsigned char **value, int *length)
{
	_Ls_link_ptr link;
	_Tt_string_list_ptr propvalues;
	_Tt_string ivalue;
	_Ls_lm_status err;

	_LS_INITCHK
	if (TT_OK!=tt_ptr_error(lhandle))
	  return (Ls_status)TT_ERR_POINTER;
	err = _lm_lookup(lhandle, link);
	switch (err) {
	      case _LS_OK:
		break;
	      default:
		return LS_ERR_INTERNAL;
	}
	err = link->prop_get(propname, propvalues);
	switch (err) {
	      case _LS_OK:
		break;
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return (Ls_status)err;
	      case _LS_ERR_DB:
		return LS_ERR_DB;
	      default:
		return LS_ERR_INTERNAL;
	}
	if (i >= propvalues->count()) {
		return (Ls_status)TT_ERR_NUM;  // index out of range
	}
	ivalue = (*propvalues)[i];
	*length = ivalue.len();
	*value = (unsigned char *)_tt_strdup(ivalue, *length);
	return LS_OK;
}

/* 
 * Add a binary value to the end of the list of values for the given
 * property of the specified link. Both a pointer to the data and a
 * length are provided. This takes effect only after a "write".
 */
Ls_status
_ls_link_bprop_add(Ls_link lhandle, const char *propname,
		   const unsigned char *value, int length)
{
	_Ls_link_ptr link;
	_Tt_string_list_ptr propvalues;
	_Ls_lm_status err;

	_LS_INITCHK
	if (TT_OK!=tt_ptr_error(lhandle))
	  return (Ls_status)TT_ERR_POINTER;
	err = _lm_lookup(lhandle, link);
	switch (err) {
	      case _LS_OK:
		break;
	      default:
		return LS_ERR_INTERNAL;
	}
	err = link->prop_get(propname, propvalues);
	switch (err) {
	      case _LS_OK:
		break;
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return (Ls_status)err;
	      case _LS_ERR_DB:
		return LS_ERR_DB;
	      default:
		return LS_ERR_INTERNAL;
	}
	propvalues->append(_Tt_string(value, length));
	err = link->prop_set(propname, propvalues);
	switch (err) {
	      case _LS_OK:
		break;
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return (Ls_status)err;
	      case _LS_ERR_DB:
		return LS_ERR_DB;
	      default:
		return LS_ERR_INTERNAL;
	}
	return LS_OK;
}

/* 
 * Replace the value for this property on the link with the new value.
 * This takes effect only after a "write".
 */
Ls_status
_ls_link_bprop_set(Ls_link lhandle, const char *propname,
		   const unsigned char *value, int length)
{
	_Ls_link_ptr link;
	_Tt_string_list_ptr propvalues;
	_Ls_lm_status err;

	_LS_INITCHK
	if (TT_OK!=tt_ptr_error(lhandle))
	  return (Ls_status)TT_ERR_POINTER;
	err = _lm_lookup(lhandle, link);
	switch (err) {
	      case _LS_OK:
		break;
	      default:
		return LS_ERR_INTERNAL;
	}
	if (value == 0) {
		// a null value means remove the property
		err = link->prop_remove(propname);
		switch (err) {
		      case _LS_OK:
			break;
		      case (_Ls_lm_status)TT_ERR_ACCESS:
			return (Ls_status)err;
		      case _LS_ERR_DB:
			return LS_ERR_DB;
		      default:
			return LS_ERR_INTERNAL;
		}
	} else {
		propvalues = new _Tt_string_list;
		propvalues->push(_Tt_string(value, length));
		err = link->prop_set(propname, propvalues);
		switch (err) {
		      case _LS_OK:
			break;
		      case (_Ls_lm_status)TT_ERR_ACCESS:
			return (Ls_status)err;
		      case _LS_ERR_DB:
			return LS_ERR_DB;
		      default:
			return LS_ERR_INTERNAL;
		}
	}
	return LS_OK;
}

/* 
 * Check a link.
 */
Tt_message
_ls_link_check(const char *linkid)
{
	_Ls_link_ptr link;
	_Ls_lm_status err;

	_LS_MSG_INITCHK
	if (TT_OK!=tt_ptr_error(linkid)) {
		return (Tt_message)error_pointer(TT_ERR_POINTER);
	}
	err = _lm_open(linkid, link);
	switch (err) {
	      case _LS_OK:
		break;
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return (Tt_message)error_pointer(err);
	      case _LS_ERR_BAD_OID:
		return (Tt_message)error_pointer(TT_ERR_OBJID);
	      case _LS_ERR_DB:
		return (Tt_message)error_pointer(LS_ERR_DB);
	      default:
		return (Tt_message)error_pointer(LS_ERR_INTERNAL);
	}
	Tt_message msg;
	err = link->check(msg);
	switch (err) {
	      case _LS_OK:
		break;
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return (Tt_message)error_pointer(err);
	      case _LS_ERR_MSG:
		return (Tt_message)error_pointer(LS_ERR_MSG);
	      default:
		return (Tt_message)error_pointer(LS_ERR_INTERNAL);
	}
	return msg;
}

/* 
 * Close a link, that is, consider this handle to be no longer valid.
 */
Ls_status
_ls_link_close(Ls_link lhandle)
{
	_Ls_lm_status err;
	_Ls_link_ptr link;	

	_LS_INITCHK
	err = _lm_lookup(lhandle, link);
	switch (err) {
	      case _LS_OK:
		break;
	      default:
		return LS_ERR_INTERNAL;
	}
	err = link->close();
	switch (err) {
	      case _LS_OK:
		break;
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return (Ls_status)err;
	      case _LS_ERR_LOST_LINK:
		return LS_ERR_HANDLE;
	      default:
		return LS_ERR_INTERNAL;
	}
	return LS_OK;
}

/* 
 * Create a new link and return the handle for the link.  A "write" is needed
 * to actually create the real link.
 */
Ls_link
_ls_link_create()
{
	Ls_link lhandle;
	_Ls_lm_status err;

	_LS_LINK_INITCHK
	_Ls_link_ptr link(new _Ls_link);
	err = link->create();
	switch (err) {
	      case _LS_OK:
		break;
	      default:
		return (Ls_link)error_pointer(LS_ERR_INTERNAL);
	}
	err = link->handle(lhandle);
	switch (err) {
	      case _LS_OK:
		break;
	      default:
		return (Ls_link)error_pointer(LS_ERR_INTERNAL);
	}
	return lhandle;
}

/* 
 * Return the nth member of the set of destinations for the link.
 */
char *
_ls_link_dest(Ls_link lhandle, int n)
{
	_Ls_link_ptr link;
	_Tt_string_list_ptr dests;
	_Tt_string dest;
	char *destid;
	_Ls_lm_status err;

	_LS_CHAR_INITCHK
	if (TT_OK!=tt_ptr_error(lhandle))
	  return (char *)error_pointer(TT_ERR_POINTER);
	err = _lm_lookup(lhandle, link);
	switch (err) {
	      case _LS_OK:
		break;
	      default:
		return (char *)error_pointer(LS_ERR_INTERNAL);
	}
	err = link->destinations_get(dests);
	switch (err) {
	      case _LS_OK:
		break;
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return (char *)error_pointer(err);
	      case _LS_ERR_DB:
		return (char *)error_pointer(LS_ERR_DB);
	      default:
		return (char *)error_pointer(LS_ERR_INTERNAL);
	}
	if (n >= dests->count()) {
		return (char *)error_pointer(TT_ERR_NUM); // index out of range
	}
	dest = (*dests)[n];
	destid = _tt_strdup(dest);
	return destid;
}

/* 
 * Add a new member to the set of destinations for this link. This only
 * takes effect after a "write" is done.
 */
Ls_status
_ls_link_dest_add(Ls_link lhandle, const char *nodeid)
{
	_Ls_link_ptr link;
	_Tt_string_list_ptr dests;
	_Ls_lm_status err;

	_LS_INITCHK
	if (TT_OK!=tt_ptr_error(lhandle))
	  return (Ls_status)TT_ERR_POINTER;
	err = _lm_lookup(lhandle, link);
	switch (err) {
	      case _LS_OK:
		break;
	      default:
		return LS_ERR_INTERNAL;
	}
	err = link->destinations_get(dests);
	switch (err) {
	      case _LS_OK:
		break;
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return (Ls_status)err;
	      case _LS_ERR_DB:
		return LS_ERR_DB;
	      default:
		return LS_ERR_INTERNAL;
	}
	dests->append(_Tt_string(nodeid));
	err = link->destinations_set(dests);
	switch (err) {
	      case _LS_OK:
		break;
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return (Ls_status)err;
	      case _LS_ERR_DB:
		return LS_ERR_DB;
	      default:
		return LS_ERR_INTERNAL;
	}
	return LS_OK;
}

/* 
 * Remove the specified node from the set of destinations for the link.
 * This takes effect only after a "write".
 */
Ls_status
_ls_link_dest_remove(Ls_link lhandle, const char *nodeid)
{
	_Ls_link_ptr link;
	_Tt_string_list_ptr dests;
	int found;
	_Ls_lm_status err;

	_LS_INITCHK
	if (TT_OK!=tt_ptr_error(lhandle))
	  return (Ls_status)TT_ERR_POINTER;
	err = _lm_lookup(lhandle, link);
	switch (err) {
	      case _LS_OK:
		break;
	      default:
		return LS_ERR_INTERNAL;
	}
	err = link->destinations_get(dests);
	switch (err) {
	      case _LS_OK:
		break;
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return (Ls_status)err;
	      case _LS_ERR_DB:
		return LS_ERR_DB;
	      default:
		return LS_ERR_INTERNAL;
	}
	_Tt_string_list_cursor dp = dests;
	found = 0;
	while (dp.next()) {
		if (*dp == nodeid) {
			dp.remove();
			found = 1;
			break;	// remove all of them or just one??
		}
	}
	if (!found) {
		return (Ls_status)TT_ERR_OBJID;  // not found
	}
	err = link->destinations_set(dests);
	switch (err) {
	      case _LS_OK:
		break;
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return (Ls_status)err;
	      case _LS_ERR_DB:
		return LS_ERR_DB;
	      default:
		return LS_ERR_INTERNAL;
	}
	return LS_OK;
}

/* 
 * Destroy this link.  This operation takes effect immediately.
 */
Tt_message
_ls_link_destroy(const char *linkid)
{
	_Ls_link_ptr link;
	_Ls_lm_status err;

	_LS_MSG_INITCHK
	if (TT_OK!=tt_ptr_error(linkid)) {
		return (Tt_message)error_pointer(TT_ERR_POINTER);
	}
	link = new _Ls_link;
	err = link->open(linkid);
	switch (err) {
	      case _LS_OK:
		break;
	      case _LS_ERR_BAD_OID:
		return (Tt_message)error_pointer(TT_ERR_OBJID);
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return (Tt_message)error_pointer(err);
	      case _LS_ERR_DB:
		return (Tt_message)error_pointer(LS_ERR_DB);
	      default:
		return (Tt_message)error_pointer(LS_ERR_INTERNAL);
	}
	Tt_message msg;
	err = link->destroy(msg);
	switch (err) {
	      case _LS_OK:
		break;
	      case _LS_ERR_MSG:
		return (Tt_message)error_pointer(LS_ERR_MSG);
	      default:
		return (Tt_message)error_pointer(LS_ERR_INTERNAL);
	}
	return msg;
}

/*
 *  Return the number of destination nodes for the link.
 */
int
_ls_link_dests_count(Ls_link lhandle)
{
	_Ls_link_ptr link;
	_Tt_string_list_ptr dests;
	int cnt;
	_Ls_lm_status err;

	_LS_INT_INITCHK
	if (TT_OK!=tt_ptr_error(lhandle))
	  return error_int(TT_ERR_POINTER);
	err = _lm_lookup(lhandle, link);
	switch (err) {
	      case _LS_OK:
		break;
	      default:
		return error_int(LS_ERR_INTERNAL);
	}
	err = link->destinations_get(dests);
	switch (err) {
	      case _LS_OK:
		break;
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return error_int(err);
	      case _LS_ERR_DB:
		return error_int(LS_ERR_DB);
	      default:
		return error_int(LS_ERR_INTERNAL);
	}
	cnt = dests->count();
	return cnt;
}

/* 
 * Follow the specified link.
 */
Tt_message
_ls_link_follow(const char *linkid, const char *from_nodeid)
{
	_Ls_link_ptr link;
	_Ls_lm_status err;

	_LS_MSG_INITCHK
	if (TT_OK!=tt_ptr_error(linkid))
	  return (Tt_message)error_pointer(TT_ERR_POINTER);
	if (TT_OK!=tt_ptr_error(from_nodeid))
	  return (Tt_message)error_pointer(TT_ERR_POINTER);
	link = new _Ls_link;
	err = link->open(linkid);
	switch (err) {
	      case _LS_OK:
		break;
	      case _LS_ERR_BAD_OID:
		return (Tt_message)error_pointer(TT_ERR_OBJID);
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return (Tt_message)error_pointer(err);
	      case _LS_ERR_DB:
		return (Tt_message)error_pointer(LS_ERR_DB);
	      default:
		return (Tt_message)error_pointer(LS_ERR_INTERNAL);
	}
	Tt_message msg;
	err = link->follow(from_nodeid, msg);
	switch (err) {
	      case _LS_OK:
		break;
	      case _LS_ERR_MSG:
		return (Tt_message)error_pointer(LS_ERR_MSG);
	      default:
		return (Tt_message)error_pointer(LS_ERR_INTERNAL);
	}
	return msg;
}

Ls_link
_ls_link_open(const char *linkid)
{
	_Ls_lm_status err;
	_Ls_link_ptr link;
	Ls_link lhandle;

	_LS_LINK_INITCHK
	err = _lm_open(linkid, link);
	switch (err) {
	      case _LS_OK:
		break;
	      case _LS_ERR_BAD_OID:
		return (Ls_link)error_pointer(TT_ERR_OBJID);
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return (Ls_link)error_pointer(err);
	      case _LS_ERR_DB:
		return (Ls_link)error_pointer(LS_ERR_DB);
	      default:
		return (Ls_link)error_pointer(LS_ERR_INTERNAL);
	}
	err = link->handle(lhandle);
	switch (err) {
	      case _LS_OK:
		break;
	      case _LS_ERR_LOST_LINK:
		return (Ls_link)error_pointer(LS_ERR_HANDLE);
	      default:
		return (Ls_link)error_pointer(LS_ERR_INTERNAL);
	}
	return lhandle;
}

/* 
 * Return the nth node in the set of origins for the link.
 */
char *
_ls_link_origin(Ls_link lhandle, int n)
{
	_Ls_link_ptr link;
	_Tt_string_list_ptr origins;
	_Tt_string origin;
	char *originid;
	_Ls_lm_status err;

	_LS_CHAR_INITCHK
	if (TT_OK!=tt_ptr_error(lhandle))
	  return (char *)error_pointer(TT_ERR_POINTER);
	err = _lm_lookup(lhandle, link);
	switch (err) {
	      case _LS_OK:
		break;
	      default:
		return (char *)error_pointer(LS_ERR_INTERNAL);
	}
	err = link->origins_get(origins);
	switch (err) {
	      case _LS_OK:
		break;
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return (char *)error_pointer(err);
	      case _LS_ERR_DB:
		return (char *)error_pointer(LS_ERR_DB);
	      default:
		return (char *)error_pointer(LS_ERR_INTERNAL);
	}
	if (n >= origins->count()) {
		return (char *)error_pointer(TT_ERR_NUM); // index out of range
	}
	origin = (*origins)[n];
	originid = _tt_strdup(origin);
	return originid;
}

/* 
 * Add the specified node to the set of origin nodes for the link. This
 * takes effect only after a "write".
 */
Ls_status
_ls_link_origin_add(Ls_link lhandle, const char *nodeid)
{
	_Ls_link_ptr link;
	_Tt_string_list_ptr origins;
	_Ls_lm_status err;

	_LS_INITCHK
	if (TT_OK!=tt_ptr_error(lhandle))
	  return (Ls_status)TT_ERR_POINTER;
	if (TT_OK!=tt_ptr_error(nodeid))
	  return (Ls_status)TT_ERR_POINTER;
	err = _lm_lookup(lhandle, link);
	switch (err) {
	      case _LS_OK:
		break;
	      default:
		return LS_ERR_INTERNAL;
	}
	err = link->origins_get(origins);
	switch (err) {
	      case _LS_OK:
		break;
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return (Ls_status)err;
	      case _LS_ERR_DB:
		return LS_ERR_DB;
	      default:
		return LS_ERR_INTERNAL;
	}
	origins->append(_Tt_string(nodeid));
	err = link->origins_set(origins);
	switch (err) {
	      case _LS_OK:
		break;
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return (Ls_status)err;
	      case _LS_ERR_DB:
		return LS_ERR_DB;
	      default:
		return LS_ERR_INTERNAL;
	}
	return LS_OK;
}

/* 
 * Remove the specified node from the set of origin nodes for the link.
 * This takes effect only after a "write".
 */
Ls_status
_ls_link_origin_remove(Ls_link lhandle, const char *nodeid)
{
	_Ls_link_ptr link;
	_Tt_string_list_ptr origins;
	int found;
	_Ls_lm_status err;

	_LS_INITCHK
	if (TT_OK!=tt_ptr_error(lhandle))
	  return (Ls_status)TT_ERR_POINTER;
	if (TT_OK!=tt_ptr_error(nodeid))
	  return (Ls_status)TT_ERR_POINTER;
	err = _lm_lookup(lhandle, link);
	switch (err) {
	      case _LS_OK:
		break;
	      default:
		return LS_ERR_INTERNAL;
	}
	err = link->origins_get(origins);
	switch (err) {
	      case _LS_OK:
		break;
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return (Ls_status)err;
	      case _LS_ERR_DB:
		return LS_ERR_DB;
	      default:
		return LS_ERR_INTERNAL;
	}
	_Tt_string_list_cursor dp = origins;
	found = 0;
	while (dp.next()) {
		if (*dp == nodeid) {
			dp.remove();
			found = 1;
			break;	// remove all of them or just one??
		}
	}
	if (!found) {
		return (Ls_status)TT_ERR_OBJID;  // not found
	}
	err = link->origins_set(origins);
	switch (err) {
	      case _LS_OK:
		break;
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return (Ls_status)err;
	      case _LS_ERR_DB:
		return LS_ERR_DB;
	      default:
		return LS_ERR_INTERNAL;
	}
	return LS_OK;
}

/* 
 * Return the number of nodes in the set of origin nodes for the link
 */
int
_ls_link_origins_count(Ls_link lhandle)
{
	_Ls_link_ptr link;
	_Tt_string_list_ptr origins;
	int cnt;
	_Ls_lm_status err;

	_LS_INT_INITCHK
	if (TT_OK!=tt_ptr_error(lhandle))
	  return error_int(TT_ERR_POINTER);
	err = _lm_lookup(lhandle, link);
	switch (err) {
	      case _LS_OK:
		break;
	      default:
		return error_int(LS_ERR_INTERNAL);
	}
	err = link->origins_get(origins);
	switch (err) {
	      case _LS_OK:
		break;
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return error_int(err);
	      case _LS_ERR_DB:
		return error_int(LS_ERR_DB);
	      default:
		return error_int(LS_ERR_INTERNAL);
	}
	cnt = origins->count();
	return cnt;
}

/* 
 * Return the ith value for the property of the link.
 */
char *
_ls_link_prop(Ls_link lhandle, const char *propname, int i)
{
	int len;
	char *value;
	Ls_status err;

	_LS_CHAR_INITCHK
	if (TT_OK!=tt_ptr_error(lhandle))
	  return (char *)error_pointer(TT_ERR_POINTER);
	err = _ls_link_bprop(lhandle, propname, i,
			     (unsigned char **)&value, &len);
	if (err != LS_OK) {
		return (char *)error_pointer(err);
	}
	return value;
}

/* 
 * Add the specified value to the property for the link.  Takes effect
 * only after a "write".
 */
Ls_status
_ls_link_prop_add(Ls_link lhandle, const char *propname, const char *value)
{
	_LS_INITCHK
	if (TT_OK!=tt_ptr_error(lhandle))
	  return (Ls_status)TT_ERR_POINTER;
	return _ls_link_bprop_add(lhandle, propname,
				  (const unsigned char *)value, strlen(value));
}

/* 
 * Return the number of values stored under the property for the link.
 */
int
_ls_link_prop_count(Ls_link lhandle, const char *propname)
{
	_Ls_link_ptr link;
	_Tt_string_list_ptr values;
	int cnt;
	_Ls_lm_status err;

	_LS_INT_INITCHK
	if (TT_OK!=tt_ptr_error(lhandle))
	  return error_int(TT_ERR_POINTER);
	err = _lm_lookup(lhandle, link);
	switch (err) {
	      case _LS_OK:
		break;
	      default:
		return error_int(LS_ERR_INTERNAL);
	}
	err = link->prop_get(propname, values);
	switch (err) {
	      case _LS_OK:
		break;
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return error_int(err);
	      case _LS_ERR_DB:
		return error_int(LS_ERR_DB);
	      default:
		return error_int(LS_ERR_INTERNAL);
	}
	cnt = values->count();
	return cnt;
}

/* 
 * Replace all of the values for the property on the link with the new
 * value.  If the value is NULL, remove the property.  This only takes
 * effect after a "write".
 */
Ls_status
_ls_link_prop_set(Ls_link lhandle, const char *propname, const char *value)
{
	_LS_INITCHK
	if (TT_OK!=tt_ptr_error(lhandle))
	  return (Ls_status)TT_ERR_POINTER;
	return _ls_link_bprop_set(lhandle, propname,
				  (const unsigned char *)value,
				  value ? strlen(value) : 0);
}

/* 
 * Return the nth property name of the link.
 */
char *
_ls_link_propname(Ls_link lhandle, int n)
{
	_Ls_link_ptr link;
	_Tt_string_list_ptr propnames;
	_Tt_string pname;
	char *propname;
	_Ls_lm_status err;

	_LS_CHAR_INITCHK
	if (TT_OK!=tt_ptr_error(lhandle))
	  return (char *)error_pointer(TT_ERR_POINTER);
	err = _lm_lookup(lhandle, link);
	switch (err) {
	      case _LS_OK:
		break;
	      default:
		return (char *)error_pointer(LS_ERR_INTERNAL);
	}
	err = link->propnames_get(propnames);
	switch (err) {
	      case _LS_OK:
		break;
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return (char *)error_pointer(err);
	      case _LS_ERR_DB:
		return (char *)error_pointer(LS_ERR_DB);
	      default:
		return (char *)error_pointer(LS_ERR_INTERNAL);
	}
	if (n >= propnames->count()) {
		return (char *)error_pointer(TT_ERR_NUM); // index out of range
	}
	pname = (*propnames)[n];
	propname = _tt_strdup(pname);
	return propname;
}

/* 
 * Return the number of properties stored on the link.
 */
int
_ls_link_propnames_count(Ls_link lhandle)
{
	_Ls_link_ptr link;
	_Tt_string_list_ptr propnames;
	int cnt;
	_Ls_lm_status err;

	_LS_INT_INITCHK
	if (TT_OK!=tt_ptr_error(lhandle))
	  return error_int(TT_ERR_POINTER);
	err = _lm_lookup(lhandle, link);
	switch (err) {
	      case _LS_OK:
		break;
	      default:
		return error_int(LS_ERR_INTERNAL);
	}
	err = link->propnames_get(propnames);
	switch (err) {
	      case _LS_OK:
		break;
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return error_int(err);
	      case _LS_ERR_DB:
		return error_int(LS_ERR_DB);
	      default:
		return error_int(LS_ERR_INTERNAL);
	}
	cnt = propnames->count();
	return cnt;
}

/* 
 * Return the name of the type of the link.
 */
char *
_ls_link_type(Ls_link lhandle)
{
	_Ls_link_ptr link;
	_Tt_string type;
	char *typename;
	_Ls_lm_status err;

	_LS_CHAR_INITCHK
	if (TT_OK!=tt_ptr_error(lhandle))
	  return (char *)error_pointer(TT_ERR_POINTER);
	err = _lm_lookup(lhandle, link);
	switch (err) {
	      case _LS_OK:
		break;
	      default:
		return (char *)error_pointer(LS_ERR_INTERNAL);
	}
	err = link->type_get(type);
	switch (err) {
	      case _LS_OK:
		break;
	      case _LS_ERR_NO_TYPE:
		return (char *)error_pointer(LS_ERR_INTERNAL);
	      default:
		return (char *)error_pointer(LS_ERR_INTERNAL);
	}
	typename = _tt_strdup(type);
	return typename;
}

/* 
 * Set the type of the link. This is only allowed for a new link which has
 * not been written out yet. It takes effect only when the link is written.
 */
Ls_status
_ls_link_type_set(Ls_link lhandle, const char *ltype)
{
	_Ls_link_ptr link;
	_Tt_string type;
	_Ls_lm_status err;

	_LS_INITCHK
	if (TT_OK!=tt_ptr_error(lhandle))
	  return (Ls_status)TT_ERR_POINTER;
	err = _lm_lookup(lhandle, link);
	switch (err) {
	      case _LS_OK:
		break;
	      default:
		return LS_ERR_INTERNAL;
	}
	err = link->type_set(ltype);
	switch (err) {
	      case _LS_OK:
		break;
	      case _LS_ERR_LINK_EXISTS:
		return LS_ERR_INVALID;
	      default:
		return LS_ERR_INTERNAL;
	}
	return LS_OK;
}

/* 
 * Write this link out if any changes have been made to it.
 */
Tt_message
_ls_link_write(Ls_link lhandle)
{
	_Ls_link_ptr link;
	_Tt_string type;
	_Ls_lm_status err;
	Tt_message msg;

	_LS_MSG_INITCHK
	if (TT_OK!=tt_ptr_error(lhandle))
	  return (Tt_message)error_pointer(TT_ERR_POINTER);
	err = _lm_lookup(lhandle, link);
	switch (err) {
	      case _LS_OK:
		break;
	      default:
		return (Tt_message)error_pointer(LS_ERR_INTERNAL);
	}
	err = link->flush(msg);
	switch (err) {
	      case _LS_OK:
		break;
	      case _LS_ERR_NO_ENDS:
		return (Tt_message)error_pointer(LS_ERR_INVALID);
	      case _LS_ERR_MSG:
		return (Tt_message)error_pointer(LS_ERR_MSG);
	      default:
		return (Tt_message)error_pointer(LS_ERR_INTERNAL);
	}
	return msg;
}

/* 
 * Write this link out direct to the db (provided for lstar), returns
 * the link objid
 */
char *
_ls_link_write_db(Ls_link lhandle)
{
	_Ls_link_ptr link;
	_Tt_string type, linkid;
	_Ls_lm_status err;

	_LS_CHAR_INITCHK
	if (TT_OK!=tt_ptr_error(lhandle))
	  return (char *)error_pointer(TT_ERR_POINTER);
	err = _lm_lookup(lhandle, link);
	switch (err) {
	      case _LS_OK:
		break;
	      default:
		return (char *)error_pointer(LS_ERR_INTERNAL);
	}
	err = link->write();
	switch (err) {
	      case _LS_OK:
		break;
	      case _LS_ERR_NO_ENDS:
	      case _LS_ERR_NO_TYPE:
		return (char *)error_pointer(LS_ERR_INVALID);
	      case _LS_ERR_BAD_OID:
		return (char *)error_pointer(TT_ERR_OBJID);
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return (char *)error_pointer(err);
	      case _LS_ERR_DB:
		return (char *)error_pointer(LS_ERR_DB);
	      default:
		return (char *)error_pointer(LS_ERR_INTERNAL);
	}
	link->link_nodeid(linkid);
	return _tt_strdup(linkid);
}

/* 
 * Return the nth link connected to the given node.
 */
char *
_ls_node_link(const char * nodeid, int n)
{
	_Ls_node_ptr node;
	_Tt_string_list_ptr links;
	_Tt_string link;
	char *linkid;
	_Ls_lm_status err;

	_LS_CHAR_INITCHK
	if (TT_OK!=tt_ptr_error(nodeid))
	  return (char *)error_pointer(TT_ERR_POINTER);
	err = _ls_node_open(nodeid, node);
	switch (err) {
	      case _LS_OK:
		break;
	      case _LS_ERR_BAD_OID:
		return (char *)error_pointer(TT_ERR_OBJID);
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return (char *)error_pointer(err);
	      case _LS_ERR_DB:
		return (char *)error_pointer(LS_ERR_DB);
	      default:
		return (char *)error_pointer(LS_ERR_INTERNAL);
	}
	err = node->links_get(links);
	switch (err) {
	      case _LS_OK:
		break;
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return (char *)error_pointer(err);
	      case _LS_ERR_DB:
		return (char *)error_pointer(LS_ERR_DB);
	      default:
		return (char *)error_pointer(LS_ERR_INTERNAL);
	}
	if (n < 0 || n >= links->count()) {
		return (char *)error_pointer(TT_ERR_NUM);
	}
	link = (*links)[n];
	linkid = _tt_strdup(link);
	return linkid;
}

/* 
 * Return the nth incoming link to this node.
 */
char *
_ls_node_link_in(const char * nodeid, int n)
{
	_Ls_node_ptr node;
	_Tt_string_list_ptr links;
	_Tt_string link;
	char *linkid;
	_Ls_lm_status err;

	_LS_CHAR_INITCHK
	if (TT_OK!=tt_ptr_error(nodeid))
	  return (char *)error_pointer(TT_ERR_POINTER);
	err = _ls_node_open(nodeid, node);
	switch (err) {
	      case _LS_OK:
		break;
	      case _LS_ERR_BAD_OID:
		return (char *)error_pointer(TT_ERR_OBJID);
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return (char *)error_pointer(err);
	      case _LS_ERR_DB:
		return (char *)error_pointer(LS_ERR_DB);
	      default:
		return (char *)error_pointer(LS_ERR_INTERNAL);
	}
	err = node->in_links_get(links);
	switch (err) {
	      case _LS_OK:
		break;
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return (char *)error_pointer(err);
	      case _LS_ERR_DB:
		return (char *)error_pointer(LS_ERR_DB);
	      default:
		return (char *)error_pointer(LS_ERR_INTERNAL);
	}
	if (n < 0 || n >= links->count()) {
		return (char *)error_pointer(TT_ERR_NUM);
	}
	link = (*links)[n];
	linkid = _tt_strdup(link);
	return linkid;
}

/* 
 * Return the nth outgoing link from this node.
 */
char *
_ls_node_link_out(const char * nodeid, int n)
{
	_Ls_node_ptr node;
	_Tt_string_list_ptr links;
	_Tt_string link;
	char *linkid;
	_Ls_lm_status err;

	_LS_CHAR_INITCHK
	if (TT_OK!=tt_ptr_error(nodeid))
	  return (char *)error_pointer(TT_ERR_POINTER);
	err = _ls_node_open(nodeid, node);
	switch (err) {
	      case _LS_OK:
		break;
	      case _LS_ERR_BAD_OID:
		return (char *)error_pointer(TT_ERR_OBJID);
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return (char *)error_pointer(err);
	      case _LS_ERR_DB:
		return (char *)error_pointer(LS_ERR_DB);
	      default:
		return (char *)error_pointer(LS_ERR_INTERNAL);
	}
	node->out_links_get(links);
	if (n < 0 || n >= links->count()) {
		return (char *)error_pointer(TT_ERR_NUM);
	}
	link = (*links)[n];
	linkid = _tt_strdup(link);
	return linkid;
}

/* 
 * Return the number of links connected to this node.
 */
int
_ls_node_links_count(const char * nodeid)
{
	_Ls_node_ptr node;
	_Tt_string_list_ptr links;
	int cnt;
	_Ls_lm_status err;

	_LS_INT_INITCHK
	if (TT_OK!=tt_ptr_error(nodeid))
	  return error_int(TT_ERR_POINTER);
	err = _ls_node_open(nodeid, node);
	switch (err) {
	      case _LS_OK:
		break;
	      case _LS_ERR_BAD_OID:
		return error_int(TT_ERR_OBJID);
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return error_int(err);
	      case _LS_ERR_DB:
		return error_int(LS_ERR_DB);
	      default:
		return error_int(LS_ERR_INTERNAL);
	}
	err = node->in_links_get(links);
	switch (err) {
	      case _LS_OK:
		break;
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return error_int(err);
	      case _LS_ERR_DB:
		return error_int(LS_ERR_DB);
	      default:
		return error_int(LS_ERR_INTERNAL);
	}
	cnt = links->count();
	err = node->out_links_get(links);
	switch (err) {
	      case _LS_OK:
		break;
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return error_int(err);
	      case _LS_ERR_DB:
		return error_int(LS_ERR_DB);
	      default:
		return error_int(LS_ERR_INTERNAL);
	}
	cnt += links->count();
 	return cnt;
}

/* 
 * Return the number of incoming links to this node.
 */
int
_ls_node_links_in_count(const char * nodeid)
{
	_Ls_node_ptr node;
	_Tt_string_list_ptr links;
	int cnt;
	_Ls_lm_status err;

	_LS_INT_INITCHK
	if (TT_OK!=tt_ptr_error(nodeid))
	  return error_int(TT_ERR_POINTER);
	err = _ls_node_open(nodeid, node);
	switch (err) {
	      case _LS_OK:
		break;
	      case _LS_ERR_BAD_OID:
		return error_int(TT_ERR_OBJID);
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return error_int(err);
	      case _LS_ERR_DB:
		return error_int(LS_ERR_DB);
	      default:
		return error_int(LS_ERR_INTERNAL);
	}
	err = node->in_links_get(links);
	switch (err) {
	      case _LS_OK:
		break;
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return error_int(err);
	      case _LS_ERR_DB:
		return error_int(LS_ERR_DB);
	      default:
		return error_int(LS_ERR_INTERNAL);
	}
	cnt = links->count();
 	return cnt;
}

/* 
 * Return the number of outgoing links from this node.
 */
int
_ls_node_links_out_count(const char * nodeid)
{
	_Ls_node_ptr node;
	_Tt_string_list_ptr links;
	int cnt;
	_Ls_lm_status err;

	_LS_INT_INITCHK
	if (TT_OK!=tt_ptr_error(nodeid))
	  return error_int(TT_ERR_POINTER);
	err = _ls_node_open(nodeid, node);
	switch (err) {
	      case _LS_OK:
		break;
	      case _LS_ERR_BAD_OID:
		return error_int(TT_ERR_OBJID);
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return error_int(err);
	      case _LS_ERR_DB:
		return error_int(LS_ERR_DB);
	      default:
		return error_int(LS_ERR_INTERNAL);
	}
	err = node->out_links_get(links);
	switch (err) {
	      case _LS_OK:
		break;
	      case (_Ls_lm_status)TT_ERR_ACCESS:
		return error_int(err);
	      case _LS_ERR_DB:
		return error_int(LS_ERR_DB);
	      default:
		return error_int(LS_ERR_INTERNAL);
	}
	cnt = links->count();
 	return cnt;
}

/*
 * Encode this NULL-terminated string list into a byte string, point
 * *opaque_data_ptr at the malloc'd string, and return the length of
 * the byte string, or zero if the encoding failed.
 *
 * Caller is responsible for tt_free()ing *opaque_data_ptr.
 * strings.
 */
int
_ls_string_list_encode(const char **list, unsigned char **opaque_data_ptr)
{
	unsigned long bufsize;
	unsigned char *buf;
	XDR bufstream;
	char ***listaddr = (char ***)&list;
	
	_LS_INT_INITCHK
	bufsize = tt_xdr_sizeof((xdrproc_t)_ls_xdr_string_list, &list);

	if (0==bufsize) return 0;

	buf = (unsigned char *)_tt_malloc((size_t)bufsize);
	xdrmem_create(&bufstream, (char *)buf, (u_int)bufsize, XDR_ENCODE);
	if (!_ls_xdr_string_list(&bufstream, listaddr)) return 0;
	*opaque_data_ptr = buf;
	return (int)bufsize;
}

/*
 * Decode this opaque byte string into a NULL-terminated string list,
 * and return the number of strings put into the list.  Caller should
 * tt_free the string list, and all the strings in it as well.
 */
int
_ls_string_list_decode(const unsigned char *opaque_data, int opaque_data_len,
		       char ***list_ptr)
{
	int count;
	int i;
	char **tar;
	XDR bufstream;

	_LS_INT_INITCHK
	xdrmem_create(&bufstream, (char *)opaque_data,
		      (u_int)opaque_data_len, XDR_DECODE);
	if (!_ls_xdr_string_list(&bufstream, list_ptr)) return 0;

	tar = *list_ptr;
	while (*tar++);
	count = tar-*list_ptr-1; // Don't count the null at the end.
	tar = *list_ptr;

	// The XDR routine used genuine malloc to allocate the storage.
	// Use _tt_take to put all the storage elements in the storage
	// stack so tt_release will get 'em.

	_tt_take((caddr_t)tar);
	for (i=0;i<count;++i) {
		_tt_take(tar[i]);
	}
	return count;
}

/* 
 * Query all of the links emanating from the file.
 */
Ls_status
_ls_file_links_query(const char * filepath, Ls_filter_function filter,
		     void * context, void * accumulator)
{
	Tt_status err;

	_LS_INITCHK
	_Ls_query_accum accum;
	_Ls_query_context cont;
	accum.links = new _Tt_string_list;
	accum.accumulator = accumulator;
	cont.context = context;
	cont.filter = filter;
	cont.err = LS_OK;
	err = tt_file_objects_query(filepath, _ls_query_filter, &cont, &accum);
	if (tt_is_err(err)) {
		return (Ls_status)err;
	}
	return cont.err;
}

Tt_filter_action
_ls_query_filter(const char *nodeid, void *context, void *accumulator)
{
	_Tt_string_list_ptr links;
	Ls_filter_action act;
	_Ls_lm_status err;
	_Ls_query_context *cont = (_Ls_query_context *)context;
	_Ls_query_accum *accum = (_Ls_query_accum *)accumulator;

	_Ls_node_ptr node(new _Ls_node);
	err = node->open(nodeid);
	if (err != _LS_OK) {
		switch (err) {
		      case _LS_ERR_BAD_OID:
			cont->err = (Ls_status)TT_ERR_OBJID;
		      case (_Ls_lm_status)TT_ERR_ACCESS:
			cont->err = (Ls_status)err;
		      case _LS_ERR_DB:
			cont->err = LS_ERR_DB;
		      default:
			cont->err = LS_ERR_INTERNAL;
		}
		return TT_FILTER_STOP;
	}
	err = node->links_get(links);
	if (err != _LS_OK) {
		switch (err) {
		      case _LS_ERR_BAD_OID:
			cont->err = (Ls_status)TT_ERR_OBJID;
		      case (_Ls_lm_status)TT_ERR_ACCESS:
			cont->err = (Ls_status)err;
		      case _LS_ERR_DB:
			cont->err = LS_ERR_DB;
		      default:
			cont->err = LS_ERR_INTERNAL;
		}
		return TT_FILTER_STOP;
	}
	_Tt_string_list_cursor linkc(links);
	char *linkid;
	while (linkc.next()) {
		// see if *linkc is in accum.links
		_Tt_string_list_cursor seen(accum->links);
		while (seen.next()) {
			if (*seen == *linkc) {
				break;
			}
		}
		if (seen.is_valid()) {
			continue;
		}
		linkid = _tt_strdup(*linkc);
		act = cont->filter(linkid, cont->context, accum->accumulator);
		if (act == LS_FILTER_STOP) {
			cont->err = LS_WRN_STOPPED;
			return TT_FILTER_STOP;
		}
		accum->links->push(*linkc);
	}
	return TT_FILTER_CONTINUE;
}

/* 
 * Query all of the links emanating from the list of files
 */
Ls_status
_ls_filelist_links_query(const char ** /*filepathlist*/,
			 Ls_filter_function /*filter*/,
			 void * /*context*/, void * /*accumulator*/)
{
	return LS_ERR_UNIMP;
}


/*
 * Link filter functions
 */
int
_ls_filter_shows_node(Ls_filter f, const char *objid)
{
	// Since this function is a predicate, it just returns false instead
	// of any error object.
	_Ls_link_filter_ptr filter;

	_LS_INT_INITCHK
	if (tt_ptr_error(f)!=TT_OK) {
		return 0;
	}
	filter = _tt_htab->lookup_filter(f);
	if (filter.is_null()) {
		return 0;
	} else {
		return filter->shows_node(objid);
	}
}
					
int
_ls_filter_shows_link(Ls_filter f, const char * linkid)
{
	// Since this function is a predicate, it just returns false instead
	// of any error object.
	_Ls_link_filter_ptr filter;

	_LS_INT_INITCHK
	if (tt_ptr_error(f)!=TT_OK) {
		return 0;
	}
	filter = _tt_htab->lookup_filter(f);
	if (filter.is_null()) {
		return 0;
	} else {
		return filter->shows_link(linkid);
	}
}
					
Ls_filter
_ls_session_filter(const char *sessid)
{
	_Ls_link_filter_ptr filter;
	_Ls_lm_status lsrc;

	_LS_FILTER_INITCHK
	filter = new _Ls_link_filter;
	lsrc = filter->set_from_session(sessid);
	if (lsrc!=LS_OK) {
		return (Ls_filter)error_pointer(TT_ERR_SESSION);
	}
	return _tt_htab->lookup_fhandle(filter);
}
					
Ls_status
_ls_filter_destroy(Ls_filter f)
{
	_LS_INITCHK
	if (tt_ptr_error(f)!=TT_OK) return (Ls_status)TT_ERR_POINTER;
	_tt_htab->clear(f);
	return LS_OK;
}
					
Ls_status
_ls_node_glyph(const char * /*nodeid*/, Ls_filter /*filter*/,
	       int maxpixelsize,
	       unsigned int *width, unsigned int *height,
	       char **data)
{
	_LS_INITCHK
	return _ls_nodes_glyph(maxpixelsize, height, width, data);
}

Ls_status
_ls_nodes_glyph(int maxpixelsize,
	       unsigned int *width, unsigned int *height,
	       char **data)
{
	_LS_INITCHK
#define smallnode_width 10
#define smallnode_height 11
static unsigned char smallnode_bits[] = {
	0xFE, 0x00, 0x83, 0x00,	0x83, 0x80, 0x80, 0x80,
	0x80, 0xC0, 0x80, 0xC0,	0x80, 0xC0, 0x80, 0xC0,
	0x80, 0xC0, 0xFF, 0xC0,	0x3F, 0xC0};
#define largenode_width 14
#define largenode_height 15
static unsigned char largenode_bits[] = {
	0xFF, 0xC0, 0x80, 0x60, 0x80, 0x50, 0x80, 0x78,
	0x80, 0x08, 0x80, 0x0C,	0x80, 0x0C, 0x80, 0x0C,
	0x80, 0x0C, 0x80, 0x0C,	0x80, 0x0C, 0x80, 0x0C,
	0x80, 0x0C, 0xFF, 0xFC,	0x3F, 0xFC};

        if (maxpixelsize<12) {
		*width = smallnode_width;
		*height = smallnode_height;
		*data = (char *)smallnode_bits;
	} else {
		*width = largenode_width;
		*height = largenode_height;
		*data = (char *)largenode_bits;
	}

	return LS_OK;
}

