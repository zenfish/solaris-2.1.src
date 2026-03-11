/*
 *
 * node.cc - implementation of the _Ls_node class
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 * 
 */

/* 
 * This class represents a node and is used by the Link Manager to handle
 * requests of links for nodes.  A node is opened, causing us to read in
 * a small amount of information about the node.  We put this node on a
 * list of nodes open.
 * This is so we don't open the same node more than once, thereby causing
 * problems.  Other methods allow the links for the node to be accessed.
 */

#include <lm/node.h>
#include <lm/linkdb.h>

implement_list_of(_Ls_node)

/* 
 * Constructor - create an empty node
 */
_Ls_node::
_Ls_node()
{
	_nodeid = "";
}

/* 
 * Destructor - close the node
 */
_Ls_node::
~_Ls_node()
{
}

/* 
 * Open the node by accessing the database
 */
_Ls_lm_status _Ls_node::
open(_Tt_string nodeid)
{
	_Ls_lm_status lm_err;

	_nodeid = nodeid;
	lm_err = _ls_linkdb_open_node(_nodeid, linkdb);
	if (lm_err != _LS_OK) {
		return lm_err;
	}
	return _LS_OK;
}

/* 
 * Return the list of links for the node
 */
_Ls_lm_status _Ls_node::
links_get(_Tt_string_list_ptr &links)
{
	_Ls_lm_status lm_err;

	if (_inlinks.is_null()) {
		lm_err = linkdb->in_links(_nodeid, _inlinks);
		if (lm_err != _LS_OK) {
			return lm_err;
		}
	}
	if (_outlinks.is_null()) {
		lm_err = linkdb->out_links(_nodeid, _outlinks);
		if (lm_err != _LS_OK) {
			return lm_err;
		}
	}
	links = new _Tt_string_list;
	links->append(_inlinks);
	links->append(_outlinks);
	return _LS_OK;
}

/* 
 * Return the list of incoming links for the node
 */
_Ls_lm_status _Ls_node::
in_links_get(_Tt_string_list_ptr &links)
{
	_Ls_lm_status lm_err;

	if (_inlinks.is_null()) {
		lm_err = linkdb->in_links(_nodeid, _inlinks);
		if (lm_err != _LS_OK) {
			return lm_err;
		}
	}
	links = _inlinks;
	return _LS_OK;
}

/* 
 * Return the list of outgoing links for the node
 */
_Ls_lm_status _Ls_node::
out_links_get(_Tt_string_list_ptr &links)
{
	_Ls_lm_status lm_err;

	if (_outlinks.is_null()) {
		lm_err = linkdb->out_links(_nodeid, _outlinks);
		if (lm_err != _LS_OK) {
			return lm_err;
		}
	}
	links = _outlinks;
	return _LS_OK;
}

/* 
 * Return a node from the open list, or create a new one
 */
_Ls_lm_status
_ls_node_open(_Tt_string nodeid, _Ls_node_ptr &node)
{
	_Ls_lm_status lm_err;
	_Ls_node_list_cursor nodep(*_Ls_node::open_nodes);

	while (nodep.next()) {
		if (nodep->_nodeid == nodeid) {
			node = *nodep;
			break;
		}
	}
	if (nodep.is_valid()) {
		return _LS_OK;
	}
	node = new _Ls_node;
	lm_err = node->open(nodeid);
	if (lm_err != _LS_OK) {
		return lm_err;
	}
	(*_Ls_node::open_nodes)->append(node);
	if ((*_Ls_node::open_nodes)->count() > _LS_MAX_OPEN_NODES) {
		clean_open_nodes();
	}
	return _LS_OK;
}

/* 
 * Clean out the list of open nodes, flushing the old ones.
 */
void
clean_open_nodes()
{
}
