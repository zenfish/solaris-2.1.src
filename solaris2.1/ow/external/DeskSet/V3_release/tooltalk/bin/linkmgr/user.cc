/*
 *
 * user.cc - implementation of the _Ui_user class, an object for
 *	     storage of user-specific data, such as user preferences,
 *	     custom props, control panel tool menu items.
 *
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 * 
 */

#include <util/tt_gettext.h>
#include "user.h"
#include "luis_utils.h"
#include "luis_api.h"


implement_list_of(_Ui_prop)

// Forward declarations
Tt_filter_action find_user_node(char *node, void *, void *acc);

static char *suffix_name(char *prefix, int i);
/* 
 * Constructor - create an empty user object
 */
_Ui_user::
_Ui_user()
{	 	
	_nodeid = NULL;
	_rname_labels = new _Tt_string_list;
	_default_rname = "";
	_link_custom_props = new _Ui_prop_list;
	_node_custom_props = new _Ui_prop_list;
	_default_filter = _tt_gettext("Show Symbols");
	
	

}

/* 
 * Destructor 
 */
_Ui_user::
~_Ui_user()
{
}

/* 
 * Open the user object by accessing the database.
 * We look for a node associated with the user's home directory.  
 * If a node is found with the "USER_DATA_PROP" we get its nodeid
 * open it and read in the user preference props into the user object.
 * If there isn't a node in the user's home directory, 
 * we create one and assign "factory default" properties.  

 * Any changes in preferences will
 * be stored on the node keyed to the user's home directory.

 * In the rare case where the user does not have a 
 * home directory, we assign factory
 * defaults to the object (but users wont be able to
 * save any changes to the user prefereneces.)
 */
