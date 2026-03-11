/*
 *
 * link.cc - implementation of the _Ls_link class
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 * 
 */

/* 
 * These functions are called by the API functions (through the interface
 * functions in api_ls.cc).  These functions directly read from the link
 * database and maintain copies of links in memory. Link operations (as
 * defined by the link otype) are performed by sending a message.  These
 * messages eventually are dispatched and handled by the appropriate link class
 * 
 * A new link can be created, in which case the link is created in memory
 * and built up.  When the link is written, a message is sent to actually
 * create the link.
 * 
 * An existing link is opened before being read or written.  A link can
 * be locked when it is opened, and this is required if the link is going
 * to be modified.
 * 
 * When the link is opened, some of it is read in and kept on a list of
 * open links (open_links).  If a link is opened that is already on the
 * list, the already open one is returned.
 * 
 * As changes are made, the in-memory version is updated.  When the link
 * is flushed (and unlocked), all of the changes are sent to the link.
 */

#include <lm/link.h>
#include <lm/linkdb.h>
#include <lm/node.h>
#include <lm/lm_xdr.h>
#include <dm/dm.h>
#include <util/tt_log.h>
#include <string.h>

const char *_LM_LINK_SEQ_PROP = "_LM_LINK_SEQ_NUM";

implement_list_of(_Ls_link)
implement_list_of(_Ls_link_change)
implement_list_of(_Ls_lm_prop)

/* 
 * The constructor - initializes this link to empty.
 */
_Ls_link::
_Ls_link()
{
	_linkid = "";
	_type = "";
	modified = 0;
	origins_changed = 0;
	destinations_changed = 0;
	locked = 0;
}

/* 
 * The destructor - makes sure this link is unlocked
 */
_Ls_link::
~_Ls_link()
{
#ifdef LM_LOCKED
	if (locked) {
		linkdb->unlock(_linkid);
	}
#endif
}

/* 
 * Create a new (in memory only) link.  Mark the link as not yet created.
 */
_Ls_lm_status _Ls_link::
create()
{
#ifdef LM_LOCKED
	locked = 1;
#endif
	_origins = new _Tt_string_list;
	_destinations = new _Tt_string_list;
	_props = new _Ls_lm_prop_list;
	// Mark the link as not yet created
	is_new_link = 1;
	modified = 1;
	return _LS_OK;
}

/* 
 * Open an existing link by looking it up in the appropriate database.
 */
_Ls_lm_status _Ls_link::
open(_Tt_string linkid, int /* forwrite */)
{
	_Ls_lm_status err;

	_linkid = linkid;
	err = _ls_linkdb_open_link(_linkid, linkdb);
	if (err != _LS_OK) {
		return err;
	}
	is_new_link = 0;
	modified = 0;
	origins_changed = 0;
	destinations_changed = 0;
	_origins = 0;
	_destinations = 0;
	_props = 0;
#ifdef LM_CACHE
	// Need to save the seq num and recheck it in case some else writes
	// Need to implement a cache for links
	_Tt_string_list_ptr seqnum;
	err = linkdb->propvalue(_linkid, _LM_LINK_SEQ_PROP, seqnum);
	if (err != _LS_OK) {
		// assume the prop hasn't been written yet
		link_seq = 0;
	} else {
		// read the seq num
	}
#endif
#ifdef LM_LOCKED
	locked = forwrite;
	if (locked) {
		err = linkdb->lock(_linkid);
		if (err != _LS_OK) {
			locked = 0;
			return err;
		}
	}
#endif
	return _LS_OK;
}

/* 
 * Create a link write message with the changes made
 */
_Ls_lm_status _Ls_link::
flush(Tt_message &msg)
{
	_Ls_lm_status err;

	if (is_new_link) {
		// First set the type of the node for this link
		// then write it out
		if (_type.len() == 0) {
			// no type given to link, default to generic
			// this behavior should be in fn spec??
			_type = "Sun_Link";
		}
		// check to make sure at least one end was specified
		if (_origins->count() == 0 && _destinations->count() == 0) {
			LOG_ERR(_LS_ERR_NO_ENDS,
				"Creating a link with no origins or dests");
			return _LS_ERR_NO_ENDS;
		}
		// Link is being created, send a link create message
		err = create_msg(msg);
		if (err != _LS_OK) {
			return err;
		}
	} else if (modified) {
		// link is being modified, send an update msg
		err = update_msg(msg);
		if (err != _LS_OK) {
			return err;
		}
	} else {
		// should be a warning, nothing to write.
		msg = (Tt_message)0;
		return _LS_OK;
	}
	// need to flush the cache for this link
	return _LS_OK;
}

