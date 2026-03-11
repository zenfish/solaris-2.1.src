/*
 * luis_list.cc - Methods for scrolling lists of named ToolTalk objects.
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#include <xview/xview.h>
#include <xview/panel.h>
#include <api/c/ls_c.h>
#include <util/tt_string.h>
#include <util/tt_gettext.h>
#include "ui_status.h"
#include "luis_utils.h"
#include "luis_list.h"

/*
 * External variables
 */

extern Ls_filter	the_link_filter;

/*
 * Constants
 */

#define LINK_DESC_EXTRA_CHARS	6	// Number of extra characters beyond
					//  the node's name in a link
					//  description.

/*
 * object_list_info() - Constructor for object_list_info class.
 */
object_list_info::
object_list_info() {
	ids	= new _Tt_string_list;
	names	= new _Tt_string_list;
}

/*
 * object_list_info::print() - Print method for object_list_info class.
 */
Ui_status object_list_info::
print() {
	fputs( "ids: ", stdout ); fflush( stdout );
	this->ids->print(); fflush( stdout );
	fputs( "\n", stdout ); fflush( stdout );

	fputs( "names: ", stdout ); fflush( stdout );
	this->names->print(); fflush( stdout );
	fputs( "\n", stdout ); fflush( stdout );

	return UI_OK;
}

/*
 * object_list_info::remove_entry() - Remove an entry from this list.
 */
Ui_status object_list_info::
remove_entry( int nth_entry ) {
	(void) remove_string_list_element( this->ids, nth_entry );
	return remove_string_list_element( this->names, nth_entry );
}

/*
 * object_list_info::flush() - Flush this list.
 */
Ui_status object_list_info::
flush() {
	this->ids->flush();
	this->names->flush();
	return UI_OK;
}

/*
 * object_list_info::update_name() - Update the name of an entry.
 */
Ui_status object_list_info::
update_name( int nth_name, _Tt_string new_name ) {
	return replace_string_list_element( this->names, nth_name, new_name );
}

/*
 * link_list_info() - Constructor for an internal list of links.
 */
link_list_info::
link_list_info() {
	this->ids		= new _Tt_string_list;
	this->names		= new _Tt_string_list;
	this->num_of_out_links	= 0;
#ifdef LIST_KNOWS_LISTERS
	this->displayers	= new link_xvlist_list;
#else
	this->list_entries	= new _Tt_string_list;
#endif
	this->filenames		= new _Tt_string_list;
}

/*
 * link_list_info::flush() - Flush this list.
 */
Ui_status link_list_info::
flush() {
	this->filenames->flush();
	return ((object_list_info *)this)->flush();
}

/*
 * link_list_info::get_links_of_node() - Load the links of a node into our
 *	link_list_info instance.
 */
Ui_status link_list_info::
get_links_of_node( _Tt_string node_id )
{
	this->flush();
	/*
	 * Assuming OUT_LINKS_LISTED_FIRST.
	 */
	(void) this->add_links_of_node( node_id, TRUE );
	return this->add_links_of_node( node_id, FALSE );
}

/*
 * link_list_info::add_links_of_node() - Add the links of a node to this
 *	info list instance.  Does not do any drawing.
 */
