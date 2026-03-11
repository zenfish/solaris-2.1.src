/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident   "@(#)Xlib3dLi2Mdot.cc 1.7     92/10/23 SMI"

#include <malloc.h>
#include <X11/Xlib.h>
#include "xgli/PrimData.h"
#include "DpCtx3dXlib.h"
#include "DpCtxXlib.h"
#include "XlibGroupChanges.h"


//
//  Xlib LI2 MultiDot function:
//  1. Handle attribute changes and update the GC
//  2. Draw the dots
//

int XglDpCtx3dXlib::li2MultiDot(XglPrimData* pd)
{
    TRACE("XglXlibCtx3d::li2MultiDot");

    XglLevel*           level;
    Xgli_point_list*    pt_list;
    Xgl_usgn32          num_pl;      // number of point list
    int                 n_pts;

    Xgl_usgn32          changeBits;

    Xgl_render_mode renderMode = ctx->getRenderBuffer();
    if (renderMode == XGL_RENDER_NONE)
        return 1;
    if (*pDrawBuf == *pDisplayBuf)
        renderMode = XGL_RENDER_DRAW_BUFFER;

    // Fall back to swp if Z buffer used, or  Depth-cueing on
    if (ctx->getHlhsrMode() ||
        (ctx->getDepthCueMode() != XGL_DEPTH_CUE_OFF))
        return 0;
 
    // pd will never be NULL when it gets here
    level = pd->getCurrentLevelData();
    num_pl = level->getNumPointLists();
    pt_list = level->getPointLists();

    HANDLE_GENERAL_GROUP(changeBits)

    n_pts = 0;
    if (!(pt_list->pt_type & XGL__CLR)) {    //  use ctx marker color
        SET_X_FOREGROUND(ctx->getMarkerColor())
        for (int i = 0; i < num_pl; i++, pt_list++) {
            Xgl_usgn32  num_pts = pt_list->current_num_points;
            Xgl_pt_f3d* xglpts = (Xgl_pt_f3d* )pt_list->geom_ptr.base_ptr;
            Xgl_usgn32  pts_step = pt_list->geom_ptr.step_size;
            for (long j = 0; j < num_pts; j++) {
                xPts[n_pts].x = (short)xglpts->x;
                xPts[n_pts].y = (short)xglpts->y;
                n_pts++;
                XGLI_INCR(xglpts, Xgl_pt_f3d*, pts_step);
                if (n_pts >= xNPts) {
                    if (renderMode & XGL_RENDER_DRAW_BUFFER)
                        XDrawPoints(display, *pDrawBuf, gc, xPts, n_pts, CoordModeOrigin);
                    if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                        XDrawPoints(display, *pDisplayBuf, gc, xPts, n_pts, CoordModeOrigin);
                    n_pts = 0;
                }
            }   
        } 
    } else {                                // use vertex color 
    	for (int i = 0; i < num_pl; i++, pt_list++) {
        	Xgl_usgn32  num_pts = pt_list->current_num_points;
        	Xgl_pt_f3d *xglpts = (Xgl_pt_f3d *)pt_list->geom_ptr.base_ptr;
        	Xgl_usgn32  pts_step = pt_list->geom_ptr.step_size;
        	Xgl_color  *color = (Xgl_color *)pt_list->color_ptr.base_ptr;
        	Xgl_usgn32  color_step = pt_list->color_ptr.step_size;
        	SET_X_FOREGROUND(*color)
        	for (long j = 0; j < num_pts; j++) {
            	xPts[n_pts].x = (short)xglpts->x;
            	xPts[n_pts].y = (short)xglpts->y;
            	n_pts++;
            	if ((n_pts >= xNPts) ||
                	XGLI_COLOR_NOT_EQUAL(fgColor, *color, XGL_COLOR_RGB)) {
                	SET_X_FOREGROUND(*color)
                	if (n_pts > 0) {
                            if (renderMode & XGL_RENDER_DRAW_BUFFER)
                    	        XDrawPoints(display, *pDrawBuf, gc, xPts, n_pts, CoordModeOrigin);
                            if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                    	        XDrawPoints(display, *pDisplayBuf, gc, xPts, n_pts, CoordModeOrigin);
                        }
                	n_pts = 0;
            	}
            	color += color_step;
        	}
    	}
	}
    if (n_pts > 0) {
        if (renderMode & XGL_RENDER_DRAW_BUFFER)
            XDrawPoints(display, *pDrawBuf, gc, xPts, n_pts, CoordModeOrigin);
        if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
            XDrawPoints(display, *pDisplayBuf, gc, xPts, n_pts, CoordModeOrigin);
    }

    if (ctx->getDeferralMode() == XGL_DEFER_ASAP)
        XFlush(display);

    return 1;   // successful
}

