#ident "@(#)evq_cursor.c	1.6 91/07/07 LIBSUNEVQ SMI"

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
#include <sys/stat.h>
#include <sys/file.h>
#include <sys/time.h>

#ifdef SYSV
#include <sys/evq_input.h>
#include <sys/evq_data.h>
#include <sys/evq_ioctl.h>
#else
#include <npsiSun/evq_input.h>
#include <npsiSun/evq_data.h>
#include <npsiSun/evq_ioctl.h>
#endif
#include <npsiSun/sunevq.h>

static int   xnews_should_move_cursor;
extern SCREENINFO WorkingScreen;
extern REF ConstrainCanvas;

evq_setmouseposition(fd, x, y)
int fd;
int x, y;
{
    /* fd is ignored. Need to fix this? REMIND */

    extern int vsdev;

    struct mouseposition mp;
    mp.msp_x = x;
    mp.msp_y = y;
    if (ioctl(vsdev, EVQSETMOUSE, &mp) == -1)
	perror("ioctl: EVQSETMOUSE"); 

/* REMINDRAJ: Need to do this?
    if (scr != WorkingScreen)
        WorkingScreen = scr;
*/

}

void
evq_update_cursor(screen, eventp)
SCREENINFO screen;
struct inputevent	*eventp;
{
    int		x = eventp->ie_locx,
    		y = eventp->ie_locy;

    x += canvas_get_x((RCANVAS) entity_addr(cs_sceneroot(screen)));
    y += canvas_get_y((RCANVAS) entity_addr(cs_sceneroot(screen)));

    if (!is_ref_zero(ConstrainCanvas)) {
        /* XXX maybe later, should investigate whether we
         * need to warp the coordinates in motion events
         * which are already queued
         */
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

    /*
     * if our request to move cursor is not done, then we should update
     * the cursor again after we get out of the interrupt routine.
     */
    if (cs_movecursor_in_interrupt(x,y) == -1) {
	xnews_should_move_cursor = 1;
    } else {
	xnews_should_move_cursor = 0;
    }
}