Ui_status link_list_info::
add_links_of_node( _Tt_string node_id, bool_t do_in_links )
{
	int		links_to_get	= 0;
	int		linknum;
	_Tt_string     	link_id;
	_Tt_string     	linked_node_id;
	_Tt_string	linked_file_name;
	int		first_ttmalloc;
	_Tt_string     	link_name;
	_Tt_string	list_entry;
#ifdef LIST_KNOWS_LISTERS
	link_xvlist_list_cursor	displayer_cursor( this->displayers );
#endif

	if ( NULL_OR_EMPTY(node_id) ) {
		return (Ui_status)TT_OK;
	}
	first_ttmalloc = tt_mark();
	this->name_of_node = node_name( node_id );
	if (do_in_links) {
		note_int_err( ls_node_links_in_count( (char *)node_id ));
	} else {
		note_int_err( ls_node_links_out_count( (char *)node_id ));
	}
	switch (err_noted) {
	    case TT_OK:
		links_to_get = int_returned;
		break;
	    case TT_ERR_OBJID:
	    case TT_ERR_DBAVAIL:
		my_tt_release( first_ttmalloc );
		return (Ui_status)err_noted;
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
		}
	}
	for ( linknum = 0; linknum < links_to_get; linknum++ )
	{
		/*
		 * Get this link's id.
		 */
		if (do_in_links) {
		    note_ptr_err( ls_node_link_in( (char *)node_id, linknum ));
		} else {
		    note_ptr_err( ls_node_link_out( (char *)node_id, linknum ));
		}
		switch (err_noted) {
		    case TT_OK:
			link_id = ptr_returned;
			break;
		    case TT_ERR_DBAVAIL:
		    case TT_ERR_NUM:
			continue;
		    case TT_ERR_OBJID:
			my_tt_release( first_ttmalloc );
			return (Ui_status)err_noted;
		    default:
			if (IS_TT_ERR(err_noted)) {
				DIE( (int)err_noted );
			}
		}
		/*
		 * Check if this link is visible under the current filter.
		 */
		note_int_err( ls_filter_shows_link( the_link_filter, (char *)link_id ));
		switch (err_noted) {
		    case TT_OK:
			/*
			 * Skip this link if it's not visible under the filter.
			 */
			if (int_returned == 0) {
				continue;
			}
			break;
		    case TT_ERR_POINTER:
		    case TT_ERR_OBJID:
		    case TT_ERR_NOMP:
			break;
		    default:
			if (IS_TT_ERR(err_noted)) {
				DIE( (int)err_noted );
			}
		}
		/*
		 * Open the link.
		 */
		note_ptr_err( (char *)ls_link_open( (char *)link_id ));
		switch (err_noted) {
		    case TT_ERR_POINTER:
			return (Ui_status)err_noted;
		    default:
			if (IS_TT_ERR(err_noted)) {
				DIE( (int)err_noted );
				return (Ui_status)err_noted;
			}
		}
		Ls_link link_handle = (Ls_link)ptr_returned;
		/*
		 * Get the the node on the other end of the link.
		 */
		if (do_in_links) {
			note_ptr_err( ls_link_origin( link_handle, 0 ));
		} else {
			note_ptr_err( ls_link_dest( link_handle, 0 ));
		}
		switch (err_noted) {
		    case TT_OK:
			break;
		    case TT_ERR_DBAVAIL:
		    case TT_ERR_NUM:
			continue;
		    case TT_ERR_OBJID:
			my_tt_release( first_ttmalloc );
			return (Ui_status)err_noted;
		    default:
			if (IS_TT_ERR(err_noted)) {
				DIE( (int)err_noted );
			}
		}
		linked_node_id = ptr_returned;
		link_name = node_name( (char *)linked_node_id );
		/*
		 * Close the link.
		 */
		note_ls_err( ls_link_close( link_handle ));
		if (IS_TT_ERR(ls_err_noted)) {
			DIE( (int)ls_err_noted );
		}
		/*
		 * Get the name of the file linked to.
		 */
		note_ptr_err( tt_spec_file( (char *)linked_node_id ));
		switch (err_noted) {
		    case TT_OK:
			linked_file_name = basename( ptr_returned );
			break;
		    case TT_WRN_STALE_OBJID:
		    case TT_ERR_OBJID:
			break;
		    case TT_ERR_DBAVAIL:
			my_tt_release( first_ttmalloc );
			return (Ui_status)err_noted;
		    default:
			if (IS_TT_ERR(err_noted)) {
				DIE( (int)err_noted );
			}
			linked_file_name = basename( ptr_returned );
		}
		/*
		 * Add the info to the lists.
		 */
		this->ids->push( link_id );
		this->names->push( link_name );
		this->filenames->push( linked_file_name );
#ifdef LIST_KNOWS_LISTERS
		/*
		 * Have all displayers of this list of links add the new
		 * link to their internal data structures.
		 */
		displayer_cursor.reset();
		while (! displayer_cursor.next()) {
			(*displayer_cursor).add_entry( link_name,
						       do_in_links,
						       linked_file_name );
		}
#else
		list_entry = _Tt_string( link_name.len() + LINK_DESC_EXTRA_CHARS );
		_Tt_string to = _tt_gettext("To:");
		_Tt_string from = _tt_gettext("From:");
	
		if (do_in_links) {
			(void) sprintf( list_entry, "%s %s",
				(char *)from, (char *)link_name );
		} else {
			(void) sprintf( list_entry, "%s %s",
				(char *)to, (char *)link_name );
		}

		this->list_entries->push( list_entry );
#endif
		if (! do_in_links) {
			this->num_of_out_links++;
		}
	}
	my_tt_release( first_ttmalloc );
	return (Ui_status)TT_OK;
}