Ui_status _Ui_user::
open()
{
	int i;
	char *filename;

	filename = getenv("LINKMGR_HOME");
	if (filename == NULL) {
		filename = getenv("HOME");
		/*
		 * If user does not have a home directory,
		 * assign factory defaults to user object.
		 */
		if (filename == NULL) {
			this->set_factory_defaults(0);
			return (Ui_status)TT_OK;
		}
	}
	
	int first_ttmalloc = tt_mark();
	
	// Does this user have a "user data" node?
	// Look in home directory for node with USER_DATA property 
	
	char *user_node = NULL;
	
	Tt_status query_err = tt_file_objects_query(
					filename,
					(Tt_filter_function)find_user_node,
					0, &user_node );

	/*
	 * Apparently, TT_ERR_FILE signals the lack of a dbserver,
	 * instead of TT_ERR_DBEXIST.
	 */
	if (query_err == TT_ERR_FILE) {
		this->set_factory_defaults(0);
		return (Ui_status)TT_ERR_FILE;
	}

	if (user_node == NULL) {
		// User does not have user data node.
		// Create a new node and put in factory defaults.
		
		note_ptr_err(tt_spec_create(filename));
		switch (err_noted) {
		      case TT_OK:
			_nodeid = ptr_returned;
			break;
		      case TT_ERR_PROPNAME:
		      case TT_ERR_NUM:
		      case TT_ERR_OBJID:
			break;
		      case TT_ERR_DBAVAIL:
			my_tt_release( first_ttmalloc );
			return((Ui_status) err_noted);
		      default:
			if ( IS_TT_ERR( err_noted )) {
				exit( (int)err_noted );
			}
			
		}
		
		this->set_factory_defaults(0);
		
	} else {
		
		// There should be a user node.
		
		switch (query_err) {
		      case TT_OK:
		      case TT_WRN_STOPPED:  
			_nodeid = user_node;
			break;
		      case TT_ERR_PATH:
		      case TT_ERR_DBEXIST:
		      case TT_ERR_DBAVAIL:
			break;
		      default:
			if ( IS_TT_ERR( err_noted )) {
				exit( (int)err_noted );
			}
			
		}
		
		if (_nodeid == NULL) return UI_ERR_NO_NODEID;
		
		// Read in data for this user
		
		// get relationship labels
		
		// relationship labels are stored as multiple values on the
		// single RNAME_LABELS property
		char *rlabel;
		i = 0;
		_rname_labels->flush();
		err_noted = TT_OK; // Normally while breaks on null.
		while (rlabel=tt_spec_prop(user_node,RNAME_LABELS,i++)) {
			note_ptr_err(rlabel);
			if (err_noted!=TT_OK) break;
			_rname_labels->append(_Tt_string(rlabel));
			tt_free(rlabel);
		}
		switch (err_noted) {
		      case TT_OK:
			break;
		      case TT_ERR_DBAVAIL:
			my_tt_release( first_ttmalloc );
			return((Ui_status) err_noted);
		      default:
			if ( IS_TT_ERR( err_noted )) {
				exit( (int)err_noted );
			}
		}
		
		
		// get default relationship label
		note_ptr_err( tt_spec_prop( user_node, DEFAULT_RNAME, 0 ));
		switch (err_noted) {
		      case TT_OK:
			_default_rname = ptr_returned;
			break;
		      case TT_ERR_PROPNAME:
		      case TT_ERR_NUM:
		      case TT_ERR_OBJID:
		      case TT_ERR_DBEXIST:
			break;
		      case TT_ERR_DBAVAIL:
			my_tt_release( first_ttmalloc );
			return (Ui_status)err_noted;
		      default:
			if ( IS_TT_ERR( err_noted )) {
				exit( (int)err_noted );
			}
		}
		
		
		// get link custom props
		// Stored as multiple properties, see write()

		for (i=0;;++i) {
			char *pname = suffix_name(LINK_CUSTOM_PROPS,i);
			char *cname = tt_spec_prop(user_node,pname,0);
			note_ptr_err(cname);
			if ((char *)0==cname) break;
			if (err_noted!=TT_OK) break;
			char *cdef  = tt_spec_prop(user_node,pname,1);
			note_ptr_err(cdef);
			if (err_noted!=TT_OK) break;
			_Ui_prop_ptr n = new _Ui_prop;
			n->name_set(cname);
			n->value_set(cdef);
			tt_free(cname);
			tt_free(cdef);
			_link_custom_props->append(n);
		}
		switch (err_noted) {
		      case TT_OK:
			break;
		      case TT_ERR_PROPNAME:
		      case TT_ERR_NUM:
		      case TT_ERR_OBJID:
		      case TT_ERR_DBEXIST:
			break;
			
		      case TT_ERR_DBAVAIL:
			my_tt_release( first_ttmalloc );
			return((Ui_status) err_noted);
		      default:
			if ( IS_TT_ERR( err_noted )) {
				exit( (int)err_noted );
			}
		} 
		
		
		// get node custom props
		// Stored as multiple properties, see write()

		for (i=0;;++i) {
			char *pname = suffix_name(NODE_CUSTOM_PROPS,i);
			char *cname = tt_spec_prop(user_node,pname,0);
			note_ptr_err(cname);
			if (err_noted!=TT_OK) break;
			if (0==cname) break;
			char *cdef  = tt_spec_prop(user_node,pname,1);
			note_ptr_err(cdef);
			if (err_noted!=TT_OK) break;
			_Ui_prop_ptr n = new _Ui_prop;
			n->name_set(cname);
			n->value_set(cdef);
			tt_free(cname);
			tt_free(cdef);
			_node_custom_props->append(n);
		}
		switch (err_noted) {
		      case TT_OK:
			break;
		      case TT_ERR_PROPNAME:
		      case TT_ERR_NUM:
		      case TT_ERR_OBJID:
		      case TT_ERR_DBEXIST:
			break;
			
		      case TT_ERR_DBAVAIL:
			my_tt_release( first_ttmalloc );
			return((Ui_status) err_noted);
		      default:
			if ( IS_TT_ERR( err_noted )) {
				exit( (int)err_noted );
			}
		} 
		
		
		// get default filter
		note_ptr_err( tt_spec_prop( user_node, DEFAULT_FILTER, 0 ));
		switch (err_noted) {
		      case TT_OK:
			_default_filter = ptr_returned;
			break;
		      case TT_ERR_PROPNAME:
		      case TT_ERR_NUM:
		      case TT_ERR_OBJID:
		      case TT_ERR_DBEXIST:
			break;
		      case TT_ERR_DBAVAIL:
			my_tt_release( first_ttmalloc );
			return (Ui_status)err_noted;
		      default:
			if ( IS_TT_ERR( err_noted )) {
				exit( (int)err_noted );
			}
		}
		
	}  // end else
	
	return ((Ui_status) TT_OK);
	
}


