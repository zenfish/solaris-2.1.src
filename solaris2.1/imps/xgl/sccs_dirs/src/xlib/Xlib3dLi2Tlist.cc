/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)Xlib3dLi2Tlist.cc 1.14 92/10/23 SMI"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include "xgli/utils.h"
#include "xgli/PrimData.h"
#include "DpCtx3dXlib.h"
#include "XlibGroupChanges.h"


//
//  Xlib LI2 TriangleList function:
//  
//  Note: Assume that LI2 triangle list consists of either all triangle strips
//        or triangle stars.  There is no mixed case.  If the list consists
//        of all triangle strips, it calls li2TriangleStrip.  The triangles are
//        all front facing or all back facing.
//
// Assume more than 4 points (include hollow & edges) are allocated for xPts
// so that it's not necessary to alloacte/deallocate xpts.
//

int XglDpCtx3dXlib::li2TriangleList(XglPrimData* pd)
{
    TRACE("XglDpCtx3dXlib::li2TriangleList");

    XglLevel*           level;
    Xgli_point_list*    ipt_lists;
    Xgl_color           fg_color;
    Xgl_color           bg_color;

    Xgl_boolean         pt_has_flag = FALSE;
    int                 flagMask, prevFlagMask;
    Xgl_usgn32*         pt_flag = NULL;
    Xgl_usgn32          flag_step_size;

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

    // pd will never be NULL when it gets here
    level = pd->getCurrentLevelData();

    // Punt to software for independent triangles
    if (level->getRenderFlags() & XGLI_RENDER_FLAG_TRI_RESTART) {
        return 0;
    }
    // call li2TriangleStrip if it's a triangle strip
    if (level->getRenderFlags() & XGLI_RENDER_FLAG_TRI_STRIP) {
        return (li2TriangleStrip(pd));
    }

    ipt_lists = level->getPointLists();

    // Fall back to swp if:
    // ~~~~~~~~~~~~~~~~~~~
 
    // 3D specific:
    //    Z buffer used or Depth Cueing on
    if (ctx->getHlhsrMode() ||
        (ctx->getDepthCueMode() != XGL_DEPTH_CUE_OFF)) 
        return 0;

    XlibSurfAttr*       p_new_surf;

    // determine front face or back face
    if (((Xgli_surf_attr_3d*)level->getFaceAttrs())->front) { // front face
        frontSurf.surfChangedBits = udTable.getSurfFrontGroup();
        p_new_surf = &frontSurf;
    }
    else {
        backSurf.surfChangedBits = udTable.getSurfBackGroup();
        p_new_surf = &backSurf;
    }
 
    if ((p_new_surf->faceAttr->fill_style != XGL_SURF_FILL_EMPTY)
        && (!p_new_surf->selectColor(ctx, level)))
        return 0;       // can't handle illum/interp at vertices

    // assume more than 4 points (for hollow) are allocated for xPts
    XPoint*             xpts = xPts;

    // get geom data
    Xgl_pt_f3d* xglpts = (Xgl_pt_f3d*)ipt_lists->geom_ptr.base_ptr;
    Xgl_usgn32 geom_step = ipt_lists->geom_ptr.step_size;
 
    HANDLE_GENERAL_GROUP(changeBits);

     if (ipt_lists->pt_type & XGL__FLG) {
        pt_has_flag = TRUE;
        flagMask = XGL_DRAW_EDGE | XGL_EDGE_IS_INTERNAL;
        prevFlagMask = XGL_DRAW_PREV_EDGE | XGL_PREV_EDGE_IS_INTERNAL;
        pt_flag = (Xgl_usgn32 *)ipt_lists->flag_ptr.base_ptr;
        flag_step_size = ipt_lists->flag_ptr.step_size;
    }
 
    GET_EDGE_ATTRIBUTES

    SET_X_FILL_STYLE(p_new_surf->faceAttr->fill_style)   // Set to FillSolid
                                                         // for Hollow

    switch (p_new_surf->faceAttr->fill_style) {
    case XGL_SURF_FILL_OPAQUE_STIPPLE:
        bg_color = ctx->getBackgroundColor();
        SET_X_BACKGROUND(bg_color);
        // no break;
 
    case XGL_SURF_FILL_STIPPLE:
        XLIB_STIPPLE_SETUP(p_new_surf);
        SET_X_STIPPLE(p_new_surf);
        goto fill_processing;
 
    case XGL_SURF_FILL_PATTERN:
        XLIB_TILE_SETUP(p_new_surf);
        SET_X_TILE(p_new_surf);
        goto fill_processing;
 
    case XGL_SURF_FILL_SOLID:
        {
fill_processing:

            if (edge_flag)
                SET_X_LINE_ATTRIBUTES(edge_width, edge_style, edge_cap, edge_join)
                // TODO - set edge pattern

            switch (p_new_surf->useColor) {
            case XLIB_CTX:      // set foreground color once
                {
                    fg_color = p_new_surf->faceAttr->color;

                    // draw first triangle
                    SET_X_FOREGROUND(fg_color)
                    xpts[0].x = (short)xglpts->x;
                    xpts[0].y = (short)xglpts->y;
                    XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
                    xpts[1].x = (short)xglpts->x; 
                    xpts[1].y = (short)xglpts->y;
                    XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
                    xpts[2].x = (short)xglpts->x; 
                    xpts[2].y = (short)xglpts->y;
                    if (pt_has_flag)
                        XGLI_INCR(pt_flag, Xgl_usgn32*, flag_step_size);
                    if (renderMode & XGL_RENDER_DRAW_BUFFER)
                        XLIB_FILL_FIRST_TRIANGLE_STAR(xpts, p_new_surf->faceAttr->fill_style, pt_flag, *pDrawBuf)
                    if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                        XLIB_FILL_FIRST_TRIANGLE_STAR(xpts, p_new_surf->faceAttr->fill_style, pt_flag, *pDisplayBuf)

                    // draw the rest of the triangles
                    for (long i = 2; i < ipt_lists->current_num_points - 1; i++) {
                        SET_X_FOREGROUND(fg_color)
                        xpts[1].x = xpts[2].x;
                        xpts[1].y = xpts[2].y;
                        XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
                        xpts[2].x = (short)xglpts->x;
                        xpts[2].y = (short)xglpts->y;
                        if (pt_has_flag)
                            XGLI_INCR(pt_flag, Xgl_usgn32*, flag_step_size);
                        if (renderMode & XGL_RENDER_DRAW_BUFFER)
                            XLIB_FILL_TRIANGLE_STAR(xpts, p_new_surf->faceAttr->fill_style, pt_flag, *pDrawBuf)
                    if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                        XLIB_FILL_TRIANGLE_STAR(xpts, p_new_surf->faceAttr->fill_style, pt_flag, *pDisplayBuf)
                    }
                }
                break;

            case XLIB_FACET:    // set color facet by facet
                {
                    Xgl_color* p_facet_color = (Xgl_color*)(level->getFacetList()->color_ptr.base_ptr);
                    Xgl_usgn32 facet_color_step = level->getFacetList()->color_ptr.step_size;
                    // draw first triangle
                    fg_color = *p_facet_color;
                    SET_X_FOREGROUND(fg_color);
                    xpts[0].x = (short)xglpts->x;
                    xpts[0].y = (short)xglpts->y;
                    XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
                    xpts[1].x = (short)xglpts->x; 
                    xpts[1].y = (short)xglpts->y;
                    XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
                    xpts[2].x = (short)xglpts->x; 
                    xpts[2].y = (short)xglpts->y;
                    if (pt_has_flag)
                        XGLI_INCR(pt_flag, Xgl_usgn32*, flag_step_size);
                    if (renderMode & XGL_RENDER_DRAW_BUFFER)
                        XLIB_FILL_FIRST_TRIANGLE_STAR(xpts, p_new_surf->faceAttr->fill_style, pt_flag, *pDrawBuf)
                    if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                        XLIB_FILL_FIRST_TRIANGLE_STAR(xpts, p_new_surf->faceAttr->fill_style, pt_flag, *pDisplayBuf)

                    // process the rest of the triangles
                    for (long i = 2; i < ipt_lists->current_num_points - 1; i++) {
                        XGLI_INCR(p_facet_color, Xgl_color*, facet_color_step);
                        fg_color = *p_facet_color;
                        SET_X_FOREGROUND(fg_color);
                        xpts[1].x = xpts[2].x;
                        xpts[1].y = xpts[2].y;
                        XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
                        xpts[2].x = (short)xglpts->x;
                        xpts[2].y = (short)xglpts->y;
                        if (pt_has_flag)
                            XGLI_INCR(pt_flag, Xgl_usgn32*, flag_step_size);

                        if (renderMode & XGL_RENDER_DRAW_BUFFER)
                            XLIB_FILL_TRIANGLE_STAR(xpts, p_new_surf->faceAttr->fill_style, pt_flag, *pDrawBuf)
                        if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                            XLIB_FILL_TRIANGLE_STAR(xpts, p_new_surf->faceAttr->fill_style, pt_flag, *pDisplayBuf)
                    }
                }
                break;

            case XLIB_1ST_VERTEX:   // use color of first vertex
                {
                    Xgl_color* p_vertex_color = (Xgl_color*)ipt_lists->color_ptr.base_ptr;
                    // draw first triangle
                    fg_color = *p_vertex_color;
                    SET_X_FOREGROUND(fg_color);
                    xpts[0].x = (short)xglpts->x;
                    xpts[0].y = (short)xglpts->y;
                    XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
                    xpts[1].x = (short)xglpts->x; 
                    xpts[1].y = (short)xglpts->y;
                    XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
                    xpts[2].x = (short)xglpts->x; 
                    xpts[2].y = (short)xglpts->y;
                    if (pt_has_flag)
                        XGLI_INCR(pt_flag, Xgl_usgn32*, flag_step_size);

                    if (renderMode & XGL_RENDER_DRAW_BUFFER)
                        XLIB_FILL_FIRST_TRIANGLE_STAR(xpts, p_new_surf->faceAttr->fill_style, pt_flag, *pDrawBuf)
                    if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                        XLIB_FILL_FIRST_TRIANGLE_STAR(xpts, p_new_surf->faceAttr->fill_style, pt_flag, *pDisplayBuf)

                    // process the triangles
                    for (long i = 2; i < ipt_lists->current_num_points - 1; i++) {
                        xpts[1].x = xpts[2].x;
                        xpts[1].y = xpts[2].y;
                        XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
                        xpts[2].x = (short)xglpts->x;
                        xpts[2].y = (short)xglpts->y;
                        if (pt_has_flag)
                            XGLI_INCR(pt_flag, Xgl_usgn32*, flag_step_size);

                        if (renderMode & XGL_RENDER_DRAW_BUFFER)
                            XLIB_FILL_TRIANGLE_STAR(xpts, p_new_surf->faceAttr->fill_style, pt_flag, *pDrawBuf)
                        if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                            XLIB_FILL_TRIANGLE_STAR(xpts, p_new_surf->faceAttr->fill_style, pt_flag, *pDisplayBuf)

                    }
                }
                break;
            }
            if (edge_flag)
                RESTORE_X_LINE_ATTRIBUTES
        }
        break;      // End fill_processing
 
    case XGL_SURF_FILL_HOLLOW:
        {
            // Set line attrs. to width = 0, LineSolid, CapButt, & JoinMiter
            XSetLineAttributes(display, gc, 0, LineSolid, CapButt, JoinMiter);
 
            switch (p_new_surf->useColor) {
            case XLIB_CTX:      // set foreground color once
                {
                    fg_color = p_new_surf->faceAttr->color;

                    // draw the first triangle
                    SET_X_FOREGROUND(fg_color)
                    xpts[0].x = (short)xglpts->x;
                    xpts[0].y = (short)xglpts->y;
                    XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
                    xpts[1].x = (short)xglpts->x;
                    xpts[1].y = (short)xglpts->y;
                    XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
                    xpts[2].x = (short)xglpts->x;
                    xpts[2].y = (short)xglpts->y;
                    if (pt_has_flag)
                        XGLI_INCR(pt_flag, Xgl_usgn32*, flag_step_size);

                    if (renderMode & XGL_RENDER_DRAW_BUFFER)
                        XLIB_HOLLOW_FIRST_TRIANGLE_STAR(xpts, pt_flag, *pDrawBuf)
                    if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                        XLIB_HOLLOW_FIRST_TRIANGLE_STAR(xpts, pt_flag, *pDisplayBuf)
                    // draw the rest of the triangles
                    for (long i = 2; i < ipt_lists->current_num_points - 1; i++) {
                        xpts[1].x = xpts[2].x;
                        xpts[1].y = xpts[2].y;
                        XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
                        xpts[2].x = (short)xglpts->x;
                        xpts[2].y = (short)xglpts->y;
                        if (pt_has_flag)
                            XGLI_INCR(pt_flag, Xgl_usgn32*, flag_step_size);

                        if (renderMode & XGL_RENDER_DRAW_BUFFER)
                            XLIB_HOLLOW_TRIANGLE_STAR(xglpts, xpts, *pDrawBuf)
                        if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                            XLIB_HOLLOW_TRIANGLE_STAR(xglpts, xpts, *pDisplayBuf)
                    }
                }
                break;

            case XLIB_FACET:    // set color facet by facet
                {
                    Xgl_color* p_facet_color = (Xgl_color*)(level->getFacetList()->color_ptr.base_ptr);
                    Xgl_usgn32 facet_color_step = level->getFacetList()->color_ptr.step_size;
                    // draw the first triangle
                    fg_color = *p_facet_color;
                    SET_X_FOREGROUND(fg_color)
                    xpts[0].x = (short)xglpts->x;
                    xpts[0].y = (short)xglpts->y;
                    XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
                    xpts[1].x = (short)xglpts->x;
                    xpts[1].y = (short)xglpts->y;
                    XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
                    xpts[2].x = (short)xglpts->x;
                    xpts[2].y = (short)xglpts->y;
                    if (pt_has_flag)
                        XGLI_INCR(pt_flag, Xgl_usgn32*, flag_step_size);

                    if (renderMode & XGL_RENDER_DRAW_BUFFER)
                        XLIB_HOLLOW_FIRST_TRIANGLE_STAR(xpts, pt_flag, *pDrawBuf)
                    if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                        XLIB_HOLLOW_FIRST_TRIANGLE_STAR(xpts, pt_flag, *pDisplayBuf)

                    // draw the rest of the triangles
                    for (long i = 2; i < ipt_lists->current_num_points - 1; i++) {
                        XGLI_INCR(p_facet_color, Xgl_color*, facet_color_step);
                        fg_color = *p_facet_color;
                        SET_X_FOREGROUND(fg_color);
                        xpts[1].x = xpts[2].x;
                        xpts[1].y = xpts[2].y;
                        XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
                        xpts[2].x = (short)xglpts->x;
                        xpts[2].y = (short)xglpts->y;
                        if (pt_has_flag)
                            XGLI_INCR(pt_flag, Xgl_usgn32*, flag_step_size);

                        if (renderMode & XGL_RENDER_DRAW_BUFFER)
                            XLIB_HOLLOW_TRIANGLE_STAR(xglpts, xpts, *pDrawBuf)
                        if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                            XLIB_HOLLOW_TRIANGLE_STAR(xglpts, xpts, *pDisplayBuf)
                    }
                }
                break;
            case XLIB_1ST_VERTEX:   // use color of first vertex
                {
                    Xgl_color* p_vertex_color = (Xgl_color*)ipt_lists->color_ptr.base_ptr;
                    // draw the first triangle
                    fg_color = *p_vertex_color;
                    SET_X_FOREGROUND(fg_color)
                    xpts[0].x = (short)xglpts->x;
                    xpts[0].y = (short)xglpts->y;
                    XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
                    xpts[1].x = (short)xglpts->x;
                    xpts[1].y = (short)xglpts->y;
                    XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
                    xpts[2].x = (short)xglpts->x;
                    xpts[2].y = (short)xglpts->y;
                    if (pt_has_flag)
                        XGLI_INCR(pt_flag, Xgl_usgn32*, flag_step_size);

                    if (renderMode & XGL_RENDER_DRAW_BUFFER)
                        XLIB_HOLLOW_FIRST_TRIANGLE_STAR(xpts, pt_flag, *pDrawBuf)
                    if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                        XLIB_HOLLOW_FIRST_TRIANGLE_STAR(xpts, pt_flag, *pDisplayBuf)

                    // draw the rest of the triangles
                    for (long i = 2; i < ipt_lists->current_num_points - 1; i++) {
                        xpts[1].x = xpts[2].x;
                        xpts[1].y = xpts[2].y;
                        XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
                        xpts[2].x = (short)xglpts->x;
                        xpts[2].y = (short)xglpts->y;
                        if (pt_has_flag)
                            XGLI_INCR(pt_flag, Xgl_usgn32*, flag_step_size);

                        if (renderMode & XGL_RENDER_DRAW_BUFFER)
                            XLIB_HOLLOW_TRIANGLE_STAR(xglpts, xpts, *pDrawBuf)
                        if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                            XLIB_HOLLOW_TRIANGLE_STAR(xglpts, xpts, *pDisplayBuf)
                    }
                }
                break;
            }
            RESTORE_X_LINE_ATTRIBUTES
        }
        break;
 
    case XGL_SURF_FILL_EMPTY:
        if (edge_flag) {
            SET_X_LINE_ATTRIBUTES(edge_width, edge_style, edge_cap, edge_join)
            // TODO - set edge pattern
            SET_X_FOREGROUND(edge_color)
            if (edge_style == XGL_LINE_ALT_PATTERNED)
                SET_X_BACKGROUND(edge_altcolor)

            // draw the first triangle
            xpts[0].x = (short)xglpts->x;
            xpts[0].y = (short)xglpts->y;
            XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
            xpts[1].x = (short)xglpts->x;
            xpts[1].y = (short)xglpts->y;
            XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
            xpts[2].x = (short)xglpts->x;
            xpts[2].y = (short)xglpts->y;
            if (pt_has_flag)
                XGLI_INCR(pt_flag, Xgl_usgn32*, flag_step_size);

            if (renderMode & XGL_RENDER_DRAW_BUFFER)
                XLIB_HOLLOW_FIRST_TRIANGLE_STAR(xpts, pt_flag, *pDrawBuf)
            if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                XLIB_HOLLOW_FIRST_TRIANGLE_STAR(xpts, pt_flag, *pDisplayBuf)

            // draw the rest of the triangles
            for (long i = 2; i < ipt_lists->current_num_points - 1; i++) {
                xpts[1].x = xpts[2].x;
                xpts[1].y = xpts[2].y;
                XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
                xpts[2].x = (short)xglpts->x;
                xpts[2].y = (short)xglpts->y;
                if (pt_has_flag)
                    XGLI_INCR(pt_flag, Xgl_usgn32*, flag_step_size);
 
                if (renderMode & XGL_RENDER_DRAW_BUFFER)
                    XLIB_TRIANGLE_STAR_EDGE(xglpts, xpts, *pDrawBuf)
                if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                    XLIB_TRIANGLE_STAR_EDGE(xglpts, xpts, *pDisplayBuf)
            }
            RESTORE_X_LINE_ATTRIBUTES
        }    
        break;

    default:
        break;
    }

    if (ctx->getDeferralMode() == XGL_DEFER_ASAP)
        XFlush(display);

    return 1;                   // successful!
}



