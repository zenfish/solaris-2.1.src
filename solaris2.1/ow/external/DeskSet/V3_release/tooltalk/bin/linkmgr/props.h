/*
 * props.h - Inter-module communication for the Link Service
 *	     ui server's Properties Sheet.
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef	_LS_UI_PROPS_H
#define	_LS_UI_PROPS_H

#include <generic.h>
#include <xview/xview.h>
#include "ui_status.h"
#include "luis_utils.h"
#include "luis_node.h"
#include "luis_link.h"
#include "luis_list.h"
#include "props_ui.H"

/*
 * Constants
 */

#define LINK_SHEET_FILENAME_DISPLAY_LEN	22

/*
 * Type definitions
 */

typedef enum property_category {
	GENERAL,
	CUSTOM_NODE,
	CUSTOM_LINK,
        PROPERTY_CATEGORY_COUNT } Property_category;

class props_module : public props_win_objects {
      public:
	Xv_opaque		pages[ PROPERTY_CATEGORY_COUNT ];
	Property_category	current_page_category;
	//node_xvlist   	       *node_selected_nodes;	// Node list in node
							//   props sheet.
	node_xvlist   	       *link_selected_nodes;	// Node list in link
							//   props sheet.
	link_xvlist	       *links;			// Link list in link
							//   props sheet.
	Ui_node     	       *selected_node;
	Ui_link     	       *selected_link;

	props_module( Xv_opaque owner );
	void			activate();
	void			set_page( Property_category page );
	void			set_page_items_visible( Property_category page,
						        bool_t visible );
	void			update_links();
	void			clear_footer();
	Ui_status		update_node_props_displayed();
	Ui_status		update_link_props_displayed();
	Ui_status	       	clear_node_props_displayed();
	Ui_status	       	clear_link_props_displayed();
	Ui_status	       	dim_link_props_displayed();
	Ui_status	       	undim_link_props_displayed();
	Ui_status		draw_node_props( Ui_node *the_node,
						Property_category category);
	Ui_status		read_drawn_node_props();
	Ui_status		draw_link_props( Ui_link *the_link,
						Property_category category );
	Ui_status		read_drawn_link_props();
	Ui_status		reset(Property_category category);
	void			show_extent();
	void		sync_textfields_with_list(Property_category category);
	void		delete_selection_from_list(Property_category category);
	void		add_name_value_to_list(Property_category category, int msg_flag);
	void		change_name_value_in_list(Property_category category);

	
      private:
        _Ui_prop_list_ptr	_link_custom_list_data;
        _Ui_prop_list_ptr	_node_custom_list_data;

};

#endif /* _LS_UI_PROPS_H */
