/*
 * ctrl_panel.h - Inter-module communication for the control panel pop-up.
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef	_LS_UI_CTRL_PANEL_H
#define	_LS_UI_CTRL_PANEL_H

#include <xview/xview.h>
#include "luis_list.h"
#include "ctrl_panel_ui.H"

class ctrl_panel_module : public ctrl_panel_win_objects {
      public:
	ctrl_panel_module( Xv_opaque owner );

	void			deiconify();
};

#endif /* _LS_UI_CTRL_PANEL_H */
