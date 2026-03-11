/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GxLi1CpyBuff.cc	1.9	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/RasterWin.h"
#include "xgli/RasterMem.h"
#include "xgli/Context.h"
#include "DpCtxGx.h"


int XglDpCtxGx::sharedLi1CopyBuffer(XglDrawable* drawable, 
				    Xgl_bounds_i2d* rect,
				    Xgl_pt_i2d* pt, XglRaster* ras)
{
    TRACE("XglDpCtxGx::li1CopyBuffer");

    //TODO: handle (reject) copy from other frame buffers

    if(ras->getObjType() != XGL_WIN_RAS) return 0; //don't it if it isn't GX

    //TODO: should I set "do accum buffer" bit here, or in calling function

    switch(ras->getSourceBuffer()) { //check type of source buffer
    case XGL_BUFFER_SEL_NONE: //don't do anything
    case XGL_BUFFER_SEL_Z: //let RefDpCtx do zbuffer
    case XGL_BUFFER_SEL_ACCUM: //let RefDpCtx do accum buffer
	return 0; 
    } //only operation left is XGL_BUFFER_SEL_DRAW or XGL_BUFFER_SEL_DISPLAY

    switch(gctx->getRenderBuffer()) { //check type of rendering requested
    case XGL_RENDER_NONE: //don't do anything
    case XGL_RENDER_Z_BUFFER: //let RefDpCtx do zbuffer rop
    case XGL_RENDER_ACCUM_BUFFER: //let RefDpCtx do accum buffer rop
	return 0;
    } //only type left is XGL_RENDER_DRAW_BUFFER or XGL_RENDER_DISPLAY_BUFFER

    register GxAddr	fbc = hardware->getFbc();

    //find source & dest rectangles (Gx will clip dest rectangle)

    //Clip source to (0,0)->(width - 1, height - 1) rectangle
    //if min < 0, make 0
    register Xgl_sgn32 srcxmin = XGLI_MAX(0, rect->xmin);
    register Xgl_sgn32 srcymin = XGLI_MAX(0, rect->ymin);

    //if max < 0, make 0
    register Xgl_sgn32 srcxmax = XGLI_MAX(0, rect->xmax);
    register Xgl_sgn32 srcymax = XGLI_MAX(0, rect->ymax);

    //if max > width - 1 or height - 1, clamp to width - 1, height - 1
    srcxmax = XGLI_MIN(rect->xmax, (ras->getWidth() - 1));
    srcymax = XGLI_MIN(rect->ymax, (ras->getHeight() - 1));

    //Load clipped source values

    register Xgl_usgn32 srcwinx = ((XglRasterWin *)ras)->getPosition().x;
    register Xgl_usgn32 srcwiny = ((XglRasterWin *)ras)->getPosition().y;

    //If dest point is NULL, use (0,0) as lowerleft corner
    Xgl_sgn32 dstxmin = ((pt == NULL) ? 0 : pt->x);
    Xgl_sgn32 dstymin = ((pt == NULL) ? 0 : pt->y);

    //Get source raster clip list
    //TODO: do I need to winlock this drawable too?
    const Xgl_irect_list &srccliplist = ras->getDrawable()->getMergeClipList();
    const Xgl_irect* irectsrc = srccliplist.rects; //each clip rectangle
    Xgl_usgn32 nrectsrc = srccliplist.num_irects; //number of clip rects


    //Destination clip list
    const Xgl_irect_list &cliplist = drawable->getMergeClipList();
    Xgl_usgn32 nrect = cliplist.num_irects; //number of clip rectangles
    const Xgl_irect* irect = cliplist.rects; //each clip rectangle

    hardware->waitforidle(); //do I need to do this?
    if(nrectsrc == 1) { //source window not obscured
	//load source min
	fbc[L_FBC_X0] = srcxmin + srcwinx;
	fbc[L_FBC_Y0] = srcymin + srcwiny;

	//load source max
	fbc[L_FBC_X1] = srcxmax + srcwinx;
	fbc[L_FBC_Y1] = srcymax + srcwiny;

	//Load destination values (Gx h/w will clip)

	//Load destination xmin, ymin into Gx
	fbc[L_FBC_X2] = dstxmin + drawable->getWindowX(); 
	fbc[L_FBC_Y2] = dstymin + drawable->getWindowY();

	//Load destination xmax, ymax into Gx
	fbc[L_FBC_X3] = dstxmin + (srcxmax - srcxmin) + drawable->getWindowX();
	fbc[L_FBC_Y3] = dstymin + (srcymax - srcymin) + drawable->getWindowY();
	
	//rop
	int blitstat;
	if(nrect == 1) {
	    XGLI_GX_BLIT(fbc,&blitstat);
	    if(blitstat < 0) return 0; //if h/w can't blit, punt to swp
	    irect = cliprects; //restore cached vdc/dc window cliplist in hw
	    fbc[L_FBC_CLIPMINX] = (Xgl_usgn32) irect->xmin;
	    fbc[L_FBC_CLIPMAXX] = (Xgl_usgn32) irect->xmax - 1;
	    fbc[L_FBC_CLIPMINY] = (Xgl_usgn32) irect->ymin;
	    fbc[L_FBC_CLIPMAXY] = (Xgl_usgn32) irect->ymax - 1;
	} else { //more than one clip rectangle
	    Xgl_usgn32 nr;
	    const Xgl_irect* r;
	    for(r = irect, nr = nrect;nr--;r++) { 
		fbc[L_FBC_CLIPMINX] = (Xgl_usgn32) r->xmin;
		fbc[L_FBC_CLIPMAXX] = (Xgl_usgn32) r->xmax - 1;
		fbc[L_FBC_CLIPMINY] = (Xgl_usgn32) r->ymin;
		fbc[L_FBC_CLIPMAXY] = (Xgl_usgn32) r->ymax - 1;
		XGLI_GX_BLIT(fbc,&blitstat); //macro to speed things up
		//TODO: what if hardware can't blit?
	    }
	}
    } else { //source window is obscured, multiple clip rects
	for(Xgl_usgn32 i = 0; i < nrectsrc;i++, irectsrc++) {

	    //clip rect in window coords
	    register Xgl_usgn32 clipxmin = irectsrc->xmin - srcwinx;
	    register Xgl_usgn32 clipymin = irectsrc->ymin - srcwiny;
	    register Xgl_usgn32 clipxmax = irectsrc->xmax - srcwinx - 1;
	    register Xgl_usgn32 clipymax = irectsrc->ymax - srcwiny - 1;

	    if((srcxmax < clipxmin) ||
	       (srcymax < clipymin) ||
	       (srcxmin > clipxmax) ||
	       (srcymin > clipymax))
		continue; //skip clip rects outside of source rect range

	    //intersect src and clip rectangles (in window coords)
	    register Xgl_usgn32 rectxmin = XGLI_MAX(srcxmin,clipxmin);
	    register Xgl_usgn32 rectymin = XGLI_MAX(srcymin,clipymin);
	    register Xgl_usgn32 rectxmax = XGLI_MIN(srcxmax,clipxmax);
	    register Xgl_usgn32 rectymax = XGLI_MIN(srcymax,clipymax);

	    //load source min

	    //"upper right" (min x and y) corner (screen coords)
	    fbc[L_FBC_X0] = srcwinx + rectxmin;
	    fbc[L_FBC_Y0] = srcwiny + rectymin;

	    //"lower left" (max x and y) corner (screen coords)
	    fbc[L_FBC_X1] = srcwinx + rectxmax;
	    fbc[L_FBC_Y1] = srcwiny + rectymax;

	    //Load destination values (GX h/w will clip to dst window)

	    //base base location for destination window
	    register Xgl_usgn32 dstwinx = drawable->getWindowX(); 
	    register Xgl_usgn32 dstwiny = drawable->getWindowY(); 

	    //Load destination xmin, ymin into Gx (screen coords)
	    //window base + rectmin + dest position
	    fbc[L_FBC_X2] = dstwinx + dstxmin + rectxmin;
	    fbc[L_FBC_Y2] = dstwiny + dstymin + rectymin;

	    //Load destination xmax, ymax into Gx (screen coords)
	    //window base + rectmax + dest position
	    fbc[L_FBC_X3] = dstwinx + dstxmin + rectxmax;
	    fbc[L_FBC_Y3] = dstwiny + dstymin + rectymax;
	
	    //rop
	    int blitstat;
	    if(nrect == 1) {
		XGLI_GX_BLIT(fbc,&blitstat);
		if(blitstat < 0) return 0; //if h/w can't blit, punt to swp
	    } else { //more than one clip rectangle
		Xgl_usgn32 nr;
		const Xgl_irect* r;
		for(r = irect, nr = nrect;nr--;r++) { 
		    fbc[L_FBC_CLIPMINX] = (Xgl_usgn32) r->xmin;
		    fbc[L_FBC_CLIPMAXX] = (Xgl_usgn32) r->xmax - 1;
		    fbc[L_FBC_CLIPMINY] = (Xgl_usgn32) r->ymin;
		    fbc[L_FBC_CLIPMAXY] = (Xgl_usgn32) r->ymax - 1;
		    XGLI_GX_BLIT(fbc,&blitstat); //macro to speed things up
		    //TODO: what if hardware can't blit?
		}
	    } //end more than one dst clip rect
	} //end, for loop of src clip rects
    } //end, obscured src window
    return 1;
}