/* 
 * Write the accumulated changes for the link direct to the database
 */
_Ls_lm_status _Ls_link::
write()
{
	return write(get_changes());
}

/* 
 * Write the specified changes for the link direct to the database
 */
_Ls_lm_status _Ls_link::
write(_Ls_link_change_list_ptr changes)
{
	_Ls_lm_status err;
	_Ls_linkdb_ptr ldb;

	if (is_new_link) {
		if (_type.len() == 0) {
			LOG_ERR(_LS_ERR_NO_TYPE,
				"Creating a new link with no type defined");
			return _LS_ERR_NO_TYPE;
		}
		/* 
		 * Find the first node in the origins + destinations
		 */
		_Tt_string first_nodeid;
		if (_origins->count() > 0) {
			first_nodeid = (*_origins)[0];
		} else if (_destinations->count() > 0) {
			first_nodeid = (*_destinations)[0];
		} else{
			// look in the changes list for a node
			_Tt_string_list_ptr nodes;
			int found = 0;
			_Ls_link_change_list_cursor change_cursor(changes);
			while (change_cursor.next()) {
				switch (change_cursor->kind()) {
				      case _LS_DESTINATIONS:
				      case _LS_ORIGINS:
					nodes = change_cursor->vals();
					if (nodes->count() > 0) {
						first_nodeid = (*nodes)[0];
						found = 1;
					}
					break;
				}
				if (found) break;
			}
			if (! found) {
				LOG_ERR(_LS_ERR_NO_ENDS,
				  "Creating a link with no origins or dests");
				return _LS_ERR_NO_ENDS;
			}
		}
		/* 
		 * Open the link database and create the link
		 */
		err = _ls_linkdb_open_node(first_nodeid, ldb);
		if (err != _LS_OK) {
			return err;
		}
		/* 
		 * Add the type as a property
		 */
		_Tt_string_list_ptr type_list(new _Tt_string_list);
		type_list->append(_type);
		changes->append(new _Ls_link_change(_LS_SET_PROP,
						    LS_LINK_TYPE_PROPERTY,
						    type_list));
		err = ldb->link_create(changes, _type, _linkid);
		if (err != _LS_OK) {
			return err;
		}
		return _LS_OK;
	}
	err = _ls_linkdb_open_link(_linkid, ldb);
	if (err != _LS_OK) {
		return err;
	}
	err = ldb->write(_linkid, changes);
	return err;
}

/* 
 * Destroy this link.  This action takes effect immediately.  The link is
 * closed as a result.
 */
_Ls_lm_status _Ls_link::
destroy(Tt_message &msg)
{
	_Ls_lm_status err;

	if (is_new_link) {
		msg = 0;
	} else {
		err = delete_msg(msg);
		if (err != _LS_OK) {
			return err;
		}
	}
	close();
	return _LS_OK;
}

/* 
 * Return the oid for this link.
 */
_Ls_lm_status _Ls_link::
link_nodeid(_Tt_string &linkid)
{
	if (_linkid.len() == 0) {
		LOG_ERR(_LS_ERR_NO_LINK, "Link object has no linkid");
		return _LS_ERR_NO_LINK;
	} else {
		linkid = _linkid;
		return _LS_OK;
	}
}

/* 
 * Check the status of this link.
 */
_Ls_lm_status _Ls_link::
check(Tt_message &msg)
{
	return check_msg(msg);
}

/* 
 * Follow this link from the specified node (which must be in the origin
 * or destination sets for the link).
 */
