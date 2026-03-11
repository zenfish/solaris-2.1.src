/*
 * luis_node.cc - Methods on objects containing in-core data about
 *		  a ToolTalk node.
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#include <stdio.h>
#include <osfcn.h>
#include <pwd.h>
#include <api/c/ls_c.h>
#include <util/tt_string.h>
#include "luis_utils.h"
#include "luis_node.h"

/*
 * Ui_node() - Constructor for the Ui_node class.
 */
Ui_node::
Ui_node( _Tt_string node_id ) {
	int	first_ttmalloc;

	if (NULL_OR_EMPTY(node_id)) {
		return;
	}

	this->_node_id		= node_id;
	this->_node_label	= "No Anchor Label";
	this->_docname		= "No Document Name";
	this->_owner		= "No Owner";
	this->_birthday		= "No Creation Date";
	_custom_props 		= new _Ui_prop_list;
	_deleted_custom_props 	= new _Ui_prop_list;

	first_ttmalloc = tt_mark();

	/*
	 * Get the node's label.
	 */
	this->_node_label = node_name( this->_node_id );
	/*
	 * Get the node's document name.
	 */
	note_ptr_err( tt_spec_file( (char *)node_id ));
	switch (err_noted) {
	    case TT_OK:
		this->_docname = ptr_returned;
		break;
	    case TT_ERR_OBJID:
		break;
	    case TT_ERR_DBAVAIL:
		my_tt_release( first_ttmalloc );
		return;
	    default:
		if ( IS_TT_ERR( err_noted )) {
			DIE( (int)err_noted );
		}
	}
	/*
	 * Get the owner.
	 */
	note_ptr_err( tt_spec_prop( (char *)node_id, TT_OBJECT_OWNER_PROPERTY, 0 ));
	switch (err_noted) {
	    case TT_OK:
		break;
	    case TT_ERR_PROPNAME:
	    case TT_ERR_NUM:
	    case TT_ERR_OBJID:
		break;
	    case TT_ERR_DBAVAIL:
		my_tt_release( first_ttmalloc );
		return;
	    default:
		if ( IS_TT_ERR( err_noted )) {
			DIE( (int)err_noted );
		}
	}
#if defined(SVR4)
	uid_t uid = (uid_t)ptr_returned;
#else
	int uid = (int)ptr_returned;
#endif /* SVR4 */
#ifdef BACKBONE_SETS_OWNER
	if (! IS_TT_ERR(err_noted)) {
#else
	uid = getuid();
	if (TRUE) {
#endif
		struct passwd *passwd_entry = NULL;
		passwd_entry = getpwuid((uid_t)uid);
		if (passwd_entry != NULL) {
			this->_owner = passwd_entry->pw_name;
		}
	}
	if ( ! IS_TT_ERR( err_noted )) {
		/*
		 * Get the birthday.
		 */
		note_ptr_err( tt_spec_prop( (char *)node_id, TT_OBJECT_CREATION_DATE_PROPERTY, 0 ));
		switch (err_noted) {
		    case TT_OK:
	     		this->_birthday=ptr_returned;
			break;
		    case TT_ERR_PROPNAME:
		    case TT_ERR_NUM:
			break;
		    case TT_ERR_OBJID:
			break;
		    case TT_ERR_DBAVAIL:
			my_tt_release( first_ttmalloc );
			return;
		    default:
			if ( IS_TT_ERR( err_noted )) {
				DIE( (int)err_noted );
			}
		}
	}

	/*
	 * Get Custom Props.
	 */
	
	read_custom_props_from_db();

	my_tt_release( first_ttmalloc );
}

/*
 * Ui_node::write() - Write a node's properties back to the database.
 *	We only write the label, since that's all that we change.
 */
Ui_status Ui_node::
write() {
	note_err(tt_spec_prop_set( (char *)_node_id, TT_OBJECT_NAME_PROPERTY, _node_label ));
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
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
		}
	}

	/*
	 * Set the custom properties.
	 */
	
	set_custom_props_in_db();
		
	
	/*
	 * Write out changes to database.
	 */

	if ( ! IS_TT_ERR( err_noted )) {
		note_err( tt_spec_write( (char *)_node_id ));
		switch (err_noted) {
		    case TT_OK:
			break;
		    case TT_ERR_OBJID:
		    case TT_ERR_DBAVAIL:
			return (Ui_status)err_noted;
		    default:
			if ( IS_TT_ERR( err_noted )) {
				DIE( (int)err_noted );
			}
		}
	}
	return (Ui_status)err_noted;
}


