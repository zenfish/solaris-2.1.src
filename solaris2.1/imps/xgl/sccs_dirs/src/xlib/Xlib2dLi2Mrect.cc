/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)Xlib2dLi2Mrect.cc 1.16 92/10/23 SMI"

#define XLIB_2D_SURF_SETUP

#include <malloc.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include "xgli/RectData2d.h"
#include "DpCtx2dXlib.h"
#include "XlibMacro.h"
#include "XlibGroupChanges.h"


//
//  Xlib LI2 MultiRectangle function:
//  1. Handle attribute changes and update the GC
//  2. Draw the rectangles
//

int XglDpCtx2dXlib::li2MultiRect(XglRectData2d* rd)
{
    TRACE("XglXlibCtx2d::li2MultiRect");

    XglRectList2d*      rect_list;
    int                 num_rects;      // number of rectangles
    Xgl_rect_i2d*       corners;
    int                 corners_step;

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

    // rd will never be NULL when it gets here
    rect_list = rd->getCurrentLevelData();
    num_rects = (int )(rect_list->getNumRects());

    int nrects = (int)((num_rects < xNRects) ? num_rects : xNRects);

    XlibSurfAttr*       p_new_surf;

    frontSurf.surfChangedBits = udTable.getSurfFrontGroup();
    p_new_surf = &frontSurf;

    corners = (Xgl_rect_i2d *)(rect_list->cornerPoints.base_ptr);
    corners_step = (int)rect_list->cornerPoints.step_size;

    if (surf_fill_style != XGL_SURF_FILL_SOLID) {
        // TODO set fill pattern
        if (surf_fill_style == XGL_SURF_FILL_OPAQUE_STIPPLE)
            bg_color = ctx->getBackgroundColor();
    }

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
 
            while (num_rects > 0) {
                for (long j = 0; j < nrects; j++) {
                    xRects[j].x = (short)(corners->corner_min.x);
                    xRects[j].y = (short)(corners->corner_min.y);
                    xRects[j].width = (unsigned short )(corners->corner_max.x -corners->corner_min.x);
                    xRects[j].height = (unsigned short )(corners->corner_max.y -corners->corner_min.y);
                    if (edge_flag) {
                        if (renderMode & XGL_RENDER_DRAW_BUFFER)
                            XFillRectangle(display, *pDrawBuf, gc,
                                (int)xRects[j].x, (int)xRects[j].y,
                                (unsigned int)xRects[j].width, (unsigned int)xRects[j].height);
                        if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                            XFillRectangle(display, *pDisplayBuf, gc,
                                (int)xRects[j].x, (int)xRects[j].y,
                                (unsigned int)xRects[j].width, (unsigned int)xRects[j].height);
                        if (corners->corner_min.flag) {
                            SET_X_FOREGROUND(edge_color)
                            if (edge_style == XGL_LINE_ALT_PATTERNED)
                                SET_X_BACKGROUND(edge_altcolor)
                            if (renderMode & XGL_RENDER_DRAW_BUFFER)
                                XDrawRectangle(display, *pDrawBuf, gc,
                                    (int)xRects[j].x, (int)xRects[j].y,
                                    (unsigned int)xRects[j].width, (unsigned int)xRects[j].height);
                            if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                                XDrawRectangle(display, *pDisplayBuf, gc,
                                    (int)xRects[j].x, (int)xRects[j].y,
                                    (unsigned int)xRects[j].width, (unsigned int)xRects[j].height);
                            SET_X_FOREGROUND(surf_color)
                            if ((surf_fill_style == XGL_SURF_FILL_OPAQUE_STIPPLE) &&
                                (edge_style == XGL_LINE_ALT_PATTERNED))
                                SET_X_BACKGROUND(bg_color)
                        }
                    }
                    corners = (Xgl_rect_i2d *)((char *)corners + corners_step);
                }
                if (!edge_flag) {
                    if (renderMode & XGL_RENDER_DRAW_BUFFER)
                        XFillRectangles(display, *pDrawBuf, gc, xRects, nrects);
                    if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                        XFillRectangles(display, *pDisplayBuf, gc, xRects, nrects);
                }
                num_rects -= (int)xNRects;       
                if (num_rects < xNRects) nrects = num_rects;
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
            while (num_rects > 0) {
                for (long j = 0; j < nrects; j++) {
                    xRects[j].x = (short)(corners->corner_min.x);
                    xRects[j].y = (short)(corners->corner_min.y);
                    xRects[j].width = (unsigned short )(corners->corner_max.x -corners->corner_min.x);
                    xRects[j].height = (unsigned short )(corners->corner_max.y -corners->corner_min.y);
                    if (edge_flag) {
                        if (renderMode & XGL_RENDER_DRAW_BUFFER)
                            XDrawRectangle(display, *pDrawBuf, gc,
                                (int)xRects[j].x, (int)xRects[j].y,
                                (unsigned int)xRects[j].width, (unsigned int)xRects[j].height);
                        if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                            XDrawRectangle(display, *pDisplayBuf, gc,
                                (int)xRects[j].x, (int)xRects[j].y,
                                (unsigned int)xRects[j].width, (unsigned int)xRects[j].height);
                        if (corners->corner_min.flag) {
                             SET_X_LINE_ATTRIBUTES(edge_width, edge_style, edge_cap, edge_join)
                            SET_X_FOREGROUND(edge_color)

                            if (renderMode & XGL_RENDER_DRAW_BUFFER)
                                XDrawRectangle(display, *pDrawBuf, gc,
                                    (int)xRects[j].x, (int)xRects[j].y,
                                    (unsigned int)xRects[j].width, (unsigned int)xRects[j].height);
                            if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                                XDrawRectangle(display, *pDisplayBuf, gc,
                                    (int)xRects[j].x, (int)xRects[j].y,
                                    (unsigned int)xRects[j].width, (unsigned int)xRects[j].height);
                            XSetLineAttributes(display, gc, 0, LineSolid, CapButt, JoinMiter);
                        }
                    }
                    corners = (Xgl_rect_i2d *)((char *)corners + corners_step);
                }
                if (!edge_flag) {
                    if (renderMode & XGL_RENDER_DRAW_BUFFER)
                        XDrawRectangles(display, *pDrawBuf, gc, xRects, nrects);
                    if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                        XDrawRectangles(display, *pDisplayBuf, gc, xRects, nrects);
                }
                num_rects -= (int)xNRects;
                if (num_rects < xNRects) nrects = num_rects;
            }
            RESTORE_X_LINE_ATTRIBUTES
        }
        break;
    case XGL_SURF_FILL_EMPTY:
        if (edge_flag) {
            int             x, y;
            unsigned int    width, height;

            SET_X_LINE_ATTRIBUTES(edge_width, edge_style, edge_cap, edge_join)

            SET_X_FOREGROUND(edge_color)
            if (edge_style == XGL_LINE_ALT_PATTERNED)
                SET_X_BACKGROUND(edge_altcolor)
            for (long j = 0; j < num_rects; j++) {
                if (corners->corner_min.flag) {
                    x = (short)(corners->corner_min.x);
                    y = (short)(corners->corner_min.y);
                    width = (unsigned short )(corners->corner_max.x -corners->corner_min.x);
                    height = (unsigned short )(corners->corner_max.y -corners->corner_min.y);
                    if (renderMode & XGL_RENDER_DRAW_BUFFER)
                        XDrawRectangle(display, *pDrawBuf, gc, x, y, width, height);
                    if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                        XDrawRectangle(display, *pDisplayBuf, gc, x, y, width, height);
                }
                corners = (Xgl_rect_i2d *)((char *)corners + corners_step);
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

