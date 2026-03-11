/*
 *
 * linkdb.cc - implementation of the link database class
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 * 
 */

#include <memory.h>
#include <lm/linkdb.h>
#include <lm/link.h>
#include <dm/dm.h>
#include <dm/dm_link_prop_record.h>
#include <dm/dm_link_ends_record.h>
#include <util/tt_log.h>

implement_list_of(_Ls_linkdb)

const char *_LS_LOCK = "_LINK_LOCK";

_Ls_linkdb::
_Ls_linkdb()
{
}

_Ls_linkdb::
~_Ls_linkdb()
{
	close();
}

/* 
 * Open the link database associated with the link nodeid
 */
_Ls_lm_status _Ls_linkdb::
open(_Tt_string nodeid)
{
	_Tt_string node = nodeid.unquote_nulls();
	_Tt_oid_ptr linkoid(new _Tt_oid);
	_Tt_dm_status dmerr;
	_Ls_lm_status err;

	dmerr = linkoid->open(node);
	if (dmerr == DM_CONVERSION_ERROR) {
		LOG_ERR(dmerr, "DM oid open failed");
		return _LS_ERR_BAD_OID;
	} else if (dmerr != DM_OK) {
		LOG_ERR(dmerr, "DM oid open failed");
		return _LS_ERR_DB;
	}
	err = open(linkoid->dbref());
	return err;
}

/* 
 * Open the link database associated with the dbref
 */
_Ls_lm_status _Ls_linkdb::
open(_Tt_dbref_ptr dbref)
{
	_Tt_dm_status dmerr;

	linkdbref = dbref;
	link_ends = new _Tt_db;
	dmerr = link_ends->open(linkdbref, DM_TABLE_LINK_ENDS);
	if (dmerr != DM_OK) {
		LOG_ERR(dmerr, "DM link_ends open failed");
		return _LS_ERR_DB;
	}
	link_props = new _Tt_db;
	dmerr = link_props->open(linkdbref, DM_TABLE_LINK_PROP);
	if (dmerr != DM_OK) {
		LOG_ERR(dmerr, "DM link_props open failed");
		return _LS_ERR_DB;
	}
	return _LS_OK;
}

/* 
 * Create a new link with the given data and return the linkid for it.
 */
_Ls_lm_status _Ls_linkdb::
link_create(_Ls_link_change_list_ptr changes, _Tt_string link_type,
	    _Tt_string &linkid)
{
	Tt_status tterr;
	char *link;
	gid_t group;
	mode_t mode;

	_Tt_string dbpath = linkdbref->db_path();
	if (dbpath.len() == 0) {
		LOG_ERR(-1, "DM dbref->db_path failed");
		return _LS_ERR_SPEC;
	}
	link = tt_spec_create(dbpath);
	if (tt_is_err(tterr = tt_pointer_error(link))) {
		LOG_ERR(tterr, "tt_spec_create failed");
		return _LS_ERR_SPEC;
	}
	tterr = tt_spec_type_set(link, link_type);
	if (tt_is_err(tterr)) {
		LOG_ERR(tterr, "tt_spec_type_set failed");
		return _LS_ERR_SPEC;
	}
	_Ls_link_change_list_cursor change_cursor(changes);
	_Ls_link_change_ptr change;
	_Tt_string access_val;
	while (change_cursor.next()) {
		change = *change_cursor;
		if (change->kind() == _LS_SET_PROP &&
		    change->prop() == TT_OBJECT_GROUP_PROPERTY) {
			access_val = (*(change->vals()))[0];
			memcpy((char *)&group, (char *)access_val,
			       sizeof(gid_t));
			break;
		}
	}
	mode = 0444;  // make oid read only
	tterr = tt_spec_bprop_set(link, TT_OBJECT_GROUP_PROPERTY,
				  (unsigned char *)&group,
				  sizeof(gid_t));
	if (tt_is_err(tterr)) {
		LOG_ERR(tterr, "tt_spec_bprop_set failed");
		return _LS_ERR_SPEC;
	}
	tterr = tt_spec_bprop_set(link, TT_OBJECT_MODE_PROPERTY,
				  (unsigned char *)&mode,
				  sizeof(mode_t));
	if (tt_is_err(tterr)) {
		LOG_ERR(tterr, "tt_spec_bprop_set failed");
		return _LS_ERR_SPEC;
	}
	tterr = tt_spec_write(link);
	if (tt_is_err(tterr)) {
		LOG_ERR(tterr, "tt_spec_write failed");
		return _LS_ERR_SPEC;
	}
	linkid = link;
	return write(linkid, changes);
}

/* 
 * Lock the specified link by writing a special lock property on the link
 */
_Ls_lm_status _Ls_linkdb::
lock(_Tt_string nodeid)
{
	_Tt_string node = nodeid.unquote_nulls();
	_Tt_key_ptr nodekey(new _Tt_key(node));
	_Tt_dm_status dmerr;

	_Tt_link_prop_record_ptr rec(new _Tt_link_prop_record);
	rec->set_linkkey(nodekey);
	rec->set_propname(_LS_LOCK);
	_Tt_string lockval("Link locked");
	rec->set_value(lockval);
	link_props->reset_read();
	dmerr = link_props->test_and_set(rec);
	if (dmerr == DM_RECORD_SET) {
		return _LS_ERR_LINK_LOCKED;
	}
	return _LS_OK;
}


/* 
 * Unlock the specified link by removing the special lock property on the link
 */
_Ls_lm_status _Ls_linkdb::
unlock(_Tt_string nodeid)
{
	_Tt_string node = nodeid.unquote_nulls();
	_Tt_key_ptr nodekey(new _Tt_key(node));
	_Tt_dm_status dmerr;

	_Tt_link_prop_record_ptr rec(new _Tt_link_prop_record);
	rec->set_linkkey(nodekey);
	rec->set_propname(_LS_LOCK);
	link_props->reset_read();
	dmerr = link_props->read(rec);
	if (dmerr == DM_NO_RECORD) {
		// Lock is gone?
		return _LS_OK;
	}
	dmerr = link_props->remove(rec);
	if (dmerr != DM_OK) {
		LOG_ERR(dmerr, "DM link_props->remove failed");
		return _LS_ERR_DB;
	}
	return _LS_OK;
}

