/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)Xlib2dLi2Msp.cc 1.18 92/10/23 SMI"

#define XLIB_2D_SURF_SETUP

#include <malloc.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include "xgli/PrimData.h"
#include "DpCtx2dXlib.h"
#include "XlibMacro.h"
#include "XlibGroupChanges.h"


//
//  Xlib LI2 MultiSimplePolygon function:
//  1. Handle attribute changes and update the GC
//  2. Draw the Simple Polygons
//

int XglDpCtx2dXlib::li2MultiSimplePolygon(XglPrimData* pd)
{
    TRACE("XglXlibCtx2d::li2MultiSimplePolygon");

    XglLevel*           level;
    Xgli_point_list*    pt_lists;
    Xgli_facet_list*    facet_lists;
    Xgl_usgn32          numpl;      // number of point list
    Xgl_color           fg_color;
    Xgl_color           bg_color;
    Xgl_sgn32           use_ctx_color = FALSE;

    Xgl_boolean         pt_has_flag = FALSE;
    int                 expFlag;
    int                 flagMask;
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
    numpl = level->getNumPointLists();
    pt_lists = level->getPointLists();
    facet_lists = level->getFacetList();

    XlibSurfAttr*       p_new_surf;
 
    frontSurf.surfChangedBits = udTable.getSurfFrontGroup();
    p_new_surf = &frontSurf;
 
    if ((ctx->getSurfFrontColorSelector() == XGL_SURF_COLOR_CONTEXT) ||
        !facet_lists || (facet_lists->facet_type != XGL_FACET_COLOR))
        use_ctx_color = TRUE;

    XPoint*     xpts = NULL;
    Xgl_boolean xpts_allocated = False;

    long        numpts; 
    GET_MAX_NUMPTS(numpts, numpl, pt_lists);

    numpts++;                           // for hollow polygon
    if (xNPts < numpts) {
        if (!(xpts = new XPoint[numpts])) {
            // TODO: error
            return 0;       // error
        }
        xpts_allocated = True;
    } else
        xpts = xPts;

    HANDLE_GENERAL_GROUP(changeBits)

    CHECK_POINT_HAS_FLAG(pt_lists)

    GET_EDGE_ATTRIBUTES

    Xgl_surf_fill_style surf_fill_style = ctx->getSurfFrontFillStyle();

    SET_X_FILL_STYLE(surf_fill_style); // This sets to FillSolid for HOLLOW

    switch (surf_fill_style) {
    case XGL_SURF_FILL_OPAQUE_STIPPLE:
        bg_color = ctx->getBackgroundColor();
        SET_X_BACKGROUND(bg_color)
        // no break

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
            SET_X_FILL_RULE(ctx->getSurfInteriorRule());

            if (use_ctx_color) {    // use contex color for fill color
                fg_color = ctx->getSurfFrontColor();

                for (long i = 0; i < numpl; i++, pt_lists++) {
                    Xgl_pt_i2d* xglpts = (Xgl_pt_i2d* )pt_lists->geom_ptr.base_ptr;
                    Xgl_usgn32  geom_step_size = pt_lists->geom_ptr.step_size;
                    Xgl_usgn32  num_points = pt_lists->current_num_points;

                    SETUP_FLAG_POINTER(pt_lists)

                    for (long j = 0; j < num_points; j++) {
                        xpts[j].x = (short)xglpts->x;
                        xpts[j].y = (short)xglpts->y;
                        XGLI_INCR(xglpts, Xgl_pt_i2d*, geom_step_size);
                    }
                    if (renderMode & XGL_RENDER_DRAW_BUFFER)
                        XLIB_FILL_POLYGON(xpts, num_points, surf_fill_style, pt_flag, Complex, *pDrawBuf)
                    if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                        XLIB_FILL_POLYGON(xpts, num_points, surf_fill_style, pt_flag, Complex, *pDisplayBuf)
                }
            } else {        // Set color facet by facet
                Xgl_color* facet_color = (Xgl_color *) facet_lists->color_ptr.base_ptr;
                Xgl_usgn32  facet_color_step = (Xgl_usgn32) facet_lists->color_ptr.step_size;
                for (long i = 0; i < numpl; i++, pt_lists++) {
                    Xgl_pt_i2d* xglpts = (Xgl_pt_i2d* )pt_lists->geom_ptr.base_ptr;
                    Xgl_usgn32  geom_step_size = pt_lists->geom_ptr.step_size;
                    Xgl_usgn32  num_points = pt_lists->current_num_points;

                    SETUP_FLAG_POINTER(pt_lists)

                    for (long j = 0; j < num_points; j++) {
                        xpts[j].x = (short)xglpts->x;
                        xpts[j].y = (short)xglpts->y;
                        XGLI_INCR(xglpts, Xgl_pt_i2d*, geom_step_size);
                    }
                    // set facet color
                    fg_color = *facet_color;
                    if (renderMode & XGL_RENDER_DRAW_BUFFER)
                        XLIB_FILL_POLYGON(xpts, num_points, surf_fill_style, pt_flag, Complex, *pDrawBuf)
                    if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                        XLIB_FILL_POLYGON(xpts, num_points, surf_fill_style, pt_flag, Complex, *pDisplayBuf)
                    XGLI_INCR(facet_color, Xgl_color*, facet_color_step);
                }
            }
        }
        break;
    case XGL_SURF_FILL_HOLLOW:
        {
            // Set line attrs. to width = 0, LineSolid, CapButt, & JoinMiter
            XSetLineAttributes(display, gc, 0, LineSolid, CapButt, JoinMiter);

            if (use_ctx_color) {
                fg_color = ctx->getSurfFrontColor();

                for (long i = 0; i < numpl; i++, pt_lists++) {
                    Xgl_pt_i2d* xglpts = (Xgl_pt_i2d* )pt_lists->geom_ptr.base_ptr;
                    Xgl_usgn32  geom_step_size = pt_lists->geom_ptr.step_size;
                    Xgl_usgn32  num_points = pt_lists->current_num_points;

                    SETUP_FLAG_POINTER(pt_lists)

                    for (long j = 0; j < num_points; j++) {
                        xpts[j].x = (short)xglpts->x;
                        xpts[j].y = (short)xglpts->y;
                        XGLI_INCR(xglpts, Xgl_pt_i2d*, geom_step_size);
                    }
                    xpts[num_points].x = xpts[0].x;
                    xpts[num_points].y = xpts[0].y;
   
                    if (renderMode & XGL_RENDER_DRAW_BUFFER)
                        XLIB_HOLLOW_POLYGON(xpts, num_points, pt_flag, *pDrawBuf)
                    if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                        XLIB_HOLLOW_POLYGON(xpts, num_points, pt_flag, *pDisplayBuf)
                }
            } else {        // Set color facet by facet
                Xgl_color* facet_color = (Xgl_color *) facet_lists->color_ptr.base_ptr;
                Xgl_usgn32  facet_color_step = (Xgl_usgn32) facet_lists->color_ptr.step_size;
                for (long i = 0; i < numpl; i++, pt_lists++) {
                    Xgl_pt_i2d* xglpts = (Xgl_pt_i2d* )pt_lists->geom_ptr.base_ptr;
                    Xgl_usgn32  geom_step_size = pt_lists->geom_ptr.step_size;
                    Xgl_usgn32  num_points = pt_lists->current_num_points;

                    SETUP_FLAG_POINTER(pt_lists)

                    for (long j = 0; j < num_points; j++) {
                        xpts[j].x = (short)xglpts->x;
                        xpts[j].y = (short)xglpts->y;
                        XGLI_INCR(xglpts, Xgl_pt_i2d*, geom_step_size);
                    }
                    xpts[num_points].x = xpts[0].x;
                    xpts[num_points].y = xpts[0].y;
   
                    fg_color = *facet_color;
                    if (renderMode & XGL_RENDER_DRAW_BUFFER)
                        XLIB_HOLLOW_POLYGON(xpts, num_points, pt_flag, *pDrawBuf)
                    if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                        XLIB_HOLLOW_POLYGON(xpts, num_points, pt_flag, *pDisplayBuf)
                    XGLI_INCR(facet_color, Xgl_color*, facet_color_step);
                }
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
            for (long i = 0; i < numpl; i++, pt_lists++) {
                Xgl_pt_i2d* xglpts = (Xgl_pt_i2d* )pt_lists->geom_ptr.base_ptr;
                Xgl_usgn32  geom_step_size = pt_lists->geom_ptr.step_size;
                Xgl_usgn32  num_points = pt_lists->current_num_points;

                SETUP_FLAG_POINTER(pt_lists)

                XLIB_POLYGON_EDGE(Xgl_pt_i2d, xglpts, xpts, num_points, geom_step_size, pt_flag)
            }
            RESTORE_X_LINE_ATTRIBUTES
        }
        break;
    default:
        break;
    }

    if (xpts_allocated)
        delete xpts;

    if (ctx->getDeferralMode() == XGL_DEFER_ASAP)
        XFlush(display);


    return 1;   // successful
}