/*
 * link_list_info::remove_entry() - Remove an entry from this list,
 *	and have all displayers remove it also.
 */
Ui_status link_list_info::
remove_entry( int nth_entry ) {
#ifdef LIST_KNOWS_LISTERS
	link_xvlist_list_cursor	displayer_cursor( this->displayers );
#endif

	if (nth_entry < this->num_of_out_links) {
		this->num_of_out_links--;
	}
	((object_list_info *)this)->remove_entry( nth_entry );
#ifdef LIST_KNOWS_LISTERS
	while (! displayer_cursor.next()) {
		Ui_status err = (*displayer_cursor).remove_entry( nth_entry );
		(*displayer_cursor).update_list_label();
	}
	return err;
#else
	return remove_string_list_element( this->list_entries, nth_entry );
#endif
}

#ifdef LIST_KNOWS_LISTERS
/*
 * link_list_info::add_displayer() - Remove an entry from this list.
 */
Ui_status link_list_info::
add_displayer( link_xvlist *displayer2add ) {
	this->displayers->push( displayer2add );
}
#endif

/*
 * link_list_info::draw_links() - Redraw these links in all the XView
 *	scrolling lists that list them.
 */
Ui_status link_list_info::
draw_links() {
#ifdef LIST_KNOWS_LISTERS
	link_xvlist_list_cursor	displayer_cursor( this->displayers );

	while (! displayer_cursor.next()) {
		(*displayer_cursor).enlist_links();
	}
#endif
	return UI_OK;
}

/*
 * link_list_info::update_node_name() - Update the name of the node that
 *	this list of links thinks its links are for, and have our
 *	displayers redraw themselves accordingly.
 */
Ui_status link_list_info::
update_node_name( _Tt_string new_node_name ) {
#ifdef LIST_KNOWS_LISTERS
	link_xvlist_list_cursor	displayer_cursor( this->displayers );
#endif

	this->name_of_node = new_node_name;
#ifdef LIST_KNOWS_LISTERS
	while (! displayer_cursor.next()) {
		(*displayer_cursor).update_list_label();
	}
#endif
	return UI_OK;
}

/*
 * link_list_info::update_linked_node_name() - Update the name of the node
 *	on the other end of one of our links, and have our displayers
 *	update their list entries and redraw themselves accordingly.
 */
Ui_status link_list_info::
update_linked_node_name( int /* nth_link */, _Tt_string /* new_node_name */ ) {
#ifdef LIST_KNOWS_LISTERS
	link_xvlist_list_cursor	displayer_cursor( this->displayers );

	this->update_name( nth_link, new_node_name );
	while (! displayer_cursor.next()) {
		(*displayer_cursor).update_entry( nth_link );
	}
#endif
	return UI_OK;
}

/*
 * link_list_info::is_in_link() - Is this link an in link?
 */
bool_t link_list_info::
is_in_link( int nth_link ) {
	return ( nth_link >= this->num_of_out_links );
}

/*
 * scrolling_xvlist() - Constructor for the scrolling_xvlist class.
 */
scrolling_xvlist::
scrolling_xvlist( Xv_opaque list_to_manage ) {
	this->last_sel = (Xv_opaque)-1;
	this->num_rows_selected = 0;
	this->list = list_to_manage;
}

/*
 * scrolling_xvlist::num_entries() - Return how many rows are in this
 *	scrolling list.
 */
int scrolling_xvlist::
num_entries() {
	return (int)xv_get( this->list, PANEL_LIST_NROWS );
}

