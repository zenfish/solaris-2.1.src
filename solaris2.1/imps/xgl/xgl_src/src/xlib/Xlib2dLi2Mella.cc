/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)Xlib2dLi2Mella.cc 1.23 92/10/23 SMI"

#define XLIB_2D_SURF_SETUP

#include <math.h>
#include <malloc.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include "xgli/ConicData2d.h"
#include "DpCtx2dXlib.h"
#include "XlibMacro.h"
#include "XlibGroupChanges.h"

#define RAD2DEG (180. / M_PI)
//
//  Xlib LI2 MultiEllipticalArc function:
//  1. Handle attribute changes and update the GC
//  2. Draw the elliptic arcs
//

int XglDpCtx2dXlib::li2MultiEllipticalArc(XglConicData2d* cd)
{
    TRACE("XglXlibCtx2d::li2MultiEllipticalArc");

    XglConicList2d*     conic_list;
    Xgl_sgn32           num_arcs;       // number of arcs
    Xgl_pt_flag_f2d*    center;
    Xgl_usgn32*         major_axis;
    Xgl_usgn32*         minor_axis;
    float*              start_angle;
    float*              stop_angle;
    float*              rot_angle;
    Xgl_pt_f2d*         start_point;
    Xgl_pt_f2d*         stop_point;
    Xgl_usgn32          center_step, major_axis_step, minor_axis_step,
                        start_angle_step, stop_angle_step, rot_angle_step,
                        start_point_step, stop_point_step;
    Xgli_pointer*       ptr;
    Xgl_color           surf_color = ctx->getSurfFrontColor();
    Xgl_color           bg_color;
    Xgl_arc_fill_style  arc_fill_style = ctx->getArcFillStyle();
    Xgl_surf_fill_style surf_fill_style = ctx->getSurfFrontFillStyle();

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
    num_arcs = (int )(conic_list->getNumConics());
     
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

    ptr = conic_list->getStartAnglePtr();
    start_angle = (float *)ptr->base_ptr;
    start_angle_step = ptr->step_size;
 
    ptr = conic_list->getStopAnglePtr();
    stop_angle = (float *)ptr->base_ptr;
    stop_angle_step = ptr->step_size;
 
    ptr = conic_list->getRotAnglePtr();
    rot_angle = (float *)ptr->base_ptr;
    rot_angle_step = ptr->step_size;

    ptr = conic_list->getStartPointPtr();
    start_point = (Xgl_pt_f2d *)ptr->base_ptr;
    start_point_step = ptr->step_size;
 
    ptr = conic_list->getStopPointPtr();
    stop_point = (Xgl_pt_f2d *)ptr->base_ptr;
    stop_point_step = ptr->step_size;
 
    HANDLE_GENERAL_GROUP(changeBits)
 
    GET_EDGE_ATTRIBUTES

    switch(arc_fill_style) {
    case XGL_ARC_SECTOR:
    case XGL_ARC_CHORD:
        {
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
                    int narcs = (int )((num_arcs < xNArcs) ? num_arcs : xNArcs);

                    SET_X_FOREGROUND(surf_color)

                    SET_X_ARC_MODE(arc_fill_style)

                    if (edge_flag)
                        SET_X_LINE_ATTRIBUTES(edge_width, edge_style, edge_cap, edge_join)
                        while (num_arcs > 0) {
                            for (long j = 0; j < narcs; j++) {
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
                                {
                                    float temp;

                                    xArcs[j].angle1 = (short )(64 * RAD2DEG * (*start_angle));
                                    temp = *stop_angle - *start_angle;
                                    if (temp < 0.0)
                                        temp += 2.0 * M_PI;
                                    xArcs[j].angle2 = (short )(64 * RAD2DEG * temp);
                                }
                                if (edge_flag) {
                                    if (renderMode & XGL_RENDER_DRAW_BUFFER)
                                        XLIB_ELLARC_FILL_EDGE(xArcs[j], *pDrawBuf)
                                    if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                                        XLIB_ELLARC_FILL_EDGE(xArcs[j], *pDisplayBuf)
                                }
                                XLIB_ELLARC_PTRS_INCR
                            }
                            if (!edge_flag) {
                                if (renderMode & XGL_RENDER_DRAW_BUFFER)
                                    XFillArcs(display, *pDrawBuf, gc, xArcs, narcs);
                                if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                                    XFillArcs(display, *pDisplayBuf, gc, xArcs, narcs);
                            }
                            num_arcs -= (int)xNArcs;   
                            if (num_arcs < xNArcs) narcs = (int) num_arcs;
                        }
                        if (edge_flag)
                            RESTORE_X_LINE_ATTRIBUTES
                    }
                    break;
            case XGL_SURF_FILL_HOLLOW:  // draw arcs one by one in this case
                {
                    int             x, y, angle1, angle2;
                    unsigned int    width, height;
                    XPoint          xpts[3];

                    // Set line attrs. to width = 0, LineSolid, CapButt, & JoinMiter
                    XSetLineAttributes(display, gc, 0, LineSolid, CapButt, JoinMiter);

                    SET_X_FOREGROUND(surf_color)

                    if (edge_flag && edge_style == XGL_LINE_ALT_PATTERNED) {
                        SET_X_BACKGROUND(edge_altcolor)
                    }

                    for (long j = 0; j < num_arcs; j++) {
                        if (XGLI_EQUAL_ZERO(*rot_angle, XGLI_ANGULAR_TOLERANCE)) {
                            x = (int )(center->x - (*major_axis));
                            y = (int )(center->y - (*minor_axis));
                            width = (unsigned int )(2 * (*major_axis));
                            height = (unsigned int )(2 * (*minor_axis));
                        }
                        else {
                            x = (int )(center->x - (*minor_axis));
                            y = (int )(center->y - (*major_axis));
                            width = (unsigned int )(2 * (*minor_axis));
                            height = (unsigned int )(2 * (*major_axis));
                        }
                        {
                            float temp;

                            angle1 = (int )(64 * RAD2DEG * (*start_angle));
                            temp = *stop_angle - *start_angle;
                            if (temp < 0.0)
                                temp += 2.0 * M_PI;
                            angle2 = (int )(64 * RAD2DEG * temp);
                        }
                        if (renderMode & XGL_RENDER_DRAW_BUFFER)
                            XLIB_ELLARC_HOLLOW(x, y, width, height, angle1, angle2, *pDrawBuf)
                        if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                            XLIB_ELLARC_HOLLOW(x, y, width, height, angle1, angle2, *pDisplayBuf)
                        XLIB_ELLARC_PTRS_INCR
                    }
                    RESTORE_X_LINE_ATTRIBUTES
                }
                break;
            case XGL_SURF_FILL_EMPTY:
                if (edge_flag) {
                    int             x, y, angle1, angle2;
                    unsigned int    width, height;
                    XPoint          xpts[3];

                    SET_X_FOREGROUND(edge_color);
                    if (edge_style == XGL_LINE_ALT_PATTERNED)
                        SET_X_BACKGROUND(edge_altcolor)
                    SET_X_LINE_ATTRIBUTES(edge_width, edge_style, edge_cap, edge_join)
                    for (long j = 0; j < num_arcs; j++) {
                        if (center->flag) {
                            if (XGLI_EQUAL_ZERO(*rot_angle, XGLI_ANGULAR_TOLERANCE)) {
                                x = (int )(center->x - (*major_axis));
                                y = (int )(center->y - (*minor_axis));
                                width = (unsigned int )(2 * (*major_axis));
                                height = (unsigned int )(2 * (*minor_axis));
                            }
                            else {
                                x = (int )(center->x - (*minor_axis));
                                y = (int )(center->y - (*major_axis));
                                width = (unsigned int )(2 * (*minor_axis));
                                height = (unsigned int )(2 * (*major_axis));
                            }
                            {
                                float temp;

                                angle1 = (int )(64 * RAD2DEG * (*start_angle));
                                temp = *stop_angle - *start_angle;
                                if (temp < 0.0)
                                    temp += 2.0 * M_PI;
                                angle2 = (int )(64 * RAD2DEG * temp);
                            }

                            if (renderMode & XGL_RENDER_DRAW_BUFFER)
                                XLIB_ELLARC_EMPTY_EDGE(x, y, width, height, angle1, angle2, *pDrawBuf)
                            if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                                XLIB_ELLARC_EMPTY_EDGE(x, y, width, height, angle1, angle2, *pDisplayBuf)
                        }
                        XLIB_ELLARC_PTRS_INCR
                    }
                    RESTORE_X_LINE_ATTRIBUTES
                }
                break;
            default:
                break;
            }
        }
        break;
    case XGL_ARC_OPEN:
        {
            const XglStrokeGroup*   curr_stroke = ctx->getCurrentStroke();
            Xgl_color               line_color = curr_stroke->getColor();
            Xgl_color               line_alt_color = curr_stroke->getAltColor();
            Xgl_line_style          line_style = curr_stroke->getStyle();

            if (udTable.updateTableChanged())
                handleMplineChanges(curr_stroke, udTable);
 
            int     narcs = (int )((num_arcs < xNArcs) ? num_arcs : xNArcs);
            SET_X_FOREGROUND(line_color)
            if (line_style == XGL_LINE_ALT_PATTERNED)
                    SET_X_BACKGROUND(line_alt_color)
                while (num_arcs > 0) {
                    for (long j = 0; j < narcs; j++) {
                        if (XGLI_EQUAL_ZERO(*rot_angle, XGLI_ANGULAR_TOLERANCE)) {
                            xArcs[j].x = (short )(center->x - (*major_axis));
                            xArcs[j].y = (short )(center->y - (*minor_axis));
                            xArcs[j].width = (unsigned short )(2 * (*major_axis));
                            xArcs[j].height = (unsigned short )(2 * (*minor_axis));
                        }
                        else {
                            xArcs[j].x = (short )(center->x - (*minor_axis));
                            xArcs[j].y = (short )(center->y - (*major_axis));
                            xArcs[j].width = (unsigned short )(2 * (*minor_axis));
                            xArcs[j].height = (unsigned short )(2 * (*major_axis));
                        }
                        {
                            float temp;

                            xArcs[j].angle1 = (short )(64 * RAD2DEG * (*start_angle));
                            temp = *stop_angle - *start_angle;
                            if (temp < 0.0)
                                temp += 2.0 * M_PI;
                            xArcs[j].angle2 = (short )(64 * RAD2DEG * temp);
                        }
                        XLIB_ELLARC_PTRS_INCR
                    }
                    if (renderMode & XGL_RENDER_DRAW_BUFFER)
                        XDrawArcs(display, *pDrawBuf, gc, xArcs, narcs);
                    if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                        XDrawArcs(display, *pDisplayBuf, gc, xArcs, narcs);
                    num_arcs -= (int)xNArcs;
                    if (num_arcs < xNArcs)
                        narcs = (int) num_arcs;
                }
                restoreMplineChanges();
        }
        break;
    }

    if (ctx->getDeferralMode() == XGL_DEFER_ASAP)
        XFlush(display);

    return 1;   //successful
}
