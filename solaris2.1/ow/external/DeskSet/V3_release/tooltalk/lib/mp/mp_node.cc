/*
 *  Tool Talk Message Passer - mp_node.cc
 *
 *  Copyright (c) 1990 Sun Microsystems, Inc.
 *
 *  Implementation of the _Tt_node member functions.
 */

#include <stdio.h>
#include <api/c/tt_c.h>
#include <mp/mp_node.h>
#include <dm/dm.h>
#include <dm/dm_docoid_path_record.h>
#include <dm/dm_oid_container_record.h>
#include <dm/dm_oid_prop_record.h>
#include <dm/dm_path.h>
#include <string.h>
#include <sysent.h>
#include <stdlib.h>
#include <sys/utsname.h>
#include <sys/stat.h>
#include <memory.h>

const char *MP_NODE_LOCK = "_NODE_LOCK";
const char *MP_TYPE_PROP = "_NODE_TYPE";
const char *MP_NEW_OIDKEY_PROP = "_NEW_OIDKEY";
const int _MP_CACHE_TIMEOUT = 5;
const int _MP_MAX_NODES = 110;
const int _MP_NODES_TO_REMOVE = 10;

/* 
 * Initialize the node data structures
 */
_Tt_node::
_Tt_node()
{
	modified = 0;
	new_node = 0;
	_doc_node = 0;
}

/*
 *  ~_Tt_node - close this node
 */
_Tt_node::
~_Tt_node()
{
}

/*
 *  Create a new node.  The path is used to create a new nodeid; the
 *  properties are initialized; and this node is added to the list of open
 *  nodes.
 */
_Tt_mp_status _Tt_node::
create(_Tt_string path)
{
	return create(path, (_Tt_key_ptr)0);
}

_Tt_mp_status _Tt_node::
create(_Tt_string path, _Tt_key_ptr key)
{
	_Tt_dm_status dm_err;

	if (modified || new_node) {
		return _MP_ERR;  // current contents of node needs writing out
	}
	_nodeoid = new _Tt_oid;
	// this is really dumb and should be fixed.  We've got an abspath
	// but oid->create needs a relative path (which it promptly converts
	// back into an abs path)
	_Tt_string relpath;
	dm_err = _tt_rel_path_of(path, relpath);
	if (dm_err != DM_OK) {
		return _MP_ERR;  // how to translate errors from dm to tt?
	}
	if (! key.is_null()) {
		// keep the same key, some people depend on that
		dm_err = _nodeoid->create(relpath, key);
	} else {
		dm_err = _nodeoid->create(relpath);
	}
	if (dm_err != DM_OK) {
		return _MP_ERR;  // how to translate errors from dm to tt?
	}
	_node = *_nodeoid;
	_nodekey = _nodeoid->key();
	_props = new _Tt_mp_prop_list;
	_path = path;
	add_new_node(this);
	new_node = 1;
	_doc_node = 0;
	last_mod = 0;
	_propdb = (_Tt_db *)0;
	_contdb = (_Tt_db *)0;
	_accessdb = (_Tt_db *)0;
	_docdb = (_Tt_db *)0;
	_type = (char *)0;
	return _MP_OK;
}

/* 
 * Destroys an object in the node database.  Find/read all properties of this
 * node from the database and then delete them.
 */
_Tt_mp_status _Tt_node::
destroy()
{
	_Tt_mp_status err;
	_Tt_dm_status dm_err;
	_Tt_oid_prop_record_ptr proprec;
	_Tt_oid_container_record_ptr contrec;

	if (_node.len() == 0) {
		return _MP_NO_NODE;
	}
	if (new_node) {
		// nothing to do, just flush the state
		modified = 0;
		new_node = 0;
		return _MP_OK;
	}
	err = propdb();
	if (err != _MP_OK) {
		return err;
	}
	err = contdb();
	if (err != _MP_OK) {
		return err;
	}
	// remove all of the properties for the node

	proprec = new _Tt_oid_prop_record();
	proprec->set_oidkey(_nodekey);
	while (1) {
		dm_err = _propdb->read(proprec);
		switch (dm_err) {
		      case DM_OK:
		      case DM_NO_RECORD:
			break;
		      case DM_ACCESS_DENIED:
			return _MP_ERR_ACCESS;
		      default:
			return _MP_ERR_DB;
		}
		if (dm_err == DM_NO_RECORD) {
			break;
		}
		dm_err = _propdb->remove(proprec);
		switch (dm_err) {
		      case DM_OK:
			break;
		      case DM_ACCESS_DENIED:
			return _MP_ERR_ACCESS;
		      default:
			return _MP_ERR_DB;
		}
	}
	// remove the oid to docoid mapping

	contrec = new _Tt_oid_container_record();
	contrec->set_oidkey(_nodekey);
	dm_err = _contdb->read(contrec);
	switch (dm_err) {
	      case DM_OK:
		break;
	      case DM_ACCESS_DENIED:
		return _MP_ERR_ACCESS;
	      default:
		return _MP_ERR_DB;
	}
	dm_err = _contdb->remove(contrec);
	switch (dm_err) {
	      case DM_OK:
	      case DM_NO_RECORD:
		break;
	      case DM_ACCESS_DENIED:
		return _MP_ERR_ACCESS;
	      default:
		return _MP_ERR_DB;
	}

	modified = 0;
	new_node = 0;
	return _MP_OK;
}


/* 
 * Open an existing node
 */
_Tt_mp_status _Tt_node::
open(_Tt_string nodeid)
{
	_Tt_dm_status dm_err;

	if (modified || new_node) {
		return _MP_ERR;  // current contents of node needs writing out
	}
	_node = nodeid;
	_nodeoid = new _Tt_oid;
	dm_err = _nodeoid->open(_node);
	if (dm_err != DM_OK) {
		return _MP_ERR;
	}
	_nodekey = _nodeoid->key();
	_propdb = (_Tt_db *)0;
	_contdb = (_Tt_db *)0;
	_accessdb = (_Tt_db *)0;
	_docdb = (_Tt_db *)0;
	_type = (char *)0;
	_path = (char *)0;
	new_node = 0;
	last_mod = 0;
	last_checked = 0;
	add_new_node(this);
	return _MP_OK;
}

_Tt_mp_status _Tt_node::
create_doc(_Tt_string path)
{
	_Tt_key_ptr	k(new _Tt_key);

	return(create_doc(path, k));
}


_Tt_mp_status _Tt_node::
create_doc(_Tt_string path, _Tt_key_ptr &key)
{
	_Tt_dm_status			dm_err;
	_Tt_docoid_path_record_ptr	docrec;
	_Tt_oid_ptr			docoid;

	docrec = new _Tt_docoid_path_record();
	docoid = new _Tt_oid();
	docrec->set_path(path);
	// this is really dumb and should be fixed.  We've got an abspath
	// but oid->create needs a relative path (which it promptly converts
	// back into an abs path)
	_Tt_string relpath;
	dm_err = _tt_rel_path_of(path, relpath);
	if (dm_err != DM_OK) {
		return _MP_ERR;  // how to translate errors from dm to tt?
	}
	dm_err = docoid->create(relpath);
	if (dm_err != DM_OK) {
		return _MP_ERR;
	}
	key = docoid->key();
	// write out the path to key mapping
	docrec->setnew();
	docrec->set_docoid_key(key);
	dm_err = _docdb->write(docrec);
	switch (dm_err) {
	      case DM_OK:
		break;
	      case DM_ACCESS_DENIED:
		return _MP_ERR_ACCESS;
	      default:
		return _MP_ERR_DB;
	}
	_path = path;
	_props = new _Tt_mp_prop_list;
	new_node = 1;
	_doc_node = 1;
	return _MP_OK;
}

/*
 *  open_doc - open this node as a document node with the given document path.
 *  Creates the document node if necessary.
 */

