/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp2dClipPline.cc	1.7	92/10/23 SMI"

#include "xgli/utils.h"
#include "xgli/Context2d.h"
#include "xgli/ItfMgr2d.h"
#include "xgli/PrimData.h"
#include "xgli/ViewCache2d.h"
#include "xgli/Transform.h"
#include "SwpCtx2dDef.h"
#include "SwpUtils.h"

#define XGLI_CLIP_POINT_X(xx, yy, xb) {	\
    x = xb;		\
    t = (x - xx) / dx;	\
    y = yy + t*dy;	\
}

#define XGLI_CLIP_POINT_Y(xx, yy, yb) {	\
    y = yb;		\
    t = (y - yy) / dy;	\
    x = xx + t*dx;	\
}

#define XGLI_CLIP_POINT(cc, xx, yy) {	\
    if (cc & XGLI_CLIP_LEFT) {			\
	XGLI_CLIP_POINT_X(xx, yy, xmin);	\
        XGLI_CALCULATE_4BIT_CLIP_CODE(cc, x, y);	\
    } else if (cc & XGLI_CLIP_RIGHT) {		\
	XGLI_CLIP_POINT_X(xx, yy, xmax);	\
        XGLI_CALCULATE_4BIT_CLIP_CODE(cc, x, y);	\
    }						\
    if (cc & XGLI_CLIP_TOP) {			\
	XGLI_CLIP_POINT_Y(xx, yy, ymin);	\
        XGLI_CALCULATE_4BIT_CLIP_CODE(cc, x, y);	\
    } else if (cc & XGLI_CLIP_BOTTOM) {		\
	XGLI_CLIP_POINT_Y(xx, yy, ymax);	\
        XGLI_CALCULATE_4BIT_CLIP_CODE(cc, x, y);	\
    }						\
}


void XglSwpCtx2dDef::clipPline(
    Xgli_point_list*  ipl,
    Xgli_point_list*  opl)
{
    const Xgl_bounds_d2d& bounds = viewGrpItf->getVclipBoundsDc();
    Xgli_matrix_f3x3*  m;
    void*              geom_ptr = ipl->geom_ptr.base_ptr;
    Xgl_usgn32         step = ipl->geom_ptr.step_size;
    Xgl_pt_i2d*        dp;
    double             x1, y1;
    double             x2, y2;
    double             t;
    float              x,  y;
    float              m00, m01;
    float              m10, m11;		// mc-to-dc
    float              m20, m21;
    float              xmin, xmax;
    float              ymin, ymax;
    float              dx, dy;
    int                cc1, cc2;

    TRACE("xgli_swp_clip_pline_2d");

    //
    //  Load up the mc-to-dc xform
    //
    m = (Xgli_matrix_f3x3*) viewGrpItf->getMcToDc()->getMatrix();
    XGLI_LOAD_MC_TO_DC(m);

    //
    //  Set the clip bounds
    //
    xmin = bounds.xmin;
    xmax = bounds.xmax;
    ymin = bounds.ymin;
    ymax = bounds.ymax;
 
    dp = (Xgl_pt_i2d*) opl->geom_ptr.base_ptr;

    if (ipl->pt_type & XGL_FLT) {
        XGLI_TRANSFORM_MC2_TO_DC(((Xgl_pt_f2d*)geom_ptr), x1, y1);
    } else {
        XGLI_TRANSFORM_MC2_TO_DC(((Xgl_pt_i2d*)geom_ptr), x1, y1);
    }
    XGLI_CALCULATE_4BIT_CLIP_CODE(cc1, x1, y1);
    XGLI_INCR(geom_ptr, void*, step);

    if (ipl->pt_type & XGL_FLT) {
        XGLI_TRANSFORM_MC2_TO_DC(((Xgl_pt_f2d*)geom_ptr), x2, y2);
    } else {
        XGLI_TRANSFORM_MC2_TO_DC(((Xgl_pt_i2d*)geom_ptr), x2, y2);
    }
    XGLI_CALCULATE_4BIT_CLIP_CODE(cc2, x2, y2);

    dx = x2 - x1;
    dy = y2 - y1;

    if (cc1) {
	XGLI_CLIP_POINT(cc1, x1, y1);
	if (cc1 == 0) {
	    XGLI_SAVE_POINT(dp, x, y);
	} else {
	    opl->current_num_points = 0;
	    return;
	}
    } else {
	XGLI_SAVE_POINT(dp, x1, y1);
    }

    if (cc2) {
	XGLI_CLIP_POINT(cc2, x2, y2);
	XGLI_SAVE_POINT(dp, x, y);
    } else {
	XGLI_SAVE_POINT(dp, x2, y2);
    }

    opl->current_num_points = 2;
}