/*
 * scrolling_xvlist::flush() - Delete all the rows in this scrolling list.
 */
void scrolling_xvlist::
flush() {
	int		rows_left;
	caddr_t		delete_av_pairs[ ATTR_STANDARD_SIZE ];
	int		av_num;
	const int	DELETE_AV_PAIR_SIZE = 2;

	rows_left = this->num_entries();
	/*
	 * TO_DO: Use PANEL_LIST_DELETE_ROWS in XView version 3.
	 */
	//xv_set( this->list, PANEL_LIST_DELETE_ROWS, 0, rows_left, NULL );

	while (rows_left > 0) {
		av_num = 0;
		/*
		 * Fill up the array of attribute/value pairs, but don't
		 * ask to delete more rows than we have, and don't overflow
		 * the array.
		 */
		for ( ;
		      (    ( rows_left > 0 )
		        && (    av_num + DELETE_AV_PAIR_SIZE + 1
			     <= ATTR_STANDARD_SIZE ));
		      rows_left-- )
		{
			delete_av_pairs[ av_num++ ] = (caddr_t)PANEL_LIST_DELETE;
			delete_av_pairs[ av_num++ ] = 0;
		}
		delete_av_pairs[ av_num++ ] = NULL;
		xv_set( this->list, ATTR_LIST, delete_av_pairs, NULL );
	}
	this->last_sel = (Xv_opaque)-1;
	this->num_rows_selected = 0;
}

/*
 * scrolling_xvlist::select_entry() - Select and scroll to a list entry.
 */
void scrolling_xvlist::
select_entry( int row ) {
	xv_set( this->list, PANEL_LIST_SELECT, row, TRUE, NULL );
	this->last_sel = (Xv_opaque)row;
	this->num_rows_selected++;
}

/*
 * scrolling_xvlist::next_selected_entry() - Starting at from_row, return
 *	the next selected row.
 *	Returns -1 if no selected row is found.
 */
int scrolling_xvlist::
next_selected_entry( int from_row ) {
	int row;
	int total_rows;

	/*
	 * TO_DO: Use PANEL_LIST_FIRST_SELECTED in XView version 3.
	 */
	total_rows = this->num_entries();
	for ( row = from_row; row < total_rows; row++ ) {
		if ( xv_get( this->list, PANEL_LIST_SELECTED, row )){
			return row;
		}
	}
	return -1;
}

/*
 * scrolling_xvlist::prev_selected_entry() - Starting at from_row, return
 *	the previous selected row.
 *	Returns -1 if no selected row is found.
 */
int scrolling_xvlist::
prev_selected_entry( int from_row ) {
	int row;
	int total_rows;

	total_rows = this->num_entries();
	if (from_row > total_rows) {
		from_row = total_rows - 1;
	}
	for ( row = from_row; row >= 0; row-- ) {
		if ( xv_get( this->list, PANEL_LIST_SELECTED, row )){
			return row;
		}
	}
	return -1;
}

/*
 * scrolling_xvlist::last_selected_entry() - Starting at from_row, return
 *	the last selected row.
 *	Returns -1 if no selected row is found.
 */
int scrolling_xvlist::
last_selected_entry() {
	int row;
	int last_row;

	last_row = this->num_entries() - 1;
	for ( row = last_row; row >= 0; row-- ) {
		if ( xv_get( this->list, PANEL_LIST_SELECTED, row )){
			return row;
		}
	}
	return -1;
}

/*
 * scrolling_xvlist::enlist_strings() - Put the names of some strings into
 *	the scrolling list, starting at the given list position.
 */
