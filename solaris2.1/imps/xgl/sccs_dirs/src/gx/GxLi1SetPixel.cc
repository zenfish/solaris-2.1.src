/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GxLi1SetPixel.cc	1.12	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/SysState.h"
#include "xgli/utils.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PipeCtx3d.h"
#include "xgli/StrokeGroup3d.h"
#include "xgli/RasterWin.h"
#include "xgli/ViewCache3d.h"
#include "xgli/Cmap.h"
#include "DpMgrGx.h"
#include "DpDevGx.h"
#include "DpCtx3dGx.h" 
#include "DpCtxGx.h" 
#include "GxRegs.h"
#include "GxMac.h"

void XglDpCtxGx::sharedLi1SetPixel(XglDrawable* drawable, Xgl_pt_i2d* pos,
				   Xgl_color* color)
{
    TRACE("XglDpCtxGx::li1SetPixel");

    GxAddr fbc = hardware->getFbc();
    XglCmap *cmap = dpDev->cMap; //get colormap

    Xgl_usgn32 index; //index color pixel value
    cmap->getColorMapper()(cmap, color, &index,TRUE);
    hardware->setFcolor(index); //TODO: should be done in dispatcher?

    fbc[L_FBC_IPOINTABSY] = pos->y;
    fbc[L_FBC_IPOINTABSX] = pos->x;

    const Xgl_irect_list &cliplist = drawable->getMergeClipList();
    Xgl_usgn32 nrect = cliplist.num_irects; //number of clip rectangles
    const Xgl_irect* rect = cliplist.rects; //each clip rectangle

    int drawstat; //results of drawing
    if(nrect == 1) { //always matches number of vdc/dc window merged lists
	XGLI_GX_DRAW(fbc, &drawstat); //assume drawstat is never < 0
	if(drawstat < 0) {
	    //TODO: handle error condition
	}
	//Restore merged vdc/dc window cliplist in Gx hardware regs
	rect = cliprects; //get merged cliplist
	fbc[L_FBC_CLIPMINX] = (Xgl_usgn32) rect->xmin;
	fbc[L_FBC_CLIPMAXX] = (Xgl_usgn32) rect->xmax - 1;
	fbc[L_FBC_CLIPMINY] = (Xgl_usgn32) rect->ymin;
	fbc[L_FBC_CLIPMAXY] = (Xgl_usgn32) rect->ymax - 1;
    } else { //obscurred window
	for(; nrect--; rect++) { 
	    hardware->waitforidle();
	    fbc[L_FBC_CLIPMINX] = (Xgl_usgn32) rect->xmin;
	    fbc[L_FBC_CLIPMAXX] = (Xgl_usgn32) rect->xmax - 1;
	    fbc[L_FBC_CLIPMINY] = (Xgl_usgn32) rect->ymin;
	    fbc[L_FBC_CLIPMAXY] = (Xgl_usgn32) rect->ymax - 1;
	    XGLI_GX_DRAW(fbc, &drawstat); //assume drawstat is never < 0
	    if(drawstat < 0) {
		//TODO: handle error condition
	    }
	}
    }
}
