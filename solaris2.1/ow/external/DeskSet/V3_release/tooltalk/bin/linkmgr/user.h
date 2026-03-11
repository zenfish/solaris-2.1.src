/*
 *
 * user.h - object for storage of user data, such as user preferences
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 * 
 */

#ifndef _UI_USER_H
#define _UI_USER_H

#include <stdio.h>
// #include <stdlib.h>  /* for getenv() */
#include <api/c/ls_c.h>
#include <util/tt_list.h>
#include <util/tt_string.h>
#include "luis_api.h"
#include "luis_utils.h"
#include "ui_status.h"
#include "luis_utils.h"


declare_list_of(_Ui_prop)
class _Ui_prop : public _Tt_object {

	public:
	  _Ui_prop();
	  ~_Ui_prop();
	  _Tt_string		name();
	  _Tt_string		value();
	   
	   Ui_status  		name_set(_Tt_string name);
 	   Ui_status  		value_set(_Tt_string value);

	private:
	  _Tt_string		_name;
	  _Tt_string		_value;
};



class _Ui_user : public _Tt_object {
	public:
	  _Ui_user();
	  ~_Ui_user();
	  Ui_status  		open();
	  Ui_status  		write();
	  Ui_status  		set_factory_defaults(int custom_prop_flag);

	  _Tt_string_list_ptr	rname_labels();
	  _Tt_string		default_rname();
	  _Ui_prop_list_ptr	link_custom_props();
	  _Ui_prop_list_ptr	node_custom_props();
	  _Tt_string		default_filter();

	
	  Ui_status  	rname_labels_set(_Tt_string_list_ptr rname_labels);
	  Ui_status  	default_rname_set(_Tt_string default_filter);
	  Ui_status  	link_custom_props_set(_Ui_prop_list_ptr link_custom_props);
	  Ui_status  	node_custom_props_set(_Ui_prop_list_ptr node_custom_props);
	  Ui_status  	default_filter_set(_Tt_string default_filter);

	private:
	  
	  _Tt_string		_nodeid;

	  _Tt_string_list_ptr	_rname_labels;
	  _Tt_string		_default_rname;
	  _Ui_prop_list_ptr	_link_custom_props;
	  _Ui_prop_list_ptr	_node_custom_props;
	  _Tt_string		_default_filter;
  

};


/*
 * Procedure declarations
 */

_Ui_prop_list_ptr	alpha_prop_sort( _Ui_prop_list_ptr list);
		    		


#endif /* _UI_USER_H */