/* 
 * Write the user object data to the database.
 */
Ui_status _Ui_user::
write()
{
	
	// Be sure this node has a USER_DATA_PROP.  
	// This property is used by
	// find_user_node() to determine which node associated
	// with the user's home dir is the user-data node.
	// We simply assoicate the value of USER_DATA_PROP with this
	// prop because it seems that TT requires props to have 
	// a non-NULL value.
	


	if (_nodeid.len() == 0) {
		//	find msg for UI_ERR_NO_HOME_DIR in catalog
		// 	print it in footer of user pref window
		// 
		// To Do: check in prefs.cc for this error condition
		// and display appropriate msg in prefs footer.
		//
		return UI_ERR_NO_HOME_DIR;
	}
			

	note_err(tt_spec_prop_set( (char *) _nodeid, USER_DATA_PROP, USER_DATA_PROP ));
	switch (err_noted) {
	    case TT_OK:
		break;
	    case TT_ERR_PROPNAME:
	    case TT_ERR_PROPLEN:
	    case TT_ERR_OBJID:
		break;
	    case TT_ERR_DBAVAIL:
		return (Ui_status)err_noted;
	    default:
		exit( (int)err_noted );
	}
 

	// set relationship labels

	// relationship labels are stored as multiple values on the
	// single RNAME_LABELS property.

	note_err(tt_spec_prop_set((char *) _nodeid, RNAME_LABELS, (char *)0));
	if (err_noted == TT_OK) {
		_Tt_string_list_cursor c(_rname_labels);
		while (c.next()) {
			note_err(tt_spec_prop_add( (char *) _nodeid,
						   RNAME_LABELS,
						   (char *)*c));
			if (err_noted != TT_OK) break;
		}
	}
	switch (err_noted) {
	    case TT_OK:
		break;
	    case TT_ERR_PROPNAME:
	    case TT_ERR_PROPLEN:
	    case TT_ERR_OBJID:
	    case TT_ERR_DBEXIST:
		break;
	    case TT_ERR_DBAVAIL:
		return (Ui_status)err_noted;
	    default:
		exit( (int)err_noted );
	} 


	// set default relationship label
	note_err(tt_spec_prop_set( (char *) _nodeid, DEFAULT_RNAME,
				  (char *) _default_rname ));
	switch (err_noted) {
	    case TT_OK:
		break;
	    case TT_ERR_PROPNAME:
	    case TT_ERR_PROPLEN:
	    case TT_ERR_OBJID:
		break;
	    case TT_ERR_DBAVAIL:
		return (Ui_status)err_noted;
	    default:
		exit( (int)err_noted );
	}


	// store custom link props

	// custom link props are stored as multiple properties,
        // named LINK_CUSTOM_PROPS suffixed by a decimal number.
        // Each prop has two values:  Value 0 is the custom prop name,
	// value 1 is the default values for the custom prop.  This
	// allows a later extension of more values, to represent
	// other valid values (a menu of choices.)
	// A clever person would make this a function and call it
	// twice, but I'll just put the code in twice for now (RFM)

	// First we have to delete all the LINK_CUSTOM_PROPS values
	// currently in use (otherwise we'd end up with leftovers
	// when the user removes a custom property.

	int i;
	for (i=0;;++i) {
		char *name = suffix_name(LINK_CUSTOM_PROPS, i);
		note_ptr_err(tt_spec_prop((char *)_nodeid,
					    name, 0));
		if (err_noted!=TT_OK || 0==ptr_returned) break;
		tt_spec_prop_set((char *)_nodeid, name, (char *)0);
	}

	// Now write each property.
	
	_Ui_prop_list_cursor plc(_link_custom_props);
	i = 0;
	while(plc.next()) {
		char *name = suffix_name(LINK_CUSTOM_PROPS, i++);
		tt_spec_prop_set((char *)_nodeid, name, (char *)plc->name());
		tt_spec_prop_add((char *)_nodeid, name, (char *)plc->value());
	}


	// store custom node props

	// custom node props are stored just like link ones.
	// A clever person would make this a function and call it
	// twice, but I'll just put the code in twice for now (RFM)

	// First we have to delete all the NODE_CUSTOM_PROPS values
	// currently in use (otherwise we'd end up with leftovers
	// when the user removes a custom property.

	for (i=0;;++i) {
		char *name = suffix_name(NODE_CUSTOM_PROPS, i);
		note_ptr_err(tt_spec_prop((char *)_nodeid,
					  name, 0));
		if (err_noted!=TT_OK || 0==ptr_returned) break;
		tt_spec_prop_set((char *)_nodeid, name, (char *)0);
	}

	// Now write each property.
	
	plc.reset(_node_custom_props);
	i = 0;
	while(plc.next()) {
		char *name = suffix_name(NODE_CUSTOM_PROPS, i++);
		tt_spec_prop_set((char *)_nodeid, name, (char *)plc->name());
		tt_spec_prop_add((char *)_nodeid, name, (char *)plc->value());
	}

	// set default filter
	note_err(tt_spec_prop_set((char *) _nodeid, DEFAULT_FILTER,
				  (char *) _default_filter ));
	switch (err_noted) {
	    case TT_OK:
		break;
	    case TT_ERR_PROPNAME:
	    case TT_ERR_PROPLEN:
	    case TT_ERR_OBJID:
		break;
	    case TT_ERR_DBAVAIL:
		return (Ui_status)err_noted;
	    default:
		exit( (int)err_noted );
	}
		
	// write the node out to the database
	note_err( tt_spec_write( (char *) _nodeid ));
	switch (err_noted) {
		case TT_OK:
			break;
		case TT_ERR_OBJID:
		case TT_ERR_DBAVAIL:
			return (Ui_status)err_noted;
		default:
			if ( IS_TT_ERR( err_noted )) {
				exit( (int)err_noted );
			}
	}
	
	return (Ui_status)TT_OK;
	
}

