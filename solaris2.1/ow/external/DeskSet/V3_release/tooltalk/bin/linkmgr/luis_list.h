/*
 * luis_list.h - Interface to scrolling lists of nodes and links
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef	_LUIS_LIST_H
#define	_LUIS_LIST_H

/*
 * I'm in the middle of migrating over to a new way of doing shared
 * list_info's, in which the xvlist(s) displaying a list_info still
 * know which list_info they display, but also in which the list_info
 * itself knows which xvlist(s) display it.  That way you're main
 * interface is to the list_info, and every place the list_info can change
 * you don't have to remember which xvlist(s) need updating.
 */
#undef LIST_KNOWS_LISTERS

#include <util/tt_list.h>
#include <util/tt_string.h>
#include "ui_status.h"

class object_list_info {
      public:
	_Tt_string_list_ptr	ids;
	_Tt_string_list_ptr	names;

	object_list_info();

	Ui_status		print();
	Ui_status		remove_entry( int nth_entry );
	Ui_status		flush();
	Ui_status		update_name( int nth_name, _Tt_string new_name );
};

#ifdef LIST_KNOWS_LISTERS
class link_xvlist;
class link_xvlist_list_ptr;
#endif

class link_list_info : public object_list_info {
      public:
	_Tt_string		name_of_node;
	int			num_of_out_links;
#ifdef LIST_KNOWS_LISTERS
	link_xvlist_list_ptr	displayers;
#else
	_Tt_string_list_ptr	list_entries;
#endif
	_Tt_string_list_ptr	filenames;

	link_list_info();

	Ui_status	flush();
	Ui_status	get_links_of_node( _Tt_string node_id );
	Ui_status	add_links_of_node( _Tt_string node_id,
					   bool_t do_in_links );
	Ui_status	remove_entry( int nth_entry );
#ifdef LIST_KNOWS_LISTERS
	Ui_status	add_displayer( link_xvlist *displayer2add );
#endif
	Ui_status	draw_links();
	Ui_status	update_node_name( _Tt_string new_node_name );
	Ui_status	update_linked_node_name( int nth_link,
						 _Tt_string new_node_name );
	bool_t		is_in_link( int nth_link );
};

class scrolling_xvlist {
      public:
	Xv_opaque	list;
	Xv_opaque	last_sel;
	int		num_rows_selected;

	scrolling_xvlist( Xv_opaque list_to_manage );

	int		num_entries();
	void		flush();
	void		select_entry( int row );
	int		next_selected_entry( int from_row );
	int		prev_selected_entry( int from_row );
	int		last_selected_entry();
	void		enlist_strings( _Tt_string_list_ptr list_entries,
					int list_position );
	Ui_status	remove_entry( int nth_entry );
	Ui_status	remove_selected_entry();
};

class node_xvlist : public scrolling_xvlist {
      public:
	object_list_info *nodes;

	node_xvlist( Xv_opaque		list_to_manage )
                        	: scrolling_xvlist( list_to_manage )
				{
					nodes = new object_list_info;
				};
	node_xvlist( Xv_opaque		list_to_manage,
                     object_list_info  *nodes_to_list )
                        	: scrolling_xvlist( list_to_manage )
				{
					if ( nodes_to_list == NULL ) {
						nodes = new object_list_info;
					} else {
						nodes = nodes_to_list;
					}
				};

	void		add_node( _Tt_string node_id );
	void		flush();
	void		enlist_nodes();
        _Tt_string	next_selected_node( int from_row );
        _Tt_string	selected_node();
	Ui_status	update_node_name( int nth_node, _Tt_string new_name );
	Ui_status	update_list_label();
	Ui_status	remove_entry( int nth_node );
	Ui_status	remove_selected_entry();
};

declare_list_of(link_xvlist)

class link_xvlist : public scrolling_xvlist {
      public:
	link_list_info	       *links;
#ifdef LIST_KNOWS_LISTERS
	_Tt_string_list_ptr	list_entries;
#endif
	bool_t			file_in_link_names;

	link_xvlist( Xv_opaque	      list_to_manage,
		     bool_t	      put_file_in_link_names )
				: scrolling_xvlist( list_to_manage )
				{
					this->links = new link_list_info;
#ifdef LIST_KNOWS_LISTERS
					this->list_entries =
						new _Tt_string_list;
					this->links->add_displayer( this );
#endif
					this->file_in_link_names = 
						put_file_in_link_names;
				}
	link_xvlist( Xv_opaque	      list_to_manage,
		     bool_t	      put_file_in_link_names,
		     link_list_info  *links_to_list )
				: scrolling_xvlist( list_to_manage )
				{
#ifdef LIST_KNOWS_LISTERS
					this->list_entries =
						new _Tt_string_list;
					this->links->add_displayer( this );
#endif
					if ( links_to_list == NULL ) {
						links  = new link_list_info;
					} else {
						links = links_to_list;
					}
					this->file_in_link_names = 
						put_file_in_link_names;
				};

#ifndef LIST_KNOWS_LISTERS
	void		flush_internal_lists();
	Ui_status	get_links_of_node( _Tt_string node_id );
#endif
	void		enlist_links();
        _Tt_string	next_selected_link( int from_row, bool_t *is_in_link );
        _Tt_string	selected_link( bool_t *is_in_link );
	Ui_status	update_list_label();
#ifdef LIST_KNOWS_LISTERS
	Ui_status	update_entry( int nth_link );
	Ui_status	add_entry( _Tt_string link_name, bool_t is_in_link,
				   _Tt_string linked_file_name );
	Ui_status	derive_entry( int nth_link );
	Ui_status	entry_string( _Tt_string link_name, bool_t is_in_link,
				      _Tt_string linked_file_name );
#else
	Ui_status	update_node_name( _Tt_string new_node_name );
	Ui_status	update_other_node_name( int nth_link,
					        _Tt_string new_node_name );
	Ui_status	remove_entry( int nth_link );
#endif
#ifdef LIST_KNOWS_LISTERS
	// figure out which entry is selected & call list_info's method
#endif
	Ui_status	remove_selected_entry();
};

#endif /* _LUIS_LIST_H */
