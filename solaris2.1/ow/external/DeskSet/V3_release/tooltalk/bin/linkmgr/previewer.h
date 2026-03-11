/*
 * previewer.h - Inter-module communication for the previewer pop-up.
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef	_LS_UI_PREVIEWER_H
#define	_LS_UI_PREVIEWER_H

#include <xview/xview.h>
#include "luis_list.h"
#include "previewer_ui.H"

class previewer_module : public previewer_win_objects {
      public:
	node_xvlist   	       *nodes;
	link_xvlist	       *links;

	previewer_module( Xv_opaque ownwer );

	void			activate();
	void			show_extent();
};

#endif /* _LS_UI_PREVIEWER_H */
