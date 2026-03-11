/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)Xlib2dLi2Mell.cc 1.17 92/09/05 SMI"

#define XLIB_2D_SURF_SETUP

#include <math.h>
#include <malloc.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include "xgli/ConicData2d.h"
#include "xgli/utils.h"
#include "DpCtx2dXlib.h"
#include "XlibMacro.h"
#include "XlibGroupChanges.h"


//
//  Xlib LI2 MultiEllipse function:
//  1. Handle attribute changes and update the GC
//  2. Draw the ellipses
//

int XglDpCtx2dXlib::li2MultiEllipse(XglConicData2d* cd)
{
    TRACE("XglXlibCtx2d::li2MultiEllipse");

    XglConicList2d*     conic_list;
    int                 num_ells;       // number of ellipses
    Xgl_pt_flag_f2d*    center;
    Xgl_usgn32*         major_axis;
    Xgl_usgn32*         minor_axis;
    float*		rot_angle;
    Xgl_usgn32		center_step, major_axis_step, minor_axis_step, 
			rot_angle_step;
    Xgli_pointer*	ptr;
    Xgl_surf_fill_style surf_fill_style = ctx->getSurfFrontFillStyle();
    Xgl_color           surf_color = ctx->getSurfFrontColor();
    Xgl_color           bg_color;

    Xgl_boolean         edge_flag = ctx->getSurfEdgeFlag();
    Xgl_color           edge_color;
    Xgl_line_style      edge_style;
    float               edge_width;
    Xgl_line_cap        edge_cap;
    Xgl_line_join       edge_join;
    float               edge_miter_limit;
    XglLinePattern      *edge_pattern;
    Xgl_color           edge_altcolor;

    Xgl_usgn32          changeBits;

    Xgl_render_mode renderMode = ctx->getRenderBuffer();
    if (renderMode == XGL_RENDER_NONE)
        return 1;
    if (*pDrawBuf == *pDisplayBuf)
        renderMode = XGL_RENDER_DRAW_BUFFER;

    // cd will never be NULL when it gets here
    conic_list = cd->getCurrentLevelData();
    num_ells = (int )(conic_list->getNumConics());

    int nells = (int )((num_ells < xNArcs) ? num_ells : xNArcs);

    // Xlib can only handle ellipses with major axis aligned to a coord axis
    ptr = conic_list->getRotAnglePtr();
    if (!XGLI_EQUAL_ZERO(*(float*)(ptr->base_ptr), XGLI_ANGULAR_TOLERANCE) &&
	!XGLI_EQUAL_ZERO(XGLI_FABS(*(float*)(ptr->base_ptr)) - M_PI/2.0, 
			 XGLI_ANGULAR_TOLERANCE)) {
	return 0;
    }

    XlibSurfAttr*       p_new_surf;

    frontSurf.surfChangedBits = udTable.getSurfFrontGroup();
    p_new_surf = &frontSurf;

    ptr = conic_list->getCenterPtr();
    center = (Xgl_pt_flag_f2d *)ptr->base_ptr;
    center_step = ptr->step_size;
 
    ptr = conic_list->getMajorAxisPtr();
    major_axis = (Xgl_usgn32 *)ptr->base_ptr;
    major_axis_step = ptr->step_size;
 
    ptr = conic_list->getMinorAxisPtr();
    minor_axis = (Xgl_usgn32 *)ptr->base_ptr;
    minor_axis_step = ptr->step_size;

    ptr = conic_list->getRotAnglePtr();
    rot_angle = (float *)ptr->base_ptr;
    rot_angle_step = ptr->step_size;

    HANDLE_GENERAL_GROUP(changeBits)

    GET_EDGE_ATTRIBUTES

    SET_X_FILL_STYLE(surf_fill_style);   // This sets to FillSolid for HOLLOW

    switch(surf_fill_style) {
    case XGL_SURF_FILL_OPAQUE_STIPPLE:
        bg_color = ctx->getBackgroundColor();
        SET_X_BACKGROUND(bg_color)
        // no break;
 
    case XGL_SURF_FILL_STIPPLE:
        XLIB_STIPPLE_SETUP(p_new_surf)
        SET_X_STIPPLE(p_new_surf)
        goto fill_processing;
     
    case XGL_SURF_FILL_PATTERN:
        XLIB_TILE_SETUP(p_new_surf);
        SET_X_TILE(p_new_surf);
        goto fill_processing;
     
    case XGL_SURF_FILL_SOLID:
        {
fill_processing:
            SET_X_FOREGROUND(surf_color)
     
            if (edge_flag)
                SET_X_LINE_ATTRIBUTES(edge_width, edge_style, edge_cap, edge_join)
            while (num_ells >0) {
                for (long j = 0; j < nells; j++) {
		    if (XGLI_EQUAL_ZERO(*rot_angle, XGLI_ANGULAR_TOLERANCE)) {
			xArcs[j].x = (int)(center->x - (*major_axis));
			xArcs[j].y = (int)(center->y - (*minor_axis));
			xArcs[j].width = (unsigned short )(2 * (*major_axis));
			xArcs[j].height = (unsigned short )(2 * (*minor_axis));
		    }
		    else {
			xArcs[j].x = (int)(center->x - (*minor_axis));
			xArcs[j].y = (int)(center->y - (*major_axis));
			xArcs[j].width = (unsigned short )(2 * (*minor_axis));
			xArcs[j].height = (unsigned short )(2 * (*major_axis));
		    }
                    xArcs[j].angle1 = 0;     
                    xArcs[j].angle2 = 23040;        // = 360 * 64;
                    if (edge_flag) {
                        if (renderMode & XGL_RENDER_DRAW_BUFFER)
                            XLIB_ELL_FILL_EDGE(xArcs[j], *pDrawBuf);
                        if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                            XLIB_ELL_FILL_EDGE(xArcs[j], *pDisplayBuf);
                    }
                    XLIB_ELL_PTRS_INCR
                }
                if (!edge_flag) {
                    if (renderMode & XGL_RENDER_DRAW_BUFFER)
                        XFillArcs(display, *pDrawBuf, gc, xArcs, nells);
                    if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                        XFillArcs(display, *pDisplayBuf, gc, xArcs, nells);
                }
                num_ells -= (int)xNArcs;    
		if (num_ells < 1) break;   
                if (num_ells < xNArcs) nells = num_ells;
            }
            if (edge_flag)
                RESTORE_X_LINE_ATTRIBUTES
        }
        break;
    case XGL_SURF_FILL_HOLLOW:
        {
            // Set line attrs. to width = 0, LineSolid, CapButt, & JoinMiter
            XSetLineAttributes(display, gc, 0, LineSolid, CapButt, JoinMiter);

            SET_X_FOREGROUND(surf_color)

            if (edge_flag && edge_style == XGL_LINE_ALT_PATTERNED) {
                SET_X_BACKGROUND(edge_altcolor)
            }
            while (num_ells > 0) {
                for (long j = 0; j < nells; j++) {
		    if (XGLI_EQUAL_ZERO(*rot_angle, XGLI_ANGULAR_TOLERANCE)) {
			xArcs[j].x = (int)(center->x - (*major_axis));
			xArcs[j].y = (int)(center->y - (*minor_axis));
			xArcs[j].width = (unsigned short )(2 * (*major_axis));
			xArcs[j].height = (unsigned short )(2 * (*minor_axis));
		    }
		    else {
			xArcs[j].x = (int)(center->x - (*minor_axis));
			xArcs[j].y = (int)(center->y - (*major_axis));
			xArcs[j].width = (unsigned short )(2 * (*minor_axis));
			xArcs[j].height = (unsigned short )(2 * (*major_axis));
		    }
                    xArcs[j].angle1 = 0;
                    xArcs[j].angle2 = 23040;        // = 360 * 64;

                    if (edge_flag) {
                        if (renderMode & XGL_RENDER_DRAW_BUFFER)
                            XLIB_ELL_HOLLOW_EDGE(xArcs[j], *pDrawBuf);
                        if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                            XLIB_ELL_HOLLOW_EDGE(xArcs[j], *pDisplayBuf);
                    }
                    XLIB_ELL_PTRS_INCR
                }
                if (!edge_flag) {
                    if (renderMode & XGL_RENDER_DRAW_BUFFER)
                        XDrawArcs(display, *pDrawBuf, gc, xArcs, nells);
                    if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                        XDrawArcs(display, *pDisplayBuf, gc, xArcs, nells);
                }
                num_ells -= (int)xNArcs;
		if (num_ells < 1) break;   
                if (num_ells < xNArcs) nells = num_ells;
            }
            RESTORE_X_LINE_ATTRIBUTES
        break;
        }
    case XGL_SURF_FILL_EMPTY:
        if (edge_flag) {
            int     k;
            SET_X_FOREGROUND(edge_color)
            if (edge_style == XGL_LINE_ALT_PATTERNED)
            SET_X_BACKGROUND(edge_altcolor)
            SET_X_LINE_ATTRIBUTES(edge_width, edge_style, edge_cap, edge_join)
            if (edge_style == XGL_LINE_ALT_PATTERNED)
            SET_X_BACKGROUND(edge_altcolor)
            while (num_ells > 0) {
                k = 0;
                for (long j = 0; j < nells; j++) {
                    if (center->flag) {
		        if (XGLI_EQUAL_ZERO(*rot_angle, XGLI_ANGULAR_TOLERANCE)) {
                            xArcs[k].x = (int)(center->x - (*major_axis));
                            xArcs[k].y = (int)(center->y - (*minor_axis));
                            xArcs[k].width = (unsigned short )(2 * (*major_axis));
                            xArcs[k].height = (unsigned short )(2 * (*minor_axis));
		        } else {
			    xArcs[j].x = (int)(center->x - (*minor_axis));
			    xArcs[j].y = (int)(center->y - (*major_axis));
			    xArcs[j].width = (unsigned short )(2 * (*minor_axis));
			    xArcs[j].height = (unsigned short )(2 * (*major_axis));
		        }
                        xArcs[k].angle1 = 0;
                        xArcs[k].angle2 = 23040;
                        k++;
                    }
                    center = (Xgl_pt_flag_f2d *)((char *)center + center_step);
                    major_axis = (Xgl_usgn32 *)((char *)major_axis + major_axis_step);
                    minor_axis = (Xgl_usgn32 *)((char *)minor_axis + minor_axis_step);
                }
                if (k > 0) {
                    if (renderMode & XGL_RENDER_DRAW_BUFFER)
                        XDrawArcs(display, *pDrawBuf, gc, xArcs, nells);
                    if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                        XDrawArcs(display, *pDisplayBuf, gc, xArcs, nells);
                }
                num_ells -= (int)xNArcs;
		if (num_ells < 1) break;   
                if (num_ells < xNArcs) nells = num_ells;
            }
            RESTORE_X_LINE_ATTRIBUTES
        }
        break;
    default:
        break;
    }

    if (ctx->getDeferralMode() == XGL_DEFER_ASAP)
        XFlush(display);

    return 1;   // successful
}