_Tt_mp_status _Tt_node::
open_doc(_Tt_string path)
{
	_Tt_mp_status		s;

	if (modified || new_node) {
		return _MP_ERR;  // current contents of node needs writing out
	}
	_path = path;
	/* Find the document's key and open the document's oid */
	_Tt_key_ptr dockey;
	/* open with path since _node is not yet known */
	if (_docdb.is_null()) {
		_docdb = new _Tt_db;
		// This needs to be fixed, but currently open_path expects
		// a relative path
		_Tt_string relpath;
		_Tt_dm_status dm_err;
		dm_err = _tt_rel_path_of(path, relpath);
		if (dm_err != DM_OK) {
			return _MP_ERR;
		}
		if (_docdb->open_path(relpath, DM_TABLE_DOCOID_PATH)
		    != DM_OK) {
			_docdb = (_Tt_db *)0;
			return _MP_ERR;
		}
	} else {
		_docdb->reset_read();
	}
	_Tt_docoid_path_record_ptr docrec(new _Tt_docoid_path_record);
	docrec->set_path(path);
	if (_docdb->read(docrec) == DM_OK) {
		dockey = docrec->docoid_key();
	} else {
		if ((s=create_doc(_path, dockey)) != _MP_OK) {
			return(s);
		}
	}
	_nodeoid = new _Tt_oid;
	// this is really dumb and should be fixed.  We've got an abspath
	// but oid->create needs a relative path (which it promptly converts
	// back into an abs path)
	_Tt_string relpath2;
	_Tt_dm_status dm_err;
	dm_err = _tt_rel_path_of(_path, relpath2);
	if (dm_err != DM_OK) {
		return _MP_ERR;  // how to translate errors from dm to tt?
	}
	if (_nodeoid->create(relpath2, dockey) != DM_OK) {
		return _MP_ERR;
	}
	/* initialize node info */
	_node = *_nodeoid;
	_nodekey = _nodeoid->key();
	add_new_node(this);
	last_mod = 0;
	_propdb = (_Tt_db *)0;
	_contdb = (_Tt_db *)0;
	_accessdb = (_Tt_db *)0;
	_type = "_doc_node";
	if (new_node) {
		// make the mode rw-rw-rw so file joins can be done
		mode_t mode = S_IRUSR+S_IWUSR+S_IRGRP+S_IWGRP+S_IROTH+S_IWOTH;
		_Tt_string doc_mode((unsigned char *)&mode, sizeof(mode_t));
		set_propval(TT_OBJECT_MODE_PROPERTY, doc_mode);
		_Tt_mp_lock_ptr lock;
		s = flush(lock);
		return s;
	}
	return _MP_OK;
}


/* 
 * Flush the node and remove it from the open nodes.
 */
_Tt_mp_status _Tt_node::
close()
{
	_Tt_mp_status err;
	_Tt_mp_lock_ptr lock;

	err = flush(lock);
	// remove this from _nodes
	_Tt_node_list_cursor nodec(*_nodes);
	while (nodec.next()) {
		if (nodec->_node == _node) {
			nodec.remove();
		}
	}

	/* close all databases */
	if (!_propdb.is_null() && (_propdb->close() != DM_OK)) {
		return _MP_ERR;
	}
	_propdb = (_Tt_db *)0;
	if (!_contdb.is_null() && (_contdb->close() != DM_OK)) {
		return _MP_ERR;
	}
	_contdb = (_Tt_db *)0;
	if (!_accessdb.is_null() && (_accessdb->close() != DM_OK)) {
		return _MP_ERR;
	}
	_accessdb = (_Tt_db *)0;
	if (!_docdb.is_null() && (_docdb->close() != DM_OK)) {
		return _MP_ERR;
	}
	_docdb = (_Tt_db *)0;
	if (err != _MP_OK) {
		return err;
	}
	return _MP_OK;
}

/* 
 * Write all changes to the database.
 */
_Tt_mp_status _Tt_node::
flush(_Tt_mp_lock_ptr &lock)
{
	_Tt_mp_status err;
	_Tt_dm_status dm_err;
	int		reinit_props = 0;

	if (_node.len() == 0) {
		return _MP_NO_NODE;
	}
	if (!(modified || new_node)) {
		return _MP_OK;
	}
	err = propdb();
	if (err != _MP_OK) {
		return err;
	}
	if (new_node) {
		// this is a new node to be created.
		// create the doc oid if needed,
		// write out the type and the access protection
		if (_type.len() == 0) {
			return _MP_ERR_TYPE; // no type defined
		}
		// Open the databases
		err = contdb();
		if (err != _MP_OK) {
			return err;
		}
		err = accessdb();
		if (err != _MP_OK) {
			return err;
		}
		err = docdb();
		if (err != _MP_OK) {
			return err;
		}
		err = add_to_doc();
		if (err != _MP_OK) {
			return err;
		}
		// write out the owner in the access table
		dm_err = _accessdb->setuid(_nodeoid);
		switch (dm_err) {
		      case DM_OK:
			break;
		      case DM_ACCESS_DENIED:
			return _MP_ERR_ACCESS;
		      default:
			return _MP_ERR_DB;
		}
		// Write out the special type property
		_Tt_oid_prop_record_ptr proprec(new _Tt_oid_prop_record);
		proprec->set_oidkey(_nodekey);
		proprec->set_propname(MP_TYPE_PROP);
		proprec->set_value(_type);
		dm_err = _propdb->write(proprec);
		switch (dm_err) {
		      case DM_OK:
			break;
		      case DM_ACCESS_DENIED:
			return _MP_ERR_ACCESS;
		      default:
			return _MP_ERR_DB;
		}
	}

	// Write out the modified properties
	_Tt_mp_prop_list_cursor propc(_props);
	_Tt_oid_prop_record_ptr proprec(new _Tt_oid_prop_record);
	proprec->set_oidkey(_nodekey);
#ifdef LOCKING
	// Check to see if the node is locked before writing
	// if the lock parameter is not null we'll assume we
	// already got the lock on this node.
	//
	// HACK: this should probably do more checking to see
	// whether the lock is still valid.
	if (lock.is_null()) {
		proprec->set_propname(MP_NODE_LOCK);
		dm_err = _propdb->read(proprec);
		if (dm_err != DM_NO_RECORD) {
			if (dm_err == DM_OK) {
				lock = new _Tt_mp_lock(proprec->value());
				return _MP_NODE_LOCKED;
			} else {
				return _MP_ERR_DB;
			}
		}
	}
#endif /* LOCKING */
	int owner_written = 0;
	while (propc.next()) {
		if ((*propc)->state == _MP_NODE_OLD) {
			continue;
		}
		if ((*propc)->propname == TT_OBJECT_OWNER_PROPERTY) {
			// This is the special user field, set specially
			err = accessdb();
			if (err != _MP_OK) {
				return err;
			}
			uid_t euid;
			memcpy((char *)&euid,
			       (char *)((*(*propc)->values)[0]->value),
			       sizeof(uid_t));
			dm_err = _accessdb->setuid(_nodeoid, euid);
			switch (dm_err) {
			      case DM_OK:
				break;
			      case DM_ACCESS_DENIED:
				return _MP_ERR_ACCESS;
			      default:
				return _MP_ERR_DB;
			}
			owner_written = 1;
		}
		if ((*propc)->propname == TT_OBJECT_GROUP_PROPERTY) {
			// This is the special group field, set specially
			err = accessdb();
			if (err != _MP_OK) {
				return err;
			}
			gid_t group;
			memcpy((char *)&group,
			       (char *)((*(*propc)->values)[0]->value),
			       sizeof(gid_t));
			dm_err = _accessdb->setgroup(_nodeoid, group);
			switch (dm_err) {
			      case DM_OK:
				break;
			      case DM_ACCESS_DENIED:
				return _MP_ERR_ACCESS;
			      default:
				return _MP_ERR_DB;
			}
		}
		if ((*propc)->propname == TT_OBJECT_MODE_PROPERTY) {
			// This is the special user field, set specially
			err = accessdb();
			if (err != _MP_OK) {
				return err;
			}
			mode_t mode;
			memcpy((char *)&mode,
			       (char *)((*(*propc)->values)[0]->value),
			       sizeof(mode_t));
			dm_err = _accessdb->setmode(_nodeoid, mode);
			switch (dm_err) {
			      case DM_OK:
				break;
			      case DM_ACCESS_DENIED:
				return _MP_ERR_ACCESS;
			      default:
				return _MP_ERR_DB;
			}
		}
		_Tt_mp_prop_value_list_cursor valc((*propc)->values);
		while (valc.next()) {
			proprec->reset();
			proprec->set_oidkey(_nodekey);
			switch ((*valc)->state) {
			      case _MP_NODE_OLD:
				break;
			      case _MP_NODE_NEW:
				proprec->setnew();
				if ((*valc)->index != 0) {
					// This is a replacement value
					proprec->set_record_num((*valc)->index);
					dm_err = _propdb->read(proprec);
					switch (dm_err) {
					      case DM_OK:
						break;
					      case DM_ACCESS_DENIED:
						return _MP_ERR_ACCESS;
					      default:
						return _MP_ERR_DB;
					}
				} else {
					// if the index or record
					// number is 0 for an existing
					// prop then we have to invoke
					// init_props at the end to
					// read in the right record
					// number for all the props.
					// Otherwise, prop deletion
					// won't work properly.

					// XXX: there should be a way
					// of getting the record
					// number when you do a write
					// of a new record!
					reinit_props = 1;
				}
				proprec->set_propname((*propc)->propname);
				proprec->set_value((*valc)->value);
				dm_err = _propdb->write(proprec);
				switch (dm_err) {
				      case DM_OK:
					break;
				      case DM_ACCESS_DENIED:
					return _MP_ERR_ACCESS;
				      default:
					return _MP_ERR_DB;
				}
				(*valc)->state = _MP_NODE_OLD;
				// remove the value from memory?
				break;
			      case _MP_NODE_DELETED:
				proprec->setnew();
				proprec->set_record_num((*valc)->index);
				dm_err = _propdb->read(proprec);
				switch (dm_err) {
				      case DM_OK:
					break;
				      case DM_ACCESS_DENIED:
					return _MP_ERR_ACCESS;
				      default:
					return _MP_ERR_DB;
				}
				dm_err = _propdb->remove(proprec);
				switch (dm_err) {
				      case DM_OK:
					break;
				      case DM_ACCESS_DENIED:
					return _MP_ERR_ACCESS;
				      default:
					return _MP_ERR_DB;
				}
				valc.remove();
				break;
			}
		}
		if ((*propc)->values->count() == 0) {
			propc.remove();
		} else {
			(*propc)->state = _MP_NODE_OLD;
		}
	}
	if (new_node && ! owner_written) {
		// For a new node, write out the owner record if not
		// already written
		proprec->reset();
		proprec->set_oidkey(_nodekey);
		proprec->set_propname(TT_OBJECT_OWNER_PROPERTY);
		// value doesn't matter, we use the access table
		proprec->set_value("");
		dm_err = _propdb->write(proprec);
		switch (dm_err) {
		      case DM_OK:
			break;
		      case DM_ACCESS_DENIED:
			return _MP_ERR_ACCESS;
		      default:
			return _MP_ERR_DB;
		}
	}
	// update the mod time for this node
	proprec->reset();
	proprec->set_oidkey(_nodekey);
	proprec->set_propname(_MP_NODE_MOD_PROP);
	dm_err = _propdb->read(proprec);
	switch (dm_err) {
	      case DM_OK:
	      case DM_NO_RECORD:
		break;
	      case DM_ACCESS_DENIED:
		return _MP_ERR_ACCESS;
	      default:
		return _MP_ERR_DB;
	}
	time_t tsecs;
	if (time(&tsecs) < 0) {
		tsecs = 0;
	}
	char asctime[16];
	sprintf(asctime, "%ld", (long)tsecs);
	proprec->set_value(asctime);
	dm_err = _propdb->write(proprec);
	switch (dm_err) {
	      case DM_OK:
		break;
	      case DM_ACCESS_DENIED:
		return _MP_ERR_ACCESS;
	      default:
		return _MP_ERR_DB;
	}
	if (reinit_props) {
		init_props(1);
	}
	modified = 0;
	new_node = 0;
  	return _MP_OK;
}