void scrolling_xvlist::
enlist_strings( _Tt_string_list_ptr strings, int start_position )
{
	int			string_num			= 0;
	int			list_position;
	int			strings_to_enlist;
	caddr_t			av_list[ ATTR_STANDARD_SIZE ];
	int			av_num				= 0;
	// How many attributes/values it takes to do 1 insert
	const int		INSERT_AV_TUPLE_SIZE		= 8;
	_Tt_string_list_cursor	string_cursor( strings );

	strings_to_enlist = strings->count();
	if ( strings_to_enlist <= 0 ) {
	        return;
	}
	/*
	 * TO_DO: Use PANEL_LIST_INSERT_STRINGS in XView version 3.
	 */
	list_position = start_position;
	/*
	 * While there are more strings to enlist, ...
	 */
	while (string_num < strings_to_enlist) {
		/*
		 * ... fill up the attribute-value array with our
		 * enlistings, being careful not to overflow the
		 * array and stopping when we are out of strings.
		 */
		for ( ;
		      (    ( string_num < strings_to_enlist )
			&& (    av_num + INSERT_AV_TUPLE_SIZE + 1
			     <= ATTR_STANDARD_SIZE ));
		      string_num++ )
		{
			/*
			 * Write the fistful of attributes/values into the
			 * av array so that the current string will be
			 * enlisted.
			 */
			list_position = start_position + string_num;
			if (! string_cursor.next()) {
				fprintf( stderr,
					 "%s: scrolling_xvlist::"
					 "enlist_strings(): Woah! String list "
					 "cursor's next() method returned "
					 "0 before giving us count() strings!\n",
					 our_process_name );
				break;
			}
			av_list[ av_num++ ] = (caddr_t) PANEL_LIST_INSERT;
			av_list[ av_num++ ] = (caddr_t) list_position;
			av_list[ av_num++ ] = (caddr_t) PANEL_LIST_STRING;
			av_list[ av_num++ ] = (caddr_t) list_position;
			av_list[ av_num++ ] = (char *)*string_cursor;
			/*
			 * Store the list position as a PANEL_LIST_CLIENT_DATA,
			 * so we can use it in notify routines to figure out
			 * which list entry we're being notified about.
			 */
			av_list[ av_num++ ] = (caddr_t) PANEL_LIST_CLIENT_DATA;
			av_list[ av_num++ ] = (caddr_t) list_position;
			av_list[ av_num++ ] = (caddr_t) list_position;
		}
		av_list[ av_num++ ] = NULL;
		xv_set( this->list, ATTR_LIST, av_list, NULL );
		av_num = 0;
	}
}

/*
 * scrolling_xvlist::remove_entry() - Remove a row from this list.
 */
Ui_status scrolling_xvlist::
remove_entry( int nth_entry ) {
	if ( (nth_entry >= 0) && (nth_entry < this->num_entries()) ) {
		xv_set( this->list, PANEL_LIST_DELETE, nth_entry, NULL );
	}
	return UI_OK;
}

/*
 * scrolling_list::remove_selected_entry() - Remove 1st selection from the list.
 */
Ui_status scrolling_xvlist::
remove_selected_entry() {
	int nth_entry = this->next_selected_entry( 0 );
	this->remove_entry( nth_entry );
	return UI_OK;
}

/*
 * node_xvlist::add_node() - Add a node to the nodes being handled by
 *	this node_xvlist if it is visible under the current link filter.
 */
void node_xvlist::
add_node( _Tt_string node_id ) {
#ifdef FILTERS_TO_DO
	int_returned = ls_filter_shows_node( the_link_filter, (char *)node_id );
	err_noted = tt_int_error( int_returned );
#else
	note_int_err( ls_filter_shows_node( the_link_filter, (char *)node_id ));
#endif
	switch (err_noted) {
	    case TT_OK:
		break;
	    case TT_ERR_POINTER:
	    case TT_ERR_OBJID:
	    case TT_ERR_NOMP:
		return;
	    default:
		if (IS_TT_ERR(err_noted)) {
			DIE( (int)err_noted );
		}
	}
	if (int_returned != 0) {
		this->nodes->ids->push( node_id );
		this->nodes->names->push( node_name( node_id ) );
	}
}

/*
 * node_xvlist::flush() - Flush internal node lists, and empty the scrolling
 *	list of nodes.
 */
void node_xvlist::
flush() {

	((scrolling_xvlist *)this)->flush();
	this->nodes->ids->flush();
	this->nodes->names->flush();
}

/*
 * node_xvlist::enlist_nodes() - Put the names of our nodes into the
 *	scrolling list.
 */
void node_xvlist::
enlist_nodes() {
	((scrolling_xvlist *)this)->flush();
	this->update_list_label();
	this->enlist_strings( this->nodes->names, 0 );
}

