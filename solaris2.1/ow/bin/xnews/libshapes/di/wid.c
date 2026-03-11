#ident "@(#)wid.c	1.2 91/07/07 LIBSHAPES/DI SMI"  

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


/****
 *
 *
 *   @          @   @@   @@@@
 *    @        @    @@   @   @
 *     @  @@  @     @@   @   @
 *      @@  @@      @@   @@@@
 *
 *
 * Window id object utilities
 *
 ******/

#include "di/shapes.h"
#include "di/sh_WID.h"
#include "di/sh_SCR.h"
#include "sh_RAS.h"
#include "sh_mpg.h"
#include "di/mpg_wid.h"

/****
 *
 * Create_Wid(screen, vindex,n)
 * Creates a wid for the screen on a particular visual index.
 * If n wids cannot be allocated the object is destroyed and NULL is returned
 ****/

WID
sh_Create_Wid(screen, pg, n)
    SCREEN screen;	/* A screen to get device wid operators*/ 
    int pg;		/* The plane group of the raster the wid is for.
			   To get correct wid bank */
    int n;		/* Number of wids needed */
{
    WID	wid;

    if (!(wid = (WID) New_Obj(CLASS_WID, 0)))
      return NULL;

    wid->wid_screen = screen;
    wid->WID_VALUE = NO_WID;
    wid->WID_PLANE_GROUP = pg;
    wid->WID_NUMBER = 0;
    wid->WID_UNIQUE = 0;
    
    Set_Obj(wid, OBJ_CLASS_TYPE, Get_Obj(screen, OBJ_CLASS_TYPE));
    if (!Alloc_Wid(wid,n)) {
	Destroy_Obj(wid);
	return NULL;
    }
    Use_Obj(wid);
    return wid;
}

/****
 * Destroy_wid(wid)
 *
 * Firsts calls Free_Wid(wid) then Destroy_Obj(wid)
 *
 ****/
static void
destroy_wid(wid)
    WID wid;
{
    if (Get_Wid(wid,WID_VALUE) != NO_WID)
      Free_Wid(wid);
}

/****
 * Alloc_wid(wid,n)
 *
 * The actual allocation is performed by this routine. The default class
 * implements a software wid management scheme.
 * Device drives can maintain this job so this function is typically
 * customized to issue the right IOCTLs.
 *
 * Side effects (if successful):
 *	sets WID_VALUE to the value allocated
 *	sets WID_NUMBER to n
 *
 * returns 1 if successful, 0 otherwise
 *
 ****/

static int
alloc_wid(wid, n)
    WID wid;
    int n;
{

    VISUAL_INFO  vi = Get_Screen(wid->wid_screen, SCR_VISUAL_INFO);
    
    PER_VISUAL_INFO dv = &vi->vinfo[wid->wid_screen->SCR_VINDEX];

    int soft_wid = wid_alloc(dv->wtable, n, 0);

    if (soft_wid >= 0) {	
	wid->WID_VALUE = soft_wid;
	wid->WID_NUMBER = n;
	return 1;
    } else {
	wid->WID_VALUE = NO_WID;
    }
      return 0;
}

/****
 * Free_Wid(wid)
 *
 * Frees the window id's used by this object. Like Alloc_Wid, it is specialized
 * to call IOCTLs.
 *
 * Side effects:
 *	sets WID_VALUE to -1
 *	sets WID_NUMBER to 0
 ****/
 
static void
free_wid(wid)
    WID wid;
{

    VISUAL_INFO  vi = Get_Screen(wid->wid_screen, SCR_VISUAL_INFO);
    
    PER_VISUAL_INFO dv = &vi->vinfo[wid->wid_screen->SCR_VINDEX];

    wid_free(dv->wtable, Get_Wid(wid,WID_VALUE), Get_Wid(wid,WID_NUMBER));

    wid->WID_VALUE = NO_WID;
    wid->WID_NUMBER = 0;
}

CLASS_OPER sh_Ops_Wid[WID_OPERS] = {
    (CLASS_OPER)	destroy_wid,
    (CLASS_OPER)	alloc_wid,
    (CLASS_OPER)	free_wid,
};