/* 
 * Return the nodeid for this node
 */
_Tt_mp_status _Tt_node::
nodeid(_Tt_string &node)
{
	if (_node.len() == 0) {
		return _MP_NO_NODE;
	}
	node = _node;
	return _MP_OK;
}

/* 
 * Return the type of this node
 */
_Tt_mp_status _Tt_node::
get_type(_Tt_string &typename)
{
	_Tt_mp_status err;
	_Tt_dm_status dm_err;

	if (_node.len() == 0) {
		return _MP_NO_NODE;
	}
	if (_type.len() != 0) {
		typename = _type;
		return _MP_OK;
	}
	err = propdb();
	if (err != _MP_OK) {
		return err;
	}
	dm_err = _propdb->gettype(_nodeoid, MP_TYPE_PROP, _type);
	switch (dm_err) {
	      case DM_OK:
		break;
	      case DM_ACCESS_DENIED:
		return _MP_ERR_ACCESS;
	      default:
		return _MP_ERR_DB;
	}

	typename = _type;
	return _MP_OK;
}

/* 
 * Set the type of this node.  This is only allowed for a new node.
 */
_Tt_mp_status _Tt_node::
set_type(_Tt_string typename)
{
	if (_node.len() == 0) {
		return _MP_NO_NODE;
	}
	if (!new_node) {
		return (_Tt_mp_status)TT_ERR_READONLY;
	}
	_type = typename;
	return _MP_OK;
}

/* 
 * Return the count of properties on this node.  While counting the
 * properties, build up a data structure which will allow us to directly
 * index each property name using its number
 */
_Tt_mp_status _Tt_node::
propnames_count(int &cnt)
{
	_Tt_mp_status err;
	_Tt_mp_prop_ptr prop;

	if (_node.len() == 0) {
		return _MP_NO_NODE;
	}
	err = init_props();
	if (err != _MP_OK) {
		return err;
	}
	cnt = _props->count();
	return _MP_OK;
}

/* 
 * Return the number of values on the specified property of the node
 */
_Tt_mp_status _Tt_node::
prop_count(_Tt_string propname, int &cnt)
{
	_Tt_mp_status err;
	_Tt_mp_prop_ptr prop;

	if (_node.len() == 0) {
		return _MP_NO_NODE;
	}
	err = find_prop(propname, prop);
	if (err != _MP_OK) {
		return err;
	}
	cnt = prop->val_count;
	return _MP_OK;
}

/* 
 * Return the nth property name for this node
 */
_Tt_mp_status _Tt_node::
get_propname(int n, _Tt_string &name)
{
	_Tt_mp_status err;

	if (_node.len() == 0) {
		return _MP_NO_NODE;
	}
	err = init_props();
	if (err != _MP_OK) {
		return err;
	}
	if (n < 0 || n >= _props->count()) {
		return _MP_ERR;
	}
	name = (*_props)[n]->propname;
	return _MP_OK;
}

/* 
 * Get the first value for this property
 */
_Tt_mp_status _Tt_node::
get_propval(_Tt_string propname, _Tt_string &value)
{
	return get_propval(propname, 0, value);
}

/* 
 * Get the ith value for this property
 */
_Tt_mp_status _Tt_node::
get_propval(_Tt_string propname, int i, _Tt_string &value)
{
	_Tt_mp_status err;
	_Tt_mp_prop_ptr prop;
	_Tt_mp_prop_value_list_cursor valc;
	_Tt_mp_prop_value_ptr pvalue;
	_Tt_dm_status dm_err;

	if (_node.len() == 0) {
		return _MP_NO_NODE;
	}
	if (propname == TT_OBJECT_OWNER_PROPERTY ||
	    propname == TT_OBJECT_GROUP_PROPERTY ||
	    propname == TT_OBJECT_MODE_PROPERTY) {
		// This is one of the special user field
		if (i != 0) {
			// only one value for this prop
			return _MP_ERR;
		}
		err = accessdb();
		if (err != _MP_OK) {
			return err;
		}
		uid_t euid;
		gid_t group;
		mode_t mode;
		dm_err = _accessdb->getaccess(_nodeoid, euid, group, mode);
		switch (dm_err) {
		      case DM_OK:
			break;
		      case DM_ACCESS_DENIED:
			return _MP_ERR_ACCESS;
		      default:
			return _MP_ERR_DB;
		}
		if (propname == TT_OBJECT_OWNER_PROPERTY) {
			value.set((unsigned char *)&euid, sizeof(euid));
		} else if (propname == TT_OBJECT_GROUP_PROPERTY) {
			if (group == (gid_t)-1) {
				return _MP_ERR;
			}
			value.set((unsigned char *)&group, sizeof(group));
		} else if (propname == TT_OBJECT_MODE_PROPERTY) {
			if (mode == (mode_t)-1) {
				return _MP_ERR;
			}
			value.set((unsigned char *)&mode, sizeof(mode));
		} else {
			return _MP_ERR;
		}
		return _MP_OK;
	}
	err = find_prop(propname, prop);
	if (err != _MP_OK) {
		return err;
	}
	if (i < 0 || i >= prop->val_count) {
		return _MP_ERR;
	}
	valc.reset(prop->values);
	valc.next();
	for (int j=0; j < i && valc.is_valid(); j++) {
		valc.next();
	}
	if (! valc.is_valid()) {
		return _MP_ERR;
	}
	pvalue = *valc;
	if (pvalue->state == _MP_NODE_NEW) {
		// this is a new value not in the db yet
		value = pvalue->value;
	} else {
		// get value from db
		_Tt_dm_status dm_err;
		_Tt_oid_prop_record_ptr proprec(new _Tt_oid_prop_record);
		proprec->set_oidkey(_nodekey);
		proprec->set_record_num(pvalue->index);
		err = propdb();
		if (err != _MP_OK) {
			return err;
		}
		_propdb->reset_read();
		dm_err = _propdb->read(proprec);
		switch (dm_err) {
		      case DM_OK:
			break;
		      case DM_ACCESS_DENIED:
			return _MP_ERR_ACCESS;
		      case DM_NO_RECORD:
			return _MP_NO_VALUE;
		      default:
			return _MP_ERR_DB;
		}
		value = proprec->value();
	}
	return _MP_OK;
}

