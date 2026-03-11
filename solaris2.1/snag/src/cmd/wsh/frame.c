/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)frame.c	1.1	92/04/30 SMI"


/*
 *	File:		frame.c
 *
 *	Description:	This file contains functions needed to
 *			support Frame object types.
 */


#include "parser.h"

extern char		*get_result();
extern Tool_object	*find_obj_byhandle();

extern Tool_object	*tool_head;


/*
 *	frame_interpose:
 *
 *	Generic event interpose handler for frames.  For a given frame,
 *	execute the associated TCL interposition function
 *	(if one exists) for the frame, invoking it with the ID of the
 *	frame and the event.
 */

Notify_value
frame_interpose(frame, event, arg, type)
	Frame		frame;
	Event		*event;
	Notify_arg	arg;
	Notify_event_type type;
{
	Tool_object	*t;
	char		buf[256];
	char		*result;

	t = (Tool_object *)find_obj_byhandle(tool_head, frame);

	if (!t || !(t->notify))
		return (notify_next_event_func(frame,
				(Notify_event)event, arg, type));

	sprintf(buf, "%s %s", t->notify, t->id);

/*	We currently only pass on resize events */
	if (event_action(event) == WIN_RESIZE)
		strcat(buf, " resize");
	else
		return (notify_next_event_func(frame,
				(Notify_event)event, arg, type));

	if (Tcl_execute(buf)) {
		display_error(t->owner->handle, get_result(),
				event_x(event), event_y(event), 0);
		return (NOTIFY_IGNORED);
	}

	result = get_result();
	if (!strcmp(result, "ignored"))
		return (NOTIFY_IGNORED);

	return (notify_next_event_func(frame,
			(Notify_event)event, arg, type));
}
