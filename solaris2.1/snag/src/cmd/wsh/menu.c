/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)menu.c	1.8	92/04/30 SMI"


/*
 *	File:		menu.c
 *
 *	Description:	This file contains functions needed to
 *			support Menu object types.
 */


#include "parser.h"

extern char		*get_result();
extern Tool_object	*tool_head;
extern Event		input_event;



/*
 *	menu_notify:
 *
 *	Generic notify handler for menus.  For a selected
 *	menu item, execute the specified TCL notify function
 *	for the menu, invoking it with the name of the menu
 *	and the ordinal position of the selected menu item,
 *	or if it was explicitly created, the name of the menu item.
 */

void
menu_notify(menu, mi)
	Menu		menu;
	Menu_item	mi;
{
	Tool_object	*t, *ti;
	char		buf[256];
	char		*notify;
	char		mi_id[50];
	Event		*event;

	/* Get internal handle to the menu and the selected menu item */
	t = (Tool_object *)xv_get(menu, MENU_CLIENT_DATA);
	ti = (Tool_object *)xv_get(mi, MENU_CLIENT_DATA);

	/* If no menu handle, simply return */
	if (!t)
		return;

	/* Get name of TCL notify function */
	notify = t->notify;

	/*
	 * Get ordinal position of selected menu item.  If menu item
	 * was explicitly created, get its name.  If it has it's own
	 * TCL notify handler, get that, too.
	 */
	sprintf(mi_id, "%d", xv_get(mi, MENU_VALUE));
	if (ti) {
		strcpy(mi_id, ti->id);
		if (ti->notify)
			notify = ti->notify;
	}

	/* If no TCL notify handler to call, simply return. */
	if (!notify)
		return;

	/*
	 * Get the event (if any) for the menu.  Note that clicking
	 * SELECT on a button that has an attached menu will cause
	 * this handler to be executed, but event will be NULL.
	 * If the event is needed, use the event recorded by the
	 * the button handler (see panel.c).
	 */
	event = (Event *)xv_get(menu, MENU_FIRST_EVENT);

	/*
	 * If the menu has a pullright, and this handler was invoked
	 * due to the user clicking MENU, then no need to execute
	 * the TCL callback, as the default callback for the pullright
	 * menu will eventually be invoked.
	 */
	if (xv_get(mi, MENU_PULLRIGHT) && (event != NULL) &&
	   (event_action(event) == ACTION_MENU))
		return;

	/*
	 * Call the TCL notify handler, arguments are the menu
	 * name and menu item.  If unable to make the call, or there
	 * was an error (TCL syntax error) in executing the function,
	 * then display the error.  If menu item selected via button
	 * press on menu button, use the archived event location from
	 * the button notifer.
	 */
	sprintf(buf, "%s %s %s", notify, t->id, mi_id);
	if (Tcl_execute(buf)) {
		if (event == NULL)
			event = &input_event;
		display_error(tool_head->handle, get_result(),
				event_x(event), event_y(event));
	}
}
