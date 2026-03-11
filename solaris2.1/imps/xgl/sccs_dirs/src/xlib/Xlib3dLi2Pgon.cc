/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident   "@(#)Xlib3dLi2Pgon.cc 1.28 92/10/23 SMI"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include "xgli/PrimData.h"
#include "xgli/RasterMem.h"
#include "xgli/ItfMgr3d.h"
#include "DpCtx3dXlib.h"
#include "XlibMacro.h"
#include "XlibGroupChanges.h"


//
// Xlib LI2 GeneralPolygon function:
//      1. Handle fall back cases
//      2. Handle attribute changes and update GC
//      3. Draw the general polygon
//      
//  Can only handle:
//      Z buffer off and No depth-cueing
//  If FILLED or HOLLOW: 
//      use surface attributes, no shading or lighting (for 3D only)
//      If EMPTY:
//          The color of edges is not affected by shading or lighting 
//          computations
//
//  NOTE: - There is only one facet for general polygon!
//        - FILL_HOLLOW - check interior/exterior flag!
//        - FILL_EMPTY  - check interior/exterior flag and/or vertex
//                            flag!
//        - Edge will always draw on top of surface color, the final
//      appearance may be affected by the Rop mode setting.
//
//  TODO: would I need to worry about culling?  Or would LI1 
//      eliminate those for me already?
//
//  TODO: Need to add an "if" block if edge on:
//      need to Hollow and draw edge ONE polygon at a time
//      Note that if edges on and not patterned edges, I
//      don't need to draw hollow
//

#define MAX_NUMPL   128                  // max number of point lists before
                                         // falling back to swp