/* 
 * Read in the ends of this link and return in the list
 */
_Ls_lm_status _Ls_linkdb::
ends(_Tt_string nodeid, _Tt_string_list_ptr &ends)
{
	_Tt_dm_status dmerr;
	_Tt_string node = nodeid.unquote_nulls();
	_Tt_key_ptr nodekey(new _Tt_key(node));
	_Tt_string linkedobj;

	ends = new _Tt_string_list;
	_Tt_link_ends_record_ptr rec(new _Tt_link_ends_record);
	rec->set_linkkey(nodekey);
	link_ends->reset_read();
	while ((dmerr = link_ends->read(rec)) == DM_OK) {
		rec->get_end(linkedobj);
		linkedobj = linkedobj.quote_nulls();
		ends->append(linkedobj);
	}
	switch (dmerr) {
	      case DM_OK:
	      case DM_NO_RECORD:
		break;
	      case DM_ACCESS_DENIED:
		return (_Ls_lm_status)TT_ERR_ACCESS;
	      default:
		LOG_ERR(dmerr, "DM link_ends->read failed");
		return _LS_ERR_DB;
	}
	return _LS_OK;
}

/* 
 * Read in the ends of this link and return in the list
 */
_Ls_lm_status _Ls_linkdb::
origins(_Tt_string nodeid, _Tt_string_list_ptr &ends)
{
	_Tt_dm_status dmerr;
	_Tt_string node = nodeid.unquote_nulls();
	_Tt_key_ptr nodekey(new _Tt_key(node));
	_Tt_string linkedobj;

	ends = new _Tt_string_list;
	_Tt_link_ends_record_ptr rec(new _Tt_link_ends_record);
	rec->set_linkkey(nodekey);
	link_ends->reset_read();
	while ((dmerr = link_ends->read(rec)) == DM_OK) {
		if (rec->dir() == 'F') {
			rec->get_end(linkedobj);
			linkedobj = linkedobj.quote_nulls();
			ends->append(linkedobj);
		}
	}
	switch (dmerr) {
	      case DM_OK:
	      case DM_NO_RECORD:
		break;
	      case DM_ACCESS_DENIED:
		return (_Ls_lm_status)TT_ERR_ACCESS;
	      default:
		LOG_ERR(dmerr, "DM link_ends->read failed");
		return _LS_ERR_DB;
	}
	return _LS_OK;
}

/* 
 * Read in the ends of this link and return in the list
 */
_Ls_lm_status _Ls_linkdb::
destinations(_Tt_string nodeid, _Tt_string_list_ptr &ends)
{
	_Tt_dm_status dmerr;
	_Tt_string node = nodeid.unquote_nulls();
	_Tt_key_ptr nodekey(new _Tt_key(node));
	_Tt_string linkedobj;

	ends = new _Tt_string_list;
	_Tt_link_ends_record_ptr rec(new _Tt_link_ends_record);
	rec->set_linkkey(nodekey);
	link_ends->reset_read();
	while ((dmerr = link_ends->read(rec)) == DM_OK) {
		if (rec->dir() == 'T') {
			rec->get_end(linkedobj);
			linkedobj = linkedobj.quote_nulls();
			ends->append(linkedobj);
		}
	}
	switch (dmerr) {
	      case DM_OK:
	      case DM_NO_RECORD:
		break;
	      case DM_ACCESS_DENIED:
		return (_Ls_lm_status)TT_ERR_ACCESS;
	      default:
		LOG_ERR(dmerr, "DM link_ends->read failed");
		return _LS_ERR_DB;
	}
	return _LS_OK;
}

/* 
 * Return the links for the node
 */
_Ls_lm_status _Ls_linkdb::
links(_Tt_string nodeid, _Tt_string_list_ptr &links)
{
	_Tt_dm_status dmerr;
	_Tt_string node = nodeid.unquote_nulls();
	_Tt_string link;

	links = new _Tt_string_list;
	_Tt_link_ends_record_ptr rec(new _Tt_link_ends_record);
	rec->set_endkey(node);
	link_ends->reset_read();
	while ((dmerr = link_ends->read(rec)) == DM_OK) {
		rec->get_link(link);
		link = link.quote_nulls();
		links->append(link);
	}
	switch (dmerr) {
	      case DM_OK:
	      case DM_NO_RECORD:
		break;
	      case DM_ACCESS_DENIED:
		return (_Ls_lm_status)TT_ERR_ACCESS;
	      default:
		LOG_ERR(dmerr, "DM link_ends->read failed");
		return _LS_ERR_DB;
	}
	return _LS_OK;
}

/* 
 * Return the incoming links for the node
 */
_Ls_lm_status _Ls_linkdb::
in_links(_Tt_string nodeid, _Tt_string_list_ptr &links)
{
	_Tt_dm_status dmerr;
	_Tt_string node = nodeid.unquote_nulls();
	_Tt_string link;

	links = new _Tt_string_list;
	_Tt_link_ends_record_ptr rec(new _Tt_link_ends_record);
	rec->set_endkey(node);
	link_ends->reset_read();
	while ((dmerr = link_ends->read(rec)) == DM_OK) {
		if (rec->dir() == 'T') {
			rec->get_link(link);
			link = link.quote_nulls();
			links->append(link);
		}
	}
	switch (dmerr) {
	      case DM_OK:
	      case DM_NO_RECORD:
		break;
	      case DM_ACCESS_DENIED:
		return (_Ls_lm_status)TT_ERR_ACCESS;
	      default:
		LOG_ERR(dmerr, "DM link_ends->read failed");
		return _LS_ERR_DB;
	}
	return _LS_OK;
}

