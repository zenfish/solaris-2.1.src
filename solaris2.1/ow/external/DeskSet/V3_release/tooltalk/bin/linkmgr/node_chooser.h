/*
 * node_chooser.h - Inter-module communication for the Node Chooser pop-up.
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef	_LS_UI_NODE_CHOOSER_H
#define	_LS_UI_NODE_CHOOSER_H

#include <api/c/tt_c.h>
#include "luis_list.h"
#include "node_chooser_ui.H"

/*
 * Type definitions
 */

typedef enum node_chooser_kind {
	NODE_CHOOSER_MAKE_LINK } Node_chooser_kind;

typedef enum link_maker_state {
	LINK_MAKER_START_LINK,
        LINK_MAKER_END_LINK } Link_maker_state;

class node_chooser_module : public node_chooser_win_objects {
      public:
	node_xvlist    	       *nodes;
	Tt_message		last_msg;
	bool_t			awaiting_callback;
	Node_chooser_kind	kind;
	Link_maker_state	linker_state;

	node_chooser_module( Xv_opaque ownwer,
			     Node_chooser_kind kind_to_construct );

	void			activate();
	void			deactivate();
	void			set_buttons();
	void			set_node_button();
	void			set_cancel_button();
	void			assign_msg( Tt_message msg );
};

#endif _LS_UI_NODE_CHOOSER_H
