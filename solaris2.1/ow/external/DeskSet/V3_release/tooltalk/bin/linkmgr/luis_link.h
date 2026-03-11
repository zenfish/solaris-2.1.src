/*
 * luis_link.h - In-core data about a Link Service link.
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef	_LUIS_LINK_H
#define	_LUIS_LINK_H

#include <api/c/ls_c.h>
#include "ui_status.h"
#include "user.h"

/*
 * SET() - Set a private member to the formal parameter of its set method.
 */
#define SET(identifier)				\
{						\
	name2(_,identifier) = identifier;	\
	return UI_OK;				\
}

typedef enum tt_prop_level {
	TT_LEVEL_USER,
	TT_LEVEL_API,
	TT_LEVEL_INTERNAL }  Tt_prop_level;
	
	
class Ui_link {
      public:
	Ui_link( _Tt_string link_id, bool_t is_in_link );
	~Ui_link();

	bool_t	   in_link()	{ return _in_link;	};
	Ls_link	   handle()	{ return _handle;	};
	_Tt_string id()		{ return _id;		};
	_Tt_string node_id()	{ return _node_id;	}; // node on the other
	_Tt_string node_label()	{ return _node_label;	}; // end of the link
	_Tt_string docname()	{ return _docname;	};
	_Tt_string rname()	{ return _rname;	};
	_Tt_string type()	{ return _type;		};
	_Tt_string owner()	{ return _owner;	};
	_Tt_string birthday()	{ return _birthday;	};
	_Ui_prop_list_ptr custom_props()	{ return _custom_props;	};

	Ui_status  in_link_set(     bool_t in_link )	    SET(in_link);
	Ui_status  handle_set(	    Ls_link   handle )	    SET(handle);
	Ui_status  id_set(	   _Tt_string id )          SET(id);
	Ui_status  node_id_set(    _Tt_string node_id )	    SET(node_id);
	Ui_status  node_label_set( _Tt_string node_label )  SET(node_label);
	Ui_status  docname_set(    _Tt_string docname )	    SET(docname);
	Ui_status  rname_set(      _Tt_string rname )	    SET(rname);
	Ui_status  type_set(       _Tt_string type )	    SET(type);
	Ui_status  owner_set(      _Tt_string owner )	    SET(owner);
	Ui_status  birthday_set(   _Tt_string birthday )    SET(birthday);
	Ui_status  custom_props_set(_Ui_prop_list_ptr newprops);

	Ui_status  write();

      private:
	bool_t	   _in_link;
	Ls_link	   _handle;
	_Tt_string _id;
	_Tt_string _node_id;
	_Tt_string _node_label;
	_Tt_string _docname;
	_Tt_string _rname;
	_Tt_string _type;
	_Tt_string _owner;
	_Tt_string _birthday;
	_Ui_prop_list_ptr _custom_props;
	_Ui_prop_list_ptr _deleted_custom_props;
	
	Ui_status 	read_custom_props_from_db();
	Ui_status 	set_custom_props_in_db();

};

/*
 *  Procedure Declarations
 */
int 		is_custom_prop (_Tt_string propname);
int 		is_member_of_prop_list(_Ui_prop_ptr p,  _Ui_prop_list_ptr list);
Tt_prop_level	tt_propname_level (const char *propname);

#undef SET

#endif /* _LUIS_LINK_H */
