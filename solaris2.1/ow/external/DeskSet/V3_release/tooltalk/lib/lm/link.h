/*
 *
 * link.h - the link class
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 * 
 */

#ifndef _LS_LINK_H
#define _LS_LINK_H

#include <lm/status.h>
#include <lm/ptr_defs.h>

enum _Ls_link_change_kind {
	_LS_ORIGINS,
	_LS_DESTINATIONS,
	_LS_SET_PROP,
	_LS_REMOVE_PROP
};

declare_list_of(_Ls_lm_prop);

class _Ls_link_change : public _Tt_object {
      public:
	_Ls_link_change(_Ls_link_change_kind change,
			_Tt_string_list_ptr newvals);
	_Ls_link_change(_Ls_link_change_kind change, _Tt_string prop);
	_Ls_link_change(_Ls_link_change_kind change, _Tt_string prop,
			_Tt_string_list_ptr newvals);
	_Ls_link_change();
	~_Ls_link_change();
	_Ls_link_change_kind kind();
	_Tt_string_list_ptr vals();
	_Tt_string &prop();
	bool_t xdr(XDR *xdrs);
      private:
	_Ls_link_change_kind _change;
	_Tt_string _prop;
	_Tt_string_list_ptr _vals;
};

class _Ls_link : public _Tt_object {
      public:
	_Ls_link();
	~_Ls_link();
	_Ls_lm_status create();
	_Ls_lm_status open(_Tt_string linkid, int forwrite = 0);
	_Ls_lm_status flush(Tt_message &msg);
	_Ls_lm_status write();
	_Ls_lm_status write(_Ls_link_change_list_ptr changes);
	_Ls_lm_status destroy(Tt_message &msg);
	_Ls_lm_status link_nodeid(_Tt_string &linkid);
	_Ls_lm_status check(Tt_message &msg);
	_Ls_lm_status follow(_Tt_string from_node, Tt_message &msg);
	_Ls_lm_status origins_get(_Tt_string_list_ptr &origins);
	_Ls_lm_status origins_set(_Tt_string_list_ptr origins);
	_Ls_lm_status destinations_get(_Tt_string_list_ptr &dests);
	_Ls_lm_status destinations_set(_Tt_string_list_ptr dests);
	_Ls_lm_status propnames_get(_Tt_string_list_ptr &propnames);
	_Ls_lm_status prop_get(_Tt_string propname, _Tt_string_list_ptr &value);
	_Ls_lm_status prop_set(_Tt_string propname, _Tt_string_list_ptr value);
	_Ls_lm_status prop_remove(_Tt_string propname);
	_Ls_lm_status type_get(_Tt_string &typename);
	_Ls_lm_status type_set(_Tt_string typename);
	friend _Ls_lm_status _lm_open(_Tt_string linkid, _Ls_link_ptr &link,
				      int forwrite = 0);
	_Ls_lm_status close();
	_Ls_lm_status handle(Ls_link &lhandle);
	friend _Ls_lm_status _lm_lookup(Ls_link lhandle, _Ls_link_ptr &link);
	friend _Ls_lm_status _lm_init();
	friend _Ls_lm_status _lm_fini();

      private:
	static _Ls_link_list_ptr *open_links;
	_Tt_string	_linkid, _type;
	_Ls_linkdb_ptr	linkdb;
	_Tt_string_list_ptr _origins, _destinations;
	_Ls_lm_prop_list_ptr _props;
	int		modified, origins_changed, destinations_changed;
	int		link_seq;
	int		is_new_link;
	int		locked;
	_Ls_lm_status	init_props();
	_Ls_lm_status	init_values(_Ls_lm_prop_ptr prop);
	_Ls_lm_status	find_prop(_Tt_string propname, _Ls_lm_prop_ptr &prop);
	_Ls_link_change_list_ptr get_changes(int no_ends = 0);
	_Ls_lm_status	create_msg(Tt_message &msg);
	_Ls_lm_status	update_msg(Tt_message &msg);
	_Ls_lm_status	delete_msg(Tt_message &msg);
	_Ls_lm_status	check_msg(Tt_message &msg);
};

enum _Ls_lm_prop_state {
	_LM_PROP_OLD,
	_LM_PROP_NEW,
	_LM_PROP_DELETED
};

class _Ls_lm_prop : public _Tt_object {
      public:
	_Ls_lm_prop();
	~_Ls_lm_prop();
	_Tt_string	propname;
	_Tt_string_list_ptr values;
	_Ls_lm_prop_state state;
};

#endif /* _LS_LINK_H */