/* 
 * Return the outgoing links for the node
 */
_Ls_lm_status _Ls_linkdb::
out_links(_Tt_string nodeid, _Tt_string_list_ptr &links)
{
	_Tt_dm_status dmerr;
	_Tt_string node = nodeid.unquote_nulls();
	_Tt_string link;

	links = new _Tt_string_list;
	_Tt_link_ends_record_ptr rec(new _Tt_link_ends_record);
	rec->set_endkey(node);
	link_ends->reset_read();
	while ((dmerr = link_ends->read(rec)) == DM_OK) {
		if (rec->dir() == 'F') {
			rec->get_link(link);
			link = link.quote_nulls();
			links->append(link);
		}
	}
	switch (dmerr) {
	      case DM_OK:
	      case DM_NO_RECORD:
		break;
	      case DM_ACCESS_DENIED:
		return (_Ls_lm_status)TT_ERR_ACCESS;
	      default:
		LOG_ERR(dmerr, "DM link_ends->read failed");
		return _LS_ERR_DB;
	}
	return _LS_OK;
}

/* 
 * Read in the propnames of this link and return in the list
 */
_Ls_lm_status _Ls_linkdb::
propnames(_Tt_string nodeid, _Tt_string_list_ptr &propnames)
{
	_Tt_dm_status dmerr;
	_Tt_string node = nodeid.unquote_nulls();
	_Tt_key_ptr nodekey(new _Tt_key(node));

	propnames = new _Tt_string_list;
	_Tt_link_prop_record_ptr rec(new _Tt_link_prop_record);
	rec->set_linkkey(nodekey);
	link_props->reset_read();
	while ((dmerr = link_props->read(rec)) == DM_OK) {
		propnames->append(rec->propname());
	}
	switch (dmerr) {
	      case DM_OK:
		break;
	      case DM_NO_RECORD:
		// just return the empty propnames list
		break;
	      case DM_ACCESS_DENIED:
		return (_Ls_lm_status)TT_ERR_ACCESS;
	      default:
		LOG_ERR(dmerr, "DM link_props->read failed");
		return _LS_ERR_DB;
	}
	return _LS_OK;
}

/* 
 * Return the values for the specified property of the link
 */
_Ls_lm_status _Ls_linkdb::
propvalue(_Tt_string nodeid, _Tt_string propname, _Tt_string_list_ptr &values)
{
	_Tt_dm_status dmerr;
	_Tt_string node = nodeid.unquote_nulls();
	_Tt_key_ptr nodekey(new _Tt_key(node));

	values = new _Tt_string_list;
	_Tt_link_prop_record_ptr rec(new _Tt_link_prop_record);
	rec->set_linkkey(nodekey);
	rec->set_propname(propname);
	link_props->reset_read();
	while ((dmerr = link_props->read(rec)) == DM_OK) {
		values->append(rec->value());
	}
	switch (dmerr) {
	      case DM_OK:
		break;
	      case DM_NO_RECORD:
		break;
	      case DM_ACCESS_DENIED:
		return (_Ls_lm_status)TT_ERR_ACCESS;
	      default:
		LOG_ERR(dmerr, "DM link_props->read failed");
		return _LS_ERR_DB;
	}
	return _LS_OK;
}

/* 
 * Write out the specified changes to the link, takes effect immediately
 */
_Ls_lm_status _Ls_linkdb::
write(_Tt_string nodeid, _Ls_link_change_list_ptr changes)
{
	_Ls_lm_status err;

	if (! master_db(nodeid)) {
		// can only write to the master db
		LOG_ERR(_LS_ERR_NOT_MASTER,
			"Attempt to write non master link");
		return _LS_ERR_NOT_MASTER;
	}
	_Tt_string_list_ptr link_objs;
	err = ends(nodeid, link_objs);
	if (err != _LS_OK) {
		return err;
	}
	_Tt_dbref_list_ptr old_link_dbs;
	err = dbrefs_for_nodes(link_objs, old_link_dbs);
	if (err != _LS_OK) {
		return err;
	}
	err = write_changes(nodeid, changes);
	if (err != _LS_OK) {
		// if can't write to master db, then we fail
		return err;
	}

/*
 * 	Now we need to update all of the replicated dbs.
 * 	We try to open each one and do the writes if it succeeds
 * 	If a db open fails, we return an error.
 *	NOTE!! We must open all of the dbs before doing any writes
 */
/* 
 * 	NOTE!!! when a node gets moved, the replicated link must move too!!
 */
	err = ends(nodeid, link_objs);
	if (err != _LS_OK) {
		return err;
	}
	_Tt_dbref_list_ptr new_link_dbs;
	err = dbrefs_for_nodes(link_objs, new_link_dbs);
	if (err != _LS_OK) {
		return err;
	}
	_Ls_linkdb_ptr linkdb(new _Ls_linkdb);
	_Tt_string node = nodeid.unquote_nulls();
	_Tt_key_ptr nodekey(new _Tt_key(node));
	_Tt_dbref_list_cursor dbnew;
	_Tt_dbref_list_cursor dbold;
	// First check to make sure the master db is still in the list
	int master_db_moved = 1;
	dbnew.reset(new_link_dbs);
	while (dbnew.next()) {
		if (*linkdbref == **dbnew) {
			// Whew, found it
			master_db_moved = 0;
			break;
		}
	}
	if (master_db_moved) {	
		// must designate a new db as the master
		// pick the first end node for the master db
		// NOTE: should make sure somewhere that there is at
		//	least one node left!
		if (new_link_dbs->count() == 0) {
			LOG_ERR(_LS_ERR_NO_ENDS,
				"Attempt to remove all ends to link");
			return _LS_ERR_NO_ENDS;
		}
		err = open((*new_link_dbs)[0]);
		if (err != _LS_OK) {
			return err;
		}
		_Tt_string dbpath = linkdbref->db_path();
		if (dbpath.len() == 0) {
			LOG_ERR(-1, "DM dbref->db_path failed");
			return _LS_ERR_DB;
		}
		char *newlink = tt_spec_move(nodeid, dbpath);
		Tt_status tterr;
		if (tt_is_err(tterr = tt_pointer_error(newlink))) {
			LOG_ERR(tterr, "tt_spec_move failed");
			return _LS_ERR_SPEC;
		}
		nodeid = newlink;
		node = nodeid.unquote_nulls();
		err = write_changes(nodeid, changes);
		if (err != _LS_OK) {
			return err;
		}
		update_linkid(node);
	}
		
	dbnew.reset(new_link_dbs);
	// check all of the current (new, after changes) dbs
	while (dbnew.next()) {
		if (*linkdbref == **dbnew) {
			// don't need to update the master db
			continue;
		}
		dbold.reset(old_link_dbs);
		while (dbold.next()) {
			if (**dbnew == **dbold) {
				// this is an old db, update it with changes
				err = linkdb->open(*dbnew);
				if (err != _LS_OK) {
					return err;
				} else {
					err = linkdb->write_changes(nodeid,
								    changes);
					if (err != _LS_OK) {
						return err;
					}
				}
				if (master_db_moved) {
					linkdb->update_linkid(node);
				}
				break;
			}
		}
		if (! dbold.is_valid()) {
			// This is a new db, need to copy the link there
			err = linkdb->open(*dbnew);
			if (err != _LS_OK) {
				return err;
			} else {
				err = copy_link(linkdb, nodekey);
				if (err != _LS_OK) {
					return err;
				}
			}
		}
	}
	// now remove the link from any db no longer needed
	dbold.reset(old_link_dbs);
	while (dbold.next()) {
		dbnew.reset(new_link_dbs);
		while (dbnew.next()) {
			if (**dbold == **dbnew) {
				break;
			}
		}
		if (! dbnew.is_valid()) {
			// didn't find it in new, need to remove link
			err = linkdb->open(*dbold);
			if (err != _LS_OK) {
				return err;
			} else {
				err = linkdb->delete_link(nodeid);
				if (err != _LS_OK) {
					return err;
				}
			}
		}
	}
	return _LS_OK;
}

