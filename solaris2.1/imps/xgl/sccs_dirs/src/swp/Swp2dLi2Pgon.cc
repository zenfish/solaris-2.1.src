/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp2dLi2Pgon.cc	1.14	92/10/23 SMI"

#include "xgli/utils.h"
#include "xgli/Context2d.h"
#include "xgli/ItfMgr2d.h"
#include "SwpCtx2dDef.h"
#include "Swp2dLRend.h"


int XglSwpCtx2dDef::li2GeneralPolygon(XglPrimData* pd,
                                      Xgl_boolean  do_retained)
{
    XglLevel* level = pd->getCurrentLevelData();

    Xgli_point_list*     pl = level->getPointLists();
    Xgli_facet_list*     fl = level->getFacetList();
    Xgl_usgn32           npl = level->getNumPointLists();
    Xgl_usgn32           step = pl->geom_ptr.step_size;
    Xgl_surf_fill_style  fstyle;

    TRACE("XglSwpCtx2dDef::li2GeneralPolygon");

    if (npl == 0)
        return(1);

    fstyle = ctx->getSurfFrontFillStyle();
    if(fstyle == XGL_SURF_FILL_HOLLOW) {
	Xgl_surf_color_sel cs = ctx->getSurfFrontColorSelector();
	if((cs == XGL_SURF_COLOR_FACET || cs == XGL_SURF_COLOR_VERTEX_ILLUM_DEP)
			&& fl && (fl->facet_type & XGL_F__CLR)) {
	    const Xgl_color front_color = ctx->getSurfFrontColor();
	    const Xgl_color facet_color = *(Xgl_color*) fl->color_ptr.base_ptr;
	    ctx->setSurfFrontColor(facet_color);
            ctx->assignCurStrokeAsSurfFront();
            pd->setProcessFlags(XGLI_CLOSE_FLAG);
            itfMgr->li2MultiPolyline(pd, FALSE, do_retained);
	    ctx->setSurfFrontColor(front_color);
	}
	else {
	    ctx->assignCurStrokeAsSurfFront();
	    pd->setProcessFlags(XGLI_CLOSE_FLAG);
	    itfMgr->li2MultiPolyline(pd, FALSE, do_retained);
	}
        pd->unsetProcessFlags(XGLI_CLOSE_FLAG);
    }
    else if (fstyle == XGL_SURF_FILL_EMPTY) {}
    else {
	Xgli_span_control_2d span_control;
	const Xgl_color* facet_color;
	Xgl_surf_color_sel cs = ctx->getSurfFrontColorSelector();

	span_control.fill_style_info.fill_style = fstyle;
	span_control.fill_style_info.fill_raster = ctx->getSurfFrontFpat();
	span_control.fill_style_info.offset = ctx->getSurfFrontFpatPosition();

	itfMgr->li3SetSpanControl(span_control);

        // setting the correct color according to the color selector
	// TODO: Double-check this
        if (cs == XGL_SURF_COLOR_CONTEXT)
	    facet_color = &ctx->getSurfFrontColor();
        else if ((cs == XGL_SURF_COLOR_FACET || 
		  cs == XGL_SURF_COLOR_VERTEX_ILLUM_DEP) && 
		  fl && (fl->facet_type & XGL_F__CLR))
	    facet_color = (Xgl_color*) fl->color_ptr.base_ptr;
        else if (pl->pt_type & XGL__CLR)
	    facet_color = (Xgl_color*) pl->color_ptr.base_ptr;
        else
	    facet_color = &ctx->getSurfFrontColor();

        renderGeneralPolygon(npl, pl, facet_color, do_retained);
    }

    // handle edges if edge is on
    if(ctx->getSurfEdgeFlag()) {
        ctx->assignCurStrokeAsEdge();
	pd->setProcessFlags(XGLI_CLOSE_FLAG);
	itfMgr->li2MultiPolyline(pd, FALSE, do_retained);
	pd->unsetProcessFlags(XGLI_CLOSE_FLAG);
    }
    return(1);
}
