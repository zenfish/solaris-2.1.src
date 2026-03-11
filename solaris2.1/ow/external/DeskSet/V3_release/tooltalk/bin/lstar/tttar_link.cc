/*
 * tttar_link.cc - Implementation of links for Link Service/ToolTalk archiving
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 */

#include <osfcn.h>
#include <api/c/tt_c.h>
#include "tttar_utils.h"
#include "tttar_link.h"

/*
 * Lstar_link::Lstar_link()
 */
Lstar_link::
Lstar_link()
{
	_props = new Lstar_link_prop_list();
}

/*
 * Lstar_link::Lstar_link() - 
 */
Lstar_link::
Lstar_link(  _Tt_string id )
{
	_id = id;
	_origins = new _Tt_string_list();
	_dests   = new _Tt_string_list();
	_props   = new Lstar_link_prop_list();
}

/*
 * Lstar_link::Lstar_link() - 
 */
Lstar_link::
Lstar_link(  _Tt_string id, Ls_link handle )
{
	_id = id;
	_handle = handle;
	_origins = new _Tt_string_list();
	_dests   = new _Tt_string_list();
	_props   = new Lstar_link_prop_list();
}

/*
 * Lstar_link::~Lstar_link()
 */
Lstar_link::
~Lstar_link()
{
}

/*
 * Lstar_link::xdr()
 */
bool_t Lstar_link::
xdr( XDR *xdrs )
{
	if (! _id.xdr(xdrs)) {
		return FALSE;
	}
	if (! _type.xdr(xdrs)) {
		return FALSE;
	}
	if (! _origins.xdr(xdrs)) {
		return FALSE;
	}
	if (! _dests.xdr(xdrs)) {
		return FALSE;
	}
	if (! _props.xdr(xdrs)) {
		return FALSE;
	}
	return TRUE;
}

/*
 * Lstar_link::open() - Do an ls_link_open().
 */
Ls_status Lstar_link::
open()
{
	if (_handle == NULL) {
		note_ptr_err( (char *)ls_link_open( (char *)_id ));
		if (! IS_TT_ERR(err_noted)) {
			_handle = (Ls_link)ptr_returned;
		}
		return (Ls_status)err_noted;
	} else {
		return LS_OK;
	}
}

/*
 * Lstar_link::close() - Do an ls_link_close().
 */
Ls_status Lstar_link::
close()
{
	if (_handle != NULL) {
		note_ls_err( ls_link_close( _handle ));
		return ls_err_noted;
	} else {
		return LS_OK;
	}
}

/*
 * Lstar_link::read_self() - Read everything we need to know
 *	about ourselves in order to archive ourself.
 */