/*
 * node_xvlist::next_selected_node() - Return the node id of the next
 *	selected node, starting inclusively from the given row.
 */
_Tt_string node_xvlist::
next_selected_node( int from_row ) {
	_Tt_string_list_cursor	node_id( this->nodes->ids );
	int			index_of_selected_node;
	int			index;
	_Tt_string		null_string((int)0);

	index_of_selected_node = this->next_selected_entry( from_row );
	if (index_of_selected_node < from_row) {
		return null_string;
	}
	for ( index = 0; index <= index_of_selected_node; index++ ) {
		if (! node_id.next()) {
			fprintf( stderr,
				 "%s: node_xvlist::"
				 "selected_node(): Woah! I thought "
				 "there were more node id's in my list!\n",
				 our_process_name );
			return null_string;
		}
	}
	return *node_id;
}

/*
 * node_xvlist::selected_node() - Return the id of the (1st) selected node.
 */
_Tt_string node_xvlist::
selected_node() {
	return this->next_selected_node( 0 );
}

/*
 * node_xvlist::update_node_name() - Change a node's name.
 */
Ui_status node_xvlist::
update_node_name( int nth_node, _Tt_string new_name ) {
	replace_string_list_element( this->nodes->names, nth_node, new_name );
	xv_set( this->list,
	        PANEL_LIST_STRING, nth_node, (char *)new_name,
	        NULL );
	return (Ui_status)TT_OK;
}

/*
 * node_xvlist::update_list_label() - Update the label telling how
 *	many nodes are in this list.
 */
Ui_status node_xvlist::
update_list_label() {
	char node_list_label[ LINK_LIST_LABEL_MAX_LEN ];
	int  num_nodes;

	num_nodes = this->nodes->names->count();
	_Tt_string an = _tt_gettext("Anchor");
	_Tt_string ans = _tt_gettext("Anchors");
	if (num_nodes == 1) {
		(void) sprintf( node_list_label, "%d %s",
		        num_nodes, (char *)an);
	} else {
		(void) sprintf( node_list_label, "%d %s",
		        num_nodes, (char *)ans);
	}
	xv_set( this->list, PANEL_LABEL_STRING, node_list_label, NULL );
	
	return UI_OK;
}

/*
 * node_xvlist::remove_entry() - Remove a node from the list.
 */
Ui_status node_xvlist::
remove_entry( int nth_node ) {
	this->nodes->remove_entry( nth_node );
	((scrolling_xvlist *)this)->remove_entry( nth_node );
	return this->update_list_label();
}

/*
 * node_xvlist::remove_selected_entry() - Remove 1st selection from the list.
 */
Ui_status node_xvlist::
remove_selected_entry() {
	int nth_node = this->next_selected_entry( 0 );
	this->nodes->remove_entry( nth_node );
	((scrolling_xvlist *)this)->remove_entry( nth_node );
	return this->update_list_label();
}

#ifndef LIST_KNOWS_LISTERS
/*
 * link_xvlist::flush_internal_lists() - Flush internal lists of links.
 */
void link_xvlist::
flush_internal_lists() {
	this->links->name_of_node = "";
	this->links->ids->flush();
	this->links->names->flush();
	this->links->num_of_out_links = 0;
	this->links->list_entries->flush();
}

/*
 * link_xvlist::get_links_of_node() - Load the links of a node into our
 *	link_list_info instance.
 */
Ui_status link_xvlist::
get_links_of_node( _Tt_string node_id )
{
	this->flush_internal_lists();
	/*
	 * Assuming OUT_LINKS_LISTED_FIRST.
	 */
	(void) this->links->add_links_of_node( node_id, TRUE );
	return this->links->add_links_of_node( node_id, FALSE );
}
#endif /* LIST_KNOWS_LISTERS */

/*
 * link_xvlist::enlist_links() - Rederive our list entries, put those entries
 *	into the scrolling list, and update the list's label.
 */
void link_xvlist::
enlist_links() {
	this->flush();
	this->update_list_label();
#ifdef LIST_KNOWS_LISTERS
	this->create_entries();
	this->enlist_strings( this->list_entries, 0 );
#else
	this->enlist_strings( this->links->list_entries, 0 );
#endif
}