_Ls_lm_status _Ls_linkdb::
write_changes(_Tt_string nodeid, _Ls_link_change_list_ptr changes)
{
	_Tt_string node = nodeid.unquote_nulls();
	_Tt_oid_ptr nodeoid(new _Tt_oid);
	_Tt_key_ptr nodekey(new _Tt_key(node));
	_Tt_link_ends_record_ptr endrec(new _Tt_link_ends_record);
	_Tt_link_prop_record_ptr proprec(new _Tt_link_prop_record);
	_Tt_string endnode;
	_Ls_lm_status err;
	_Tt_dm_status dmerr;
	uid_t uid;
	gid_t group;
	mode_t mode;
	int mode_changed = 0;

	dmerr = nodeoid->open(node);
	if (dmerr == DM_CONVERSION_ERROR) {
		LOG_ERR(dmerr, "DM oid open failed");
		return _LS_ERR_BAD_OID;
	} else if (dmerr != DM_OK) {
		LOG_ERR(dmerr, "DM oid open failed");
		return _LS_ERR_DB;
	}
	_Ls_link_change_list_cursor change_cursor(changes);
	_Ls_link_change_ptr change;
	_Tt_string access_val;
	uid = (uid_t)-1;
	// Check to see if this is a new link by getting the access info
	if (get_access(node, uid, group, mode) != DM_OK) {
		// must be new, write out the owner first, then add
		// the special props
		change_cursor.reset();
		while (change_cursor.next()) {
			change = *change_cursor;
			if (change->kind() == _LS_SET_PROP &&
			    change->prop() == TT_OBJECT_OWNER_PROPERTY) {
				access_val = (*(change->vals()))[0];
				memcpy((char *)&uid, (char *)access_val,
				       sizeof(uid_t));
				// remove it since we'll write it next
				change_cursor.remove();
			} else if (change->kind() == _LS_SET_PROP &&
				   change->prop() == TT_OBJECT_MODE_PROPERTY) {
				access_val = (*(change->vals()))[0];
				memcpy((char *)&mode, (char *)access_val,
				       sizeof(mode_t));
				// remove it since we need to write it last
				// in case it disables write permission
				mode_changed = 1;
				change_cursor.remove();
			}
		}
		if (uid == (uid_t)-1) {
			// The owner wasn't specified?
			return _LS_ERR;
		}
		err = init_access();
		if (err != _LS_OK) {
			return err;
		}
		dmerr = link_access->setuid(nodeoid, uid);
		if (dmerr != DM_OK) {
			LOG_ERR(dmerr, "DM link_access->setuid failed");
			return _LS_ERR_DB;
		}
		// Now set the special props
		link_props->reset_read();
		proprec->reset();
		proprec->set_linkkey(nodekey);
		proprec->set_propname(TT_OBJECT_OWNER_PROPERTY);
		proprec->set_value("");
		dmerr = link_props->write(proprec);
		switch (dmerr) {
		      case DM_OK:
			break;
		      case DM_ACCESS_DENIED:
			return (_Ls_lm_status)TT_ERR_ACCESS;
		      default:
			LOG_ERR(dmerr, "DM link_props->write failed");
			return _LS_ERR_DB;
		}
		link_props->reset_read();
		proprec->reset();
		proprec->set_linkkey(nodekey);
		proprec->set_propname(TT_OBJECT_GROUP_PROPERTY);
		proprec->set_value("");
		dmerr = link_props->write(proprec);
		switch (dmerr) {
		      case DM_OK:
			break;
		      case DM_ACCESS_DENIED:
			return (_Ls_lm_status)TT_ERR_ACCESS;
		      default:
			LOG_ERR(dmerr, "DM link_props->write failed");
			return _LS_ERR_DB;
		}
		link_props->reset_read();
		proprec->reset();
		proprec->set_linkkey(nodekey);
		proprec->set_propname(TT_OBJECT_MODE_PROPERTY);
		proprec->set_value("");
		dmerr = link_props->write(proprec);
		switch (dmerr) {
		      case DM_OK:
			break;
		      case DM_ACCESS_DENIED:
			return (_Ls_lm_status)TT_ERR_ACCESS;
		      default:
			LOG_ERR(dmerr, "DM link_props->write failed");
			return _LS_ERR_DB;
		}
	}
 	// Write out each change to the link.
	// A change is either a property change or an end change
	change_cursor.reset();
	while (change_cursor.next()) {
		change = *change_cursor;
		switch (change->kind()) {
		      case _LS_DESTINATIONS:
		      case _LS_ORIGINS:
		      {
			/* 
			 * For each end in the change list, add it if it isn't
			 * already there.  For every end not in the change
			 * list, remove it.
			 */
			_Tt_string_list_ptr current;
			char dir;
			if (change->kind() == _LS_ORIGINS) {
				err = origins(nodeid, current);
				if (err != _LS_OK) {
					return err;
				}
				dir = 'F';
			} else {
				err = destinations(nodeid, current);
				if (err != _LS_OK) {
					return err;
				}
				dir = 'T';
			}
			_Tt_string_list_cursor new_end(change->vals());
			_Tt_string_list_cursor old_end(current);
			while (new_end.next()) {
				// for each new end, see if already there
				old_end.reset();
				while (old_end.next()) {
					if (*new_end == *old_end) {
						break;
					}
				}
				if (!old_end.is_valid()) {
					// We didn't find this end, add it
					endrec->reset();
					endrec->set_linkkey(nodekey);
					endnode = (*new_end).unquote_nulls();
					endrec->set_endkey(endnode);
					endrec->set_dir(dir);
					endrec->set_link(node);
					endrec->set_end(endnode);
					dmerr= link_ends->write(endrec);
					switch (dmerr) {
					      case DM_OK:
						break;
					      case DM_ACCESS_DENIED:
						return (_Ls_lm_status)TT_ERR_ACCESS;
					      default:
						LOG_ERR(dmerr, "DM link_ends->write failed");
						return _LS_ERR_DB;
					}
				}
			}
			// now remove any old ends not in the new list
			old_end.reset();
			while (old_end.next()) {
				new_end.reset();
				while (new_end.next()) {
					if (*new_end == *old_end) {
						break;
					}
				}
				if (!new_end.is_valid()) {
					// not in new list, delete it
					endrec->reset();
					endrec->set_linkkey(nodekey);
					endrec->set_dir(dir);
					endnode = (*old_end).unquote_nulls();
					_Tt_key_ptr endkey(new _Tt_key(endnode));
					link_ends->reset_read();
					// find the end rec and remove it
					while (1) {
						dmerr =
						   link_ends->read(endrec);
						switch (dmerr) {
						      case DM_OK:
							break;
						      case DM_ACCESS_DENIED:
							return (_Ls_lm_status)TT_ERR_ACCESS;
						      default:
							LOG_ERR(dmerr, "DM link_ends->read failed");
							return _LS_ERR_DB;
						}
						if (*endkey ==
						    *(endrec->endkey())) {
							dmerr =
							   link_ends->
							       remove(endrec);
							switch (dmerr) {
							      case DM_OK:
								break;
							      case DM_ACCESS_DENIED:
								return (_Ls_lm_status)TT_ERR_ACCESS;
							      default:
								LOG_ERR(dmerr, "DM link_ends->remove failed");
								return _LS_ERR_DB;
							}
							break;
						}
					}
				}
			}
		      }
		      break;
		      case _LS_SET_PROP:
		      {
			if (change->prop() == TT_OBJECT_OWNER_PROPERTY) {
				access_val = (*(change->vals()))[0];
				memcpy((char *)&uid, (char *)access_val,
				       sizeof(uid_t));
				err = init_access();
				if (err != _LS_OK) {
					return err;
				}
				dmerr = link_access->setuid(nodeoid, uid);
				if (dmerr != DM_OK) {
					LOG_ERR(dmerr, "DM link_access->setuid failed");
					return _LS_ERR_DB;
				}
				break;
			}
			if (change->prop() == TT_OBJECT_GROUP_PROPERTY) {
				access_val = (*(change->vals()))[0];
				memcpy((char *)&group, (char *)access_val,
				       sizeof(gid_t));
				err = init_access();
				if (err != _LS_OK) {
					return err;
				}
				dmerr = link_access->setgroup(nodeoid, group);
				if (dmerr != DM_OK) {
					LOG_ERR(dmerr, "DM link_access->setgroup failed");
					return _LS_ERR_DB;
				}
				break;
			}
			if (change->prop() == TT_OBJECT_MODE_PROPERTY) {
				access_val = (*(change->vals()))[0];
				memcpy((char *)&mode, (char *)access_val,
				       sizeof(mode_t));
				err = init_access();
				if (err != _LS_OK) {
					return err;
				}
				dmerr = link_access->setmode(nodeoid, mode);
				if (dmerr != DM_OK) {
					LOG_ERR(dmerr, "DM link_access->setmode failed");
					return _LS_ERR_DB;
				}
				break;
			}
			_Tt_string_list_cursor value(change->vals());
			while (value.next()) {
				proprec->reset();
				proprec->set_linkkey(nodekey);
				proprec->set_propname(change->prop());
				proprec->set_value(*value);
				dmerr = link_props->write(proprec);
				switch (dmerr) {
				      case DM_OK:
					break;
				      case DM_ACCESS_DENIED:
					return (_Ls_lm_status)TT_ERR_ACCESS;
				      default:
					LOG_ERR(dmerr, "DM link_props->write failed");
					return _LS_ERR_DB;
				}
			}
		      }
		      break;
		      case _LS_REMOVE_PROP:
		      {
			proprec->reset();
			proprec->set_linkkey(nodekey);
			proprec->set_propname(change->prop());
			link_props->reset_read();
			while ((dmerr = link_props->read(proprec)) == DM_OK) {
				dmerr = link_props->remove(proprec);
				switch (dmerr) {
				      case DM_OK:
					break;
				      case DM_ACCESS_DENIED:
					return (_Ls_lm_status)TT_ERR_ACCESS;
				      default:
					LOG_ERR(dmerr, "DM link_props->remove failed");
					return _LS_ERR_DB;
				}
			}
			switch (dmerr) {
			      case DM_OK:
			      case DM_NO_RECORD:
				break;
			      case DM_ACCESS_DENIED:
				return (_Ls_lm_status)TT_ERR_ACCESS;
			      default:
				LOG_ERR(dmerr, "DM link_props->write failed");
				return _LS_ERR_DB;
			}
			break;
		      }
		      default:
		        LOG_ERR(-1, "Bad change record in write_changes");
			return _LS_ERR_INTERNAL;
		}
	}
	if (mode_changed) {
		// the mode was specified and we do it here at the end
		// to avoid permission problems
		err = init_access();
		if (err != _LS_OK) {
			return err;
		}
		dmerr = link_access->setmode(nodeoid, mode);
		if (dmerr != DM_OK) {
			LOG_ERR(dmerr, "DM link_access->setmode failed");
			return _LS_ERR_DB;
		}
	}
	return _LS_OK;
}

