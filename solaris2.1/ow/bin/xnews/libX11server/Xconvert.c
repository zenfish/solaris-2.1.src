#ident "@(#)Xconvert.c	24.2 91/07/06 LIBX11SERVER SMI"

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


/*
 *	Xconvert.c: utilities to go between NeWS & X representations
 */


#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#define NEED_EVENTS

#include <NeWS/PostScript.h>
#include <NeWS/input.h>
#include <X11/X.h>
#include <X11/Xproto.h>

#include <X11server/windowstr.h>
#include <X11server/X11.h>
#include <X11server/dixstruct.h>
#include <X11server/cache.h>

extern	REF	WindowTable[];
extern REF	get_nearest_X11_window();

/*	These routines are all starting as incorrect stubs:
 *
 *  x_child_window:	ID of the leaf window in which this event occurred
 *  x_coords_from_NeWS:	convert NeWs event position to X window coords
 *  x_event_window:	ID of the window for which this event is reported
 *  x_root_of:		the ultimate ancestor of a window
 *  x_root_window:	ID of the ultimate ancestor of the event window
 */

/*
 * Convert NeWS event position to X window coords.
 */
void
x_coords_from_NeWS(ee, e, win, X, Y)
    register struct execution_environment *ee;
    register struct corpus *e;
    REF            win;
    short	   *X, *Y;
{
    int cvcoords_x, cvcoords_y;
    unsigned short border;

    cs_screentocanvas(win,
		      e->corpus.event.loc_x,
		      e->corpus.event.loc_y,
		      &cvcoords_x, &cvcoords_y);
    border = xcs_borderwidth(win);
    *X = (short) cvcoords_x - border;
    *Y = (short) cvcoords_y - border;
}

/*
 * Convert NeWS canvas origin to X canvas origin.
 */
void
x_canvas_origin(win, X, Y)
    REF            win;
    short	   *X, *Y;
{
    /*
     * the relpos is from the parent's outer border, not inner, so
     * we have to add the parent's borderwidth in
     */
    *X = (short) cs_xrelpos(win) - 
	(short) (xcs_x(cs_parent(win)) ? xcs_borderwidth(cs_parent(win)) : 0);
    *Y = (short) cs_yrelpos(win) - 
	(short) (xcs_x(cs_parent(win)) ? xcs_borderwidth(cs_parent(win)) : 0);
}


/*
 * From the X protocol:
 * "If the source window (scv) is an inferior of the event
 * window (ecv), then child is set to the child of the event
 * window that is an ancestor of (or is) the source window."
 */
unsigned int
x_child_window(ecv, scv)
    REF ecv;
    REF scv;
{
    REF cv;

    cv = scv;
    if (!is_ref_zero(ecv))
	while (!is_ref_zero(cv)) {
            if (equal_ref(cs_parent(cv), ecv)){
		return xcs_wid(cv);
            }

            cv = cs_parent(cv);
        }
    return None;
}

/*
 * REMINDJDN
 * Should make this function obsolete. It shouldn't be passed
 * pixmaps and the REF of get_nearest_X11_window() will be needed
 * at a higher level.
 */
unsigned int
x_event_window(ecv)
    REF ecv;
{
    REF tmp;
    if (xcs_type(ecv) == DRAWABLE_WINDOW){
          tmp = get_nearest_X11_window(ecv);
          return xcs_wid(tmp);
    }

    /* pixmaps might have their id's in another area */
    else    return xcs_id(ecv);
}

REF
x_root_of(cv)
    REF	cv;
{
    if (!is_ref_zero(cv))
	while (!cs_isroot(cv))
	    cv = cs_parent(cv);
    return cv;
}

unsigned int		/* the ultimate ancestor of the event window  */
x_root_window(scv)
    REF scv;
{
    return xcs_wid(WindowTable[cs_screeninfo(scv)->myNum]);
}
