/*
 * prefs.h - Inter-module communication for the preferences pop-ups.
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef	_LS_UI_PREFS_H
#define	_LS_UI_PREFS_H

#include <util/tt_list.h>
#include <util/tt_string.h>
#include "ui_status.h"
#include "prefs_ui.H"


/*
 * Type definitions
 */

typedef enum pref_category {
	LINK_DEFAULTS,
	NODE_DEFAULTS,
	MENUS,
	PREF_CATEGORY_COUNT } Pref_category;


class prefs_module : public prefs_win_objects {
      public:
	Xv_opaque		pages[ PREF_CATEGORY_COUNT ];
	Pref_category		current_page_category;
	
	prefs_module( Xv_opaque owner );
	~prefs_module();
	void			activate();
	void			clear_footer();
	void			set_page( Pref_category page );
	void			set_page_items_visible( Pref_category page,
						        bool_t visible );

	Ui_status		reset(Pref_category page);
	
  
};


/*
 *  Called by props.cc
 */
 
extern	Menu	rname_menu_handler(Menu menu, Menu_generate op);
extern	void	add_rname_to_list(_Tt_string rn);



#endif _LS_UI_PREFS_H