_Ls_lm_status _Ls_link::
follow(_Tt_string from_node, Tt_message &msg)
{
// 	create a "follow" message to the link
	Tt_status tterr;

	msg = tt_orequest_create(_linkid, "follow");
	if (tt_is_err(tterr = tt_pointer_error(msg))) {
		LOG_ERR(tterr, "tt_orequest_create failed in follow");
		return _LS_ERR_MSG;
	}
	tterr = tt_message_arg_add(msg, TT_IN, "string", (char *)from_node);
	if (tt_is_err(tterr)) {
		LOG_ERR(tterr, "tt_message_arg_add failed in follow");
		return _LS_ERR_MSG;
	}
	tterr = tt_message_arg_add(msg, TT_OUT, "string", 0);
	if (tt_is_err(tterr)) {
		LOG_ERR(tterr, "tt_message_arg_add failed in follow");
		return _LS_ERR_MSG;
	}
	return _LS_OK;
}

/* 
 * Return the list of origins for the link
 */
_Ls_lm_status _Ls_link::
origins_get(_Tt_string_list_ptr &origins)
{
	_Ls_lm_status err;

	if (_origins.is_null()) {
		err = linkdb->origins(_linkid, _origins);
		if (err != _LS_OK) {
			return err;
		}
	}
	origins = _origins;
	return _LS_OK;
}

/* 
 * Replace the origin set for this link with the specified origins. This
 * takes effect globally upon a flush or close.
 */
_Ls_lm_status _Ls_link::
origins_set(_Tt_string_list_ptr origins)
{
#ifdef LM_LOCKED
	if (!locked) {
		return _LS_ERR_NOT_WRITABLE;
	}
#endif
	_origins = origins;
	origins_changed = 1;
	modified = 1;
	return _LS_OK;
}

/* 
 * Return the list of destinations for the link.
 */
_Ls_lm_status _Ls_link::
destinations_get(_Tt_string_list_ptr &dests)
{
	_Ls_lm_status err;

	if (_destinations.is_null()) {
		err = linkdb->destinations(_linkid, _destinations);
		if (err != _LS_OK) {
			return err;
		}
	}
	dests = _destinations;
	return _LS_OK;
}

/* 
 * Replace the destination set for this link with the specified destinations.
 * This takes effect globally upon a flush or close.
 */
_Ls_lm_status _Ls_link::
destinations_set(_Tt_string_list_ptr dests)
{
#ifdef LM_LOCKED
	if (!locked) {
		return _LS_ERR_NOT_WRITABLE;
	}
#endif
	_destinations = dests;
	destinations_changed = 1;
	modified = 1;
	return _LS_OK;
}

/* 
 * Return a list of all of the property names on this link
 */
_Ls_lm_status _Ls_link::
propnames_get(_Tt_string_list_ptr &propnames)
{
	_Ls_lm_status err;

	err = init_props();
	if (err != _LS_OK) {
		return err;
	}
	propnames = new _Tt_string_list();
	_Ls_lm_prop_list_cursor propc(_props);
	while (propc.next()) {
		if (propc->state != _LM_PROP_DELETED) {
			propnames->append(propc->propname);
		}
	}
	return _LS_OK;
}

/* 
 * Return the values for the property for the link.
 */
_Ls_lm_status _Ls_link::
prop_get(_Tt_string propname, _Tt_string_list_ptr &value)
{
	_Ls_lm_status err;
	_Ls_lm_prop_ptr prop;

	if (propname == TT_OBJECT_OWNER_PROPERTY ||
	    propname == TT_OBJECT_GROUP_PROPERTY ||
	    propname == TT_OBJECT_MODE_PROPERTY) {
		// This is one of the special user fields
		uid_t euid;
		gid_t group;
		mode_t mode;
		_Tt_string access_val;
		err = linkdb->get_access(_linkid, euid, group, mode);
		if (err != _LS_OK) {
			return err;
		}
		if (propname == TT_OBJECT_OWNER_PROPERTY) {
			value = new _Tt_string_list;
			access_val.set((unsigned char *)&euid, sizeof(euid));
			value->append(access_val);
		} else if (propname == TT_OBJECT_GROUP_PROPERTY) {
			value = new _Tt_string_list;
			if (group != (gid_t)-1) {
				value = new _Tt_string_list;
				access_val.set((unsigned char *)&group,
					       sizeof(group));
				value->append(access_val);
			}
		} else if (propname == TT_OBJECT_MODE_PROPERTY) {
			value = new _Tt_string_list;
			if (mode != (mode_t)-1) {
				value = new _Tt_string_list;
				access_val.set((unsigned char *)&mode,
					       sizeof(mode));
				value->append(access_val);
			}
		} else {
			return _LS_ERR;
		}
		return _LS_OK;
	}
	err = find_prop(propname, prop);
	if (err == _LS_ERR_NOT_FOUND) {
		value = new _Tt_string_list;
		return _LS_OK;
	} else if (err != _LS_OK) {
		return err;
	}
	if (prop->values.is_null()) {
		return linkdb->propvalue(_linkid, propname, value);
	} else {
		value = prop->values;
		return _LS_OK;
	}
}