/* 
 * Set the factory defaults for this user object.
 */
Ui_status _Ui_user::
set_factory_defaults(int custom_prop_flag)
{
	// Sets factory defaults for User Preferences and
	// and Link/Node props that can sensibly have 
	// a default value.
	
	// For 1st time users, we don't set default values for 
	// custom props. If users didn't notice the link/anchor
	// creation templates in user prefs, then every new link 
	// & anchor would have the default custom props, which
	// would be undesirable.
 

	// default _rname_labels
	
	_rname_labels->flush();

	_Tt_string  un = _tt_gettext("unspecified");  
	_Tt_string  sa = _tt_gettext("see also");
	_Tt_string  ex = _tt_gettext("example");
	
	_rname_labels->push(un).push(sa).push(ex);

	//  default _rname_label
	_default_rname = _tt_gettext("unspecified");

	
		
	if (custom_prop_flag) {
		// example _link_custom_props 
		_link_custom_props->flush();
	
		_Ui_prop_ptr link_prop1 = new _Ui_prop;
		_Tt_string  l1 = _tt_gettext("Project");
		link_prop1->name_set(l1);
		_Tt_string  lv1 = _tt_gettext("Annual Report");
		link_prop1->value_set(lv1);
		_link_custom_props->append(link_prop1);
	
		_Ui_prop_ptr link_prop2 = new _Ui_prop;
		_Tt_string  l2 = _tt_gettext("Reviewer");
		link_prop2->name_set(l2);
		_Tt_string  lv2 = _tt_gettext("John Doe");
		link_prop2->value_set(lv2);
		_link_custom_props->append(link_prop2);
	
		_Ui_prop_ptr link_prop3 = new _Ui_prop;
		_Tt_string  l3 = _tt_gettext("Status");
		link_prop3->name_set(l3);
		_Tt_string  lv3 = _tt_gettext("Not Done");
		link_prop3->value_set(lv3);
		_link_custom_props->append(link_prop3);

		_link_custom_props = alpha_prop_sort(_link_custom_props);
	

 		// example _node_custom_props 
		_node_custom_props->flush();

		_Ui_prop_ptr node_prop1 = new _Ui_prop;
		_Tt_string  n1 = _tt_gettext("Project");
		node_prop1->name_set(n1);
		_Tt_string  nv1 = _tt_gettext("Annual Report");
		node_prop1->value_set(nv1);
		_node_custom_props->append(node_prop1);
	
		_Ui_prop_ptr node_prop2 = new _Ui_prop;
		_Tt_string  n2 = _tt_gettext("Reviewer");
		node_prop2->name_set(n2);
		_Tt_string  nv2 = _tt_gettext("John Doe");
		node_prop2->value_set(nv2);
		_node_custom_props->append(node_prop2);
	
		_Ui_prop_ptr node_prop3 = new _Ui_prop;
		_Tt_string  n3 = _tt_gettext("Status");
		node_prop3->name_set(n3);
		_Tt_string  nv3 = _tt_gettext("Not Done");
		node_prop3->value_set(nv3);
		_node_custom_props->append(node_prop3);

		_node_custom_props = alpha_prop_sort(_node_custom_props);
	}


 	// default _default_filter
	_default_filter = _tt_gettext("Show Symbols");

	
	
	return (Ui_status)UI_OK;
}

