/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp2dLi2Mrect.cc	1.11	92/10/23 SMI"

#include "xgli/utils.h"
#include "xgli/Context2d.h"
#include "xgli/ItfMgr2d.h"
#include "xgli/RectData2d.h"
#include "SwpCtx2dDef.h" 
#include "Swp2dLRend.h"

// TODO: Should get rid of XglRectData2d* (too complicated)
// and use Xgl_rect_list* instead
int XglSwpCtx2dDef::li2MultiRect(XglRectData2d* rd,
                                 Xgl_boolean    do_retained)
{
    XglRectList2d* rlist = rd->getCurrentLevelData();
    Xgl_usgn32 nrect = rlist->getNumRects();
    Xgli_pointer corner = rlist->cornerPoints;
    Xgl_rect_i2d* rectdata = (Xgl_rect_i2d*) corner.base_ptr;
    Xgl_rect_i2d* startrect = rectdata;
    Xgl_usgn32 step = corner.step_size;
    Xgl_surf_fill_style fstyle = ctx->getSurfFrontFillStyle();
    int i;

    if(fstyle == XGL_SURF_FILL_HOLLOW) {
    	XglPrimData pd;
	Xgl_pt_list* pl;
	Xgl_pt_i2d *pts;

	pl = (Xgl_pt_list*) new Xgl_pt_list[nrect];
	// create primdata and send it to LI2 multipolyline
	for(i = 0; i < nrect; i++)
        {
            pl[i].pt_type = XGL_PT_I2D;
	    pl[i].num_pts = 4;
	    pl[i].pts.i2d = pts = (Xgl_pt_i2d*) new Xgl_pt_i2d[4];
            pts[0].x = rectdata->corner_min.x;
            pts[0].y = rectdata->corner_min.y;
            pts[1].x = rectdata->corner_max.x;
            pts[1].y = rectdata->corner_min.y;
            pts[2].x = rectdata->corner_max.x;
            pts[2].y = rectdata->corner_max.y;
            pts[3].x = rectdata->corner_min.x;
            pts[3].y = rectdata->corner_max.y;
            XGLI_INCR(rectdata, Xgl_rect_i2d*, step);
	}
	pd.setApiData(nrect, NULL, NULL, NULL, pl, NULL);
	ctx->assignCurStrokeAsSurfFront();
	itfMgr->li2MultiPolyline(&pd, FALSE, do_retained);
	for(i = 0; i < nrect; i++)
	    delete pl[i].pts.i2d;
	delete pl;
    }
    else if(fstyle == XGL_SURF_FILL_EMPTY) {}
    else {
        Xgli_span_control_2d	span_control;
	Xgli_span_list_2d	spanlist;
	Xgli_span_2d*		sp;
	Xgl_usgn32		height, width, xorg, yorg;

        span_control.fill_style_info.fill_style = fstyle;
        if(fstyle != XGL_SURF_FILL_SOLID) { 
            span_control.fill_style_info.fill_raster = ctx->getSurfFrontFpat();
            span_control.fill_style_info.offset = ctx->getSurfFrontFpatPosition();
        } 
        itfMgr->li3SetSpanControl(span_control);

        const Xgl_color* intcolor = &ctx->getSurfFrontColor();
	for(i = 0; i < nrect; i++)
        {
            height = rectdata->corner_max.y - rectdata->corner_min.y;
            width = rectdata->corner_max.x - rectdata->corner_min.x;
            xorg = rectdata->corner_min.x;
            yorg = rectdata->corner_min.y;
            spanlist.spans  = sp = new Xgli_span_2d[height];
            while(height--)
            {
	        sp->y_start = yorg;
	        sp->x_start = xorg;
	        sp->num_x = width;
	        sp->x_delta = 1;
	        spanlist.num_spans++;
	        sp++;
                yorg++;
            }
	    itfMgr->li3MultiSpan(&spanlist, intcolor, do_retained);
            XGLI_INCR(rectdata, Xgl_rect_i2d*, step);
	}
        delete spanlist.spans;
    }

    if(ctx->getSurfEdgeFlag()) {
	// create PrimData and send it to LI2 multipolyline
    	XglPrimData pd;
	Xgl_pt_list* pl;
	Xgl_pt_i2d *pts;

        rectdata = startrect;
	i = 0;
	pl = (Xgl_pt_list*) new Xgl_pt_list[nrect];
        while(nrect--) {
	    if(rectdata->corner_min.flag) {
	        pl[i].num_pts = 4;
	        pl[i].pts.i2d = pts = (Xgl_pt_i2d*) new Xgl_pt_i2d[4];
		pl[i].pt_type = XGL_PT_I2D;
                pts[0].x = rectdata->corner_min.x;
                pts[0].y = rectdata->corner_min.y;
                pts[1].x = rectdata->corner_max.x;
                pts[1].y = rectdata->corner_min.y;
                pts[2].x = rectdata->corner_max.x;
                pts[2].y = rectdata->corner_max.y;
                pts[3].x = rectdata->corner_min.x;
                pts[3].y = rectdata->corner_max.y;
                XGLI_INCR(rectdata, Xgl_rect_i2d*, step);
	        i++;
	    }
	}
	pd.setApiData(i, NULL, NULL, NULL, pl, NULL);
	ctx->assignCurStrokeAsEdge();
	itfMgr->li2MultiPolyline(&pd, FALSE, do_retained);
	for(i = 0; i < nrect; i++)
	    delete pl[i].pts.i2d;
	delete pl;
    }

    return 1;
    // TODO: set proper flags(close flag and per vertex flags)
}