/* 
 * Replace the user's custom props with a new list of props.
 */
Ui_status Ui_node::
custom_props_set(_Ui_prop_list_ptr newprops)
{
// If some of the property objects in _custom_props 
// are missing from newprops, then assume they were deleted; 
// add them to the _deleted_custom_props list.

	_deleted_custom_props->flush();
	_Ui_prop_list_cursor cp(_custom_props);
	
	if (newprops->is_empty()) {
		_deleted_custom_props->append(_custom_props);
		_custom_props->flush();
	}
	else {
		while (cp.next()) {
			if (!is_member_of_prop_list(*cp, newprops))
				_deleted_custom_props->push(*cp);
	
		}
	
		_custom_props->flush();
		_Ui_prop_list_cursor np(newprops);
		_Ui_prop_ptr p;
		while (np.next()) {
			p = new _Ui_prop();
			_Tt_string n(np->name());
			_Tt_string v(np->value());
			p->name_set(n);
			p->value_set(v);
			_custom_props->append(p); 
		}
	}
		
	return (Ui_status)TT_OK;
}


Ui_status Ui_node::
read_custom_props_from_db()
{

	_Tt_string propname;
	_Tt_string propvalue;

	//determine total number of props on node
	int count;
	note_int_err( tt_spec_propnames_count( this->_node_id ));
	switch (err_noted) {
	    case TT_OK:
		count = int_returned;
		break;
	    case TT_WRN_STALE_OBJID:
	    case TT_ERR_OBJID:
		break;
	    case TT_ERR_DBAVAIL:
		return (Ui_status)TT_ERR_DBAVAIL;
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
		}
	}

	int i;
	for (i = 0; i < count; i++) {

		// get name of each prop
		note_ptr_err( tt_spec_propname( this->_node_id, i));
		switch (err_noted) {
		    case TT_OK:
			 propname = ptr_returned;
			break;
		case TT_WRN_STALE_OBJID:
		case TT_ERR_OBJID:
			break;
		case TT_ERR_DBAVAIL:
			return(Ui_status)TT_ERR_DBAVAIL;
		default:
			if (IS_TT_ERR(err_noted)) {
				DIE( (int)err_noted );
			}
		}

			
		if (is_custom_prop(propname)) {
			// if it is the name of a custom prop,
			// then get its value...
			note_ptr_err( tt_spec_prop( this->_node_id, propname, 0 ));
			switch (err_noted) {
	   			case TT_OK:
					propvalue = ptr_returned;
					break;
	    			case TT_ERR_PROPNAME:
	    			case TT_ERR_NUM:
					break;
	    			case TT_WRN_STALE_OBJID:
	    			case TT_ERR_OBJID:
					break;
	    			case TT_ERR_DBAVAIL:
					return (Ui_status)TT_ERR_DBAVAIL;
	    			default:
					if (IS_TT_ERR(err_noted)) {
						DIE( (int)err_noted );
					}
			
			}
			
			// ... make an object and add it to list of custom props
			_Ui_prop_ptr p = new _Ui_prop();
			p->name_set(propname);
			p->value_set(propvalue);
			_custom_props->push(p);
		}
		
	}
	
	if (count > 1)
		_custom_props = alpha_prop_sort(_custom_props);
		
}


Ui_status Ui_node::
set_custom_props_in_db()
{

	// set props in _custom_props
	
	_Ui_prop_list_cursor c(_custom_props);
	
	while (c.next()) {

		note_err( tt_spec_prop_set( this->_node_id, 
				(char *) c->name(), (char *) c->value() ));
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
				if ( IS_TT_ERR( err_noted )) {
					DIE( (int)err_noted );
				}
		}
	}
	
	// delete props in _deleted_custom_props		

	_Ui_prop_list_cursor d(_deleted_custom_props);
	
	while (d.next()) {

		note_err( tt_spec_prop_set( this->_node_id, 
				(char *) d->name(), NULL ));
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
				if ( IS_TT_ERR( err_noted )) {
					DIE( (int)err_noted );
				}
		}
	}
}
