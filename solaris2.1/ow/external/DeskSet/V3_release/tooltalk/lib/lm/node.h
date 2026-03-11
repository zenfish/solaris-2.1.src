/*
 *
 * node.h - link operations on nodes
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 * 
 */

#ifndef _LS_NODE_H
#define _LS_NODE_H

#include <lm/status.h>
#include <lm/ptr_defs.h>

const _LS_MAX_OPEN_NODES = 10;

class _Ls_node : public _Tt_object {
      public:
	_Ls_node();
	~_Ls_node();
	_Ls_lm_status open(_Tt_string nodeid);
	_Ls_lm_status links_get(_Tt_string_list_ptr &links);
	_Ls_lm_status in_links_get(_Tt_string_list_ptr &links);
	_Ls_lm_status out_links_get(_Tt_string_list_ptr &links);
	friend _Ls_lm_status _ls_node_open(_Tt_string nodeid,
					   _Ls_node_ptr &node);
	friend _Ls_lm_status _lm_init();
	friend _Ls_lm_status _lm_fini();
      private:
	static _Ls_node_list_ptr *open_nodes;
	_Tt_string		_nodeid;
	_Ls_linkdb_ptr		linkdb;
	_Tt_string_list_ptr	_inlinks, _outlinks;
	friend void	        clean_open_nodes();
};

#endif /* _LS_NODE_H */