Ls_status Lstar_link::
read_self()
{
	Ls_status val2return = this->open();
	if (IS_TT_ERR(val2return)) {
		return val2return;
	}
	/*
	 * Get the link's type.
	 */
	note_ptr_err( ls_link_type( _handle ));
	if (IS_TT_ERR(err_noted)) {
		(void) this->close();
		return (Ls_status)err_noted;
	}
	_type = ptr_returned;
	/*
	 * Get the link's origins.
	 */
	note_int_err( ls_link_origins_count( _handle ));
	if (IS_TT_ERR(err_noted)) {
		(void) this->close();
		return (Ls_status)err_noted;
	}
	int num_origins = int_returned;
	for (int n = num_origins - 1; n >= 0; n--) {
		note_ptr_err( ls_link_origin( _handle, n ));
		val2return = (Ls_status)err_noted;
		switch (err_noted) {
		    case TT_ERR_OBJID:
		    case TT_ERR_DBAVAIL:
			(void) this->close();
			return (Ls_status)err_noted;
		    case TT_ERR_NUM:
			continue;
		    case TT_ERR_DBEXIST:
		    default:
			if (IS_TT_ERR(err_noted)) {
				(void) this->close();
				return (Ls_status)err_noted;
			}
		}
		_Tt_string origin = ptr_returned;
		_origins->push( origin );
	}
	/*
	 * Get the link's destinations.
	 */
	note_int_err( ls_link_dests_count( _handle ));
	if (IS_TT_ERR(err_noted)) {
		(void) this->close();
		return (Ls_status)err_noted;
	}
	int num_dests = int_returned;
	for (n = num_dests - 1; n >= 0; n--) {
		note_ptr_err( ls_link_dest( _handle, n ));
		val2return = (Ls_status)err_noted;
		switch (err_noted) {
		    case TT_ERR_OBJID:
		    case TT_ERR_DBAVAIL:
			(void) this->close();
			return (Ls_status)err_noted;
		    case TT_ERR_NUM:
			continue;
		    case TT_ERR_DBEXIST:
		    default:
			if (IS_TT_ERR(err_noted)) {
				(void) this->close();
				return (Ls_status)err_noted;
			}
		}
		_Tt_string dest = ptr_returned;
		_dests->push( dest );
	}
	/*
	 * Get how many properties are on the link.
	 */
	note_int_err( ls_link_propnames_count( _handle ));
	if (IS_TT_ERR(err_noted)) {
		(void) this->close();
		return (Ls_status)err_noted;
	}
	int num_props = int_returned;
	/*
	 * Push the link's properties onto our list in reverse order,
	 * to preserve the admittedly meaningless order they had.
	 */
	for (n = num_props - 1; n >= 0; n--) {
		note_ptr_err( ls_link_propname( _handle, n ));
		val2return = (Ls_status)err_noted;
		switch (err_noted) {
		    case TT_ERR_OBJID:
		    case TT_ERR_DBAVAIL:
			(void) this->close();
			return (Ls_status)err_noted;
		    case TT_ERR_NUM:
			continue;
		    case TT_ERR_DBEXIST:
		    default:
			if (IS_TT_ERR(err_noted)) {
				(void) this->close();
				return (Ls_status)err_noted;
			}
		}
		_Tt_string		propname = ptr_returned;
		Lstar_link_prop_ptr	prop_ptr;

		prop_ptr = new Lstar_link_prop( _handle, propname );
		_props->push( prop_ptr );
	}
	(void) this->close();
	return val2return;
}

/*
 * Lstar_link::remap_ends() - Adjust our ends using this mapping of
 *	old spec id's to new.  Return true if we did any remapping.
 */
bool_t Lstar_link::
remap_ends( Lstar_string_map_table_ptr spec_map )
{
	Lstar_string_map_ptr	pspec_map;
	bool_t			remapped = FALSE;

	_Tt_string_list_cursor end_cursor( _origins );
	while (end_cursor.next()) {
		pspec_map = spec_map->lookup(*end_cursor);
		if (! pspec_map.is_null()) {
			end_cursor.insert( pspec_map->new_string() );
			if (end_cursor.prev()) {
				end_cursor.remove();
			}
			remapped = TRUE;
		}
	}
	end_cursor.reset( _dests );
	while (end_cursor.next()) {
		pspec_map = spec_map->lookup(*end_cursor);
		if (! pspec_map.is_null()) {
			end_cursor.insert( pspec_map->new_string() );
			if (end_cursor.prev()) {
				end_cursor.remove();
			}
			remapped = TRUE;
		}
	}
	return remapped;
}

/*
 * Lstar_link::write_self() - Recreate a link like the one we are, returning
 *	the id of the link created, or NULL if no link was created.
 *	The string returned must be freed using tt_free() if it is non-NULL.
 */
char * Lstar_link::
write_self( bool_t preserve__props, Ls_status *err )
{
	Ls_status worst_err = LS_OK;

	Ls_link link_created = ls_link_create();
	_Tt_string_list_cursor end_cursor( _origins );
	while (end_cursor.next()) {
		note_ls_err( ls_link_origin_add( link_created, (char *)*end_cursor ));
		*err = ls_err_noted;
		if (IS_TT_ERR(ls_err_noted)) {
			return NULL;
		}
	}
	end_cursor.reset( _dests );
	while (end_cursor.next()) {
		note_ls_err( ls_link_dest_add( link_created, (char *)*end_cursor ));
		*err = ls_err_noted;
		if (IS_TT_ERR(ls_err_noted)) {
			return NULL;
		}
	}
	note_ls_err( ls_link_type_set( link_created, (char *)_type ));
	*err = ls_err_noted;
	if (IS_TT_ERR(ls_err_noted)) {
		return NULL;
	}
	Lstar_link_prop_list_cursor prop_cursor( _props );
	while (prop_cursor.next()) {
		worst_err = prop_cursor->write_self( link_created,
						     preserve__props );
	}
#define LS_LINK_WRITE_DB_TO_DO
#ifndef LS_LINK_WRITE_DB_TO_DO
	note_ptr_err( _ls_link_write_db( link_created ));
#else
	err_noted = (Tt_status)LS_ERR_UNIMP;
	ptr_returned = NULL;
#endif
	if (IS_TT_ERR(err_noted)) {
		*err = (Ls_status)err_noted;
		return NULL;
	}
#ifndef LS_LINK_WRITE_DB_TO_DO
	else {
		*err = worst_err;
		return ptr_returned;
	}
#endif
}