/* 
 * This link db is no longer needed.
 */
_Ls_lm_status _Ls_linkdb::
close()
{
	if (! link_ends.is_null()) {
		link_ends->close();
	}
	if (! link_props.is_null()) {
		link_props->close();
	}
	return _LS_OK;
}

_Ls_lm_status _Ls_linkdb::
destroy(_Tt_string nodeid)
{
	_Tt_string node = nodeid.unquote_nulls();
	_Tt_oid_ptr node_oid(new _Tt_oid);
	_Ls_lm_status err;
	_Tt_dm_status dmerr;

	// NOTE!! need to open all of the dbs first, so we don't
	// delete some of the links then fail

	if (! master_db(nodeid)) {
		// can only write to the master db
		LOG_ERR(_LS_ERR_NOT_MASTER,
			"Attempt to write non master link");
		return _LS_ERR_NOT_MASTER;
	}
	dmerr = node_oid->open(node);
	if (dmerr == DM_CONVERSION_ERROR) {
		LOG_ERR(dmerr, "DM oid open failed");
		return _LS_ERR_BAD_OID;
	} else if (dmerr != DM_OK) {
		LOG_ERR(dmerr, "DM oid open failed");
		return _LS_ERR_DB;
	}
	_Tt_string_list_ptr link_objs;
	err = ends(nodeid, link_objs);
	if (err != _LS_OK) {
		return err;
	}
	_Tt_dbref_list_ptr link_dbs;
	err = dbrefs_for_nodes(link_objs, link_dbs);
	if (err != _LS_OK) {
		return err;
	}
	_Ls_linkdb_ptr linkdb(new _Ls_linkdb);
	_Tt_dbref_list_cursor dbc(link_dbs);
	// delete all of the replicated links
	while (dbc.next()) {
		if (*linkdbref == **dbc) {
			// don't need to delete in the master db
			continue;
		}
		err = linkdb->open(*dbc);
		if (err != _LS_OK) {
			return err;
		} else {
			err = linkdb->delete_link(nodeid);
			if (err != _LS_OK) {
				return err;
			}
		}
	}
	// now delete the master
	err = delete_link(node_oid->key());
	if (err != _LS_OK) {
		return err;
	}
	return _LS_OK;
}