/* 
 * Return the list of  relationship name labels for the user.
 */
_Tt_string_list_ptr _Ui_user::
rname_labels()
{

	return _rname_labels;
}


/* 
 * Replace the user's relationship name labels with a new 
 * list of labels.
 * Keeps list in alphabetical order.
 */
Ui_status _Ui_user::
rname_labels_set(_Tt_string_list_ptr rname_labels)
{

	 _rname_labels = alpha_sort(rname_labels);
	 
	
	return (Ui_status)UI_OK;
}

/* 
 *  Returns the user's default relationship label
 *  (used for link creation).  Users can set this
 *  in the User Preferences category "Link Creation Defaults."
 *
 */
_Tt_string _Ui_user::
default_rname()
{

	return _default_rname;
}


/* 
 * Change the default relationship label.
 */
Ui_status _Ui_user::
default_rname_set(_Tt_string default_rname)
{

	 _default_rname = default_rname;
	return (Ui_status)UI_OK;
}




/* 
 * Return the user's list of custom link props.  The list returned is a 
 * list of _Ui_prop objects, each with the name of the prop and a list
 * of associated values.
 *
 */
_Ui_prop_list_ptr _Ui_user::
link_custom_props()
{
	return _link_custom_props;
}


/* 
 * Replace the user's custom link props with a new list of props.
 */
Ui_status _Ui_user::
link_custom_props_set(_Ui_prop_list_ptr link_custom_props)
{
	_Ui_prop_list_cursor c(link_custom_props);
	_link_custom_props->flush();
	_Ui_prop_ptr p;
	while (c.next()) {
		p = new _Ui_prop();
		_Tt_string n(c->name());
		_Tt_string v(c->value());
		p->name_set(n);
		p->value_set(v);
		_link_custom_props->append(p); 
	}
		
	return (Ui_status)UI_OK;
}


/* 
 * Return the user's list of custom node props.  The list returned is a 
 * list of _Ui_prop objects, each with the name of the prop and a list
 * of associated values.
 *
 */
_Ui_prop_list_ptr _Ui_user::
node_custom_props()
{
	return _node_custom_props;
}


/* 
 * Replace the user's custom node props with a new list of props.
 */
Ui_status _Ui_user::
node_custom_props_set(_Ui_prop_list_ptr node_custom_props)
{
	_Ui_prop_list_cursor c(node_custom_props);
	_node_custom_props->flush();
	_Ui_prop_ptr p;
	while (c.next()) {
		p = new _Ui_prop();
		_Tt_string n(c->name());
		_Tt_string v(c->value());
		p->name_set(n);
		p->value_set(v);
		_node_custom_props->append(p); 
	}
		
	return (Ui_status)UI_OK;
}


