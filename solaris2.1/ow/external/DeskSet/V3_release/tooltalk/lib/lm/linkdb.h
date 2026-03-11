/*
 *
 * linkdb.h - The interface to the link databases
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 * 
 */

#ifndef _LS_LINKDB_H
#define _LS_LINKDB_H

#include <lm/status.h>
#include <lm/ptr_defs.h>
#include <dm/dm_db.h>

const _LS_DB_VERSION = 0;
const _LS_MAX_OPEN_DBS = 10;

class _Ls_linkdb : public _Tt_object {
      public:
	_Ls_linkdb();
	~_Ls_linkdb();
	_Ls_lm_status open(_Tt_string nodeid);
	_Ls_lm_status open(_Tt_dbref_ptr dbref);
	_Ls_lm_status link_create(_Ls_link_change_list_ptr changes,
				  _Tt_string link_type, _Tt_string &linkid);
	_Ls_lm_status lock(_Tt_string nodeid);
	_Ls_lm_status unlock(_Tt_string nodeid);
	_Ls_lm_status ends(_Tt_string nodeid, _Tt_string_list_ptr &ends);
	_Ls_lm_status origins(_Tt_string nodeid, _Tt_string_list_ptr &ends);
	_Ls_lm_status destinations(_Tt_string nodeid, _Tt_string_list_ptr &ends);
	_Ls_lm_status links(_Tt_string nodeid, _Tt_string_list_ptr &links);
	_Ls_lm_status in_links(_Tt_string nodeid, _Tt_string_list_ptr &links);
	_Ls_lm_status out_links(_Tt_string nodeid, _Tt_string_list_ptr &links);
	_Ls_lm_status propnames(_Tt_string nodeid, _Tt_string_list_ptr &propnames);
	_Ls_lm_status propvalue(_Tt_string nodeid, _Tt_string propname,
			    _Tt_string_list_ptr &value);
	_Ls_lm_status write(_Tt_string nodeid, _Ls_link_change_list_ptr changes);
	_Ls_lm_status destroy(_Tt_string nodeid);
	_Ls_lm_status close();
	_Ls_lm_status get_access(_Tt_string nodeid, uid_t &euid,
				 gid_t &group, mode_t &mode);
	friend _Ls_lm_status _ls_linkdb_open_link(_Tt_string linkid,
						  _Ls_linkdb_ptr &linkdb,
						  int master = 0);
	friend _Ls_lm_status _ls_linkdb_open_node(_Tt_string nodeid,
						  _Ls_linkdb_ptr &linkdb);
	friend _Ls_lm_status _lm_init();
	friend _Ls_lm_status _lm_fini();
      private:
	static _Ls_linkdb_list_ptr *open_dbs;
	_Tt_dbref_ptr	linkdbref;
	_Tt_db_ptr	link_ends;
	_Tt_db_ptr	link_props;
	_Tt_db_ptr	link_access;
	int		master_db(_Tt_string linkid);
	void		refed();
	_Ls_lm_status	write_changes(_Tt_string nodeid,
				      _Ls_link_change_list_ptr changes);
	_Ls_lm_status	copy_link(_Ls_linkdb_ptr linkdb, _Tt_key_ptr linkkey);
	_Ls_lm_status	update_linkid(_Tt_string newnode);
	_Ls_lm_status	delete_link(_Tt_string nodeid);
	_Ls_lm_status	delete_link(_Tt_key_ptr nodekey);
	_Ls_lm_status	dbrefs_for_nodes(_Tt_string_list_ptr nodes,
					 _Tt_dbref_list_ptr &dbs);
	_Ls_lm_status	init_access();
	friend void	clean_open_dbs();
};

#endif /* _LS_LINKDB_H */