/* 
 * Replace all of the values for the property of the link. This takes effect
 * upon a flush or close.
 */
_Ls_lm_status _Ls_link::
prop_set(_Tt_string propname, _Tt_string_list_ptr value)
{
#ifdef LM_LOCKED
	if (!locked) {
		return _LS_ERR_NOT_WRITABLE;
	}
#endif
	_Ls_lm_status err;
	err = init_props();
	if (err != _LS_OK) {
		return err;
	}
	_Ls_lm_prop_ptr prop;
	err = find_prop(propname, prop);
	if (err == _LS_ERR_NOT_FOUND) {
		prop = new _Ls_lm_prop();
		prop->propname = propname;
		_props->append(prop);
	} else if (err != _LS_OK) {
		return err;
	}
	prop->values = value;
	prop->state = _LM_PROP_NEW;
	modified = 1;
	return _LS_OK;
}

/* 
 * Remove the entire property for the link. This takes effect
 * upon a flush or close.
 */
_Ls_lm_status _Ls_link::
prop_remove(_Tt_string propname)
{
#ifdef LM_LOCKED
	if (!locked) {
		return _LS_ERR_NOT_WRITABLE;
	}
#endif
	_Ls_lm_status err;
	err = init_props();
	if (err != _LS_OK) {
		return err;
	}
	_Ls_lm_prop_ptr prop;
	err = find_prop(propname, prop);
	if (err != _LS_OK) {
		return err;
	}
	prop->state = _LM_PROP_DELETED;
	prop->values = 0;
	modified = 1;
	return _LS_OK;
}

/* 
 * Return the name of the type of this link.
 */
_Ls_lm_status _Ls_link::
type_get(_Tt_string &typename)
{
	_Ls_lm_status err;

	if (_type.len() == 0) {
		if (is_new_link) {
			typename = "";
			return _LS_OK;
		}
		_Tt_string_list_ptr vals;
		err = prop_get(LS_LINK_TYPE_PROPERTY, vals);
		if (err != _LS_OK) {
			return err;
		}
		if (vals->count() == 0) {
			LOG_ERR(_LS_ERR_NO_TYPE, "No type property on link");
			return _LS_ERR_NO_TYPE;
		}
		_type = (*vals)[0];
	}
	typename = _type;
	return _LS_OK;
}

/* 
 * Set the type of this link.  Only allowed for newly created links.
 */
_Ls_lm_status _Ls_link::
type_set(_Tt_string typename)
{
	if (!is_new_link) {
		LOG_ERR(_LS_ERR_LINK_EXISTS,
			"Attempt to set type of existing link");
		return _LS_ERR_LINK_EXISTS;
	}
	_type = typename;
	return _LS_OK;
}

/* 
 * Return a link in progress, or create one if needed.
 */
_Ls_lm_status
_lm_open(_Tt_string linkid, _Ls_link_ptr &link, int forwrite)
{
	_Ls_lm_status err;

	// Search the open_links list for this linkid.
	_Ls_link_list_cursor linkp(*_Ls_link::open_links);
	while (linkp.next()) {
		if (linkp->_linkid == linkid) {
			break;
		}
	}
	if (linkp.is_valid()) {
		link = *linkp;
#ifdef LM_LOCKED
		if (forwrite && !link->locked) {
			// Open for write but the existing link is not locked
			err = link->linkdb->lock(link->_linkid);
			if (err != _LS_OK) {
				link = (_Ls_link *)0;
				return err;
			}
			link->locked = 1;
		}
#endif
		return _LS_OK;
	}
	// didn't find one, need to create a new one
	link = new _Ls_link;
	err = link->open(linkid, forwrite);
	if (err != _LS_OK) {
		link = (_Ls_link *)0;
		return err;
	}
	return _LS_OK;
}

