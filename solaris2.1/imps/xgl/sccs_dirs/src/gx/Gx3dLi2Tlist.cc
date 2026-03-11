/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gx3dLi2Tlist.cc	1.10	92/10/07 SMI"
 
#include "xgli/SysState.h"
#include "xgli/Context3d.h"
#include "xgli/utils.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PipeCtx3d.h"
#include "xgli/UpdateTable.h"
#include "xgli/UpdateTable3d.h"
#include "xgli/UpdateTableMasks.h"
#include "xgli/UpdateTableMasks3d.h"
#include "xgli/RasterWin.h"
#include "xgli/ViewCache3d.h"
#include "xgli/Utils3d.h"
#include "DpCtx3dGx.h"

//NOTE: this routine is primarily designed to catch the case of 3d, non-shaded,
//non-zbuffered wide lines, which are turned into single-tri-star tri-lists
//by the swp.  It punts on most other cases.

int XglDpCtx3dGx::li2TriangleList(XglPrimData* pd)
{
    TRACE("XglDpCtx3dGx::li2TriangleList");

    Xgl_usgn32            geom_step;
    Xgli_point_list*      ipt_lists;
    Xgli_facet_list*	  ifct_list;
    XglLevel              *level, *new_level;
    Xgl_pt_f3d*           xglpts;
    Xgl_usgn32		  num_pts;
    Xgl_usgn32		  sw_initialized = 0;	 

    // pd will never be NULL when it gets here
    // ipt_lists->current_num_points should always be > 2

    level     = pd->getCurrentLevelData();
    if (level->getRenderFlags() & XGLI_RENDER_FLAG_TRI_STRIP)
        return 0;   /*punt*/

    if(!level->getRenderFlags() & XGLI_RENDER_FLAG_TRI_STAR)
	return 0;   /*punt, for now handle only tri-stars*/

    ipt_lists = level->getPointLists();
    if(level->getNumPointLists() != 1)
	return 0;   //punt
    ifct_list = level->getFacetList();
    if(ifct_list && ifct_list->facet_type != XGL_FACET_NONE)
	return 0;   //punt
    xglpts    = (Xgl_pt_f3d*)ipt_lists->geom_ptr.base_ptr;
    geom_step = ipt_lists->geom_ptr.step_size;
    num_pts = ipt_lists->current_num_points;
    if(num_pts < 3)
	return 1; //degenerate tstrip; draw nothing TODO: correct?

    if (udTable.updateTableChanged()) {
	//TODO: if prim hasn't changed at L1, do we improperly skip this?
	updateGeneral(udTable, refDpCtx);
	updateSurf(udTable, surfIndex);
	update3dSurf();
//	updateDepthCue();
//	updateHlhsr();
	updatePickGroup(udTable, lineIndex, surfIndex, markIndex);
    }

    if(surfIndex.index.top & tl2VanMaskTop
      || surfIndex.index.bot & tl2VanMaskBot)
	return 0;   /*punt*/

    if(rendermode == XGL_RENDER_NONE)
	if(surfIndex.fld.pick)
	    return 0;  //more work to do, swp needs to pick
	else
	    return 1; //don't draw anything

    pd->saveLevel();
    
    pd->newLevel(FALSE);	//to punt individual triangles
    new_level = pd->getCurrentLevel();
    new_level->setPointLists(&l2tlPtList);
    new_level->setFacetList(&l2tlFctList);
    new_level->setNumPointLists(1);
    new_level->setRenderFlags(level->getRenderFlags());
    new_level->setFaceAttrs(level->getFaceAttrs());
    new_level->setInitialized(TRUE);

    //just render vanilla tri-stars
    register GxAddr		tec = hardware->getTec() ;
    register GxAddr		fbc = hardware->getFbc() ;


    hardware->setFcolor(fcolor);

    //connect to DGA
    XglDrawable* drawable = itfMgr->getDevice()->getDrawable();

    WIN_LOCK(drawable);// lock before getting cliplists

    if(drawable->windowIsObscured()) { //window covered or closed
	TRACE("	window is obscured, don't draw anything");
	WIN_UNLOCK(drawable);
	pd->restoreLevel();
	return 1;
    }

    const Xgl_irect_list &cliplist = drawable->getMergeClipList();

    const Xgl_irect* rect = cliplist.rects; //clip against each clip rectangle
    Xgl_usgn32 nrect = cliplist.num_irects; // for each clip rectangle

    if (drawable->clipChanged() || //if clip change or different drawable
	 (hardware->getLastDrawable() != drawable)) {

	//compensate for window offset
	fbc[L_FBC_RASTEROFFX] = (Xgl_usgn32) drawable->getWindowX() ;
	fbc[L_FBC_RASTEROFFY] = (Xgl_usgn32) drawable->getWindowY() ;

	if (nrect == 1) { // only one clip rect, else will switch below
	    //clip the first rect, fast if only one
	    fbc[L_FBC_CLIPMINX] = (Xgl_usgn32) rect->xmin; 
	    fbc[L_FBC_CLIPMAXX] = (Xgl_usgn32) rect->xmax - 1;
	    fbc[L_FBC_CLIPMINY] = (Xgl_usgn32) rect->ymin;
	    fbc[L_FBC_CLIPMAXY] = (Xgl_usgn32) rect->ymax - 1;
	}

	//TODO:set flag here, update in li3 if flag set or new win
	dpDev->updateWinPixRect(drawable);
	hardware->setLastDrawable(drawable); //not always needed, but cheap
    }

    //Software override stuff
    Xgl_pt_f3d sw_points[3];

    Xgl_pt_f3d *p = xglpts, *pnext;
    Xgl_pt_f3d* base = p; //base of every triangle

    XGLI_INCR(p, Xgl_pt_f3d*, geom_step);
    pnext = p;
    XGLI_INCR(pnext, Xgl_pt_f3d*, geom_step);

    num_pts -= 2; //count those verticies

    for(Xgl_usgn32 i = 0; i < num_pts; i++) {

	fbc[L_FBC_ITRIABSY] = (base->y)+0.5; // write first vertex
	fbc[L_FBC_ITRIABSX] = (base->x)+0.5;

	fbc[L_FBC_ITRIABSY] = (p->y)+0.5; // write 2nd vertex
	fbc[L_FBC_ITRIABSX] = (p->x)+0.5;

	fbc[L_FBC_ITRIABSY] = (pnext->y)+0.5; // write 3rd vertex
	fbc[L_FBC_ITRIABSX] = (pnext->x)+0.5;

	
	int drawstat; //status of drawing line segments

	if(nrect > 1) { //more than 1 clipping rectangle
	    Xgl_usgn32 nr;
	    const Xgl_irect* r;
	    for(r = rect, nr = nrect;nr--;r++) { //for each clip rectangle
		fbc[L_FBC_CLIPMINX] = (Xgl_usgn32) r->xmin;
		fbc[L_FBC_CLIPMAXX] = (Xgl_usgn32) r->xmax - 1;
		fbc[L_FBC_CLIPMINY] = (Xgl_usgn32) r->ymin;
		fbc[L_FBC_CLIPMAXY] = (Xgl_usgn32) r->ymax - 1;

		XGLI_GX_DRAW(fbc,&drawstat); //macro to speed things up
		if(drawstat < 0) { // can't do in hardware
		    sw_points[0] = *base;
		    sw_points[1] = *p;
		    sw_points[2] = *pnext;
		    l2tlPtList.geom_ptr.base_ptr =
		    l2tlPtList.geom_ptr.current_ptr = sw_points;
		    hardware->restoreGxStatus(tec_clipcheck);
		    ctx->getItfMgr()->li2MultiSimplePolygon(pd, TRUE, FALSE);

		    hardware->restoreGxStatus(tec_clipcheck);
		    //TODO: do we really need to do this a 2nd time?  Depends
		    //  on whether we are sure the lower level won't
		    //  leave hanging exceptions.

		    //reload last point thru FBC or TEC, depending on which we
		    //  are using.  Needed only for chained objects (polylines
		    //  and tri-strips)
		    //NOT NEEDED HERE, since each object (triangle) is drawn
		    //  independently   
		} else
		    if((drawstat & L_FBC_DRAW_FULL) == L_FBC_DRAW_FULL)
			break; //everything is inside this rect;
	    }
	} else { //unobscurred window, use preloaded clip rectangle
	    XGLI_GX_DRAW(fbc,&drawstat); //macro to speed things up
	    if(drawstat < 0) { // can't do in hardware
		sw_points[0] = *base;
		sw_points[1] = *p;
		sw_points[2] = *pnext;
		l2tlPtList.geom_ptr.base_ptr =
		l2tlPtList.geom_ptr.current_ptr = sw_points;
		hardware->restoreGxStatus(tec_clipcheck);
		ctx->getItfMgr()->li2MultiSimplePolygon(pd, TRUE, FALSE);

		hardware->restoreGxStatus(tec_clipcheck);
		    //TODO: do we really need to do this a 2nd time?  Depends
		    //  on whether we are sure the lower level won't
		    //  leave hanging exceptions.

		//reload last point thru FBC or TEC, depending on which we
		//  are using.  Needed only for chained objects (polylines
		//  and tri-strips)
		//NOT NEEDED HERE, since each object (triangle) is drawn
		//  independently   
	    }
	}
	p = pnext;
	XGLI_INCR(pnext, Xgl_pt_f3d*, geom_step);
    }
    WIN_UNLOCK(drawable); // unlock before leaving
    pd->restoreLevel();

    return 1;  // Return successful
}

