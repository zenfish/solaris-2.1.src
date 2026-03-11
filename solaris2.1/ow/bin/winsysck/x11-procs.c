#ident "@(#)x11-procs.c	1.3 91/03/14 winsysck SMI"

/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#include <config/generic.h>
#include <portable/portable.h>

#include <stdio.h>
#include <X11/Xlib.h>
#include <X11/Xos.h>
#include <X11/Xatom.h>

Display *display=NULL;
Screen *screen_ptr;

int
ConnectToX (display_name)
char* display_name;
{
    return(((display=XOpenDisplay(display_name)) != NULL));
}

int
DisconnectFromX () {
    XCloseDisplay(display);
    return(1);
}

struct _atoms {
    Atom pname;
    /* add additional atoms to end of list */
};

static struct _atoms        atoms;

/*
 * Write the timestamp into property prop_name.
 */

void
x_write_prop(ts, prop_name)
    struct timeval *ts;
    char *prop_name;
{
    atoms.pname=XInternAtom(display,prop_name,False);
    XChangeProperty(display, DefaultRootWindow(display), atoms.pname,
        XA_STRING, 8, PropModeReplace, (char *) ts,
        sizeof(struct timeval) );
    XSync(display, 0 );
}

/*
 * Remove the property prop_name now that we're done with it.
 */

void
x_remove_prop(prop_name)
    char *prop_name;
{
    atoms.pname=XInternAtom(display,prop_name,False);
    XDeleteProperty(display, DefaultRootWindow(display), atoms.pname);
    XSync(display, 0 );
}