/* 
 * Copy the entire link to the specified db
 */
_Ls_lm_status _Ls_linkdb::
copy_link(_Ls_linkdb_ptr linkdb, _Tt_key_ptr linkkey)
{
	_Tt_dm_status dmerr;

	// copy the ends of the link
	_Tt_link_ends_record_ptr endrec(new _Tt_link_ends_record);
	endrec->set_linkkey(linkkey);
	link_ends->reset_read();
	while ((dmerr = link_ends->read(endrec)) == DM_OK) {
		endrec->setnew();
		dmerr = linkdb->link_ends->write(endrec);
		switch (dmerr) {
		      case DM_OK:
			break;
		      case DM_ACCESS_DENIED:
			return (_Ls_lm_status)TT_ERR_ACCESS;
		      default:
			LOG_ERR(dmerr, "DM link_ends->write failed");
			return _LS_ERR_DB;
		}
	}
	switch (dmerr) {
	      case DM_OK:
	      case DM_NO_RECORD:
		break;
	      case DM_ACCESS_DENIED:
		return (_Ls_lm_status)TT_ERR_ACCESS;
	      default:
		LOG_ERR(dmerr, "DM link_ends->read failed");
		return _LS_ERR_DB;
	}
	// copy the props of the link
	_Tt_link_prop_record_ptr proprec(new _Tt_link_prop_record);
	proprec->set_linkkey(linkkey);
	link_props->reset_read();
	while (link_props->read(proprec) == DM_OK) {
		proprec->setnew();
		dmerr = linkdb->link_props->write(proprec);
		if (dmerr != DM_OK) {
			LOG_ERR(dmerr, "DM link_prop->write failed");
			return _LS_ERR_DB;
		}
	}
	switch (dmerr) {
	      case DM_OK:
	      case DM_NO_RECORD:
		break;
	      case DM_ACCESS_DENIED:
		return (_Ls_lm_status)TT_ERR_ACCESS;
	      default:
		LOG_ERR(dmerr, "DM link_props->read failed");
		return _LS_ERR_DB;
	}
	return _LS_OK;
}

