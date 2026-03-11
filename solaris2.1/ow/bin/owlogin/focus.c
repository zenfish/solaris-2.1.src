
#ident "@(#)focus.c	1.1 91/04/19 OWLOGIN SMI"

/*
 * We will eventually want to add code that reverts the focus whenever
 * this application looses it.  If we don't have this, then the user can
 * get stuck without a focal point, making mouseless navigation impossible
 */


#include <xview/xview.h>

static Xv_opaque current_focus_win;

void
setfocus(win)
    Xv_opaque win;
{
    win_set_kbd_focus(win, xv_get(win, XV_XID));
    current_focus_win = win;
    return;
}



void
resetfocus(server)
    Xv_Server server;
{
    Display *dpy;

    dpy = (Display *) xv_get(server, XV_DISPLAY);
    XSetInputFocus(dpy, PointerRoot, RevertToPointerRoot, CurrentTime);
    return;
}