/* 
 * Add the value to the property
 */
_Tt_mp_status _Tt_node::
add_propval(_Tt_string propname, _Tt_string value)
{
	_Tt_mp_status err;
	_Tt_mp_prop_ptr prop;

	if (_node.len() == 0) {
		return _MP_NO_NODE;
	}
	err = find_prop(propname, prop);
	if (err != _MP_OK) {
		// need to create a new property
		prop = new _Tt_mp_prop;
		prop->propname = propname;
		prop->state = _MP_NODE_NEW;
		prop->values = new _Tt_mp_prop_value_list;
		_props->append(prop);
	}
	_Tt_mp_prop_value_ptr pvalue(new _Tt_mp_prop_value);
	pvalue->value = value;
	pvalue->index = 0;
	pvalue->state = _MP_NODE_NEW;
	prop->values->append(pvalue);
	prop->val_count++;
	prop->state = _MP_NODE_NEW;
	modified = 1;
	return _MP_OK;
}

/* 
 * Set the property to be just this value
 */
_Tt_mp_status _Tt_node::
set_propval(_Tt_string propname, _Tt_string value, int use_test_and_set)
{
	_Tt_mp_status err;
	_Tt_mp_prop_ptr prop;
	_Tt_mp_prop_value_ptr pvalue;

	if (_node.len() == 0) {
		return _MP_NO_NODE;
	}
	if (use_test_and_set && !new_node) {
		err = propdb();
		if (err != _MP_OK) {
			return err;
		}

		_Tt_oid_prop_record_ptr proprec(new _Tt_oid_prop_record);
		proprec->set_oidkey(_nodekey);
		proprec->set_propname(propname);
		proprec->set_value(value);

		switch (_propdb->test_and_set(proprec)) {
		      case DM_OK:
			break;
		      case DM_RECORD_SET:
			return _MP_NODE_LOCKED;
		      case DM_ACCESS_DENIED:
			return _MP_ERR_ACCESS;
		      default:
			return _MP_ERR_DB;
		}
	}
	err = find_prop(propname, prop);
	if (err != _MP_OK) {
		if ((char *)0 == (char *)value) {
			// null means delete, but there is no prop
			return _MP_OK;
		}
		// need to create a new property
		prop = new _Tt_mp_prop;
		prop->propname = propname;
		prop->state = _MP_NODE_NEW;
		prop->values = new _Tt_mp_prop_value_list;
		_props->append(prop);
	}
	if (prop->values->count() == 0) {
		// can't happen?
		pvalue = new _Tt_mp_prop_value;
		pvalue->index = 0;
		pvalue->state = _MP_NODE_NEW;
		prop->values->append(pvalue);
		prop->val_count++;
	} else {
		pvalue = (*(prop->values))[0];
	}
	// if any values are added to a prop set its state
	// to _MP_NODE_NEW to indicate to flush() that this
	// prop needs to be examined.
	_Tt_mp_prop_value_list_cursor valc(prop->values);
	if ((char *)0 == (char *)value) {
		// a null value means delete the prop
		prop->state = _MP_NODE_NEW;
		while (valc.next()) {
			valc->state = _MP_NODE_DELETED;
			prop->val_count--;
		}
	} else {
		prop->state = _MP_NODE_NEW;
		pvalue->value = value;
		pvalue->state = _MP_NODE_NEW;
		// delete all of the other values
		valc.next();  // skip past the first value
		while (valc.next()) {
			valc->state = _MP_NODE_DELETED;
			prop->val_count--;
		}
	}
	modified = 1;
	return _MP_OK;
}


_Tt_mp_status _Tt_node::
del_propval(_Tt_string propname, int val_index)
{
	_Tt_mp_prop_ptr prop;
	_Tt_mp_status	err = find_prop(propname, prop, 0);

	if (err != _MP_OK) {
		return err;
	}
	_Tt_mp_prop_value_list_cursor	valc(prop->values);
	int				c_index = 0;

	while (valc.next()) {
		if (c_index == val_index) {
			valc->state = _MP_NODE_DELETED;
			prop->val_count--;

			return _MP_OK;
		}
		c_index++;
	}
	return _MP_NO_VALUE;
}


/* 
 * Lock this node.  This is done by writing out a special property which
 * indicates this node is locked.  If the node is locked, no writes can
 * be made.
 */