/* 
 * The link id has changed (due to changing the master link db), update
 * every record for this link key with the new link id.
 */
_Ls_lm_status _Ls_linkdb::
update_linkid(_Tt_string newnode)
{
	_Tt_oid_ptr node_oid(new _Tt_oid);
	_Tt_key_ptr nodekey;
	_Tt_dm_status dmerr;

	dmerr = node_oid->open(newnode);
	if (dmerr == DM_CONVERSION_ERROR) {
		LOG_ERR(dmerr, "DM oid open failed");
		return _LS_ERR_BAD_OID;
	} else if (dmerr != DM_OK) {
		LOG_ERR(dmerr, "DM oid open failed");
		return _LS_ERR_DB;
	}
	nodekey = node_oid->key();
	_Tt_link_ends_record_ptr endrec(new _Tt_link_ends_record);
	link_ends->reset_read();
	while (1) {
		endrec->reset();
		endrec->set_linkkey(nodekey);
		dmerr = link_ends->read(endrec);
		if (dmerr != DM_OK) {
			break;
		}
		endrec->set_link(newnode);
		dmerr = link_ends->write(endrec);
		if (dmerr != DM_OK) {
			LOG_ERR(dmerr, "DM link_ends->write failed");
			return _LS_ERR_DB;
		}
	}
	return _LS_OK;
}

_Ls_lm_status _Ls_linkdb::
delete_link(_Tt_string nodeid)
{
	_Tt_string node = nodeid.unquote_nulls();
	_Tt_oid_ptr node_oid(new _Tt_oid);
	_Tt_dm_status dmerr;

	dmerr = node_oid->open(node);
	if (dmerr == DM_CONVERSION_ERROR) {
		LOG_ERR(dmerr, "DM oid open failed");
		return _LS_ERR_BAD_OID;
	} else if (dmerr != DM_OK) {
		LOG_ERR(dmerr, "DM oid open failed");
		return _LS_ERR_DB;
	}
	return delete_link(node_oid->key());
}

_Ls_lm_status _Ls_linkdb::
delete_link(_Tt_key_ptr nodekey)
{
	_Tt_dm_status dmerr;

	// delete the ends of the link
	_Tt_link_ends_record_ptr endrec(new _Tt_link_ends_record);
	endrec->set_linkkey(nodekey);
	link_ends->reset_read();
	while ((dmerr = link_ends->read(endrec)) == DM_OK) {
		dmerr = link_ends->remove(endrec);
		switch (dmerr) {
		      case DM_OK:
			break;
		      case DM_ACCESS_DENIED:
			return (_Ls_lm_status)TT_ERR_ACCESS;
		      default:
			LOG_ERR(dmerr, "DM link_ends->remove failed");
			return _LS_ERR_DB;
		}
	}
	switch (dmerr) {
	      case DM_OK:
	      case DM_NO_RECORD:
		break;
	      case DM_ACCESS_DENIED:
		return (_Ls_lm_status)TT_ERR_ACCESS;
	      default:
		LOG_ERR(dmerr, "DM link_ends->read failed");
		return _LS_ERR_DB;
	}
	// delete the props of the link
	_Tt_link_prop_record_ptr proprec(new _Tt_link_prop_record);
	proprec->set_linkkey(nodekey);
	link_props->reset_read();
	while ((dmerr = link_props->read(proprec)) == DM_OK) {
		dmerr = link_props->remove(proprec);
		switch (dmerr) {
		      case DM_OK:
			break;
		      case DM_ACCESS_DENIED:
			return (_Ls_lm_status)TT_ERR_ACCESS;
		      default:
			LOG_ERR(dmerr, "DM link_props->remove failed");
			return _LS_ERR_DB;
		}
	}
	switch (dmerr) {
	      case DM_OK:
	      case DM_NO_RECORD:
		break;
	      case DM_ACCESS_DENIED:
		return (_Ls_lm_status)TT_ERR_ACCESS;
	      default:
		LOG_ERR(dmerr, "DM link_props->read failed");
		return _LS_ERR_DB;
	}
	return _LS_OK;
}

/* 
 * Return true if this is the master db for the link.
 */
int _Ls_linkdb::
master_db(_Tt_string linkid)
{
	_Tt_string node = linkid.unquote_nulls();
	_Tt_oid_ptr linkoid(new _Tt_oid);
	_Tt_dm_status dmerr;

	dmerr = linkoid->open(node);
	if (dmerr != DM_OK) {
		return 0;
	}
	return *linkdbref == *(linkoid->dbref());
}	

/* 
 * We have referenced this db, put it at the top of the list so the least
 * recently used dbs fall to the bottom of the list for gcing
 */
void _Ls_linkdb::
refed()
{
}

_Ls_lm_status _Ls_linkdb::
get_access(_Tt_string nodeid, uid_t &euid, gid_t &group, mode_t &mode)
{
	_Tt_dm_status dmerr;
	_Ls_lm_status err;

	err = init_access();
	if (err != _LS_OK) {
		return err;
	}
	_Tt_oid_ptr nodeoid(new _Tt_oid);
	dmerr = nodeoid->open(nodeid);
	if (dmerr == DM_CONVERSION_ERROR) {
		LOG_ERR(dmerr, "DM oid open failed");
		return _LS_ERR_BAD_OID;
	} else if (dmerr != DM_OK) {
		LOG_ERR(dmerr, "DM oid open failed");
		return _LS_ERR_DB;
	}
	dmerr = link_access->getaccess(nodeoid, euid, group, mode);
	if (dmerr != DM_OK) {
		// should check for access denied
		return _LS_ERR_DB;
	}
	return _LS_OK;
}

/* 
 * We assume that this link was gotten by asking for the links for a
 * node from a file.  When a file is opened, the db path for the links
 * is saved on a special list (and removed when the file is closed).
 */
