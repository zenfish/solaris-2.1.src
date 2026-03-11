/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)panel.c	1.14	92/04/30 SMI"


/*
 *	File:		panel.c
 *
 *	Description:	This file contains functions needed to
 *			support Panel object types.
 */


#include "parser.h"

#define	DEFAULT_DOUBLE_CLICK	4

extern char		*get_result();

Event			input_event;
Xv_opaque		input_focus = NULL;

static caddr_t		last_selection;
static struct timeval	last_time_selected;



/*
 *	button_notify:
 *
 *	Generic notify handler for buttons.  For a selected
 *	button item, execute the specified TCL notify function
 *	for the button, invoking it with the name of the button.
 */

void
button_notify(item, event)
	Xv_opaque	item;
	Event		*event;
{
	Tool_object	*t;
	char		buf[256];
	static struct timeval last_time_button_pressed = {10000, 0};
	static Xv_opaque last_button_pressed = NULL;

	if ((item == last_button_pressed)
	    && (IsDoubleClick(&last_time_button_pressed, &(event_time(event))))) {
		return;
	} else {
		last_button_pressed = item;
		last_time_button_pressed.tv_sec = event->ie_time.tv_sec;
		last_time_button_pressed.tv_usec = event->ie_time.tv_usec;
	}

	/*
	 * Archive the event location, in case this is really a menu button,
	 * and the menu notify proc might need access to the event location.
	 */
	input_event.ie_locx = event_x(event);
	input_event.ie_locy = event_y(event);
	input_focus = item;

	t = (Tool_object *)xv_get(item, PANEL_CLIENT_DATA);

	if (!t || !(t->notify))
		return;

	sprintf(buf, "%s %s", t->notify, t->id);

	if (Tcl_execute(buf))
		display_error(t->owner->handle, get_result(),
				event_x(event), event_y(event), 0);
}




/*
 *	choice_notify:
 *
 *	Generic notify handler for choice items.  For a selected
 *	choice item, execute the specified TCL notify function
 *	for the choice, invoking it with the name of the choice item,
 *	and the value of the choice.
 */

void
choice_notify(item, value, event)
	Xv_opaque	item;
	int		value;
	Event		*event;
{
	Tool_object	*t;
	char		buf[256];

	t = (Tool_object *)xv_get(item, PANEL_CLIENT_DATA);

	input_event.ie_locx = event_x(event);
	input_event.ie_locy = event_y(event);
	input_focus = item;

	if (!t || !(t->notify))
		return;

	sprintf(buf, "%s %s %d", t->notify, t->id, value);

	if (Tcl_execute(buf))
		display_error(t->owner->handle, get_result(),
				event_x(event), event_y(event), 0);
}




/*
 *	text_notify:
 *
 *	Generic notify handler for text items.  For a selected
 *	text item, execute the specified TCL notify function
 *	for the text, invoking it with the name of the text item,
 *	and the value of the text item.
 */

Panel_setting
text_notify(item, event)
	Xv_opaque	item;
	Event		*event;
{
	Tool_object	*t;
	char		buf[256];

	t = (Tool_object *)xv_get(item, PANEL_CLIENT_DATA);

	input_event.ie_locx = (int)xv_get(item, PANEL_VALUE_X);
	input_event.ie_locy = (int)xv_get(item, PANEL_VALUE_Y);
	input_focus = item;

	if (!t || !(t->notify))
		return;

	sprintf(buf, "%s %s {%c}", t->notify, t->id, event_action(event));

	if (Tcl_execute(buf))
		display_error(t->owner->handle, get_result(),
				event_x(event), event_y(event), 0);

	return (panel_text_notify(item, event));
}




/*
 *	list_notify:
 *
 *	Generic notify handler for list items.  For a selected
 *	list item, execute the specified TCL notify function
 *	for the list, invoking it with the name of the text item,
 *	the value of the selected list entry, any specified
 *	clientdata string, and whether or not the entry was
 *	selected or unselected.
 */

void
list_notify(item, string, client_data, op, event)
	Xv_opaque	item;
	char		*string;
	caddr_t		client_data;
	Panel_list_op	op;
	Event		*event;
{
	Tool_object	*t;
	char		buf[256];
	caddr_t		cookie;
	char		*opstr;

	t = (Tool_object *)xv_get(item, PANEL_CLIENT_DATA);

	input_event.ie_locx = event_x(event);
	input_event.ie_locy = event_y(event);
	input_focus = item;

	if (!t || !(t->notify))
		return;

	cookie = (caddr_t)string;

	if (op == PANEL_LIST_OP_SELECT) {
		if ((cookie == last_selection) &&
		    IsDoubleClick(&last_time_selected, &(event_time(event)))) {
			last_selection = NULL;
			opstr = "doubleclick";
		} else {
			last_selection = cookie;
			last_time_selected.tv_sec = event->ie_time.tv_sec;
			last_time_selected.tv_usec = event->ie_time.tv_usec;
			opstr = "select";
		}
	} else
		opstr = "unselect";

	sprintf(buf, "%s %s {%s} {%s} %s", t->notify, t->id,
		string ? string : "{}",
		client_data ? client_data : "{}",
		opstr);

	if (Tcl_execute(buf))
		display_error(t->owner->handle, get_result(),
				event_x(event), event_y(event), 0);
}




/*
 *	get_panel_fontsize:
 *
 *	Return the font dimensions of the current font being
 *	used for a givem window.
 */

char *
get_panel_fontsize(t, option, argv)
	Tool_object	*t;
	Option		*option;
	char		**argv;
{
	char		buf[256];
	Font_string_dims dims;
	Xv_font		font;

	switch (option->get_attr) {

	case (Attr)FONT_STRING_DIMS:
		font = (Xv_font)xv_get(t->handle, XV_FONT);
		if (!font)
			return (NULL);

		xv_get(font, FONT_STRING_DIMS, argv[3], &dims);
		sprintf(buf, "%d %d", dims.width, dims.height);
		return (buf);

	default:
		break;
	}

	return (NULL);
}




/*
 *	delete_panel_list:
 *
 *	For a given scrolling list, delete the entire list.
 */

void
delete_panel_list(t)
	Tool_object	*t;
{
	int	nrows;

	if (t->handle == NULL)
		return;

	nrows = (int)xv_get(t->handle, PANEL_LIST_NROWS);
	if (nrows == 0)
		return;

	xv_set(t->handle, PANEL_LIST_DELETE_ROWS, 0, nrows, NULL);

	return;
}




/*
 *	IsDoubleClick:
 *
 *	Routine to determine whether or not the user double-clicked
 *	the moune button.
 */
int
IsDoubleClick(first, next)
	struct timeval	*first;
	struct timeval	*next;
{
	static long	double_click_usecs = -1;  /* double-click timeout */
	long		diff;

	/*
	 * Get the default double click timeout from the X resource database.
	 * The default is DEFAULT_DOUBLE_CLICK.
	 * Units are in 1/10 sec.
	 */
	if (double_click_usecs < 0) {
		double_click_usecs = defaults_get_integer(
				"openwindows.multiclicktimeout",
				"OpenWindows.MultiClickTimeout",
				DEFAULT_DOUBLE_CLICK);

		double_click_usecs *= 100000;  /* cvt from 1/10 sec to usec */
	}

	diff = next->tv_sec - first->tv_sec;
	diff *= 1000000;
	diff += (next->tv_usec - first->tv_usec);

	if (diff < 0)
		return (0);

	return (int)(diff <= double_click_usecs);
}
