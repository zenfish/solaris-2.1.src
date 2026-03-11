/*
 *
 * mp_pattern.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include <mp/mp_global.h>
#include <mp/mp_arg.h>
#include <mp/mp_mp.h>
#include <mp/mp_pattern.h>
#include <mp/mp_message.h>
#include <mp/mp_node.h>
#include <mp/mp_rpc_implement.h>
#include <mp/mp_session.h>
#include <mp/mp_xdr_functions.h>
#include <util/tt_enumname.h>
#include <util/tt_trace.h>


void _Tt_pattern::
base_constructor()
{
	_category	= TT_CATEGORY_LAST;
	_classes	= 0;
	_paradigms	= 0;
	_reliabilities	= 0;
	_scopes		= 0;
	_states		= 0;
	_files		= new _Tt_string_list();
	_handler_ptypes = new _Tt_string_list();
	_handlers	= new _Tt_string_list();
	_objects	= new _Tt_string_list();
	_observer_ptypes = new _Tt_string_list();
	_opnums		= new _Tt_int_rec_list();
	_ops		= new _Tt_string_list();
	_args		= new _Tt_arg_list();
	_otypes		= new _Tt_string_list();
	_sender_ptypes	= new _Tt_string_list();
	_senders	= new _Tt_string_list();
	_sessions	= new _Tt_string_list();
	_flags		= 0;
}

/* 
 * Constructor for a _Tt_pattern. Initializes all the fields to point to
 * empty lists. Also initializes _category to an illegal value to catch
 * errors of registering a pattern without specifying its category.
 */
_Tt_pattern::
_Tt_pattern()
{
	if (! _tt_mp->in_server()) {
		set_id(_tt_mp->default_procid()->id());
	}
	base_constructor();
}



/* 
 * Destroys a pattern object by setting all its fields to NULL which will
 * cause the reference counting to free any space if possible.
 */
_Tt_pattern::
~_Tt_pattern()
{
}



Tt_status _Tt_pattern::
del_file(const _Tt_string &f)
{
	_Tt_string_list_cursor	fcursor(_files);

	while (fcursor.next()) {
		if (*fcursor == f) {
			fcursor.remove();
		}
	}
	return(TT_OK);
}



Tt_status _Tt_pattern::
del_session(const _Tt_string &s)
{
	_Tt_string_list_cursor	scursor(_sessions);

	while (scursor.next()) {
		if (*scursor == s) {
			scursor.remove();
		}
	}
	return(TT_OK);
}


Tt_status _Tt_pattern::
add_object(const _Tt_string &oid)
{
	_Tt_node_ptr	node;
	Tt_status	status;
	_Tt_string	oid_copy((char *)oid);
	
	switch (_tt_mp_node(oid_copy, node)) {
	      case _MP_OK:
		status = TT_OK;
		break;
	      case _MP_STALE_NODEID:
		status = TT_WRN_STALE_OBJID;
		break;
	      default:
		return(TT_ERR_OBJID);
	}
	add_field(oid, _objects);

	return(status);
}


void _Tt_pattern::
add_field(int v, _Tt_int_rec_list_ptr &vlist)
{
	_Tt_int_rec_list_cursor	c(vlist);

	while (c.next()) {
		if (c->val == v) {
			return;
		}
	}
	vlist->push(new _Tt_int_rec((int)v));
}


void _Tt_pattern::
add_field(const _Tt_string &v, _Tt_string_list_ptr &vlist)
{
	_Tt_string_list_cursor	c(vlist);

	while (c.next()) {
		if (*c == v) {
			return;
		}
	}
	vlist->push(v);
}

/* 
 * Called by _Tt_procid::add_pattern only in client mode.
 * 
 * Sets the id for this pattern which is unique. The uniqueness of the id
 * is guaranteed by giving the procid of the "sender" which is the procid
 * which is registering this pattern. To further distinguish among
 * different patterns registered by the same sender, there is a counter
 * maintainted by _Tt_mp and returned by generate_pattern_id. Thus the
 * id consists of <counter>:<sender_id>
 */
void _Tt_pattern::
set_id(_Tt_string &sender)
{
	char		id[256];

	sprintf(id,"%d:%s",_tt_mp->generate_pattern_id(),(char *)sender);
	_pattern_id = id;
}


/* 
 * Returns the id for this pattern.
 */
_Tt_string & _Tt_pattern::
id()
{
	return(_pattern_id);
}

/* 
 * Returns the procid of the process that registered this pattern.
 */
_Tt_string & _Tt_pattern::
sender()
{
	_Tt_string	prefix;
	_Tt_string	result = _pattern_id.split(':', prefix);

	return((prefix.len()) ? result : prefix);
}



/* 
 * XDR encodes/decodes a pattern. 
 */
bool_t _Tt_pattern::
xdr(XDR *xdrs)
{
	if (! tt_xdr_string(xdrs, &_pattern_id)) {
		return(0);
	}
	if (! xdr_int(xdrs, (int *)&_category)) {
		return(0);
	}
	if (! xdr_int(xdrs, (int *)&_classes)) {
		return(0);
	}
	if (! xdr_int(xdrs, (int *)&_states)) {
		return(0);
	}
	if (! xdr_int(xdrs, (int *)&_paradigms)) {
		return(0);
	}
	if (! xdr_int(xdrs, (int *)&_scopes)) {
		return(0);
	}
	if (! xdr_int(xdrs, (int *)&_reliabilities)) {
		return(0);
	}
	if (! _files.xdr(xdrs)) {
		return(0);
	}
	if (! _sessions.xdr(xdrs)) {
		return(0);
	}
	if (! _ops.xdr(xdrs)) {
		return(0);
	}
	if (! _opnums.xdr(xdrs)) {
		return(0);
	}
	if (! _objects.xdr(xdrs)) {
		return(0);
	}
	if (! _otypes.xdr(xdrs)) {
		return(0);
	}
	if (! _senders.xdr(xdrs)) {
		return(0);
	}
	if (! _handlers.xdr(xdrs)) {
		return(0);
	}
	if (! _sender_ptypes.xdr(xdrs)) {
		return(0);
	}
	if (! _handler_ptypes.xdr(xdrs)) {
		return(0);
	}
	if (! _args.xdr(xdrs)) {
		return(0);
	}

	return(1);
}


/* 
 * Function wrapper so that the xdr method for a pattern can be invoked
 * from the C RPC interface.
 */
bool_t tt_xdr_pattern(XDR *xdrs, _Tt_pattern_ptr *pat)
{
	return((*pat)->xdr(xdrs));
}