/*
 * link_xvlist::next_selected_link() - Return the link id of the next
 *	selected link, starting inclusively from the given row.
 */
_Tt_string link_xvlist::
next_selected_link( int from_row, bool_t *is_in_link ) {
	_Tt_string_list_cursor	link_id( this->links->ids );
	int			index_of_selected_link;
	int			index;
	_Tt_string		null_string((int)0);

	/*
	 * Assuming OUT_LINKS_LISTED_FIRST.
	 */
	*is_in_link = FALSE;
	index_of_selected_link = this->next_selected_entry( from_row );
	if (index_of_selected_link < 0) {
		return null_string;
	}
	if (index_of_selected_link >= this->links->num_of_out_links) {
		*is_in_link = TRUE;
	}
	for ( index = 0; index <= index_of_selected_link; index++ ) {
		if (! link_id.next()) {
			fprintf( stderr,
				 "%s: %s:%d: link_xvlist::"
				 "next_selected_link(): Woah! I thought "
				 "there were more link id's in my list!\n",
				 our_process_name, __FILE__, __LINE__ );
			break;
		}
	}
	return *link_id;
}

/*
 * link_xvlist::selected_link() - Return the link id of the selected link.
 */
_Tt_string link_xvlist::
selected_link( bool_t *is_in_link ) {
	return this->next_selected_link( 0, is_in_link );
}

/*
 * link_xvlist::update_list_label() - Draw the name of the node that
 *	this scrolling list of links thinks its links are for.
 */
Ui_status link_xvlist::
update_list_label( ) {
	int	links_to_enlist;
	char    link_list_label[ LINK_LIST_LABEL_MAX_LEN ];

#ifdef LIST_KNOWS_LISTERS
	links_to_enlist =   this->list_entries->count();
#else
	links_to_enlist =   this->links->list_entries->count();
#endif

	if ( NULL_OR_EMPTY(this->links->name_of_node)) {
		_Tt_string nolinks = _tt_gettext("0 Links");
		(void) sprintf( link_list_label, (char*)nolinks );
	} else if (links_to_enlist == 1) {
		_Tt_string onelink = _tt_gettext("1 Link for");
		(void) sprintf( link_list_label, "%s %s", 
			(char *)onelink,
		        (char *)(this->links->name_of_node.left(
				     NAME_MAX_LEN_IN_LABEL )));
	} else {
		_Tt_string linksfor = _tt_gettext("Links for");
		(void) sprintf( link_list_label, "%d %s %s",
			        links_to_enlist,
			        (char *)linksfor,
			        (char *)(this->links->name_of_node.left(
					     NAME_MAX_LEN_IN_LABEL )));
	}

	xv_set( this->list, PANEL_LABEL_STRING, link_list_label, NULL );
	return (Ui_status)TT_OK;
}

#ifdef LIST_KNOWS_LISTERS
/*
 * link_xvlist::update_entry() - Rederive the nth link's list entry from
 *	the name of the node on the other end of the link, and draw
 *	the new list entry on the XView scrolling list.
 */
Ui_status link_xvlist::
update_entry( int nth_link ) {
	if (nth_link > this->links->names->count()) {
		return UI_OK;
	}
	Ui_status err =	this->derive_entry( nth_link );
	if (err != UI_OK) {
		return err;
	}
	if (nth_link > this->list_entries->count()) {
		(void) fprintf( stderr, "%s: %s:%d: link_xvlist::"
			        "update_entry(): The link description that "
			        "I'm using to update the scrolling list "
			        "of links no longer exists!\n",
			        our_process_name, __FILE__, __LINE__ );
		return UI_ERR_INTERNAL;
	}
	xv_set( this->list, PANEL_LIST_STRING, nth_link,
	        (char *)(_Tt_string)(*this->list_entries)[nth_link],
	        NULL );
	return UI_OK;
}

/*
 * link_xvlist::add_entry() - Add a link description to our internal list
 * 	of link descriptions.  Does no drawing.
 */
