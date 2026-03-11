#include "copyright.h"

/*
 * $XConsortium: SetWMState.c,v 1.3 89/04/25 19:36:43 jim Exp $
 *
 * Copyright 1989 Massachusetts Institute of Technology
 *
 * Permission to use, copy, modify, and distribute this software and its
 * documentation for any purpose and without fee is hereby granted, provided
 * that the above copyright notice appear in all copies and that both that
 * copyright notice and this permission notice appear in supporting
 * documentation, and that the name of M.I.T. not be used in advertising
 * or publicity pertaining to distribution of the software without specific,
 * written prior permission.  M.I.T. makes no representations about the
 * suitability of this software for any purpose.  It is provided "as is"
 * without express or implied warranty.
 *
 * M.I.T. DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS SOFTWARE, INCLUDING ALL
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS, IN NO EVENT SHALL M.I.T.
 * BE LIABLE FOR ANY SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION
 * OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN 
 * CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 */

#include <stdio.h>
#include "Xlibint.h"
#include "Xatom.h"
#include "Xatomtype.h"
#include "Xutil.h"

Status XSetWMState (dpy, w, state)
    Display *dpy;
    Window w;
    XWMState *state;
{
    xPropWMState data;

    /* don't set property unless both both state and icon_window given */
    if ((state->flags & (SState | SIconWindow)) != (SState | SIconWindow))
      return False;

    if (dpy->atoms->wm_state == None) {
	Atom a = XInternAtom (dpy, "WM_STATE", False);

	if (a == None) return False;
	LockDisplay (dpy);
	dpy->atoms->wm_state = a;
	UnlockDisplay (dpy);
    }

    data.state = state->state;
    data.iconWindow = state->icon_window;

    XChangeProperty (dpy, w, dpy->atoms->wm_state, dpy->atoms->wm_state, 32,
		     PropModeReplace, (unsigned char *) &data,
		     NumPropWMStateElements);
    return True;
}

