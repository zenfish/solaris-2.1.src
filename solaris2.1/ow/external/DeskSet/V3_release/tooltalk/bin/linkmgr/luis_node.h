/*
 * luis_node.h - In-core data about a ToolTalk node.
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef	_LUIS_NODE_H
#define	_LUIS_NODE_H

#include <api/c/ls_c.h>
#include "ui_status.h"
#include "user.h"
#include "luis_link.h"   /* for 2 custom prop utility routines */


/*
 * SET() - Set a private member to the formal parameter of its set method.
 */
#define SET(identifier)				\
{						\
	name2(_,identifier) = identifier;	\
	return (Ui_status)TT_OK;		\
}

class Ui_node {
      public:
	Ui_node( _Tt_string node_id );

	_Tt_string node_id()	{ return _node_id;	};
	_Tt_string node_label()	{ return _node_label;	};
	_Tt_string docname()	{ return _docname;	};
	_Tt_string owner()	{ return _owner;	};
	_Tt_string birthday()	{ return _birthday;	};
	_Ui_prop_list_ptr custom_props()	{ return _custom_props;	};

	Ui_status  node_id_set(    _Tt_string node_id )	    SET(node_id);
	Ui_status  node_label_set( _Tt_string node_label )  SET(node_label);
	Ui_status  docname_set(    _Tt_string docname )	    SET(docname);
	Ui_status  owner_set(      _Tt_string owner )	    SET(owner);
	Ui_status  birthday_set(   _Tt_string birthday )    SET(birthday);
	Ui_status  custom_props_set(_Ui_prop_list_ptr newprops);

	Ui_status	write();

      private:
	_Tt_string _node_id;
	_Tt_string _node_label;
	_Tt_string _docname;
	_Tt_string _owner;
	_Tt_string _birthday;
	_Ui_prop_list_ptr _custom_props;
	_Ui_prop_list_ptr _deleted_custom_props;
	
	Ui_status 	read_custom_props_from_db();
	Ui_status 	set_custom_props_in_db();

};

#undef SET

#endif /* _LUIS_NODE_H */