char *
_tt_lm_get_linkdb_path(_Tt_string /*nodeid*/)
{
/* 	For each link db path on the special list, query that db to
 * 	see if the link key is found.  If so, return that path.
 * 	If no path works, use the path from the nodeid
 */
	return (char *)0;
}

/* 
 * Open a link database, either the master for the link, or a local one
 */
_Ls_lm_status
_ls_linkdb_open_link(_Tt_string linkid, _Ls_linkdb_ptr &linkdb, int master)
{
	_Tt_string node = linkid.unquote_nulls();
	_Tt_oid_ptr linkoid(new _Tt_oid);
	_Tt_dm_status dmerr;
	_Ls_lm_status err;

	dmerr = linkoid->open(node);
	if (dmerr == DM_CONVERSION_ERROR) {
		LOG_ERR(dmerr, "DM oid open failed");
		return _LS_ERR_BAD_OID;
	} else if (dmerr != DM_OK) {
		LOG_ERR(dmerr, "DM oid open failed");
		return _LS_ERR_DB;
	}
	_Tt_dbref_ptr linkdbref = linkoid->dbref();
	_Tt_key_ptr nodekey = linkoid->key();
	_Ls_linkdb_list_cursor dbc(*_Ls_linkdb::open_dbs);
	while (dbc.next()) {
		if (*linkdbref == *((*dbc)->linkdbref)) {
			// found the master link db on the list
			linkdb = *dbc;
			// move it to the top
			linkdb->refed();
			return _LS_OK;
		}
	}
	if (!master) {
		// the master isn't open, try to access each open db
		dbc.reset(*_Ls_linkdb::open_dbs);
		_Tt_link_ends_record_ptr rec(new _Tt_link_ends_record);
		while (dbc.next()) {
			rec->reset();
			rec->set_linkkey(nodekey);
			(*dbc)->link_ends->reset_read();
			dmerr = (*dbc)->link_ends->read(rec);
			if (dmerr == DM_NO_RECORD) {
				continue;
			} else if (dmerr != DM_OK) {
				// bad db?  remove from list??
				continue;
			} else {
				break;
			}
		}
		if (dbc.is_valid()) {
			// we found the db
			linkdb = *dbc;
			linkdb->refed();
			return _LS_OK;
		}
	}
	// didn't find it, open the master
	linkdb = new _Ls_linkdb;
	err = linkdb->open(linkdbref);
	if (err != _LS_OK) {
		return err;
	}
	(*_Ls_linkdb::open_dbs)->push(linkdb);
	if ((*_Ls_linkdb::open_dbs)->count() > _LS_MAX_OPEN_DBS) {
		clean_open_dbs();
	}
	return _LS_OK;
}

/* 
 * Open a link database for a node
 */
_Ls_lm_status
_ls_linkdb_open_node(_Tt_string nodeid, _Ls_linkdb_ptr &linkdb)
{
	_Tt_string node = nodeid.unquote_nulls();
	_Tt_oid_ptr nodeoid(new _Tt_oid);
	_Tt_dm_status dmerr;
	_Ls_lm_status err;

	dmerr = nodeoid->open(node);
	if (dmerr == DM_CONVERSION_ERROR) {
		LOG_ERR(dmerr, "DM oid open failed");
		return _LS_ERR_BAD_OID;
	} else if (dmerr != DM_OK) {
		LOG_ERR(dmerr, "DM oid open failed");
		return _LS_ERR_DB;
	}
	_Tt_dbref_ptr linkdbref = nodeoid->dbref();
	_Ls_linkdb_list_cursor dbc(*_Ls_linkdb::open_dbs);
	while (dbc.next()) {
		if (*linkdbref == *((*dbc)->linkdbref)) {
			// found the node db on the list
			linkdb = *dbc;
			// move it to the top
			linkdb->refed();
			return _LS_OK;
		}
	}
	// not already open
	linkdb = new _Ls_linkdb;
	err = linkdb->open(linkdbref);
	if (err != _LS_OK) {
		return err;
	}
	(*_Ls_linkdb::open_dbs)->push(linkdb);
	if ((*_Ls_linkdb::open_dbs)->count() > _LS_MAX_OPEN_DBS) {
		clean_open_dbs();
	}
	return _LS_OK;
}

/* 
 * Return the list of databases for the specified nodes
 */
_Ls_lm_status _Ls_linkdb::
dbrefs_for_nodes(_Tt_string_list_ptr nodes, _Tt_dbref_list_ptr &dbs)
{
	_Tt_dbref_list_cursor dbc;
	_Tt_oid_ptr oid(new _Tt_oid);
	_Tt_dbref_ptr db;
	_Tt_string node;
	_Tt_dm_status dmerr;

	dbs = new _Tt_dbref_list;
	_Tt_string_list_cursor nodec(nodes);
	while(nodec.next()) {
		node = (*nodec).unquote_nulls();
		dmerr = oid->open(node);
		if (dmerr == DM_CONVERSION_ERROR) {
			LOG_ERR(dmerr, "DM oid open failed");
			return _LS_ERR_BAD_OID;
		} else if (dmerr != DM_OK) {
			LOG_ERR(dmerr, "DM oid open failed");
			return _LS_ERR_DB;
		}
		db = oid->dbref();
		dbc.reset(dbs);
		while (dbc.next()) {
			if (**dbc == *db) {
				break;
			}
		}
		if (! dbc.is_valid()) {
			dbs->append(db);
		}
	}
	return _LS_OK;
}

_Ls_lm_status _Ls_linkdb::
init_access()
{
	_Tt_dm_status dmerr;

	if (link_access.is_null()) {
		link_access = new _Tt_db;
		dmerr = link_access->open(linkdbref,
					  DM_TABLE_LINK_ACCESS);
		if (dmerr != DM_OK) {
			LOG_ERR(dmerr, "DM link_access open failed");
			return _LS_ERR_DB;
		}
	}
	return _LS_OK;
}

void
clean_open_dbs()
{
}