_Tt_mp_status _Tt_node::
#ifdef LOCKING
lock(_Tt_mp_lock_ptr &node_lock)
{
	_Tt_mp_status err;
	_Tt_dm_status dm_err;
	_Tt_mp_lock_ptr lock(new _Tt_mp_lock);

	err = propdb();
	if (err != _MP_OK) {
		return err;
	}
	_Tt_oid_prop_record_ptr proprec(new _Tt_oid_prop_record);
	proprec->set_oidkey(_nodekey);
	proprec->set_propname(MP_NODE_LOCK);
	proprec->set_value(lock->record());
	dm_err = _propdb->test_and_set(proprec);
	if (dm_err == DM_RECORD_SET) {
		node_lock = new _Tt_mp_lock(proprec->value());
		return _MP_NODE_LOCKED;
	} else if (dm_err == DM_OK) {
		node_lock = lock;
	} else {
		return _MP_ERR;
	}
#else
lock(_Tt_mp_lock_ptr&)
{
#endif
	return _MP_OK;
}

/* 
 * Unlock this node.  This is done by removing the special property which
 * indicates this node is locked.
 */
_Tt_mp_status _Tt_node::
unlock()
{
#ifdef LOCKING
	_Tt_mp_status err;
	_Tt_dm_status dm_err;
	_Tt_mp_lock_ptr lock(new _Tt_mp_lock);

	err = propdb();
	if (err != _MP_OK) {
		return err;
	}
	_Tt_oid_prop_record_ptr proprec(new _Tt_oid_prop_record);
	proprec->set_oidkey(_nodekey);
	proprec->set_propname(MP_NODE_LOCK);
	dm_err = _propdb->read(proprec);
	switch (dm_err) {
	      case DM_OK:
		break;
	      case DM_ACCESS_DENIED:
		return _MP_ERR_ACCESS;
	      default:
		return _MP_ERR_DB;
	}
	dm_err = _propdb->remove(proprec);
	switch (dm_err) {
	      case DM_OK:
		break;
	      case DM_ACCESS_DENIED:
		return _MP_ERR_ACCESS;
	      default:
		return _MP_ERR_DB;
	}
#endif
	return _MP_OK;
}

/* 
 * Return the doc node for this node.
 */
_Tt_mp_status _Tt_node::
doc_node(_Tt_string &docnode)
{
	_Tt_mp_status err;
	_Tt_dm_status dm_err;
	_Tt_oid_container_record_ptr contrec(new _Tt_oid_container_record);

	if (_node.len() == 0) {
		return _MP_NO_NODE;
	}
	err = contdb();
	if (err != _MP_OK) {
		return err;
	}
	contrec->set_oidkey(_nodekey);
	dm_err = _contdb->read(contrec);
	switch (dm_err) {
	      case DM_OK:
		break;
	      case DM_ACCESS_DENIED:
		return _MP_ERR_ACCESS;
	      default:
		return _MP_ERR_DB;
	}
	_Tt_oid_ptr node(new _Tt_oid);
	dm_err = node->open(_node);
	if (dm_err != DM_OK) {
		return _MP_ERR;
	}
	_Tt_oid_ptr doc(new _Tt_oid(node->dbref(), contrec->dockey()));
	docnode = *doc;
	return _MP_OK;
}

/* 
 * Return the network absolute path for the file which contains this node
 */
_Tt_mp_status _Tt_node::
path(_Tt_string &abs_path)
{
	_Tt_mp_status err;
	_Tt_dm_status dm_err;
	_Tt_oid_container_record_ptr contrec;
	_Tt_docoid_path_record_ptr pathrec;


	if (_node.len() == 0) {
		return _MP_NO_NODE;
	}
	if (_path.len() > 0) {
		abs_path = _path;
		return _MP_OK;
		
	}

	contrec = new _Tt_oid_container_record();
	pathrec = new _Tt_docoid_path_record();
	err = contdb();
	if (err != _MP_OK) {
		return err;
	}
	contrec->set_oidkey(_nodekey);
	dm_err = _contdb->read(contrec);
	if (dm_err != DM_OK) {
		// Assume we have a doc oid instead of a node
		pathrec->set_docoid_key(_nodekey);
	} else {
		pathrec->set_docoid_key(contrec->dockey());
	}
	err = docdb();
	if (err != _MP_OK) {
		return err;
	}
	dm_err = _docdb->read(pathrec);
	switch (dm_err) {
	      case DM_OK:
		break;
	      case DM_ACCESS_DENIED:
		return _MP_ERR_ACCESS;
	      default:
		return _MP_ERR_DB;
	}
	_path = pathrec->path();
	abs_path = _path;
	pathrec = (_Tt_docoid_path_record *)0;
	contrec = (_Tt_oid_container_record *)0;
	return _MP_OK;
}


/* 
 * _Tt_node::move
 * 
 * Moves this node to a new file (document) whose path is 'newpath'.
 * Assume the document object descriptor already exists.  The old oid has
 * a property called "NEW_OIDKEY" whose value is the key of the new oid
 * (forward address).  Returns the new oid (this node's oid if same
 * document).  Also returns one of the following codes:
 * 
 * _MP_OK	- successful
 * _MP_NO_NODE - this object is not yet a node
 * _MP_ERROR - error occurred
 * 
 * Dealing with moved nodes:
 * 
 * If this isn't a moved node (ie. NEW_OIDKEY isn't set) then the node
 * descriptor is moved to a new database as dictated by newpath and
 * NEW_OIDKEY is set for this node. Note that if newpath is in the same
 * disk partition the new_node will be the same and forwarding is
 * circumvented.
 * 
 * If this is a moved node then we invoke the following recursive
 * algorithm: 
 * 
 *            if (node.new_oidkey is not null) {
 * 		   status = move(node.new_oidkey, new_node);
 * 		   node.new_oidkey.new_oidkey = new_node;
 * 	   } else {
 * 		   ... do the move to the new db, set new_node ...
 * 		   node.new_oidkey = new_node;
 * 	   }
 * 
 * This algorithm is similar to the one used in open to chase down the
 * forwarding pointers until a "real" node is hit.
 */
_Tt_mp_status _Tt_node::
move(_Tt_string newpath, _Tt_string &new_nodeid)
{
	_Tt_mp_status err;
	_Tt_dm_status dm_err;

	if (_node.len() == 0) {
		return _MP_NO_NODE;
	}
	if (newpath.len() == 0) {
		return _MP_ERR;
	}
	if (new_node) {
		// we haven't written this node yet, just change the path
		_path = newpath;
		return _MP_OK;
	}
	_Tt_string node_path;
	err = path(node_path);
	if (err != _MP_OK) {
		return err;
	}
	if (newpath == node_path) {
		// we're not moving it really
		return _MP_OK;
	}
	_Tt_oid_container_record_ptr ocrec(new _Tt_oid_container_record);
	if (contdb() != _MP_OK) {
		return _MP_ERR;
	}
#ifdef LOCKING
	/* lock the old node */
	_Tt_mp_status result;
	_Tt_mp_lock_ptr node_lock;
	// this sure looks like a bad idea...
	while ((result = lock(node_lock)) == _MP_NODE_LOCKED);
	if (result != _MP_OK) {
		unlock();
		return _MP_ERR;
	}
#endif /* LOCKING */
	_Tt_dbref_ptr old_dbref, new_dbref;
	_Tt_oid_ptr oid(new _Tt_oid);
	if (oid->open(_node) != DM_OK) {
		unlock();
		return _MP_ERR;
	}
	old_dbref = oid->dbref();
	// this needs to be fixed - docpath_to_dbref wants a relative path
	_Tt_string relpath;
	dm_err = _tt_rel_path_of(newpath, relpath);
	if (dm_err != DM_OK) {
		return _MP_ERR;
	}
	if (_tt_dm->docpath_to_dbref(relpath, new_dbref) == DM_PATHMAP_FAILED) {
		unlock();
		return _MP_ERR;
	}
	_Tt_node_ptr newnode = this;
	if (*new_dbref == old_dbref) {
		new_nodeid = _node;
	} else {
		/* new document is in different partition from old doc */
		/* create a new node, with the same key(!) */
		newnode = new _Tt_node();
		if (newnode->create(newpath, _nodekey) != _MP_OK) {
			unlock();
			return _MP_ERR;
		}
		new_nodeid = newnode->_node;
		/*
		 * XXX What other fields do we need to duplicate?
		 * _props! _nodes?? modified? last_mod? last_checked?
		 */
		/* Set the type of the new node */
		/*
		 * XXX _type wasn't getting set when the node was
		 * re-opened after being flushed.  Shouldn't that
		 * be done somewhere like in ::open()?
		 */
		_Tt_string type;
		err = get_type(type);
		if (err != _MP_OK) {
			return err;
		}
		if (_type.len() > 0) {
			err = newnode->set_type(_type);
			if (err != _MP_OK) {
				return err;
			}
		}
		// add the doc to node mapping
		err = newnode->add_to_doc();
		if (err != _MP_OK) {
			unlock();
			return err;
		}
		/*  Move all properties to new node */
		_Tt_oid_prop_record_ptr proprec(new _Tt_oid_prop_record);
		proprec->set_oidkey(_nodekey);
		err = propdb();
		if (err != _MP_OK) {
			return err;
		}
		err = newnode->propdb();
		if (err != _MP_OK) {
			return err;
		}
		while ((dm_err = _propdb->read(proprec)) == DM_OK) {
			proprec->setnew();
			dm_err = newnode->_propdb->write(proprec);
			switch (dm_err) {
			      case DM_OK:
			      case DM_NO_RECORD:
				break;
			      case DM_ACCESS_DENIED:
				unlock();
				return _MP_ERR_ACCESS;
			      default:
				unlock();
				return _MP_ERR_DB;
			}
		}
		switch (dm_err) {
		      case DM_OK:
		      case DM_NO_RECORD:
			// if the new node has a forwarding pointer property
			// then delete it
			newnode->_propdb->reset_read();
			proprec->reset();
			proprec->set_oidkey(newnode->_nodekey);
			proprec->set_propname(MP_NEW_OIDKEY_PROP);
			dm_err = newnode->_propdb->read(proprec);
			if (dm_err == DM_OK) {
				newnode->_propdb->remove(proprec);
			}
			break;
		      case DM_ACCESS_DENIED:
			unlock();
			return _MP_ERR_ACCESS;
		      default:
			unlock();
			return _MP_ERR_DB;
		}

		/* delete all the old properties */
		_propdb->reset_read();
		proprec->reset();
		proprec->set_oidkey(_nodekey);
		while ((dm_err = _propdb->read(proprec)) == DM_OK) {
			_propdb->remove(proprec);
		}
		switch (dm_err) {
		      case DM_OK:
		      case DM_NO_RECORD:
			break;
		      case DM_ACCESS_DENIED:
			unlock();
			return _MP_ERR_ACCESS;
		      default:
			unlock();
			return _MP_ERR_DB;
		}
		/* set the new key as value of property "_NEW_OIDKEY" of
		   the old oid for forwarding purpose */
		proprec->reset();
		proprec->set_oidkey(_nodekey);
		proprec->set_propname(MP_NEW_OIDKEY_PROP);
		proprec->set_value(newnode->_node);
		dm_err = _propdb->write(proprec);
		switch (dm_err) {
		      case DM_OK:
			break;
		      case DM_ACCESS_DENIED:
			unlock();
			return _MP_ERR_ACCESS;
		      default:
			unlock();
			return _MP_ERR_DB;
		}
		fwd_node = newnode;
	}

	/* remove the old oid-container entry */
	ocrec->reset();
	ocrec->set_oidkey(_nodekey);
	_contdb->reset_read();
	dm_err = _contdb->read(ocrec);
	switch (dm_err) {
	      case DM_OK:
		break;
	      case DM_ACCESS_DENIED:
		unlock();
		return _MP_ERR_ACCESS;
	      default:
		unlock();
		return _MP_ERR_DB;
	}
	dm_err = _contdb->remove(ocrec);
	switch (dm_err) {
	      case DM_OK:
		break;
	      case DM_ACCESS_DENIED:
		unlock();
		return _MP_ERR_ACCESS;
	      default:
		unlock();
		return _MP_ERR_DB;
	}
        // add the doc to node mapping
        err = newnode->add_to_doc();
        if (err != _MP_OK) {
                unlock();
                return err;
        }
	unlock();
	return _MP_OK;

	/* ? If any procs are viewing doc then how are they notified of the
	   change ? What if they are editing the file and have not seen the
	   contents of the new object? */
}

/*
 * _Tt_node::move_doc() -
 */
_Tt_mp_status _Tt_node::
move_doc(_Tt_string newpath, _Tt_string &new_nodeid)
{
	_Tt_mp_status err;
	_Tt_dm_status dm_err;

	if (_node.len() == 0) {
		return _MP_NO_NODE;
	}
	if (newpath.len() == 0) {
		return _MP_ERR;
	}
	if (new_node) {
		// we haven't written this node yet, just change the path
		_path = newpath;
		return _MP_OK;
	}
	_Tt_string node_path;
	err = path(node_path);
	if (err != _MP_OK) {
		return err;
	}
	if (newpath == node_path) {
		// we're not moving it really
		return _MP_OK;
	}
	_Tt_oid_container_record_ptr ocrec(new _Tt_oid_container_record);
	if (contdb() != _MP_OK) {
		return _MP_ERR;
	}
#ifdef LOCKING
	/* lock the old node */
	_Tt_mp_status result;
	_Tt_mp_lock_ptr node_lock;
	// this sure looks like a bad idea...
	while ((result = lock(node_lock)) == _MP_NODE_LOCKED);
	if (result != _MP_OK) {
		unlock();
		return _MP_ERR;
	}
#endif /* LOCKING */
	_Tt_dbref_ptr old_dbref, new_dbref;
	_Tt_oid_ptr oid(new _Tt_oid);
	if (oid->open(_node) != DM_OK) {
		unlock();
		return _MP_ERR;
	}
	old_dbref = oid->dbref();
	// this needs to be fixed - docpath_to_dbref wants a relative path
	_Tt_string relpath;
	dm_err = _tt_rel_path_of(newpath, relpath);
	if (dm_err != DM_OK) {
		return _MP_ERR;
	}
	if (_tt_dm->docpath_to_dbref(relpath, new_dbref) == DM_PATHMAP_FAILED) {
		unlock();
		return _MP_ERR;
	}
	_Tt_node_ptr newnode = this;
	if (! (*new_dbref == old_dbref)) {
		/* new document is in different partition from old doc */
		/* create a new node, with the same key(!) */
		newnode = new _Tt_node();
		if (newnode->create(newpath, _nodekey) != _MP_OK) {
			unlock();
			return _MP_ERR;
		}
		new_nodeid = newnode->_node;
		/*  Move all properties to new node */
		_Tt_oid_prop_record_ptr proprec(new _Tt_oid_prop_record);
		proprec->set_oidkey(_nodekey);
		err = propdb();
		if (err != _MP_OK) {
			return err;
		}
		err = newnode->propdb();
		if (err != _MP_OK) {
			return err;
		}
		while ((dm_err = _propdb->read(proprec)) == DM_OK) {
			proprec->setnew();
			dm_err = newnode->_propdb->write(proprec);
			if (dm_err != DM_OK) {
				return _MP_ERR;
			}
		}
		switch (dm_err) {
		      case DM_OK:
		      case DM_NO_RECORD:
			break;
		      case DM_ACCESS_DENIED:
			unlock();
			return _MP_ERR_ACCESS;
		      default:
			unlock();
			return _MP_ERR_DB;
		}

		/* delete all the old properties */
		_propdb->reset_read();
		proprec->reset();
		proprec->set_oidkey(_nodekey);
		while ((dm_err = _propdb->read(proprec)) == DM_OK) {
			_propdb->remove(proprec);
		}
		switch (dm_err) {
		      case DM_OK:
		      case DM_NO_RECORD:
			break;
		      case DM_ACCESS_DENIED:
			unlock();
			return _MP_ERR_ACCESS;
		      default:
			unlock();
			return _MP_ERR_DB;
		}
		/*
		 * XXX Need to update all the oid_container records!!
		 */
		/*
		 * Set the new key as value of property "_NEW_OIDKEY" of
		 * the old oid for forwarding purposes.
		 *
		 * XXX Should doc nodes really have a forwarding pointer
		 * when they move? If they do, won't we open the wrong node
		 * when we open the old file?  But if they don't,
		 * might file-scoping go wrong?  I don't buy it.  BH 6/6/91
		 *
		proprec->reset();
		proprec->set_oidkey(_nodekey);
		proprec->set_propname(MP_NEW_OIDKEY_PROP);
		proprec->set_value(newnode->_node);
		dm_err = _propdb->write(proprec);
		switch (dm_err) {
		      case DM_OK:
			break;
		      case DM_ACCESS_DENIED:
			unlock();
			return _MP_ERR_ACCESS;
		      default:
			unlock();
			return _MP_ERR_DB;
		}
		 */
	}
	unlock();
	return _MP_OK;

	/* XXX If any procs are viewing doc then how are they notified of the
	   change? What if they are editing the file and have not seen the
	   contents of the new object? */

} /* _Tt_node::move_doc() */

/* 
 * Add a session to the special session property on the doc node.  This is
 * used for file joins.
 */
_Tt_mp_status _Tt_node::
add_session(_Tt_string session)
{
	_Tt_mp_status err;
	_Tt_dm_status dm_err;

	err = propdb();
	if (err != _MP_OK) {
		return err;
	}
	dm_err = _propdb->addsession(_nodeoid, session);
	switch (dm_err) {
	      case DM_OK:
		break;
	      case DM_ACCESS_DENIED:
		return _MP_ERR_ACCESS;
	      default:
		return _MP_ERR_DB;
	}
	last_checked = 0; // force a re-read of the props
	return _MP_OK;
}

/* 
 * Remove a session from the special session property on the doc node.  This is
 * used for file quits.
 */
_Tt_mp_status _Tt_node::
del_session(_Tt_string session)
{
	_Tt_mp_status err;
	_Tt_dm_status dm_err;

	err = propdb();
	if (err != _MP_OK) {
		return err;
	}
	dm_err = _propdb->delsession(_nodeoid, session);
	switch (dm_err) {
	      case DM_OK:
		break;
	      case DM_ACCESS_DENIED:
		return _MP_ERR_ACCESS;
	      default:
		return _MP_ERR_DB;
	}
	last_checked = 0; // force a re-read of the props
	return _MP_OK;
}

/* 
 * void _Tt_node::
 * print(FILE *fs) const
 * {
 * 	if (_node.len() == 0) {
 * 		fprintf(fs, "Node: empty\n");
 * 		return;
 * 	}
 * 	fprintf(fs, "Node:%s%s", modified?" modified":"", new_node?" new":"");
 * 	if (_type.len() != 0) {
 * 		fprintf(fs, " type ");
 * 		_type.print(fs);
 * 	}
 * 	if (_path.len() != 0) {
 * 		fprintf(fs, " path ");
 * 		_path.print(fs);
 * 	}
 * 	fprintf(fs, "\n");
 * 	if (! _props.is_null()) {
 * 		_props->print(fs);
 * 	}
 * }
 */

_Tt_mp_status _Tt_node::
propdb()
{
	_Tt_dm_status dm_err;

	if (_propdb.is_null()) {
		_propdb = new _Tt_db;
		dm_err = _propdb->open(_node, DM_TABLE_OID_PROP);
		if (dm_err != DM_OK) {
			_propdb = (_Tt_db *)0;
			return _MP_ERR_DBOPEN;
		}
	} else {
		_propdb->reset_read();
	}
	return _MP_OK;
}

_Tt_mp_status _Tt_node::
contdb()
{
	_Tt_dm_status dm_err;

	if (_contdb.is_null()) {
		_contdb = new _Tt_db;
		dm_err = _contdb->open(_node, DM_TABLE_OID_CONTAINER);
		if (dm_err != DM_OK) {
			_contdb = (_Tt_db *)0;
			return _MP_ERR_DBOPEN;
		}
	} else {
		_contdb->reset_read();
	}
	return _MP_OK;
}

_Tt_mp_status _Tt_node::
accessdb()
{
	_Tt_dm_status dm_err;

	if (_accessdb.is_null()) {
		_accessdb = new _Tt_db;
		dm_err = _accessdb->open(_node, DM_TABLE_OID_ACCESS);
		if (dm_err != DM_OK) {
			_accessdb = (_Tt_db *)0;
			return _MP_ERR_DBOPEN;
		}
	} else {
		_accessdb->reset_read();
	}
	return _MP_OK;
}

_Tt_mp_status _Tt_node::
docdb()
{
	_Tt_dm_status err;
	if (_docdb.is_null()) {
		_docdb = new _Tt_db;
		err = _docdb->open(_node, DM_TABLE_DOCOID_PATH);
		if (err != DM_OK) {
			_docdb = (_Tt_db *)0;
			return _MP_ERR_DBOPEN;
		}
	} else {
		_docdb->reset_read();
	}
	return _MP_OK;
}

/* 
 * Add a new node to the list of in memory nodes.  Remove some old ones
 * if the list grows too long.
 */
_Tt_mp_status _Tt_node::
add_new_node(_Tt_node_ptr node)
{
	if ((*_nodes)->count() > _MP_MAX_NODES) {
		_Tt_node_list_cursor nodec(*_nodes);
		int i = _MP_NODES_TO_REMOVE;
		while (i >= 0) {
			if (! nodec.next()) {
				break;
			}
			if (! nodec->modified) {
				nodec.remove();
				i--;
			}
		}
	}
	(*_nodes)->append(node);
	return _MP_OK;
}

/* 
 * Initialize the list of properties for this node by reading them in
 */
_Tt_mp_status _Tt_node::
init_props(int force_init)
{
	_Tt_mp_status err;
	_Tt_dm_status dm_err;
	_Tt_mp_prop_ptr prop;
	_Tt_oid_prop_record_ptr proprec;
	_Tt_mp_prop_list_cursor propc;
	_Tt_string propname;
	_Tt_mp_prop_value_ptr value;
	_Tt_mp_prop_value_list_cursor valc;
	int vals_done;

	if (new_node) {
		return _MP_OK;
	}
	if (_props.is_null()) {
		_props = new _Tt_mp_prop_list;
	} else if (!force_init && check_cache()) {
		return _MP_OK;
	}
	err = propdb();
	if (err != _MP_OK) {
		return err;
	}
	proprec = new _Tt_oid_prop_record;
	proprec->set_oidkey(_nodekey);
	dm_err = _propdb->read(proprec);
	while (1) {
		switch (dm_err) {
		      case DM_OK:
		      case DM_NO_RECORD:
			break;
		      case DM_ACCESS_DENIED:
			return _MP_ERR_ACCESS;
		      default:
			return _MP_ERR_DB;
		}
		if (dm_err != DM_OK) {
			break;
		}
		// Look for this prop in our list
		propc.reset(_props);
		propname = proprec->propname();
		if (propname == _MP_NODE_MOD_PROP) {
			// update our record of when it last was modified
			last_mod = (time_t)atoi(proprec->value());
		}
		prop = 0;
		while (propc.next()) {
			if (propc->propname == propname) {
				prop = *propc;
				break;
			}
		}
		if (prop.is_null()) {
			// This is a new prop
			prop = new _Tt_mp_prop;
			prop->propname = propname;
			prop->state = _MP_NODE_OLD;
			prop->values = new _Tt_mp_prop_value_list;
			_props->append(prop);
		}
		valc.reset(prop->values);
		vals_done = 0;
		while (1) {
			switch (dm_err) {
			      case DM_OK:
			      case DM_NO_RECORD:
				break;
			      case DM_ACCESS_DENIED:
				return _MP_ERR_ACCESS;
			      default:
				return _MP_ERR_DB;
			}
			if (dm_err != DM_OK) {
				break;
			}
			if (proprec->propname() != propname) {
				// new propname
				break;
			}
			if (! vals_done && ! valc.next()) {
				vals_done = 1;
			}
			if (vals_done) {
				// we are adding new values to the end
				value = new _Tt_mp_prop_value;
				value->index = proprec->record_num();
				value->state = _MP_NODE_OLD;
				prop->values->append(value);
				prop->val_count++;
			} else if (valc->index == 0) {
				valc->index = proprec->record_num();
			} else {
				//
				// XXX This probably breaks multi-client
				// node-prop cache consistency (which
				// didn't work anyway), but it fixes
				// multi-session file-scoped messaging.
				//
				valc->index = proprec->record_num();
			}
			dm_err = _propdb->read(proprec);
		}
		if (!vals_done) {
			while (valc.next()) {
				if (valc->state != _MP_NODE_NEW) {
					// this value has disappeared
					prop->val_count--;
					valc.remove();
				}
			}
		}
		if (dm_err == DM_NO_RECORD) {
			break;
		}
	}
	if (dm_err != DM_NO_RECORD) {
		return _MP_ERR_DB;
	}
	return _MP_OK;
}

/* 
 * Find the property in the list of props, initializing the list if necessary
 */
_Tt_mp_status _Tt_node::
find_prop(_Tt_string propname, _Tt_mp_prop_ptr &prop, int init)
{
	if (init) {
		_Tt_mp_status err;

		err = init_props();
		if (err != _MP_OK) {
			return err;
		}
	}

	_Tt_mp_prop_list_cursor propc(_props);
	while (propc.next()) {
		if ((*propc)->propname == propname) {
			prop = *propc;
			if (prop->values.is_null()) {
				prop->values = new _Tt_mp_prop_value_list;
			}
			return _MP_OK;
		}
	}
	return _MP_NO_VALUE;
}

time_t _Tt_node::
get_mod_time()
{
	_Tt_mp_status err;
	_Tt_dm_status dm_err;
	_Tt_oid_prop_record_ptr proprec(new _Tt_oid_prop_record);

	err = propdb();
	if (err != _MP_OK) {
		return 0;
	}
	proprec->set_oidkey(_nodekey);
	proprec->set_propname(_MP_NODE_MOD_PROP);
	dm_err = _propdb->read(proprec);
	if (dm_err == DM_NO_RECORD) {
		return 0;
	} else if (dm_err != DM_OK) {
		return 0;
	}
	return (time_t)atoi(proprec->value());
}

/* 
 * Returns 1 if the cache is ok, else returns 0 meaning that it must be
 * updated.
 */
int _Tt_node::
check_cache()
{
	time_t new_mod_time;

	if (new_node) {
		return 1;
	}
	if (last_checked + _MP_CACHE_TIMEOUT > time((time_t *)0)) {
		return 1;
	}
	time(&last_checked);
	new_mod_time = get_mod_time();
	if (last_mod == new_mod_time) {
		return 1;
	}
	return 0;
}

_Tt_mp_status _Tt_node::
add_to_doc()
{
	_Tt_mp_status err;
	_Tt_dm_status dm_err;

	if (_doc_node) {
		return _MP_OK;
	}
	// Get or create the doc oid
	_Tt_key_ptr dockey;
	_Tt_docoid_path_record_ptr docrec(new _Tt_docoid_path_record);
	docrec->set_path(_path);
	err = docdb();
	if (err != _MP_OK) {
		return err;
	}
	dm_err = _docdb->read(docrec);
	if (dm_err == DM_NO_RECORD) {
		// doc oid does not exist, need to create it
		// first create the docoid and get the key for it
		_Tt_oid_ptr docoid(new _Tt_oid);
		// this is really dumb and should be fixed.  We've got an abspath
		// but oid->create needs a relative path (which it promptly converts
		// back into an abs path)
		_Tt_string relpath;
		dm_err = _tt_rel_path_of(_path, relpath);
		if (dm_err != DM_OK) {
			return _MP_ERR;  // how to translate errors from dm to tt?
		}
		dm_err = docoid->create(relpath);
		if (dm_err != DM_OK) {
			return _MP_ERR_DBOPEN;
		}
		dockey = docoid->key();
		// write out the path to key mapping
		docrec->setnew();
		docrec->set_docoid_key(dockey);
		dm_err = _docdb->write(docrec);
		switch (dm_err) {
		      case DM_OK:
			break;
		      case DM_ACCESS_DENIED:
			return _MP_ERR_ACCESS;
		      default:
			return _MP_ERR_DB;
		}
	} else if (dm_err == DM_OK) {
		// found the existing doc oid, get its key
		dockey = docrec->docoid_key();
	} else {
		return _MP_ERR_DB;
	}
	// Add this node to the oid container mapping.
	_Tt_oid_container_record_ptr contrec
	    (new _Tt_oid_container_record);
	contrec->set_oidkey(_nodekey);
	err = contdb();
	if (err != _MP_OK) {
		return err;
	}
	dm_err = _contdb->read(contrec);
	switch (dm_err) {
	      case DM_OK:
		break;
	      case DM_ACCESS_DENIED:
		return _MP_ERR_ACCESS;
	      case DM_READ_FAILED:
	      case DM_NO_RECORD:
		contrec->set_dockey(dockey);
		_Tt_dm_status dm_err2;
		dm_err2 = _contdb->write(contrec);
		switch (dm_err2) {
		      case DM_OK:
			break;
		      case DM_ACCESS_DENIED:
			return _MP_ERR_ACCESS;
		      case DM_READ_FAILED:
		      case DM_NO_RECORD:
		      default:
			return _MP_ERR;
		}
		break;
	      default:
		return _MP_ERR;
	}
	return _MP_OK;
}

_Tt_mp_status
_tt_mp_node_init()
{
	if (_Tt_node::_nodes == (_Tt_node_list_ptr *)0) {
		_Tt_node::_nodes = new _Tt_node_list_ptr(new _Tt_node_list);
	}
	return _MP_OK;
}

_Tt_mp_status
_tt_mp_node_close()
{
	delete _Tt_node::_nodes;
	return _MP_OK;
}

_Tt_mp_status
_tt_mp_node(_Tt_string nodeid, _Tt_node_ptr &node)
{
	_Tt_mp_status	err;
	_Tt_mp_status	nerr;
	_Tt_node_ptr	fwd_node_ptr;
	_Tt_string	fwd_nodeid;
	_Tt_string	val;
	_Tt_string	t;
	_Tt_mp_lock_ptr	l;

	_Tt_node_list_cursor nodec(*_Tt_node::_nodes);
	while (nodec.next()) {
		if (nodec->_node == nodeid) {
			if (! nodec->fwd_node.is_null()) {
				node = nodec->fwd_node;
				nerr = _MP_STALE_NODEID;
			} else {
				node = *nodec;
				nerr = _MP_OK;
			}
			return nerr;
		}
	}

	// not found in cache, try to open node. If a node contains a
	// forwarding node prop then open the real node. This is done
	// by recursively invoking this function until a real node is
	// reached. At the return of the recursive call, the node
	// returned is the real node so the caller can set the
	// forwarding hint to the returned node. Of course, if the
	// forwarding hint was correct to begin with then nothing is
	// changed. 

	node = new _Tt_node;
	if ((err = node->open(nodeid)) == _MP_OK) {
		err = node->get_propval(MP_NEW_OIDKEY_PROP, val);
	} else {
		return err;
	}
	if (err == _MP_OK) {
		// recursively open the forwarded nodeid
		nerr = _tt_mp_node(val,fwd_node_ptr);
		switch (nerr) {
		      case _MP_OK:
		      case _MP_STALE_NODEID:
			break;
		      default:
			if (node->get_type(t) == _MP_OK) {
				// extraneous forwarding ptr, just
				// remove it.
				node->set_propval(MP_NEW_OIDKEY_PROP,
						  (char *)0);
				node->flush(l);
				return(_MP_OK);
			} else {
				// forwarding nodeid is corrupt
				return(nerr);
			}
			break;
		}
		err = fwd_node_ptr->nodeid(fwd_nodeid);
		if (err != _MP_OK) {
			return err;
		}
		if (nerr == _MP_STALE_NODEID) {
			// forwarded nodeid is also stale, fix the
			// reference in this node.

			node->set_propval(MP_NEW_OIDKEY_PROP, fwd_nodeid);
			node->flush(l);
		}
		node->fwd_node = fwd_node_ptr;
		node = fwd_node_ptr;
		return(_MP_STALE_NODEID);
	}

	return _MP_OK;
}

_Tt_node_list_ptr *_Tt_node::_nodes;

_Tt_mp_prop::
_Tt_mp_prop()
{
	val_count = 0;
}

_Tt_mp_prop::
~_Tt_mp_prop()
{
}

/* 
 * void _Tt_mp_prop::
 * print(FILE *fs) const
 * {
 * 	fputs("Property ", fs);
 * 	propname.print(fs);
 * 	fputs("\n", fs);
 * 	if (! values.is_null()) {
 * 		values->print(fs);
 * 		fputs("\n", fs);
 * 	}
 * }
 */

_Tt_mp_prop_value::
_Tt_mp_prop_value()
{
}

_Tt_mp_prop_value::
~_Tt_mp_prop_value()
{
}

void _Tt_mp_prop_value::
print(FILE *fs) const
{
	value.print(fs);
}

#include <stdlib.h>
#include <sys/param.h>
#include <sys/types.h>
#include <sys/time.h>
#include <osfcn.h>
#include <string.h>
#include "util/tt_port.h"

/* 
 * Create a new lock record, fill in the user, machine, and time
 */
_Tt_mp_lock::
_Tt_mp_lock()
{
	char *username;
	char hostname[MAXHOSTNAMELEN+1];
	username = getenv("USER");
	if (username == (char *)0) {
		username = "Unknown user";
	}
	user = username;
	if (_tt_gethostname(hostname, MAXHOSTNAMELEN+1) < 0) {
		strcpy(hostname, "Unknown host");
	}
	machine = hostname;
	locktime = time((time_t *)0);
}

_Tt_mp_lock::
~_Tt_mp_lock()
{
}

/* 
 * Convert the lock into a string message about who has the lock.
 */
_Tt_mp_lock::
operator _Tt_string()
{
	char lock[1000];
	sprintf(lock, "Locked by %s on host %s at %s", (char *)user,
		(char *)machine,
		locktime > (time_t)0 ? ctime(&locktime) : "unknown time");
	return lock;
}

/* 
 * Create a lock from a property record
 * NOTE: should be internationalized???
 */
_Tt_mp_lock::
_Tt_mp_lock(_Tt_string lock)
{
	// the string is of the form:
	// user|machine|time|readable time
	// where the | is an octal 001
	int pos;
	pos = lock.index('\001');
	if (pos < 0) {
		user = "Unknown user";
		machine = "Unknown machine";
		locktime = (time_t)-1;
		return;
	}
	user = lock.left(pos);
	lock = lock.mid(pos+1, lock.len());
	pos = lock.index('\001');
	if (pos < 0) {
		machine = "Unknown machine";
		locktime = (time_t)-1;
		return;
	}
	machine = lock.left(pos);
	lock = lock.mid(pos+1, lock.len());
	pos = lock.index('\001');
	if (pos < 0) {
		locktime = (time_t)-1;
		return;
	}
	locktime = atoi(lock.left(pos));
}

/* 
 * Convert the lock into a form for putting in a property record
 */
_Tt_string _Tt_mp_lock::
record()
{
	// Create a string of the form:
	// user|machine|time|readable time
	// where the | is really an octal 001
	char lock[1000];

	sprintf(lock, "%s\001%s\001%d\001%s", (char *)user, (char *)machine,
		locktime, ctime(&locktime));
	return lock;
}
