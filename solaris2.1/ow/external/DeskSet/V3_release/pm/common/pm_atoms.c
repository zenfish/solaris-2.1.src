#ifndef LINT
static char sccsid[] = "@(#)pm_atoms.c	1.1 9/24/90 SMI";
#endif /* LINT */

/*
 Copyright (c) 1990, Sun Microsystems, Inc.  RESTRICTED RIGHTS LEGEND:
 Use, duplication, or disclosure by the Government is subject to
 restrictions as set forth in subparagraph (c)(1)(ii) of the Rights in
 Technical Data and Computer Software clause at DFARS 52.227-7013 and
 in similar clauses in the FAR and NASA FAR Supplement.
*/

#include <X11/Xlib.h>

Atom AtomPMProcessManager;
Atom AtomPMMessage;
Atom AtomPMUnknownTaskName;
Atom AtomPMOwnerName;
Atom AtomPMTaskLog;
Atom AtomPMProtocols;

void
PMInternAtoms(dpy)
    Display * dpy;
{
    AtomPMProcessManager = XInternAtom(dpy, "_OL_PROCESS_MANAGER", False);
    AtomPMMessage = XInternAtom(dpy, "_OL_PM_MSG", False);
    AtomPMUnknownTaskName = XInternAtom(dpy, "_OL_PM_TASK_NAME_UNKNOWN", False);
    AtomPMOwnerName = XInternAtom(dpy, "_OL_PM_OWNER_NAME", False);
    AtomPMTaskLog = XInternAtom(dpy, "_OL_PM_TASK_LOG", False);
    AtomPMProtocols = XInternAtom(dpy, "_OL_PM_PROTOCOLS", False);
}

