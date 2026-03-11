/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GxLi1GetPixel.cc	1.8	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/SysState.h"
#include "xgli/utils.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PipeCtx3d.h"
#include "xgli/StrokeGroup3d.h"
#include "xgli/RasterWin.h"
#include "xgli/ViewCache3d.h"
#include "DpCtxGx.h" 

void XglDpCtxGx::sharedLi1GetPixel(XglDrawable* drawable, Xgl_pt_i2d* pos,
				   Xgl_color* color, Xgl_boolean* obscured)
{
    TRACE("XglDpCtxGx::li1GetPixel");

    void (*inverseMap)(Xgl_cmap, Xgl_color*, Xgl_usgn32*, Xgl_boolean);
    inverseMap = dpDev->cMap->getInverseColorMapper();
    static Xgl_usgn32 pixIndex; //value read from frame buffer
    WIN_LOCK(drawable);
    if(drawable->windowIsObscured()) { //no pixels visible
	WIN_UNLOCK(drawable); //obscured already set
    }
    const Xgl_irect_list &cliplist = drawable->getMergeClipList();
    Xgl_usgn32 nrect = cliplist.num_irects; //number of clip rectangles
    const Xgl_irect* rect = cliplist.rects; //each clip rectangle
    Xgl_usgn32 lb = hardware->getLinebytes(); //fb width for calculating pixels
    Xgl_usgn32 x = pos->x + drawable->getWindowX(); //change from WC to DC
    Xgl_usgn32 y = pos->y + drawable->getWindowY();
    for(; nrect--; rect++) { 
	if((rect->xmin <= x)  && //if point inside one of the clip boundaries
	   (rect->xmax  > x)  &&
	   (rect->ymin <= y)  &&
	   (rect->ymax  > y)) {
	    *obscured = FALSE; //it's in a clip rect, so it's visible
	    hardware->waitforidle(); //must be idle before accessing dumb fb
	    pixIndex = (Xgl_usgn32)hardware->dbFrameBuf[lb * y + x] & 0xff;
	    inverseMap((Xgl_cmap)dpDev->cMap, color, &pixIndex, TRUE);
	    break;
	}
    }
    WIN_UNLOCK(drawable);
}
