#ident "@(#)osi_cursor.c	1.9 91/07/07 LIBSUNOSI SMI"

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

#include <sys/types.h>
#include <sys/time.h>
#include <values.h>
#include <ctype.h>
#include <cscript/cscript.h>
#include <cscript/cs_screene.h>
#include <nucleus/time.h>


#if defined(SYSV) && defined(sun)
#include <sys/fbio.h>
#include <sys/kbd.h>
#include <sys/kbio.h>
#else
#include <sun/fbio.h>
#include <sundev/kbd.h>
#include <sundev/kbio.h>
#endif

#include <npsiSun/sunosi.h>

#ifdef i386
#define INITIAL_IDC_STATE 0
#else
#define INITIAL_IDC_STATE 1
#endif

int     interrupt_driven_cursor = INITIAL_IDC_STATE;

short last_ptr_x, last_ptr_y;
short eventq_last_x, eventq_last_y;
REF  ConstrainCanvas;   /* canvas to clamp cursor in */
TimeStamp lastDeliveredEventTime;

/* local */
void osi_constraintocanvas();


void
osi_setinitiallocation(x, y)
    short x, y;
{
    static int calledbefore = 0;

    if (! calledbefore) {
	last_ptr_x = eventq_last_x = x;
	last_ptr_y = eventq_last_y = y;
	calledbefore = 1;
    }
}


/*
 * set the cursor location, but don't emit any motion events.
 */
void
osi_lw_setcursorposition(x, y)
    int     x, y;
{
    cs_movecursor((short) x, (short) y);
    CheckCrossings(lastEventTime);
}


void
osi_setcursorposition(scr, x, y)
    SCREENINFO scr;
    int     x, y;
{
    REF ev;
    REF tmp_cv;
    struct corpus *b;
    TimeStamp t;
    register RCANVAS cv;

    if (!is_ref_zero(ConstrainCanvas)) {
	short sx, sy;
	sx = x; sy = y;
        (void)osi_constraintocanvas(ConstrainCanvas, &sx, &sy);
	x = sx; y = sy;
    }

#ifdef	OVERSCAN
    /* If in overscan mode, constrain cursor to shrunk view area */
    if (oscan_size) 
      {
	  extern RCANVAS 	GlobalRoot;
	  short sx, sy;

	  sx = x; sy = y;
	  (void)osi_constraintocanvas(GlobalRoot->topchild, &sx, &sy);
	  x = sx; y = sy;
      }
#endif	OVERSCAN

    tmp_cv = cs_locatecanvasinglobalroot(x, y);
    cv = (RCANVAS) entity_addr(tmp_cv);
    if (!PointIn_Shape(&cv->outerclip, x, y)) {
	short sx, sy;
	/*
	 * We are warped out of any of the server's screens.
	 * Try to constrain us to the screen we came from.
	 */
	sx = x; sy = y;
	tmp_cv = scr->canvases;
        (void)osi_constraintocanvas(tmp_cv, &sx, &sy);
	x = sx; y = sy;
    } else
	scr = cs_screeninfo(tmp_cv);

    /*
    eventq_last_x = x - last_ptr_x + eventq_last_x;
    eventq_last_y = y - last_ptr_y + eventq_last_y;
    */

    last_ptr_x = x + last_ptr_x - eventq_last_x;
    last_ptr_y = y + last_ptr_y - eventq_last_y;

    eventq_last_x = x;
    eventq_last_y = y;

    cs_movecursor((short) x, (short) y);

    ev = pnew(NO_POOL, event_type, 0);
    b = corpus_of(ev);
    b->corpus.event.loc_x = x;
    b->corpus.event.loc_y = y;
    b->corpus.event.locationnotset = FALSE;
    t = lastEventTime;
    if (CompareTimeStamps(&t, &lastDeliveredEventTime) != LATER)
        t = AddTimeStamps(&lastDeliveredEventTime, &time_1msec);
    lastDeliveredEventTime = b->corpus.event.time = t;
    b->corpus.event.name = motion_keyword;
    clear_object(&(b->corpus.event.action));
    b->corpus.event.motion_event = TRUE;
    enqueueEvent(ev, collapsePtrMotion);

    x -= canvas_get_x((RCANVAS) entity_addr(cs_sceneroot(scr)));
    y -= canvas_get_y((RCANVAS) entity_addr(cs_sceneroot(scr)));
    (*setmouseposition)(osprivate(scr)->fd, x, y);
}


void
osi_constraintocanvas(cv, x, y)
REF cv;
short *x, *y;
{
    int cv_x, cv_y;

    /* XXX this is here until cscript can provide this
     * functionality
     *
     * this works for rectangular canvases
     * for nonrectangular canvases, the bounding box of
     * the canvas is used
     */
    cs_abscanvaslocation(cv, &cv_x, &cv_y);
#ifdef	OVERSCAN
    /* Add in screen offset for non 0,0 origins */
    cv_x += cs_xpos(cs_screeninfo(cv)->canvases);
    cv_y += cs_ypos(cs_screeninfo(cv)->canvases);
#endif	OVERSCAN
    if (*x < cv_x)
        *x = cv_x;
    else if (*x >= cv_x + cs_width(cv))
        *x = cv_x + cs_width(cv) - 1;
    if (*y < cv_y)
	*y = cv_y;
    else if (*y >= cv_y + cs_height(cv))
	*y = cv_y + cs_height(cv) - 1;
#ifdef SHAPEEXT
    if (isshapedcanvas(cv))
	ConfineToShapedCanvas(cv, x, y);
#endif
}


void
osi_disable_interrupt_cursor()
{
    interrupt_driven_cursor = 0;
}


void
osi_enable_interrupt_cursor()
{
/*
 * Make sure interrupt cursor mode cannot be turned
 * on for 386i because there is bug that haven't fixed
 * for it yet that makes it crash.
 */
#ifndef i386
    interrupt_driven_cursor = 1;
#endif
}