int XglDpCtx3dXlib::li2GeneralPolygon(XglPrimData* pd)
{
    TRACE("XglDpCtx3dXlib::li2GeneralPolygon");

    XglLevel*           level;
    Xgli_point_list*    pt_list;
    Xgl_color           fg_color;
    Xgl_color           bg_color = ctx->getBackgroundColor();
    long                numpl;      // number of point list
    long                num_pts;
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
 
    XPoint*             xpts;
    Xgl_boolean         xpts_allocated = FALSE;

    Xgli_point_list     ipt_list;   // used for multi-boundary polygon
    Xgl_boolean         geom_ptr_allocated = FALSE;

    Xgl_usgn32          changeBits;

    Xgl_render_mode renderMode = ctx->getRenderBuffer();
    if (renderMode == XGL_RENDER_NONE)
        return 1;
    if (*pDrawBuf == *pDisplayBuf)
        renderMode = XGL_RENDER_DRAW_BUFFER;

    // pd will never be NULL when it gets here
    level = pd->getCurrentLevelData();
    numpl = level->getNumPointLists();
    pt_list = level->getPointLists();
    num_pts = (long)pt_list->current_num_points;

    // Fall back to swp if:
    // ~~~~~~~~~~~~~~~~~~~

    // 3D specific:
    //     Z buffer used, or
    //     depth-cueing on
    //     fall back for Lighting, shading done in selectColor()
    if ((ctx->getHlhsrMode() != XGL_HLHSR_NONE) ||
        (ctx->getDepthCueMode() != XGL_DEPTH_CUE_OFF)
       )
        return 0;

    // 3D specific: get front or back facing attributes
    XlibSurfAttr* p_new_surf;

    if (level->getFaceAttrs()) {        // all single-facing
        if (((Xgli_surf_attr_3d*)level->getFaceAttrs())->front) { // front face
            frontSurf.surfChangedBits = udTable.getSurfFrontGroup();
            p_new_surf = &frontSurf;
        }
        else {
            backSurf.surfChangedBits = udTable.getSurfBackGroup();
            p_new_surf = &backSurf;
        }

        if (p_new_surf->faceAttr->fill_style != XGL_SURF_FILL_EMPTY) {
            if (!p_new_surf->selectColor(ctx, level))
                return 0;       // can't handle illum/interp at vertices

            if ((p_new_surf->faceAttr->fill_style != XGL_SURF_FILL_HOLLOW) &&
                (numpl > 1)) {
                if (edge_flag || numpl > MAX_NUMPL)      // any other cases?
                    return 0;       // fall back to sofware
                else {
                    unsigned long  totalPoints;
                    Xgl_pt_f3d      *pts, *xglpts;
                    Xgl_pt_f3d      xglpts0[MAX_NUMPL];
                    Xgl_usgn32      geom_step_size;

                    GET_TOTAL_NUMPTS(totalPoints, numpl, pt_list)
                    if (!(pts = new Xgl_pt_f3d[totalPoints + 2 * numpl - 1]))
                          return 0;

                    geom_ptr_allocated = TRUE;
                    ipt_list.pt_type = pt_list->pt_type;
                    ipt_list.geom_ptr.base_ptr = (void*)pts;
                    ipt_list.geom_ptr.step_size =  sizeof(Xgl_pt_f3d);
                    num_pts = 0;
                    for (long i = 0; i < numpl; i++, pt_list++) {
                        xglpts = (Xgl_pt_f3d *)pt_list->geom_ptr.base_ptr;
                        geom_step_size = pt_list->geom_ptr.step_size;
                        xglpts0[i] = *xglpts;
                        for (long j = 0; j < pt_list->current_num_points; j++) {
                            pts[num_pts++] = *xglpts;
                            XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step_size);
                        }
                        if ((pts[num_pts - 1].x != xglpts0[i].x) ||
                            (pts[num_pts - 1].y != xglpts0[i].y) ||
                            (pts[num_pts - 1].z != xglpts0[i].z))
                            pts[num_pts++] = xglpts0[i];
                    }
                    for (long j = 0; j < numpl - 1; j++)
                        pts[num_pts++] = xglpts0[numpl - j - 2];

                    ipt_list.current_num_points = num_pts;
                    pt_list = &ipt_list;
                }
            }
        }
    }
    else {  // TODO: Error?
        TRACE("Internal Error - missing global facing flag");
        return 0;
    }

    // get foreground color
    switch (p_new_surf->useColor) {
        case XLIB_CTX:      
            fg_color = p_new_surf->faceAttr->color;
            break;
        case XLIB_FACET:    // set color facet by facet
            fg_color = *(Xgl_color*)(level->getFacetList()->color_ptr.base_ptr);
            break;
        case XLIB_1ST_VERTEX:   // Set first vertex color
            fg_color = *(Xgl_color*)pt_list->color_ptr.base_ptr;
            break;
    }  
 
    // handle general group attribute changes
    HANDLE_GENERAL_GROUP(changeBits);

    GET_EDGE_ATTRIBUTES

    CHECK_POINT_HAS_FLAG(pt_list)

    if (xNPts < (num_pts + 1)) { // add one in case we need to draw edges
        if (!(xpts = new XPoint[num_pts + 1])) {
            // TODO: error
            return 0;       // error
        }
        xpts_allocated = True;
     } else
        xpts = xPts;
 
    // Set X fill style - This sets to FillSolid for HOLLOW
    SET_X_FILL_STYLE(p_new_surf->faceAttr->fill_style);

    switch (p_new_surf->faceAttr->fill_style) {
    case XGL_SURF_FILL_OPAQUE_STIPPLE:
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
            Xgl_pt_f3d*   xglpts = (Xgl_pt_f3d*)pt_list->geom_ptr.base_ptr;
            Xgl_usgn32    num_points = pt_list->current_num_points;
            Xgl_usgn32    geom_step_size = pt_list->geom_ptr.step_size;

            SETUP_FLAG_POINTER(pt_list)

            for (long j = 0; j < num_points; j++) {
                xpts[j].x = (short)xglpts->x;
                xpts[j].y = (short)xglpts->y;
                XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step_size);
            }
 
            // Set fill rule and style - not needed for HOLLOW or EMPTY
            SET_X_FILL_RULE(ctx->getSurfInteriorRule());
    
            if (renderMode & XGL_RENDER_DRAW_BUFFER)
                XLIB_FILL_POLYGON(xpts, num_points, p_new_surf->faceAttr->fill_style, pt_flag, Complex, *pDrawBuf)
            if (renderMode & XGL_RENDER_DISPLAY_BUFFER)
                XLIB_FILL_POLYGON(xpts, num_points, p_new_surf->faceAttr->fill_style, pt_flag, Complex, *pDisplayBuf)

        }
        break;

    case XGL_SURF_FILL_HOLLOW:
        {
            // Set line attrs. to width = 0, LineSolid, CapButt, & JoinMiter
            XSetLineAttributes(display, gc, 0, LineSolid, CapButt, JoinMiter);

            for (long i = 0; i < numpl; i++, pt_list++) {
                Xgl_pt_f3d*   xglpts = (Xgl_pt_f3d*)pt_list->geom_ptr.base_ptr;
                Xgl_usgn32    num_points = pt_list->current_num_points;
                Xgl_usgn32    geom_step_size = pt_list->geom_ptr.step_size;

                SETUP_FLAG_POINTER(pt_list)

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
            RESTORE_X_LINE_ATTRIBUTES
        }
        break;

    case XGL_SURF_FILL_EMPTY:    // draw below
        if (edge_flag) {
            SET_X_LINE_ATTRIBUTES(edge_width, edge_style, edge_cap, edge_join)
            // TODO - set edge pattern
            SET_X_FOREGROUND(edge_color)
            if (edge_style == XGL_LINE_ALT_PATTERNED)
                SET_X_BACKGROUND(edge_altcolor)

            for (long i = 0; i < numpl; i++, pt_list++) {
                Xgl_pt_f3d*   xglpts = (Xgl_pt_f3d*)pt_list->geom_ptr.base_ptr;
                Xgl_usgn32    num_points = pt_list->current_num_points;
                Xgl_usgn32    geom_step_size = pt_list->geom_ptr.step_size;

                SETUP_FLAG_POINTER(pt_list)

                XLIB_POLYGON_EDGE(Xgl_pt_f3d, xglpts, xpts, num_points, geom_step_size, pt_flag)
            }

            RESTORE_X_LINE_ATTRIBUTES
        }
        break;
    }

    if (xpts_allocated)
        delete xpts;

    if (geom_ptr_allocated)
        delete ipt_list.geom_ptr.base_ptr;

    if (ctx->getDeferralMode() == XGL_DEFER_ASAP)
        XFlush(display);

    return 1;   // successful!
}