/* 
 * Close this link by removing it from the saved list.  If this is the last
 * pointer to the link, it will get automatically destructed.
 */
_Ls_lm_status _Ls_link::
close()
{
	// Search the open_links list for this linkid.
	_Ls_link_list_cursor linkp(*open_links);
	while (linkp.next()) {
		if (linkp->_linkid == _linkid) {
			linkp.remove();
			return _LS_OK;
		}
	}
	// Didn't find it, we got messed up
	LOG_ERR(_LS_ERR_LOST_LINK, "Couldn't find link being closed");
	return _LS_ERR_LOST_LINK;
}

/* 
 * Turn an internal link structure into a handle for export
 */
_Ls_lm_status _Ls_link::
handle(Ls_link &lhandle)
{
	// for now, a handle is just a pointer to the link object
	lhandle = (Ls_link)this;
	// save this link, so it won't get garbage collected
	(*open_links)->append(this);
	return _LS_OK;
}

/* 
 * Look up the internal link structure for the handle
 */
_Ls_lm_status
_lm_lookup(Ls_link lhandle, _Ls_link_ptr &link)
{
	// For now, a handle is just a pointer to the link object
	// should check to make sure this link is on the open link list,
	//   this would prevent seg faults for out of date pointers
	link = (_Ls_link *)lhandle;
	return _LS_OK;
}

/* 
 * Initialize the statics needed by the link manager
 */
_Ls_lm_status
_lm_init()
{
	_Ls_link::open_links = new _Ls_link_list_ptr(new _Ls_link_list);
	_Ls_node::open_nodes = new _Ls_node_list_ptr(new _Ls_node_list);
	_Ls_linkdb::open_dbs = new _Ls_linkdb_list_ptr(new _Ls_linkdb_list);
	return _LS_OK;
}

/* 
 * Shutdown - flush all of the internal data structures
 */
_Ls_lm_status
_lm_fini()
{
	_Ls_link_list_cursor linkp(*_Ls_link::open_links);
	while (linkp.next()) {
		linkp.remove();
	}
	_Ls_node_list_cursor nodep(*_Ls_node::open_nodes);
	while (nodep.next()) {
		nodep.remove();
	}
	_Ls_linkdb_list_cursor dbp(*_Ls_linkdb::open_dbs);
	while (dbp.next()) {
		dbp.remove();
	}
	return _LS_OK;
}

/* 
 * Initialize the list of properties for this link by reading them in
 */
_Ls_lm_status _Ls_link::
init_props()
{
	_Ls_lm_status err;

//	if (_props.is_null()) {
		// Need to initialize the list of properties
		_Tt_string_list_ptr propnames;
		err = linkdb->propnames(_linkid, propnames);
		if (err != _LS_OK) {
			return err;
		}
		_props = new _Ls_lm_prop_list();
		_Ls_lm_prop_ptr prop;
		_Tt_string currprop("");
		_Tt_string_list_cursor propc(propnames);
		while (propc.next()) {
			if (currprop == *propc) {
				// already got this propname
				continue;
			}
			currprop = *propc;
			prop = new _Ls_lm_prop();
			prop->state = _LM_PROP_OLD;
			prop->propname = *propc;
			_props->append(prop);
		}
//	}
	return _LS_OK;
}

/* 
 * Initialize the list of values for a property
 */
_Ls_lm_status _Ls_link::
init_values(_Ls_lm_prop_ptr prop)
{
	if (prop->values.is_null()) {
		// Need to read the values for this property
		_Ls_lm_status err;

		err = linkdb->propvalue(_linkid, prop->propname, prop->values);
		if (err != _LS_OK) {
			return err;
		}
	}
	return _LS_OK;
}

/* 
 * Find the property in the list of props, initializing the list if necessary
 */
_Ls_lm_status _Ls_link::
find_prop(_Tt_string propname, _Ls_lm_prop_ptr &prop)
{
	_Ls_lm_status err;

	err = init_props();
	if (err != _LS_OK) {
		return err;
	}
	_Ls_lm_prop_list_cursor propc(_props);
	while (propc.next()) {
		if ((*propc)->propname == propname) {
			prop = *propc;
			return _LS_OK;
		}
	}
	return _LS_ERR_NOT_FOUND;
}

