#ident "@(#)pm_X.c	1.3 18 Jun 1991 SMI"

/*
 Copyright (c) 1990, Sun Microsystems, Inc.  RESTRICTED RIGHTS LEGEND:
 Use, duplication, or disclosure by the Government is subject to
 restrictions as set forth in subparagraph (c)(1)(ii) of the Rights in
 Technical Data and Computer Software clause at DFARS 52.227-7013 and
 in similar clauses in the FAR and NASA FAR Supplement.
*/

#include <stdio.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>

#include "pm_messages.h"

extern Display *pm_Display;

void
pm_XAddOwnerInterests(ownerWindow)
    Window      ownerWindow;
{
    XSelectInput(pm_Display, ownerWindow, StructureNotifyMask);
    XSync(pm_Display, True);
}

Bool
pm_XOwnSelection()
{
    Atom pm_atom;
    Window pm_window;

    pm_atom = XInternAtom(pm_Display, "_SUN_PROCESS_MANAGER", False);
    pm_window = XCreateSimpleWindow(pm_Display, DefaultRootWindow(pm_Display),
				    0, 0, 1, 1, 0,
				    BlackPixel(pm_Display, 0),
				    WhitePixel(pm_Display, 0));
				    
    if (pm_atom && pm_window) {
	XGrabServer(pm_Display);
	if (XGetSelectionOwner(pm_Display, pm_atom)) {
	    XUngrabServer(pm_Display);
	    XSync(pm_Display, True);
	    return False;
	} else {
	    XSetSelectionOwner(pm_Display, pm_atom, pm_window, CurrentTime);
	    XUngrabServer(pm_Display);
	    XSync(pm_Display, True);
	    return True;
	}
    }

    fprintf(stderr, EGET("pm: atom/window creation failed!"));
    return False;
}

