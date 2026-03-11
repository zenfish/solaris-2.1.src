#ident "@(#)focus.c	24.6 91/08/05 LIBNUCLEUS SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <NeWS/PostScript.h>
#include <NeWS/input.h>
#include <X11/X.h>

struct object accept_focus;
struct object lose_focus;
struct object parent;
struct object redistribute_keyword;
struct object restore_focus;

REF keyboard_focus;			/* UNCOUNTED REFERENCE!!! */
TimeStamp keyboard_focus_time;
unsigned keyboard_focus_revert;

int
setkeyboardfocus(newfocus, time, restore)
    REF newfocus;
    TimeStamp time;
    int restore;
{
    struct object old, new;

    set_object_from_ref(&old, keyboard_focus);
    set_object_from_ref(&new, newfocus);

    /*
     * REMINDJDN
     * Need to check if time is later than current
     * server time.
     */

    if (CompareTimeStamps(&time, &keyboard_focus_time) == EARLIER)
	return FALSE;
    else {
	keyboard_focus = newfocus;
	keyboard_focus_time = time;

#ifndef NEWS_ONLY
	X_setkeyboardfocus(newfocus);
#endif

	post_crossings(&old, &new,
	    &lose_focus, restore ? &restore_focus : &accept_focus,
	    TRUE, lastEventX, lastEventY, lastEventTime, FALSE);

	return TRUE;
    }
}


void
focus_invalid(cv)
    REF cv;
{
    REF newfocus;

    assert(cv.type == xn_canvas_type);

    switch(keyboard_focus_revert) {
	case RevertToNone:
	    setkeyboardfocus(NULLREF, keyboard_focus_time, TRUE);
	    break;
	case RevertToParent:
	    newfocus = cv;
	    do {
		newfocus = cs_parent(newfocus);
		if (cs_viewable(newfocus)) {
		    setkeyboardfocus(newfocus, keyboard_focus_time, TRUE);
		    break;
		}
	    } while (!is_ref_zero(newfocus));
	    assert(!is_ref_zero(newfocus));	/* should at least be root */
	    keyboard_focus_revert = RevertToNone;
	    break;
	case RevertToPointerRoot:
	    setkeyboardfocus(getref(&redistribute_keyword), keyboard_focus_time, TRUE);
	    break;
    }
    return;
}


void
initialize_focus()
{
    accept_focus         = new_name_from_str("AcceptFocus");
    lose_focus           = new_name_from_str("LoseFocus");
    parent               = new_name_from_str("Parent");
    redistribute_keyword = new_name_from_str("ReDistribute");
    restore_focus        = new_name_from_str("RestoreFocus");

    keyboard_focus = getref(&redistribute_keyword);
    assert(keyboard_focus_time.wsec == 0 && keyboard_focus_time.fsec == 0);
    keyboard_focus_revert = RevertToPointerRoot;
}
