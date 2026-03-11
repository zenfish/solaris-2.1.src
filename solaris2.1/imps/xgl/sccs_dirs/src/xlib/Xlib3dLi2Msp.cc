/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)Xlib3dLi2Msp.cc 1.26 92/10/23 SMI"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include "xgli/utils.h"
#include "xgli/PrimData.h"
#include "xgli/RasterMem.h"
#include "xgli/ItfMgr3d.h"
#include "DpCtx3dXlib.h"
#include "XlibGroupChanges.h"


//
//  Xlib LI2 MultiSimplePolygon function:
//
//  Note: LI2 Msp will only have Convex polygons - if it's Nonconvex,
//        LI1 will call general polygon.  
//  TODO: DL isn't sure about sides_4 Nonconvex yet.
//      TODO: Need to add an "if" block if edge on:
//              need to Hollow and draw edge ONE polygon at a time
//              Note that if edges on and not patterned edges, I 
//              don't need to draw hollow 
//
//  NOTE: Point types may be different from list to list (after clipping)!
//

int XglDpCtx3dXlib::li2MultiSimplePolygon(XglPrimData* pd)
{
    TRACE("XglDpCtx3dXlib::Li2MultiSimplePolygon");

    XglLevel*           level;
    Xgli_point_list*    ipt_lists;
    long                numpl;      // number of point list
    Xgl_color           fg_color;
    Xgl_color           bg_color;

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
    ipt_lists = level->getPointLists();

    // Fall back to swp if:
    // ~~~~~~~~~~~~~~~~~~~
 
    // 3D specific:
    //    Z buffer used or Depth Cueing on
    if (ctx->getHlhsrMode() ||
        (ctx->getDepthCueMode() != XGL_DEPTH_CUE_OFF)) 
        return 0;

    XPoint*           xpts;
    Xgl_boolean       xpts_allocated = False;
 
    long              numpts;
    GET_MAX_NUMPTS(numpts, numpl, ipt_lists);

    numpts++;                               // for hollow polygon
    if (xNPts < numpts) {
        if (!(xpts = new XPoint[numpts])) {
            //TODO: error
            return 0;       // error
        }
        xpts_allocated = True;
    } else
        xpts = xPts;
 
    HANDLE_GENERAL_GROUP(changeBits);

    CHECK_POINT_HAS_FLAG(ipt_lists)

    GET_EDGE_ATTRIBUTES

    // TODO:  check for convex and non-convex, assume Nonconvex for now
    // Don't really care about number of sides
    int shape = Nonconvex;

    XlibSurfAttr* p_new_surf;

    // all facets face the same direction
    if (level->getFaceAttrs()) {    // all single-facing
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
                return 0;   // can't handle illum/interp at vertices
 
        SET_X_FILL_STYLE(p_new_surf->faceAttr->fill_style)  // Set to FillSolid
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
                SET_X_FILL_RULE(ctx->getSurfInteriorRule());

                switch (p_new_surf->useColor) {
                case XLIB_CTX:  // set foreground color once
                    {
                        fg_color = p_new_surf->faceAttr->color;
                        for (long i = 0; i < numpl; i++, ipt_lists++) {
                            Xgl_pt_f3d* xglpts = (Xgl_pt_f3d*)ipt_lists->geom_ptr.base_ptr;
                            Xgl_usgn32  geom_step_size = ipt_lists->geom_ptr.step_size;
                            Xgl_usgn32  num_points = ipt_lists->current_num_points;

                            SETUP_FLAG_POINTER(ipt_lists)
 
                            for (long j = 0; j < num_points; j++) {
                                xpts[j].x = (short)xglpts->x;
                                xpts[j].y = (short)xglpts->y;
                                XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step_size);
                            }
                            if (renderMode & XGL_RENDER_DRAW_BUFFER) 
                                XLIB_FILL_POLYGON(xpts, num_points, p_new_surf->faceAttr->fill_style, pt_flag, shape, *pDrawBuf)
                            if (renderMode & XGL_RENDER_DISPLAY_BUFFER) 
                                XLIB_FILL_POLYGON(xpts, num_points, p_new_surf->faceAttr->fill_style, pt_flag, shape, *pDisplayBuf)
                        }
                    }
                    break;
                case XLIB_FACET:    // set color facet by facet
                    {
                        Xgl_color* p_facet_color = (Xgl_color*)(level->getFacetList()->color_ptr.base_ptr);
                        Xgl_usgn32 facet_color_step = level->getFacetList()->color_ptr.step_size;
                        for (long i = 0; i < numpl; i++, ipt_lists++) {
                            Xgl_pt_f3d* xglpts = (Xgl_pt_f3d*)ipt_lists->geom_ptr.base_ptr;
                            Xgl_usgn32  geom_step_size = ipt_lists->geom_ptr.step_size;
                            Xgl_usgn32  num_points = ipt_lists->current_num_points;

                            SETUP_FLAG_POINTER(ipt_lists)

                            for (long j = 0; j < num_points; j++) {
                                xpts[j].x = (short)xglpts->x;
                                xpts[j].y = (short)xglpts->y;
                                XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step_size);
                            }
                            // Set facet color here
                            fg_color = *p_facet_color;

                            if (renderMode & XGL_RENDER_DRAW_BUFFER) 
                                XLIB_FILL_POLYGON(xpts, num_points, p_new_surf->faceAttr->fill_style, pt_flag, shape, *pDrawBuf)
                            if (renderMode & XGL_RENDER_DISPLAY_BUFFER) 
                                XLIB_FILL_POLYGON(xpts, num_points, p_new_surf->faceAttr->fill_style, pt_flag, shape, *pDisplayBuf)
                            XGLI_INCR(p_facet_color, Xgl_color*, facet_color_step);
                        }
                    }
                    break;
                case XLIB_1ST_VERTEX:
                    {
                        for (long i = 0; i < numpl; i++, ipt_lists++) {
                            Xgl_pt_f3d* xglpts = (Xgl_pt_f3d*)ipt_lists->geom_ptr.base_ptr;
                            Xgl_usgn32  geom_step_size = ipt_lists->geom_ptr.step_size;
                            Xgl_usgn32  num_points = ipt_lists->current_num_points;

                            SETUP_FLAG_POINTER(ipt_lists)

                            for (long j = 0; j < num_points; j++) {
                                xpts[j].x = (short)xglpts->x;
                                xpts[j].y = (short)xglpts->y;
                                XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step_size);
                            }
                            // Set first vertex color
                            fg_color = *(Xgl_color*)ipt_lists->color_ptr.base_ptr;
                            if (renderMode & XGL_RENDER_DRAW_BUFFER) 
                                XLIB_FILL_POLYGON(xpts, num_points, p_new_surf->faceAttr->fill_style, pt_flag, shape, *pDrawBuf)
                            if (renderMode & XGL_RENDER_DISPLAY_BUFFER) 
                                XLIB_FILL_POLYGON(xpts, num_points, p_new_surf->faceAttr->fill_style, pt_flag, shape, *pDisplayBuf)
                        }
                    }
                    break;
                }
            }
            break;  // End fill_processing

        case XGL_SURF_FILL_HOLLOW:
            {
                // Set line attrs. to width = 0, LineSolid, CapButt & JoinMiter
                XSetLineAttributes(display, gc, 0, LineSolid, CapButt, JoinMiter);
                switch (p_new_surf->useColor) {
                case XLIB_CTX:  // set foreground color once
                    {
                        fg_color = p_new_surf->faceAttr->color;
                        for (long i = 0; i < numpl; i++, ipt_lists++) {
                            Xgl_pt_f3d* xglpts = (Xgl_pt_f3d*)ipt_lists->geom_ptr.base_ptr;
                            Xgl_usgn32  geom_step_size = ipt_lists->geom_ptr.step_size;
                            Xgl_usgn32  num_points = ipt_lists->current_num_points;

                            SETUP_FLAG_POINTER(ipt_lists)

                            for (long j = 0; j < num_points; j++) {
                                xpts[j].x = (short)xglpts->x;
                                xpts[j].y = (short)xglpts->y;
                                XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step_size);
                            }
                            xpts[num_points].x = xpts[0].x;
                            xpts[num_points].y = xpts[0].y;
 
                            if (renderMode & XGL_RENDER_DRAW_BUFFER)
                                XLIB_HOLLOW_POLYGON(xpts, num_points, pt_flag, *pDrawBuf)
                            if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                                XLIB_HOLLOW_POLYGON(xpts, num_points, pt_flag, *pDisplayBuf)
                        }
                    }
                    break;
                case XLIB_FACET:    // set color facet by facet
                    {
                        Xgl_color* p_facet_color = (Xgl_color*)(level->getFacetList()->color_ptr.base_ptr);
                        Xgl_usgn32 facet_color_step = level->getFacetList()->color_ptr.step_size;
                        for (long i = 0; i < numpl; i++, ipt_lists++) {
                            Xgl_pt_f3d* xglpts = (Xgl_pt_f3d*)ipt_lists->geom_ptr.base_ptr;
                            Xgl_usgn32  geom_step_size = ipt_lists->geom_ptr.step_size;
                            Xgl_usgn32  num_points = ipt_lists->current_num_points;

                            SETUP_FLAG_POINTER(ipt_lists)

                            for (long j = 0; j < num_points; j++) {
                                xpts[j].x = (short)xglpts->x;
                                xpts[j].y = (short)xglpts->y;
                                XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step_size);
                            }
                            xpts[num_points].x = xpts[0].x;
                            xpts[num_points].y = xpts[0].y;
 
                            // Set facet color here
                            fg_color =*p_facet_color;

                            if (renderMode & XGL_RENDER_DRAW_BUFFER)
                                XLIB_HOLLOW_POLYGON(xpts, num_points, pt_flag, *pDrawBuf)
                            if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                                XLIB_HOLLOW_POLYGON(xpts, num_points, pt_flag, *pDisplayBuf)
                            XGLI_INCR(p_facet_color, Xgl_color*, facet_color_step);
                        }
                    }
                    break;
                case XLIB_1ST_VERTEX:
                    {
                        for (long i = 0; i < numpl; i++, ipt_lists++) {
                            Xgl_pt_f3d* xglpts = (Xgl_pt_f3d*)ipt_lists->geom_ptr.base_ptr;
                            Xgl_usgn32  geom_step_size = ipt_lists->geom_ptr.step_size;
                            Xgl_usgn32  num_points = ipt_lists->current_num_points;

                            SETUP_FLAG_POINTER(ipt_lists)

                            for (long j = 0; j < num_points; j++) {
                                xpts[j].x = (short)xglpts->x;
                                xpts[j].y = (short)xglpts->y;
                                XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step_size);
                            }
                            xpts[num_points].x = xpts[0].x;
                            xpts[num_points].y = xpts[0].y;
 
                            // Set first vertex color
                            fg_color = *(Xgl_color*)ipt_lists->color_ptr.base_ptr;
                            if (renderMode & XGL_RENDER_DRAW_BUFFER)
                                XLIB_HOLLOW_POLYGON(xpts, num_points, pt_flag, *pDrawBuf)
                            if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                                XLIB_HOLLOW_POLYGON(xpts, num_points, pt_flag, *pDisplayBuf)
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
                for (long i = 0; i < numpl; i++, ipt_lists++) {
                    Xgl_pt_f3d* xglpts = (Xgl_pt_f3d* )ipt_lists->geom_ptr.base_ptr;
                    Xgl_usgn32  geom_step_size = ipt_lists->geom_ptr.step_size;
                    Xgl_usgn32  num_points = ipt_lists->current_num_points;

                    SETUP_FLAG_POINTER(ipt_lists)

                    XLIB_POLYGON_EDGE(Xgl_pt_f3d, xglpts, xpts, num_points, geom_step_size, pt_flag)
                }
                RESTORE_X_LINE_ATTRIBUTES
            }
            break;
        default:
            break;
        }
    }
    else  { // Facets can be front or back facing

        XlibSurfAttr*       p_curr_surf = NULL;
        Xgl_color*          p_facet_color = NULL;
        Xgl_usgn32          facet_color_step;
        Xgli_surf_attr_3d** facet_flags = (Xgli_surf_attr_3d**)level->getFacetList()->fflags;
        
                            // array of pointers to Xgli_surf_attr_3d

        // Select context or facet color for each set of surface attributes
        if ((frontSurf.faceAttr->fill_style != XGL_SURF_FILL_EMPTY &&
             !frontSurf.selectColor(ctx, level)) || 
            (backSurf.faceAttr->fill_style != XGL_SURF_FILL_EMPTY &&
             !backSurf.selectColor(ctx, level)))
            return 0;       // Can't handle illum/interp at vertices

        // get both set of surface attributes info 
        frontSurf.surfChangedBits = udTable.getSurfBackGroup();
        backSurf.surfChangedBits = udTable.getSurfBackGroup();

        if (frontSurf.faceAttr->fill_style & 
            (XGL_SURF_FILL_OPAQUE_STIPPLE|XGL_SURF_FILL_STIPPLE))
            XLIB_STIPPLE_SETUP((&frontSurf))
        else if (frontSurf.faceAttr->fill_style & XGL_SURF_FILL_PATTERN)
            XLIB_TILE_SETUP((&frontSurf))

        if (backSurf.faceAttr->fill_style & 
            (XGL_SURF_FILL_OPAQUE_STIPPLE|XGL_SURF_FILL_STIPPLE))
            XLIB_STIPPLE_SETUP((&backSurf))
        else if (backSurf.faceAttr->fill_style &  XGL_SURF_FILL_PATTERN)
            XLIB_TILE_SETUP((&backSurf))

        if (frontSurf.useColor == XLIB_FACET || backSurf.useColor == XLIB_FACET) {
            // If not XLIB_FACET, color_ptr can be NULL!
            // initialize facet color pointer
            p_facet_color = (Xgl_color*)(level->getFacetList()->color_ptr.base_ptr);
            facet_color_step = level->getFacetList()->color_ptr.step_size;
        }

        // loop around, check facet by facet - possible to change fill style for each msp's
        for (long i = 0; i < numpl; i++, ipt_lists++) {
             // check front or back face
            ((*facet_flags++)->front)?
                p_new_surf = &frontSurf:
                p_new_surf = &backSurf;

            if (p_new_surf != p_curr_surf)
                HANDLE_SURF_FACING_CHANGES(p_new_surf);

            SET_X_FILL_STYLE(p_new_surf->faceAttr->fill_style);

            switch (p_new_surf->faceAttr->fill_style) {
            case XGL_SURF_FILL_OPAQUE_STIPPLE:
                bg_color = ctx->getBackgroundColor();
                SET_X_BACKGROUND(bg_color);
            case XGL_SURF_FILL_STIPPLE:
            case XGL_SURF_FILL_PATTERN:
            case XGL_SURF_FILL_SOLID:
                {
                    switch (p_new_surf->useColor) {
                    case XLIB_FACET:
                        fg_color =*p_facet_color;
                        break;
                    case XLIB_1ST_VERTEX:
                        // use first vertex color
                        fg_color = *(Xgl_color*)ipt_lists->color_ptr.base_ptr;
                        break;
                    // don't need to set context color if facing unchanged
                    }

                    Xgl_pt_f3d* xglpts = (Xgl_pt_f3d*)ipt_lists->geom_ptr.base_ptr;
                    Xgl_usgn32  geom_step_size = ipt_lists->geom_ptr.step_size;
                    Xgl_usgn32  num_points = ipt_lists->current_num_points;

                    SETUP_FLAG_POINTER(ipt_lists)

                    for (long j = 0; j < num_points; j++) {
                        xpts[j].x = (short)xglpts->x;
                        xpts[j].y = (short)xglpts->y;
                        XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step_size);
                    }
                    if (renderMode & XGL_RENDER_DRAW_BUFFER)
                        XLIB_FILL_POLYGON(xpts, num_points, p_new_surf->faceAttr->fill_style, pt_flag, shape, *pDrawBuf)
                    if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                        XLIB_FILL_POLYGON(xpts, num_points, p_new_surf->faceAttr->fill_style, pt_flag, shape, *pDisplayBuf)
                }
                break;
            case XGL_SURF_FILL_HOLLOW:
                {
                    // Set line attrs. to width = 0, LineSolid, CapButt, & JoinMiter
                    XSetLineAttributes(display, gc, 0, LineSolid, CapButt, JoinMiter);
                    switch (p_new_surf->useColor) {
                    case XLIB_FACET:
                        fg_color = *p_facet_color;
                        break;
                    case XLIB_1ST_VERTEX:
                        // use first vertex color
                        fg_color = *(Xgl_color*)ipt_lists->color_ptr.base_ptr;
                        break;
                    // don't need to set context color if facing unchanged
                    }

                    Xgl_pt_f3d* xglpts = (Xgl_pt_f3d*)ipt_lists->geom_ptr.base_ptr;
                    Xgl_usgn32  geom_step_size = ipt_lists->geom_ptr.step_size;
                    Xgl_usgn32  num_points = ipt_lists->current_num_points;

                    SETUP_FLAG_POINTER(ipt_lists)

                    for (long j = 0; j < num_points; j++) {
                        xpts[j].x = (short)xglpts->x;
                        xpts[j].y = (short)xglpts->y;
                        XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step_size);
                    }
                    xpts[num_points].x = xpts[0].x;
                    xpts[num_points].y = xpts[0].y;
                            
                    if (renderMode & XGL_RENDER_DRAW_BUFFER)
                        XLIB_HOLLOW_POLYGON(xpts, num_points, pt_flag, *pDrawBuf)
                    if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                        XLIB_HOLLOW_POLYGON(xpts, num_points, pt_flag, *pDisplayBuf)
                }
                break; 
            case XGL_SURF_FILL_EMPTY:
                if (edge_flag) {
                    SET_X_LINE_ATTRIBUTES(edge_width, edge_style, edge_cap, edge_join)
                    // TODO - set edge pattern
                    SET_X_FOREGROUND(edge_color)
                    if (edge_style == XGL_LINE_ALT_PATTERNED)
                        SET_X_BACKGROUND(edge_altcolor)

                        Xgl_pt_f3d* xglpts = (Xgl_pt_f3d* )ipt_lists->geom_ptr.base_ptr;
                        Xgl_usgn32  geom_step_size = ipt_lists->geom_ptr.step_size;
                        Xgl_usgn32  num_points = ipt_lists->current_num_points;

                        SETUP_FLAG_POINTER(ipt_lists)

                        XLIB_POLYGON_EDGE(Xgl_pt_f3d, xglpts, xpts, num_points, geom_step_size, pt_flag)
                }
               // don't reset p_curr_surf - why?

               goto incr_p_facet_color;
            }

            p_curr_surf = p_new_surf;   // reset p_curr_surf

incr_p_facet_color:
            if (p_facet_color)  // if XLIB_FACET is used by at least on face
                XGLI_INCR(p_facet_color, Xgl_color*, facet_color_step);
        }
        RESTORE_X_LINE_ATTRIBUTES       // restore line attrs. in case changed
    }

    if (xpts_allocated)
        delete xpts;
         
    if (ctx->getDeferralMode() == XGL_DEFER_ASAP)
        XFlush(display);

    return 1;           // successful!
} 

