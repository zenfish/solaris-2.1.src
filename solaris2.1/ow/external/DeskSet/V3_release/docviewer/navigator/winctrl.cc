#ident "@(#)winctrl.cc	1.16 92/01/09 Copyright 1990 Sun Microsystems, Inc."

#include "winctrl.h"
#include <locale.h>
#include <xview/font.h>
#include <doc/toklist.h>

/*
 * Navigator frame dimensions in characters
 * (i.e., these values get multiplied by "panel font point size").
 */
#define	DEFAULT_FRAME_WIDTH	40
#define	DEFAULT_FRAME_HEIGHT	40


static int	OBJ_KEY   = (int) xv_unique_key();


WINCTRL::WINCTRL()
{
	DbgFunc("WINCTRL::WINCTRL\n");

	panel = NULL;
	print_menu  = NULL;
	mode_choice = NULL;

	event_handler = NULL;
	event_arg     = NULL;

	is_inited = BOOL_FALSE;

#ifdef	MC
	has_search_index = BOOL_FALSE;
#endif	MC
}

WINCTRL::~WINCTRL()
{
	DbgFunc("WINCTRL::~WINCTRL\n");

#ifdef	MC
	if (collection_list)
		delete (collection_list);
#endif	MC
	
}

STATUS
WINCTRL::Init(Xv_opaque frame)
{
	int		fontsize;
	static	STRING	selected_item,
			viewer_page;


	DbgFunc("WINCTRL::Init\n");

	if (IsInited())
		return(STATUS_OK);


	/*
 	 * Create widget panel.
	 */
	panel = xv_create(frame, PANEL,
			XV_X,			0,
			XV_Y,			0,
			WIN_DESIRED_WIDTH,	WIN_EXTEND_TO_EDGE,
			WIN_DESIRED_HEIGHT,	WIN_EXTEND_TO_EDGE,
			XV_KEY_DATA,		OBJ_KEY,   (caddr_t)this,
			NULL);

	if (panel == NULL)
		return(STATUS_FAILED);


	/*
	 * Set default window frame dimensions.
	 * Note that we do this here *before* creating any panel widgets
	 * to avoid the situation where the panel's automatic widget layout
	 * algorithm does goofy things to make widgets fit in the window.
	 *
	 * XXX	We're just guessing here as to the correct dimensions.
	 *	Dimensions *should* be based on the needs of the individual
	 *	Mode Panels, but that's too hard to do.
	 */
	fontsize = (int) xv_get(xv_get(panel, XV_FONT), FONT_SIZE);
	if (fontsize <= 0)	//XXX happens sometimes - don't know why
		fontsize = 12;
	xv_set(frame,
			XV_WIDTH,	DEFAULT_FRAME_WIDTH  * fontsize,
			XV_HEIGHT,	DEFAULT_FRAME_HEIGHT * fontsize,
			NULL);


	// Create menu for Print button.
	// Associate the appropriate WC_EVENT with each menu item
	// and "this" with the menu itself.  This info is later used by
	// the menu event handler to dispatch the corresponding event.
	//
	selected_item = gettext("Selected Item...");
	viewer_page = gettext("Viewer Page...");
	print_menu = xv_create(NULL, MENU,
			MENU_ITEM,
			    MENU_STRING,	(char *) selected_item,
			    MENU_ACTION_PROC,	WINCTRL::MenuEvent,
			    MENU_CLIENT_DATA,	WC_PRINT_EVENT,
			    XV_HELP_DATA,	PRINT_SELECTION_MENU_ITEM_HELP,
			    NULL,
			MENU_ITEM,
			    MENU_STRING,	(char *) viewer_page,
			    MENU_ACTION_PROC,	WINCTRL::MenuEvent,
			    XV_HELP_DATA,	PRINT_PAGE_MENU_ITEM_HELP,
			    MENU_CLIENT_DATA,	WC_PRINT_PAGE_EVENT,
			    NULL,
			XV_KEY_DATA,	OBJ_KEY, (caddr_t)this,
			NULL);

#ifdef	MC
	/*
	 * Create a menu for File Button
	 */
	file_menu = xv_create (NULL, MENU,
			       MENU_ITEM,
			       MENU_STRING,	gettext("Load Collection..."),
			       MENU_ACTION_PROC, ShowCollsProc,
			       NULL,
			       MENU_CLIENT_DATA,	(caddr_t) this,
			       NULL);
	
	/*
	 * Create panel buttons: File, Display, Print, New Bookmark.
	 */
	file_button = xv_create(panel, PANEL_BUTTON,
			XV_X,			xv_col(panel, 0),
			XV_Y,			xv_row(panel, 0),
			PANEL_LABEL_STRING,	gettext("File"),
			PANEL_CLIENT_DATA,	(caddr_t)this,
			PANEL_ITEM_MENU,	file_menu,
// XXX			XV_HELP_DATA,		VIEW_BUTTON_HELP,
			NULL);
#endif	MC

	view_button = xv_create(panel, PANEL_BUTTON,
			PANEL_LABEL_STRING,	gettext("Display"),
			PANEL_NOTIFY_PROC,	WINCTRL::WidgetEvent,
			PANEL_CLIENT_DATA,	WC_VIEW_EVENT,
			XV_HELP_DATA,		VIEW_BUTTON_HELP,
			NULL);

	print_button = xv_create(panel, PANEL_BUTTON,
			PANEL_LABEL_STRING,	gettext("Print"),
			PANEL_ITEM_MENU,	print_menu,
			XV_HELP_DATA,		PRINT_BUTTON_HELP,
			NULL);

	bookmark_button = xv_create(panel, PANEL_BUTTON,
			PANEL_LABEL_STRING,	gettext("New Bookmark..."),
			PANEL_NOTIFY_PROC,	WINCTRL::WidgetEvent,
			PANEL_CLIENT_DATA,	WC_BOOKMARK_EVENT,
			XV_HELP_DATA,		NEW_BOOKMARK_BUTTON_HELP,
			NULL);

/* XXX comment this out until we resolve problems with dynamically
   XXX switching Preferred Language (one of the properties)
	props_button = xv_create(panel, PANEL_BUTTON,
			PANEL_LABEL_STRING,	gettext("Properties..."),
			PANEL_NOTIFY_PROC,	WINCTRL::WidgetEvent,
			PANEL_CLIENT_DATA,	WC_PROPS_EVENT,
//			XV_HELP_DATA,		PROPS_BUTTON_HELP,
			NULL);
   XXX */
	
	/*
	 * Create 'mode select' buttons below View, Print, etc.
	 */
	xv_set(panel, PANEL_LAYOUT, PANEL_VERTICAL, NULL);

	/* 
	 * once the mode choice is created add the choice strings,
	 * graying out Search if necessary
	 */
	mode_choice = xv_create(panel, PANEL_CHOICE,
			XV_X,			xv_col(panel, 0),
//XXX			XV_Y,			xv_row(panel, 1),
#ifndef	MC
 		 	PANEL_CHOICE_STRINGS,		
 				gettext("Contents"),
 				gettext("Search"),
 				gettext("Bookmarks"),
 				NULL,
#endif	MC
			PANEL_NOTIFY_PROC,	WINCTRL::WidgetEvent,
			PANEL_CLIENT_DATA,	WC_MODE_EVENT,
			NULL);

	xv_set(panel, PANEL_LAYOUT, PANEL_HORIZONTAL, NULL);

#ifdef	MC
	// create the collection list object
	if ((collection_list = new COLL_LIST()) == NULL ||
	    collection_list->Init (frame) != STATUS_OK)	{
		DbgHigh("WINCTRL::Init: collection list creation failed\n");
		if (collection_list)
			delete (collection_list);
		return (STATUS_FAILED);
	}
#endif	MC

	/*
	 * Make sure we've got everything we need.
	 */
	if (view_button  == NULL ||
	    print_button == NULL ||
	    print_menu   == NULL ||
	    mode_choice  == NULL) {

		DbgHigh("WINCTRL::Init: xv_create failed\n");
		return(STATUS_FAILED);

	} else {
#ifndef	MC
		window_fit_height(panel);
#endif	MC
		is_inited = BOOL_TRUE;
		return(STATUS_OK);
	}
}