/*
 * Lstar_link::print()
 */
void Lstar_link::
print( FILE *fs ) const
{
	fprintf( fs, "link id: ",  );
	_id.print( fs );
	fprintf( fs, "\nlink type: " );
	_type.print( fs );
	fprintf( fs, "\norigins: " );
	_origins->print( fs );
	fprintf( fs, "\ndests: " );
	_dests->print( fs );
	fprintf( fs, "\n" );
	_props->print( fs );
	fprintf( fs, "\n" );
}

implement_list_of(Lstar_link_prop)

/*
 * Lstar_link_prop::Lstar_link_prop()
 */
Lstar_link_prop::
Lstar_link_prop()
{
}

/*
 * Lstar_link_prop::Lstar_link_prop()
 */
Lstar_link_prop::
Lstar_link_prop( Ls_link handle, _Tt_string propname )
{
	_propname = propname;
	_values = new _Tt_string_list();
	/*
	 * Get how many values are in the link's property.
	 */
	note_int_err( ls_link_prop_count( handle, (char *)propname ));
	switch (err_noted) {
	    case TT_ERR_PROPNAME:
	    case TT_ERR_OBJID:
	    case TT_ERR_DBAVAIL:
		return;
	    case TT_ERR_DBEXIST:
	    default:
		if (IS_TT_ERR(err_noted)) {
			return;
		}
	}
	int num_values = int_returned;
	/*
	 * Push the property's values onto our list in reverse order,
	 * to preserve the order they had.
	 */
	for (int n = num_values - 1; n >= 0; n--) {
		int		len;
		unsigned char  *value;

		note_ls_err( ls_link_bprop( handle, (char *)propname, n, &value, &len ));
		switch (ls_err_noted) {
		    case TT_ERR_PROPNAME:
		    case TT_ERR_OBJID:
		    case TT_ERR_DBAVAIL:
			return;
		    case TT_ERR_NUM:
			continue;
		    case TT_ERR_DBEXIST:
		    default:
			if (IS_TT_ERR(ls_err_noted)) {
				return;
			}
		}
		_Tt_string val( value, len );
		_values->push( val );
	}
}

/*
 * Lstar_link_prop::~Lstar_link_prop()
 */
Lstar_link_prop::
~Lstar_link_prop()
{
}

/*
 * Lstar_link_prop::xdr()
 */
bool_t Lstar_link_prop::
xdr( XDR *xdrs )
{
	if (! _propname.xdr(xdrs)) {
		return FALSE;
	}
	if (! _values.xdr(xdrs)) {
		return FALSE;
	}
	return TRUE;
}

/*
 * Lstar_link_prop::write_self() - Write this prop onto the given link.
 */
Ls_status Lstar_link_prop::
write_self( Ls_link link, bool_t preserve__props )
{
	/*
	 * If we're not root and this is a blessed property,
	 * do not attempt to write it.
	 * Insert link here to policy statement about prop names in tt_c.h.
	 */
	if (    (_propname[0] == '_')
	     && (    (! preserve__props)
	          || (getuid() != 0)))
	{
		return LS_OK;
	}
	_Tt_string_list_cursor value_cursor( _values );
	while (value_cursor.next()) {
		note_ls_err( ls_link_bprop_add( link, (char *)_propname, (unsigned char *)(char *)(*value_cursor), (*value_cursor).len()));
		if (IS_TT_ERR(ls_err_noted)) {
			return ls_err_noted;
		}
	}
	return ls_err_noted;
}

/*
 * Lstar_link_prop::print()
 */
void Lstar_link_prop::
print( FILE *fs ) const
{
	_propname.print( fs );
	fprintf( fs, ": " );
	_values->print( fs );
	fprintf( fs, "\n" );
}