/* 
 * If the Link Service is killed and re-started, this filter
 * will be the active filter.
 *
 * UI Policy of 8/8/90 is that the default is set to the
 * most recently active filter.
 *
 */
_Tt_string _Ui_user::
default_filter()
{

	return _default_filter;
}


/* 
 * Change the name of the default filter.
 */
Ui_status _Ui_user::
default_filter_set(_Tt_string default_filter)
{

	 _default_filter = default_filter;
	return (Ui_status)UI_OK;
}


/* 
 * Constructor - create an empty _Ui_prop object
 */
_Ui_prop::
_Ui_prop()
{
}

/* 
 * Destructor 
 */
_Ui_prop::
~_Ui_prop()
{
}


/* 
 * Return the name of the property
 */
_Tt_string _Ui_prop::
name()
{

	return _name;
}


/* 
 * Change the name of the property.
 */
Ui_status _Ui_prop::
name_set(_Tt_string name)
{

	 _name = name;
	return (Ui_status)UI_OK;
}

/* 
 * Return the list of values for the property
 */
_Tt_string _Ui_prop::
value()
{

	return _value;
}


/* 
 * Change the list of values for the property.
 */
Ui_status _Ui_prop::
value_set(_Tt_string value)
{

	 _value = value;
	return (Ui_status)UI_OK;
}


/*
 * alpha_prop_sort() - Puts list of _Ui_prop in alphabetical order using
 * insertion sort, by looking at the name and value fields concatenated.
 * This alpha sort must produce the same results as the alphabetical
 * insertion into the scrolling lists for the custom properties.
 * Alphabetical sorts on property names that
 * end in integers (eg. prop1) were not ordered the same when
 * propert names were compared (prop1, prop2, prop)
 * vs. the concatenation "name: value" 
 * ( prop: foo, prop1: foo, prop2: foo) 
 *
 * Eventually we'll have to worry about internationalization.
 */
_Ui_prop_list_ptr
alpha_prop_sort( _Ui_prop_list_ptr list)
{
	
	_Tt_string listnv;
	_Tt_string resultnv;
	_Ui_prop_list_ptr result = new _Ui_prop_list;
	_Ui_prop_list_cursor cr(result);

	_Ui_prop_list_cursor cl(list);

	while (cl.next())  {
		if (result->is_empty()) 
			result->push(*cl);
		
		else {
			//move cursor to end of result 
			cr.reset(result);
			int inserted = 0;
			while ((cr.prev()) && !inserted)  {
 				listnv = 
 				  cl->name().cat(":  ").cat(cl->value());  
				resultnv = 
				  cr->name().cat(":  ").cat(cr->value());  
				
				if (listnv >= resultnv) {
					cr.insert(*cl);
					inserted = 1;
				}
			}
			if (!inserted)
				result->push(*cl);
		}
	}	


	return result;
}

Tt_filter_action
find_user_node(char *node, void *, void *acc)
{
	
	// look for USER_DATA_PROP

	char *val;
	
	note_ptr_err(tt_spec_prop(node, USER_DATA_PROP, 0));
	switch (err_noted) {
	    case TT_OK:
		val = ptr_returned;
		break;
	    case TT_ERR_OBJID:
	    case TT_ERR_DBEXIST:
	    case TT_ERR_DBAVAIL:
	    case TT_ERR_NUM:
	    	break;
	    default:
		exit( (int)err_noted );
	}
	if (0==val) return TT_FILTER_CONTINUE;
	
	
//see write() value of User Prop 
	
	if (0==strcmp(val,USER_DATA_PROP)) {
		tt_free(val);
		*(char **) acc = (char *)malloc(strlen(node)+1);
		strcpy(* (char **)acc, node);
	        
		return TT_FILTER_STOP;	
		//(void)fprintf(stderr,"User node found.\n");
		//return TT_FILTER_CONTINUE;
	} else {
		tt_free(val);
		return TT_FILTER_CONTINUE;
	}
}

// Compute property name under which custom prop "i" is stored,
// by suffixing the name with the decimal form of the number.
char *
suffix_name(char *prefix, int i)
{
	static char buf[64];

	(void)sprintf(buf,"%s%d", prefix, i);
	return buf;
}