Ui_status link_xvlist::
add_entry( _Tt_string link_name, bool_t is_in_link, _Tt_string filename ) {
	this->list_entries->push(
		this->entry_string( link_name, is_in_link, filename ));
	return UI_OK;
}

/*
 * link_xvlist::derive_entry() - Rederive a link description.
 */
Ui_status link_xvlist::
derive_entry( int nth_link ) {
	_Tt_string	new_entry;

	new_entry = this->entry_string(
			    (_Tt_string)(*this->links->names)[ nth_link ],
			    this->links->is_in_link( nth_link ),
			    (_Tt_string)(*this->links->filenames)[ nth_link ] );
	//TO_DO
}

/*
 * link_xvlist::entry_string() - Add a link description to our internal list
 * 	of link descriptions.  Does no drawing.
 */
_Tt_string link_xvlist::
entry_string( _Tt_string link_name, bool_t is_in_link, _Tt_string filename ) {
	_Tt_string	entry;
	_Tt_string to = _tt_gettext("To:");
	_Tt_string from = _tt_gettext("From:");

	if (this->file_in_link_names) {
		entry = _Tt_string(   link_name.len() + filename.len()
				    + LINK_DESC_EXTRA_CHARS );
		(void) sprintf( entry, "%s %s (%s)"
			        ( is_in_link ? (char *)from : (char *)to ),
			        (char *)link_name, (char *)filename );
	} else {
		entry = _Tt_string( link_name.len() + LINK_DESC_EXTRA_CHARS );
		(void) sprintf( entry, "%s: %s"
			        ( is_in_link ? (char *)from : (char *)to ),
			        (char *)link_name );
	}
	return entry;
}

#else

/*
 * link_xvlist::update_node_name() - Update the name of the node that
 *	this scrolling list of links thinks its links are for.
 */
Ui_status link_xvlist::
update_node_name( _Tt_string new_node_name ) {
	this->links->name_of_node = new_node_name;
	return this->update_list_label();
}

/*
 * link_xvlist::update_other_node_name() - Change a node's name.
 */
Ui_status link_xvlist::
update_other_node_name( int nth_link, _Tt_string new_name ) {
	_Tt_string		list_entry;
	Ui_status		replacement_status;
	bool_t			is_in_link;
	_Tt_string		to = _tt_gettext("To:");
	_Tt_string		from = _tt_gettext("From:");

	if (nth_link < 0) {
		return (Ui_status)TT_OK;
	}
	/*
	 * Assuming OUT_LINKS_LISTED_FIRST.
	 */
	is_in_link = (nth_link >= this->links->num_of_out_links);
	replacement_status =
		replace_string_list_element( this->links->names,
					     nth_link, new_name );
	if ( replacement_status == (Ui_status)TT_OK ) {
		list_entry = _Tt_string(   new_name.len()
					 + LINK_DESC_EXTRA_CHARS );
		if (is_in_link) {
			(void) sprintf( list_entry, "%s %s",
				(char *)from, (char *)new_name );
		} else {
			(void) sprintf( list_entry, "%s %s",
				(char *)to, (char *)new_name );
		}

		replacement_status =
			replace_string_list_element( this->links->list_entries,
						     nth_link, new_name );
		if ( replacement_status == (Ui_status)TT_OK ) {
			xv_set( this->list, PANEL_LIST_STRING, nth_link,
			        (char *)list_entry, NULL );
		}
	}
	return replacement_status;
}

/*
 * link_xvlist::remove_entry() - Remove a link from the list.
 */
Ui_status link_xvlist::
remove_entry( int nth_link ) {
	this->links->remove_entry( nth_link );
	return ((scrolling_xvlist *)this)->remove_entry( nth_link );
}
#endif /* LIST_KNOWS_LISTERS */

/*
 * link_xvlist::remove_selected_entry() - Remove 1st selection from the list.
 */
Ui_status link_xvlist::
remove_selected_entry() {
	int nth_link = this->next_selected_entry( 0 );
	this->links->remove_entry( nth_link );
#ifndef LIST_KNOWS_LISTERS
	((scrolling_xvlist *)this)->remove_entry( nth_link );
	return this->update_list_label();
#endif
}
