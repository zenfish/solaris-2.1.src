#ident "@(#)searchctrl.cc	1.12 92/01/09 Copyright 1990 Sun Microsystems, Inc."

// This module provides the implementation of the SEARCHCTRL class.

#include "searchctrl.h"
#include "query.h"
#include <locale.h>


static int	OBJ_KEY   = (int) xv_unique_key();


SEARCHCTRL::SEARCHCTRL()
{
	DbgFunc("SEARCHCTRL::SEARCHCTRL\n");

	event_handler = NULL;
	client_data   = NULL;

	is_inited = BOOL_FALSE;
}

SEARCHCTRL::~SEARCHCTRL()
{
	DbgFunc("SEARCHCTRL::~SEARCHCTRL\n");
}

/*
 * Create the button panel for SEARCHCTRL.
 */
STATUS
SEARCHCTRL::Init(Xv_opaque panel, int x, int y)
{
	if (IsInited())
		return(STATUS_OK);


	DbgFunc("SEARCHCTRL::Init\n");
	assert(panel != NULL);


	/*
	 * Create a row of three buttons:
	 *	Full Search
	 *	Previous Searches...
	 *	Properties...
	 */
	xv_set(panel, PANEL_LAYOUT, PANEL_HORIZONTAL, NULL);

	full_search_button = xv_create(panel, PANEL_BUTTON,
			XV_X,			x,
			XV_Y,			y,
			XV_HELP_DATA,		SEARCH_FULL_BUTTON_HELP,
			PANEL_LABEL_STRING,	gettext("Full Search"),
			PANEL_NOTIFY_PROC,	ButtonEvent,
			PANEL_CLIENT_DATA,	FULL_SEARCH_EVENT,
			NULL);

	history_button = xv_create(panel, PANEL_BUTTON,
			XV_HELP_DATA,		SEARCH_HISTORY_BUTTON_HELP,
			PANEL_LABEL_STRING,    gettext("Previous Searches..."),
			PANEL_NOTIFY_PROC,	ButtonEvent,
			PANEL_CLIENT_DATA,	SEARCH_HISTORY_EVENT,
			NULL);

	props_button = xv_create(panel, PANEL_BUTTON,
			XV_HELP_DATA,		SEARCH_PROPS_BUTTON_HELP,
			PANEL_LABEL_STRING,	gettext("Properties..."),
			PANEL_NOTIFY_PROC,	ButtonEvent,
			PANEL_CLIENT_DATA,	SEARCH_PROPS_EVENT,
			NULL);

	partial_search_button = xv_create(panel, PANEL_BUTTON,
			XV_X,		xv_get(full_search_button, XV_X),
			XV_Y,		xv_get(full_search_button, XV_Y),
			XV_HELP_DATA,		SEARCH_PARTIAL_BUTTON_HELP,
			PANEL_LABEL_STRING,	gettext("Partial Search"),
			PANEL_NOTIFY_PROC,	ButtonEvent,
			PANEL_CLIENT_DATA,	PARTIAL_SEARCH_EVENT,
			XV_SHOW,		FALSE,
			NULL);

	if (full_search_button     == NULL  ||
	    partial_search_button  == NULL  ||
	    history_button         == NULL  ||
	    props_button           == NULL) {
		return(STATUS_FAILED);
	}


	// Associate current SEARCHCTRL object with this panel
	// so we can access it later from event handler.
	//
	xv_set(panel, XV_KEY_DATA, OBJ_KEY, (caddr_t)this, NULL);


	// Default mode is full search (not scoped).
	//
	curr_mode = SEARCH_ALL;


	// Mission accomplished.
	//
	is_inited = BOOL_TRUE;

	return(STATUS_OK);
}

void
SEARCHCTRL::SetSearchMode(SEARCHMODE mode)
{
	int	offset;		// button offset


	DbgFunc("SEARCHCTRL::SetSearchMode: " << mode << endl);


	if (mode == curr_mode)
		return;

	curr_mode = mode;


	/*
	 * Adjust offset of history and props buttons to compensate
	 * for change in size of search button.
	 */
	offset = (int) xv_get(partial_search_button, XV_WIDTH) -
		 (int) xv_get(full_search_button, XV_WIDTH);
	if (mode == SEARCH_ALL)
		offset *= -1;
		
	xv_set(history_button,
			XV_X,	(int) xv_get(history_button, XV_X) + offset,
			NULL);
	xv_set(props_button,
			XV_X,	(int) xv_get(props_button, XV_X) + offset,
			NULL);

	
	switch (mode) {

	case SEARCH_ALL:
		xv_set(partial_search_button, XV_SHOW, FALSE, NULL);
		xv_set(full_search_button,    XV_SHOW, TRUE,  NULL);
		xv_set(history_button,        XV_SHOW, TRUE,  NULL);
		xv_set(props_button,          XV_SHOW, TRUE,  NULL);
		break;

	case SEARCH_SCOPED:
		xv_set(full_search_button,    XV_SHOW, FALSE, NULL);
		xv_set(partial_search_button, XV_SHOW, TRUE,  NULL);
		xv_set(history_button,        XV_SHOW, TRUE,  NULL);
		xv_set(props_button,          XV_SHOW, TRUE,  NULL);
		break;

	default:
		assert(0);
	}
}

// Handle XView events from SEARCHCTRL buttons.
// Dispatch event handler if one has been registered.
//
void
SEARCHCTRL::ButtonEvent(Panel_item button, Event *)
{
	SEARCHCTRL	*searchctrl;
	SEARCH_EVENT	event;
	Panel		panel;

	panel = (Panel) xv_get(button, XV_OWNER);
	assert(panel != NULL);
	searchctrl = (SEARCHCTRL *) xv_get(panel, XV_KEY_DATA, OBJ_KEY);
	assert(searchctrl != NULL);
	event = (SEARCH_EVENT) xv_get(button, PANEL_CLIENT_DATA);

	DbgFunc("SEARCHCTRL::ButtonEvent: " << event << endl);

	if (searchctrl->event_handler != NULL)
		(*searchctrl->event_handler)(event, searchctrl,
						searchctrl->client_data);
}
