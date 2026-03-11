/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gx3dLi3Mspan.cc	1.15	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/utils.h"
#include "xgli/Li3Structs3d.h"
#include "xgli/PrimData.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/RasterWin.h"
#include "DpCtx3dGx.h"
#include "DpDevGx.h"

void XglDpCtx3dGx::li3MultiSpan(const Xgli_span_list_3d* spans,
			       const Xgl_color* color, 
			       Xgl_boolean* picked)
{
    TRACE("XglDpCtx3dGx::li3MultiSpan");

    XglDrawable* drawable = itfMgr->getDevice()->getDrawable();
    WIN_LOCK(drawable); //lock before getting cliplists, window pos

    if(drawable->windowIsObscured()) { //window covered or closed
	WIN_UNLOCK(drawable);
	return;
    }

    if (udTable.primOrUpdateTableChanged() || //prim or attrs changed
	hardware->getLastDpCtx() != this) { //last ctx used not this one
	updateGeneral(udTable, refDpCtx);
	hardware->restoreGxStatus(tec_clipcheck); //paranoid...
	hardware->setLineRop(ctx->getRop());
	hardware->setLastDpCtx(this);
    }

    //Check render buffer state
    if(rendermode == XGL_RENDER_NONE) {
	if(ctx->getPickEnable()) {
	    //need to zbuffer pick here
	    refDpCtx.li3MultiSpan(spans, color, picked);
	}
	WIN_UNLOCK(drawable);
	return; //don't draw anything
    }

    if(drawable->clipChanged() || //if window changed
       hardware->getLastDrawable() != drawable) { //or switch windows
	updateWinPixRect(drawable); //update win Pixrect with win coords
	hardware->setLineRop(ctx->getRop()); //for solid spans
	hardware->setLastDrawable(drawable);
    }

    // Check for case simple enough for GX.
    if (li3SpanControl3d.blend_type == XGLI_BLEND_TYPE_NONE &&
	li3SpanControl3d.fill_style_info.fill_style == XGL_SURF_FILL_SOLID &&
	color != NULL && //all spans one color (given by color argument)
	ctx->getHlhsrMode() == XGL_HLHSR_NONE &&
	ctx->getPickEnable() == FALSE) {
	
	//Get cliplist; offset, and rect (if only 1) already set.
	const Xgl_irect*	rect = cliprects;
	Xgl_usgn32		nrect = n_cliprects;


	int drawstat; //results of reading FBC status register

	//map color to index, and load into Gx hardware
	Xgl_usgn32 icolor = 0; //index value of color
	XglCmap* cmap = dpDev->cMap;
	cmap->getColorMapper()(cmap, (Xgl_color*)color, &icolor, TRUE);
	hardware->setFcolor(icolor); 

	Xgli_span_3d* curspan; //current span
	Xgl_usgn32 nspans; //number of spans left

	//In the unlikely (impossible?) case that the Gx can't render
	//a span...
	Xgli_span_list_3d failedspan; 
	failedspan.num_spans = 1; //override one span at a time
	GxAddr fbc = hardware->getFbc();
	if(nrect == 1) { //unobscured window
	    for(nspans = spans->num_spans, curspan = spans->spans;
		nspans--; curspan++) {
		if(!curspan->num_x) continue; //don't draw zero length spans
		fbc[L_FBC_ILINEABSY] = curspan->y_start;
		fbc[L_FBC_ILINEABSX] = curspan->x_start;

		fbc[L_FBC_ILINEABSY] = curspan->y_start; //horizontal span
		if(curspan->x_delta > 0)
		    fbc[L_FBC_ILINEABSX] = 
		    curspan->x_start + curspan->num_x - 1;
		else
		    fbc[L_FBC_ILINEABSX] = 
		    curspan->x_start - curspan->num_x + 1;

		XGLI_GX_DRAW(fbc,&drawstat);
		if(drawstat < 0) { // can't do in hardware
		    hardware->restoreGxStatus(tec_clipcheck);
		    failedspan.spans = curspan;
		    refDpCtx.li3MultiSpan(&failedspan, color, picked);
		}
	    }
	} else { //partially covered window
	    Xgl_usgn32 nr;
	    const Xgl_irect* r;
	    for(nspans = spans->num_spans, curspan = spans->spans;
		nspans--; curspan++) {
		if(!curspan->num_x) continue; //don't draw zero length spans

		fbc[L_FBC_ILINEABSY] = curspan->y_start;
		fbc[L_FBC_ILINEABSX] = curspan->x_start;

		fbc[L_FBC_ILINEABSY] = curspan->y_start; //horizontal span
		if(curspan->x_delta > 0)
		    fbc[L_FBC_ILINEABSX] = 
		    curspan->x_start + curspan->num_x - 1;
		else
		    fbc[L_FBC_ILINEABSX] = 
		    curspan->x_start - curspan->num_x + 1;
		for(nr = nrect, r = rect;nr--;r++) {
		    fbc[L_FBC_CLIPMINX] = (Xgl_usgn32) r->xmin;
		    fbc[L_FBC_CLIPMAXX] = (Xgl_usgn32) r->xmax - 1;
		    fbc[L_FBC_CLIPMINY] = (Xgl_usgn32) r->ymin;
		    fbc[L_FBC_CLIPMAXY] = (Xgl_usgn32) r->ymax - 1;
		    XGLI_GX_DRAW(fbc,&drawstat);
		    if(drawstat < 0) { // can't do in hardware
			hardware->restoreGxStatus(tec_clipcheck);
			failedspan.spans = curspan;
			refDpCtx.li3MultiSpan(&failedspan, color, picked);
		    }
		}
	    }
	}
     } else
	refDpCtx.li3MultiSpan(spans, color, picked);

    WIN_UNLOCK(drawable);
}

void XglDpCtx3dGx::li3SetSpanControl(const Xgli_span_control_3d& sc)
{
    TRACE("XglDpCtx3dGx::li3SetSpanControl");
    refDpCtx.li3SetSpanControl(sc);
    li3SpanControl3d = sc;
}

const Xgli_span_control_3d& XglDpCtx3dGx::li3GetSpanControl() const
{
    TRACE("XglDpCtx3dGx::li3GetSpanControl");
    return li3SpanControl3d;
}