/* 
 * Get all of the changes made to this link and package them together for
 * shipment.  If no_ends is specified (usually for a "create"), don't include
 * the ends in the changes.  Unmark the changes since we are getting
 * the changes in order to write them out.
 *
 * NOTE:  the changes should stay until we get confirmation back that
 * the write was successful.
 */
_Ls_link_change_list_ptr _Ls_link::
get_changes(int no_ends)
{
	_Ls_link_change_list_ptr changes(new _Ls_link_change_list);
	if (!no_ends && origins_changed) {
		changes->append(_Ls_link_change_ptr
				(new _Ls_link_change(_LS_ORIGINS,
						     _origins)));
	}
	if (!no_ends && destinations_changed) {
		changes->append(_Ls_link_change_ptr
				(new _Ls_link_change(_LS_DESTINATIONS,
						     _destinations)));
	}
	if (! _props.is_null()) {
		_Ls_lm_prop_list_cursor propc(_props);
		while (propc.next()) {
			switch (propc->state) {
			      case _LM_PROP_OLD:
				// no change
				break;
			      case _LM_PROP_NEW:
				changes->append(_Ls_link_change_ptr
				     (new _Ls_link_change(_LS_SET_PROP,
							  propc->propname,
							  propc->values)));
				propc->state = _LM_PROP_OLD;
				break;
			      case _LM_PROP_DELETED:
				changes->append(_Ls_link_change_ptr
				     (new _Ls_link_change(_LS_REMOVE_PROP,
							  propc->propname)));
				propc.remove();
				break;
			}
		}
	}
	return changes;
}

/* 
 * Send a message which creates this link
 */
_Ls_lm_status _Ls_link::
create_msg(Tt_message &msg)
{
	_Tt_string arg;
	Tt_status tterr;
	int err;

	msg = tt_message_create();
	if (tt_is_err(tterr = tt_pointer_error(msg))) {
		LOG_ERR(tterr, "tt_message_create failed for create");
		return _LS_ERR_MSG;
	}
	tterr = tt_message_arg_add(msg, TT_IN, "string", _type);
	if (tt_is_err(tterr)) {
		LOG_ERR(tterr, "tt_message_arg_add failed for create");
		return _LS_ERR_MSG;
	}
	err = _ls_xdr_encode((xdrproc_t)_ls_xdr_node_list, &_origins, arg);
	if (!err) {
		LOG_ERR(_LS_ERR_XDR, "_ls_xdr_encode failed for origins");
		return _LS_ERR_XDR;
	}
	tterr = tt_message_barg_add(msg, TT_IN, "node_list",
				    (unsigned char *)(char *)arg, arg.len());
	if (tt_is_err(tterr)) {
		LOG_ERR(tterr, "tt_message_barg_add failed for create");
		return _LS_ERR_MSG;
	}
	err = _ls_xdr_encode((xdrproc_t)_ls_xdr_node_list,
			     &_destinations, arg);
	if (!err) {
		LOG_ERR(_LS_ERR_XDR, "_ls_xdr_encode failed for destinations");
		return _LS_ERR_XDR;
	}
	tterr = tt_message_barg_add(msg, TT_IN, "node_list",
				    (unsigned char *)(char *)arg, arg.len());
	if (tt_is_err(tterr)) {
		LOG_ERR(tterr, "tt_message_barg_add failed for create");
		return _LS_ERR_MSG;
	}
	_Ls_link_change_list_ptr changes = get_changes(1);
	err = _ls_xdr_encode((xdrproc_t)_ls_xdr_changes, &changes, arg);
	if (!err) {
		LOG_ERR(_LS_ERR_XDR, "_ls_xdr_encode failed for changes");
		return _LS_ERR_XDR;
	}
	tterr = tt_message_barg_add(msg, TT_IN, "link_changes",
				    (unsigned char *)(char *)arg, arg.len());
	if (tt_is_err(tterr)) {
		LOG_ERR(tterr, "tt_message_barg_add failed for create");
		return _LS_ERR_MSG;
	}
	tterr = tt_message_class_set(msg, TT_REQUEST);
	if (tt_is_err(tterr)) {
		LOG_ERR(tterr, "tt_message_class_set failed for create");
		return _LS_ERR_MSG;
	}
	tterr = tt_message_otype_set(msg, _type);
	if (tt_is_err(tterr)) {
		LOG_ERR(tterr, "tt_message_otype_set failed for create");
		return _LS_ERR_MSG;
	}
	tterr = tt_message_op_set(msg, "create");
	if (tt_is_err(tterr)) {
		LOG_ERR(tterr, "tt_message_op_set failed for create");
		return _LS_ERR_MSG;
	}
	tterr = tt_message_address_set(msg, TT_OTYPE);
	if (tt_is_err(tterr)) {
		LOG_ERR(tterr, "tt_message_address_set failed for create");
		return _LS_ERR_MSG;
	}
	return _LS_OK;
}