#ifdef	MC
void
WINCTRL::SetCollList(COLLECTIONS   *collections, STRING	&this_coll)
{
	
	collection_list->SetCollList(collections, this_coll);
	
}

void
WINCTRL::SetModeChoices (BOOL has_index)
{
	has_search_index = has_index;
	// set up the mode choice strings
	if (has_search_index == BOOL_TRUE)
		(void)xv_set (mode_choice,
				PANEL_CHOICE_STRINGS, 
					gettext("Contents"),
					gettext("Search"),
					gettext("Bookmark"),
					NULL,
				NULL);
	else
		(void)xv_set (mode_choice,
				PANEL_CHOICE_STRINGS, 
					gettext("Contents"),
					gettext("Bookmark"),
					NULL,
				NULL);
	window_fit_height (panel);
	
}
#endif	MC
	
void
WINCTRL::SetMode(NAVMODE mode)
{
	char	*panel_help;
	char	*button_help;
	int	modeval;

	assert(IsInited());
	DbgFunc("WINCTRL::SetMode: " << mode << endl);


	switch (mode) {

	case MODE_TOC:
		modeval = 0;
		panel_help  = MODE_TOC_HELP1;
		button_help = MODE_BUTTON_TOC_HELP;
		break;

	case MODE_SEARCH:
		modeval = 1;
		panel_help  = MODE_SEARCH_HELP1;
		button_help = MODE_BUTTON_SEARCH_HELP;
		break;

	case MODE_BOOKMARK:
		modeval = 2;
		panel_help  = MODE_BOOKMARK_HELP1;
		button_help = MODE_BUTTON_BOOKMARK_HELP;
		break;

	case MODE_NONE:
	default:
		assert(0);
		break;
	}

	xv_set(mode_choice,
		PANEL_VALUE,	modeval,
		XV_HELP_DATA,	button_help,
		NULL);

	xv_set(panel,
		XV_HELP_DATA,	panel_help,
		NULL);
}

