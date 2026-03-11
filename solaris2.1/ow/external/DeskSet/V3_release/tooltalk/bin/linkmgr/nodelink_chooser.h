/*
 * nodelink_chooser.H - Inter-module communication for the Node And
 *	Link Choice pop-up.
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef	_LS_UI_NODELINK_CHOOSER_H
#define	_LS_UI_NODELINK_CHOOSER_H

#include <xview/xview.h>
#include <api/c/tt_c.h>
#include "luis_list.h"
#include "nodelink_chooser_ui.H"

/*
 * Type definitions
 */

typedef enum nodelink_chooser_kind {
	NODELINK_CHOOSER_NODES_DELETE,
	NODELINK_CHOOSER_LINKS_FOLLOW } Nodelink_chooser_kind;

class nodelink_chooser_module : public nodelink_chooser_win_objects {
      public:
	node_xvlist    	       *nodes;
	link_xvlist    	       *links;
	Tt_message		last_msg;
	Nodelink_chooser_kind	kind;

	nodelink_chooser_module( Xv_opaque ownwer,
				 Nodelink_chooser_kind kind_to_construct );

	void			activate();
	void			deactivate();
	void			set_buttons();
	void			set_node_button();
	void			set_link_button();
	void			set_cancel_button();
};

#endif /* _LS_UI_NODELINK_CHOOSER_H */
