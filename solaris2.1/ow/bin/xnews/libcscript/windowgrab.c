#ident "@(#)windowgrab.c	24.7 92/06/22 LIBCSCRIPT SMI"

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
#include <cscript/cscript.h>
#include "cv_common.h"

#ifdef WINDOWGRABBER

int
cs_wingrab_grab(win,new)
    REF         win;
    int		new ;	/* new protocol? */
{
/*
 * make shapes calls to grab the window and return the grabToken.
 * return 0 if grab failed.
 */

/* TODO: The cv->screeninfo->wgClientNum field should be re-thought.
 * currently, it counts both clients using the old protocol and the
 * new protocol.  It also counts one for display-list accelerators
 * (such as hawk) which need to be "choked" (RAS_SERVER_ONLY) during
 * cliplist changes.
 *
 * This could cause problems when we encounter clients that use the
 * protocol in an inconsistent way.
 *  a)	if a client grabs with one protocol and ungrabs with the other,
 *	the grab page could be left dangling.
 *  b)	if a client makes more ungrabs than grabs, wgClientNum could become
 *	zero, leading to a condition where the server is never choked.
 *
 * The "right" way to do this would be to have seperate counts for old
 * and new protocol clients as well as a seperate flag indicating that
 * the accelerator needs to be choked.  We should give serious thought
 * to moving the RAS_SERVER_ONLY call outside of the lockall function,
 * since choking the accelerator is totally unrelated to window-grabbing
 * other than the fact that choking the accelerator is done in the same
 * places as locking the clients.
 *
 * Also, note that seperate counts of old and new protocol clients are
 * now being kept in the info page, so perhaps the wgClientNum field
 * could go away completely.
 */

	RASTER r;
	RCANVAS     cv;
	int oldgrab, newgrab;

	cv = rcanvas_of(win);
	cv_invalidate_clip(cv, 0);
	cv_validate_clip(cv, 0, 0, 0);
	mpg_validate_wgclip();
	r = canvas_get_screenpart(cv);
	if( !new ) {
	    oldgrab = Get_Raster(r, RAS_WIN_GRAB);
	    Set_Raster(r, RAS_WIN_GRAB, 1);
	    newgrab = Get_Raster(r, RAS_WIN_GRAB);
	    if ((oldgrab == 0) && (newgrab != 0))
		    cv->screeninfo->wgClientNum++;
	} else {
	    newgrab = Grab_Raster(r, 1) ;
	    if (newgrab != 0)
		    cv->screeninfo->wgClientNum++;
	}
	return (newgrab);
}

int
cs_wingrab_ungrab(win,new)
    REF         win;
    int		new ;	/* new protocol? */
{
/*
 * make shapes calls to ungrab the window and return 1 if ok.
 * return 0 if ungrab failed.
 */
	RASTER r;
	RCANVAS     cv;
	int oldgrab, newgrab;

	cv = rcanvas_of(win);
	r = canvas_get_screenpart(cv);
	oldgrab = Get_Raster(r, RAS_WIN_GRAB);
	if( oldgrab != 0 )
	{
	    if( new ) {
		newgrab = Grab_Raster(r,0) ;
		if( newgrab != 0 )
		    cv->screeninfo->wgClientNum--;
		return( newgrab ) ;
	    } else {
		Set_Raster(r, RAS_WIN_GRAB, 0);
		newgrab = Get_Raster(r, RAS_WIN_GRAB);
		if ((oldgrab != 0) && (newgrab == 0))
			cv->screeninfo->wgClientNum--;
		return (newgrab==0);
	    }
	}
	else
	  return 0 ;
}

int
cs_wingrab_grabtoken(win)
    REF         win;
{
/*
 * make shapes call to get this windows grabToken and return it.
 * return 0 if this window is not grabbed.
 */
	RASTER r;
	RCANVAS     cv;
        extern RCANVAS GlobalRoot;	/* Needed for cs_isglobal macro */

	if (cs_isglobalroot(win))
	    return 0;		/* No grab token on global root */
	cv = rcanvas_of(win);
	r = canvas_get_screenpart(cv);
	return (Get_Raster(r, RAS_WIN_GRAB));
}

#endif				/* WINDOWGRABBER */