NAVMODE
WINCTRL::GetMode()
{
	return((NAVMODE) xv_get(mode_choice, PANEL_VALUE));
}

void
WINCTRL::WidgetEvent(Panel_item widget, Event *)
{
	Panel		panel;
	WINCTRL		*winctrl;
	WC_EVENT	event;


	panel = (Panel) xv_get(widget, XV_OWNER);
	assert(panel != NULL);
	winctrl = (WINCTRL *) xv_get(panel, XV_KEY_DATA, OBJ_KEY);
	assert(winctrl != NULL);
	event = (WC_EVENT) xv_get(widget, PANEL_CLIENT_DATA);
	assert(IsWinCtrlEvent(event));

	DbgFunc("WINCTRL::WidgetEvent" << (int)event << endl);

	if (winctrl->event_handler != NULL)
		(*winctrl->event_handler)(event, winctrl, winctrl->event_arg);
}

void
WINCTRL::MenuEvent(Menu menu, Menu_item item)
{
	WINCTRL		*winctrl;
	WC_EVENT	event;


	winctrl = (WINCTRL *) xv_get(menu, XV_KEY_DATA, OBJ_KEY);
	event   = (WC_EVENT)  xv_get(item, MENU_CLIENT_DATA);
	assert(IsWinCtrlEvent(event));

	DbgFunc("WINCTRL::MenuEvent" << (int)event << endl);

	if (winctrl->event_handler != NULL)
		(*winctrl->event_handler)(event, winctrl, winctrl->event_arg);
}

#ifdef	MC
void
WINCTRL::ShowCollsProc(Menu menu, Menu_item)
{
	WINCTRL *winctrl = (WINCTRL *) xv_get (menu, MENU_CLIENT_DATA);
	
	assert (winctrl != NULL);
	DbgFunc ("ShowCollsProc\n");
	
	if (winctrl->collection_list)
		winctrl->collection_list->Show();
}
#endif	MC