_Ls_lm_status _Ls_link::
update_msg(Tt_message &msg)
{
	_Tt_string arg;
	Tt_status tterr;
	int err;

	_Ls_link_change_list_ptr changes = get_changes();
	// send changes to link
	msg = tt_orequest_create(_linkid, "update");
	if (tt_is_err(tterr = tt_pointer_error(msg))) {
		LOG_ERR(tterr, "tt_orequest_create failed for update");
		return _LS_ERR_MSG;
	}
	err = _ls_xdr_encode((xdrproc_t)_ls_xdr_changes, &changes, arg);
	if (!err) {
		LOG_ERR(_LS_ERR_XDR, "_ls_xdr_encode failed for changes");
		return _LS_ERR_XDR;
	}
	tterr = tt_message_barg_add(msg, TT_IN, "link_changes",
				    (unsigned char *)(char *)arg, arg.len());
	if (tt_is_err(tterr)) {
		LOG_ERR(tterr, "tt_message_barg_add failed for update");
		return _LS_ERR_MSG;
	}
	return _LS_OK;
}

/* 
 * Send a message which checks this link
 */
_Ls_lm_status _Ls_link::
check_msg(Tt_message &msg)
{
	Tt_status tterr;

	msg = tt_orequest_create(_linkid, "check");
	if (tt_is_err(tterr = tt_pointer_error(msg))) {
		LOG_ERR(tterr, "tt_orequest_create failed for check");
		return _LS_ERR_MSG;
	}
	return _LS_OK;
}

/* 
 * Send a message which deletes this link
 */
_Ls_lm_status _Ls_link::
delete_msg(Tt_message &msg)
{
	Tt_status tterr;

	msg = tt_orequest_create(_linkid, "delete");
	if (tt_is_err(tterr = tt_pointer_error(msg))) {
		LOG_ERR(tterr, "tt_orequest_create failed for delete");
		return _LS_ERR_MSG;
	}
	return _LS_OK;
}

/* 
 * Create a link change record.  Changes are accumulated in a list then
 * applied all at once.  A change consists of a specification of the kind
 * of change (change an end or change a prop), and the new values.
 */
_Ls_link_change::
_Ls_link_change(_Ls_link_change_kind change, _Tt_string_list_ptr newvals)
{
	_change = change;
	_vals = newvals;
	_prop = "";
}

_Ls_link_change::
_Ls_link_change(_Ls_link_change_kind change, _Tt_string prop)
{
	_change = change;
	_prop = prop;
}

_Ls_link_change::
_Ls_link_change(_Ls_link_change_kind change, _Tt_string prop,
		_Tt_string_list_ptr newvals)
{
	_change = change;
	_prop = prop;
	_vals = newvals;
}

/* 
 * This null constructor is only used for XDR stuff
 */
_Ls_link_change::
_Ls_link_change()
{
}

_Ls_link_change::
~_Ls_link_change()
{
}

_Ls_link_change_kind _Ls_link_change::
kind()
{
	return _change;
}

_Tt_string_list_ptr _Ls_link_change::
vals()
{
	return _vals;
}

_Tt_string &_Ls_link_change::
prop()
{
	return _prop;
}

/* 
 * Write out and read in xdr representation of a link change
 */
bool_t _Ls_link_change::
xdr(XDR * xdrs)
{
        if (! xdr_int(xdrs, (int *)&_change)) {
		return 0;
	}
	if (! _prop.xdr(xdrs)) {
		return 0;
	}
	if (! _vals.xdr(xdrs)) {
		return 0;
	}
	return 1;
}

_Ls_lm_prop::
_Ls_lm_prop()
{
}

_Ls_lm_prop::
~_Ls_lm_prop()
{
}

