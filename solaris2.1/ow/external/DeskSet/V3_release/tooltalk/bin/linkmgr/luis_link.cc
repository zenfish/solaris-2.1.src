/*
 * luis_link.cc - Methods on objects containing in-core data about
 *		  a Link Service link.
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#include <stdio.h>
#include <osfcn.h>
#include <pwd.h>
#include <api/c/tt_c.h>
#include <api/c/ls_c.h>
#include <util/tt_string.h>
#include <util/tt_list.h>
#include <util/tt_enumname.h>
#include <util/ls_enumname.h>
#include "luis_utils.h"
#include "luis_msg.h"
#include "luis_link.h"

/*
 * External Variables
 */
extern bool_t			trace_msgs;

/*
 * Ui_link() - Constructor for the Ui_link class.
 */
Ui_link::
Ui_link( _Tt_string link_id, bool_t is_in_link ) {
	int	first_ttmalloc;

	if (NULL_OR_EMPTY(link_id)) {
		return;
	}

	this->_in_link		= is_in_link;
	this->_id		= link_id;
	this->_node_id		= "No Node On Other End";
	this->_node_label	= "No Label On Other End";
	this->_docname		= "No Document Name";
	this->_rname		= "None";
	this->_type		= "No Type";
	this->_owner		= "No Owner";
	this->_birthday		= "No Creation Date";
	_custom_props 		= new _Ui_prop_list;
	_deleted_custom_props 	= new _Ui_prop_list;

	first_ttmalloc = tt_mark();

	/*
	 * Open the link.
	 */
	note_ptr_err( (char *)ls_link_open( (char *)link_id ));
	switch (err_noted) {
	    case TT_ERR_POINTER:
		return;
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
			return;
		}
	}
	this->_handle = (Ls_link)ptr_returned;

	/*
	 * Get the other node's id.
	 */
	if (is_in_link) {
		note_ptr_err( ls_link_origin( this->_handle, 0 ));
	} else {
		note_ptr_err( ls_link_dest( this->_handle, 0 ));
	}
	switch (err_noted) {
	    case TT_OK:
		this->_node_id = ptr_returned;
		break;
	    case TT_WRN_STALE_OBJID:
	    case TT_ERR_OBJID:
		break;
	    case TT_ERR_DBAVAIL:
		my_tt_release( first_ttmalloc );
		return;
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
		}
	}
	/*
	 * Get the other node's label.
	 */
	this->_node_label = node_name( this->_node_id );
	/*
	 * Get the other node's document name.
	 */
	note_ptr_err( tt_spec_file( (char *)this->_node_id ));
	switch (err_noted) {
	    case TT_OK:
		this->_docname = ptr_returned;
		break;
	    case TT_WRN_STALE_OBJID:
	    case TT_ERR_OBJID:
		break;
	    case TT_ERR_DBAVAIL:
		my_tt_release( first_ttmalloc );
		return;
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
		}
	}
	/*
	 * Get the link type.
	 */
	note_ptr_err( ls_link_type( this->_handle ));
	switch (err_noted) {
	    case TT_OK:
		this->_type = ptr_returned;
		break;
	    case TT_WRN_STALE_OBJID:
	    case TT_ERR_OBJID:
		break;
	    case TT_ERR_DBAVAIL:
		my_tt_release( first_ttmalloc );
		return;
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
		}
	}
	/*
	 * Get the relationship name.
	 */
	note_ptr_err( ls_link_prop( this->_handle, LS_LINK_RELATIONSHIP_PROPERTY, 0 ));
	switch (err_noted) {
	    case TT_OK:
		this->_rname = ptr_returned;
		break;
	    case TT_ERR_PROPNAME:
	    case TT_ERR_NUM:
		break;
	    case TT_WRN_STALE_OBJID:
	    case TT_ERR_OBJID:
		break;
	    case TT_ERR_DBAVAIL:
		my_tt_release( first_ttmalloc );
		return;
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
		}
	}
	if ( ! IS_TT_ERR( err_noted )) {
		/*
		 * Get the owner.
		 */
		note_ptr_err( ls_link_prop( this->_handle, TT_OBJECT_OWNER_PROPERTY, 0 ));
		switch (err_noted) {
		    case TT_OK:
			break;
		    case TT_ERR_PROPNAME:
		    case TT_ERR_NUM:
			break;
		    case TT_WRN_STALE_OBJID:
		    case TT_ERR_OBJID:
			break;
		    case TT_ERR_DBAVAIL:
			my_tt_release( first_ttmalloc );
			return;
		    default:
			if (IS_TT_ERR(err_noted)) {
				DIE( (int)err_noted );
			}
		}
#if defined(SVR4)
		uid_t uid = (uid_t)ptr_returned;
#else
		int uid = (int)ptr_returned;
#endif /* SVR4 */
		if (! IS_TT_ERR(err_noted)) {
			struct passwd *passwd_entry = NULL;
			passwd_entry = getpwuid(uid);
			if (passwd_entry != NULL) {
				this->_owner = passwd_entry->pw_name;
			}
		}
		if ( ! IS_TT_ERR( err_noted )) {
			/*
			 * Get the birthday.
			 */
			note_ptr_err( ls_link_prop( this->_handle, TT_OBJECT_CREATION_DATE_PROPERTY, 0));
			switch (err_noted) {
			    case TT_OK:
				this->_birthday = ptr_returned;
				break;
			    case TT_ERR_PROPNAME:
			    case TT_ERR_NUM:
				break;
			    case TT_WRN_STALE_OBJID:
			    case TT_ERR_OBJID:
				break;
			    case TT_ERR_DBAVAIL:
				my_tt_release( first_ttmalloc );
				return;
			    default:
				if (IS_TT_ERR(err_noted)) {
					DIE( (int)err_noted );
				}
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
 * Ui_link::~Ui_link() - Destructor for Ui_links.  Closes the cached link.
 */
Ui_link::
~Ui_link() {
	note_ls_err( ls_link_close( this->_handle ));
}

/*
 * Ui_link::write() - Write a link's properties back to the database.
 *	We only write the rname and the other node's label, since
 *	that's all that we change.
 */
Ui_status Ui_link::
write() {
	Tt_message write_msg;

	/*
	 * Set the relationship property.
	 */
	note_ls_err( ls_link_prop_set( this->_handle, LS_LINK_RELATIONSHIP_PROPERTY, (char *)_rname ));
	switch (ls_err_noted) {
	    case TT_OK:
		break;
	    case TT_ERR_PROPNAME:
	    case TT_ERR_PROPLEN:
	    case TT_ERR_OBJID:
		break;
	    case TT_ERR_DBAVAIL:
		return (Ui_status)ls_err_noted;
	    default:
		if ( IS_TT_ERR( ls_err_noted )) {
			DIE( (int)ls_err_noted );
		}
	}
	
	/*
	 * Set the custom properties.
	 */
	
	set_custom_props_in_db();
		

	/*
	 * Generate the link-write message.
	 */
	if ( ! IS_TT_ERR( ls_err_noted )) {
		note_msg_err( ls_link_write( this->_handle ));
		switch (err_noted) {
		    case TT_OK:
			break;
		    case TT_ERR_OBJID:
		    case TT_ERR_DBAVAIL:
		    case TT_ERR_NOMP:
			break;
		    default:
			if ( IS_TT_ERR( err_noted )) {
				DIE( (int)err_noted );
			}
		}
		write_msg = msg_returned;
		if ( ! IS_TT_ERR( err_noted )) {
			/*
			 * Install a callback on the link-write message.
			 */
			note_err( tt_message_callback_add( write_msg, handle_link_reply ));
			switch (err_noted) {
			    // TO_DO: tt_message_callback_add() errors?
			    default:
				if (IS_TT_ERR(err_noted)) {
					DIE( (int)err_noted );
				}
			}
			if ( ! IS_TT_ERR( err_noted )) {
				/*
				 * Send the link-write message.
				 */
				note_err( ls_ui_message_send( write_msg ));
				switch (err_noted) {
				    case TT_OK:
				    case TT_ERR_POINTER:
					break;
				    default:
					if (IS_TT_ERR(err_noted)) {
						DIE( (int)err_noted );
					}
				}
			}
		}
	}

	/*
	 * Set the name property of the node on the other end of this link.
	 */
	note_err(tt_spec_prop_set((char *)_node_id, TT_OBJECT_NAME_PROPERTY, (char *)_node_label ));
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
	 * Write the node on the other end of this link.
	 */
	if ( ! IS_TT_ERR( err_noted )) {
		note_err( tt_spec_write( (char *)_node_id ));
		switch (err_noted) {
		    case TT_OK:
			break;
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
	return (Ui_status)err_noted;

} /* Ui_link::write() */

/* 
 * Replace the user's custom props with a new list of props.
 */
Ui_status Ui_link::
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

// 
// is_member_of_prop_list()
// Returns 1 if p is a member of the list, 0 if not.
//
int
is_member_of_prop_list(_Ui_prop_ptr p, _Ui_prop_list_ptr list)
{
	_Ui_prop_list_cursor c(list);
	int found = 0;
	while (c.next() && !found) {
		if (p->name() == c->name())
			found = 1;
	}
	
	
	return found;

}


Ui_status Ui_link::
read_custom_props_from_db()
{

	_Tt_string propname;
	_Tt_string propvalue;

	//determine total number of props on link
	int count;
	note_int_err( ls_link_propnames_count( this->_handle ));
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
		note_ptr_err( ls_link_propname( this->_handle, i));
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
			note_ptr_err( ls_link_prop( this->_handle, propname, 0 ));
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


/*
 * tt_propname_level (const char *propname)
 * Returns:
 *	TT_LEVEL_USER if property is intended to be be visible to users
 *    	TT_LEVEL_API if property is intended to be 
 *			visible only in the API
 *	TT_LEVEL_INTERNAL if property is visible to the API
 *			but not writable.
 *
 * This routine assumes these conventions apply for naming properties:
 * 	Prop_name = user-level (i.e., visible to end-users)
 *	.Prop_name = api-level, (invisible at the user level
 *			but visible and writable at the API level) 
 *	_Prop_name = internal (visible, but not writable
 *			at the API level)
 *
 */ 

Tt_prop_level
tt_propname_level (const char *propname)
{

	_Tt_string pn(propname);
	Tt_prop_level prop_level;
	
	_Tt_string dot(".");
	_Tt_string underscore("_");

	if (pn.left(1) == dot) prop_level = TT_LEVEL_API;
	else if (pn.left(1) == underscore) prop_level = TT_LEVEL_INTERNAL;
	else prop_level = TT_LEVEL_USER;
	
	
	return prop_level;
}


/*
 * is_custom_prop(_Tt_string propname)
 * Returns 1 if property should be displayed in link's property sheet 
 * in the "custom properties" category.
 * Checks whether property is visible to users 
 * (by calling tt_propname_level) and not a standard link property (which 
 * would already be displayed in a link property sheet.)
 *
 *
 */ 
int
is_custom_prop (_Tt_string propname)
{
	int custom_prop_flag = 0;
	
	Tt_prop_level prop_level = tt_propname_level((char *)propname);
	switch (prop_level) {
		case TT_LEVEL_INTERNAL:
			custom_prop_flag = 0;
			break;
		case TT_LEVEL_API:
			custom_prop_flag = 0;
			break;
		case TT_LEVEL_USER:
			{
			// is property a standard link prop?	
			_Tt_string reln(LS_LINK_RELATIONSHIP_PROPERTY);
			_Tt_string owner(TT_OBJECT_OWNER_PROPERTY);
			_Tt_string date(TT_OBJECT_CREATION_DATE_PROPERTY);
			_Tt_string name(TT_OBJECT_NAME_PROPERTY);
			
			if ((propname == reln) || (propname == owner) ||
		    	    (propname == date) || (propname == name))
		    		custom_prop_flag = 0;
		    	else custom_prop_flag =1;
		    	}
		    	break;
		default:
			break;
	}
	
	return custom_prop_flag;
}
		    	

Ui_status Ui_link::
set_custom_props_in_db()
{

	// set props in _custom_props
	
	_Ui_prop_list_cursor c(_custom_props);
	
	while (c.next()) {

		note_ls_err( ls_link_prop_set( this->_handle, 
				(char *) c->name(), (char *) c->value() ));
		switch (ls_err_noted) {
	    		case TT_OK:
				break;
	   		case TT_ERR_PROPNAME:
	    		case TT_ERR_PROPLEN:
	    		case TT_ERR_OBJID:
				break;
	    		case TT_ERR_DBAVAIL:
				return (Ui_status)ls_err_noted;
	    		default:
				if ( IS_TT_ERR( ls_err_noted )) {
					DIE( (int)ls_err_noted );
				}
		}
	}
	
	// delete props in _deleted_custom_props		

	_Ui_prop_list_cursor d(_deleted_custom_props);
	
	while (d.next()) {

		note_ls_err( ls_link_prop_set( this->_handle, 
				(char *) d->name(), NULL ));
		switch (ls_err_noted) {
	    		case TT_OK:
				break;
	   		case TT_ERR_PROPNAME:
	    		case TT_ERR_PROPLEN:
	    		case TT_ERR_OBJID:
				break;
	    		case TT_ERR_DBAVAIL:
				return (Ui_status)ls_err_noted;
	    		default:
				if ( IS_TT_ERR( ls_err_noted )) {
					DIE( (int)ls_err_noted );
				}
		}
	}
}
