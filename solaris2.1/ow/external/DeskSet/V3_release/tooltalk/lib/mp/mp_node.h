/*
 *  Tool Talk Message Passer - mp_node.h
 *
 *  Copyright (c) 1990 Sun Microsystems, Inc.
 *
 *  Declaration of the _Tt_node member functions.  _Tt_node represents an
 *  in-memory representation of an object descriptor in a node database.
 */

#ifndef _MP_NODE_H
#define _MP_NODE_H

#include <util/tt_string.h>
#include <dm/dm.h>
#include <mp/mp_global.h>
#include <mp/mp_lock_utils.h>
#include <mp/mp_node_utils.h>


declare_list_of(_Tt_mp_prop);
declare_list_of(_Tt_mp_prop_value);

class _Tt_file;

class _Tt_node : public _Tt_object {
      public:
	_Tt_node();
	virtual ~_Tt_node();
	_Tt_mp_status	create(_Tt_string path);
	_Tt_mp_status	create(_Tt_string path, _Tt_key_ptr key);
	_Tt_mp_status	destroy();
	_Tt_mp_status	open(_Tt_string nodeid);
	_Tt_mp_status	create_doc(_Tt_string path);
	_Tt_mp_status	open_doc(_Tt_string path);
	_Tt_mp_status	close();
	_Tt_mp_status	flush(_Tt_mp_lock_ptr &lock);
	_Tt_node_ptr	fwd_node;
	_Tt_mp_status	nodeid(_Tt_string &node);
	_Tt_mp_status	get_type(_Tt_string &typename);
	_Tt_mp_status	set_type(_Tt_string typename);
	_Tt_mp_status	propnames_count(int &cnt);
	_Tt_mp_status	prop_count(_Tt_string propname, int &cnt);
	_Tt_mp_status	get_propname(int n, _Tt_string &name);
	_Tt_mp_status	get_propval(_Tt_string propname, _Tt_string &value);
	_Tt_mp_status	get_propval(_Tt_string propname, int i,
				    _Tt_string &value);
	_Tt_mp_status	add_propval(_Tt_string propname, _Tt_string value);
	_Tt_mp_status	set_propval(_Tt_string propname, _Tt_string value,
				    int use_test_and_set = 0);
	_Tt_mp_status	del_propval(_Tt_string propname, int val_index);
	_Tt_mp_status	lock(_Tt_mp_lock_ptr &node_lock);
	_Tt_mp_status	unlock();
	_Tt_mp_status	doc_node(_Tt_string &docnode);
	_Tt_mp_status	path(_Tt_string &abs_path);
	_Tt_mp_status	move(_Tt_string newpath, _Tt_string &new_node);
	_Tt_mp_status	move_doc(_Tt_string newpath, _Tt_string &new_node);
	_Tt_key_ptr	key() { return _nodekey; }
	_Tt_mp_status	add_session(_Tt_string session);
	_Tt_mp_status	del_session(_Tt_string session);
/*	void		print(FILE *fs = stdout) const; */
	friend _Tt_mp_status _tt_mp_node_init(void);
	friend _Tt_mp_status _tt_mp_node_close(void);
	friend _Tt_mp_status _tt_mp_node(_Tt_string nodeid, _Tt_node_ptr &node);
	friend 	class	_Tt_file;
      private:
	_Tt_mp_status	create_doc(_Tt_string path, _Tt_key_ptr &key);
	static _Tt_node_list_ptr *_nodes;
	_Tt_db_ptr	_propdb, _contdb, _accessdb, _docdb;
	_Tt_oid_ptr	_nodeoid;
	_Tt_string	_node, _type, _path;
	_Tt_key_ptr	_nodekey;
	int		modified, new_node, _doc_node;
	time_t		last_mod, last_checked;
	_Tt_mp_prop_list_ptr _props;

	_Tt_mp_status	propdb();
	_Tt_mp_status	contdb();
	_Tt_mp_status	accessdb();
	_Tt_mp_status	docdb();
	_Tt_mp_status	add_new_node(_Tt_node_ptr node);
	_Tt_mp_status	init_props(int force_init = 0);
	_Tt_mp_status	find_prop(_Tt_string propname,
				  _Tt_mp_prop_ptr &prop,
				  int init = 1);
	time_t		get_mod_time();
	int		check_cache();
	_Tt_mp_status	add_to_doc();
};

enum _Tt_mp_prop_state {
	_MP_NODE_OLD,
	_MP_NODE_NEW,
	_MP_NODE_DELETED
};

class _Tt_mp_prop : public _Tt_object {
      public:
	_Tt_mp_prop();
	virtual ~_Tt_mp_prop();
	_Tt_string	propname;
	_Tt_mp_prop_value_list_ptr values;
	_Tt_mp_prop_state state;
	int		val_count;
/*	void		print(FILE *fs = stdout) const; */
};

class _Tt_mp_prop_value : public _Tt_object {
      public:
	_Tt_mp_prop_value();
	virtual ~_Tt_mp_prop_value();
	_Tt_string	value;
	int		index;
	_Tt_mp_prop_state state;
	void		print(FILE *fs = stdout) const;
};

#include <sys/types.h>

class _Tt_mp_lock : public _Tt_object {
      public:
	_Tt_mp_lock();
	virtual ~_Tt_mp_lock();
	operator _Tt_string();
	friend class _Tt_node;
      private:
	_Tt_mp_lock(_Tt_string lock);
	_Tt_string	user;
	_Tt_string	machine;
	time_t		locktime;
	_Tt_string	record();
};

extern "C" {
void _print_mp_node(_Tt_node *node);
void _print_mp_prop(_Tt_mp_prop *prop);
void _print_mp_prop_value(_Tt_mp_prop_value *val);
}

#endif	/* _MP_NODE_H */
