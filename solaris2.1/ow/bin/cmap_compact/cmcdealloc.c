#ifndef lint
static char sccsid[] = "@(#)cmcdealloc.c 1.3 91/02/25";
#endif

/*
** Copyright (c) 1990 by Sun Microsystems, Inc.
*/

#include <config/generic.h> 
#include <portable/portable.h>

#include <X11/Xlib.h>
#include "cmc.h"
#include "cmcutil.h"

/*
** Deallocates the colors allocated by a previous cmc client.
*/

void
cmc_dealloc ()

{
	Display		*dpy;

	/* Open display */
	if (!(dpy = open_display(display_name))) 
		fatal_error("cannot open display '%s'\n", display_name);

	resource_discard(dpy);

	XCloseDisplay(dpy);
}
