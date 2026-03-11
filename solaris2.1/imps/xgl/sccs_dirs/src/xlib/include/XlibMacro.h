/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_XLIBMACRO_H
#define _XGLI_XLIBMACRO_H

#pragma ident  "@(#)XlibMacro.h 1.30 92/09/05 SMI"

#include "xgli/utils.h"
#include "xgli/RasterMem.h"

//
// These macros are used as they cannot be inlined
//
// GET_MAX_NUMPTS(long numpts, long numpl, Xgli_point_list* ipt_lists)
//     Set numpts to be the number of points in the longest point list of
//     ipt_lists with numpl number of point lists
//
// GET_EDGE_ATTRIBUTES
//      Get edge attributes if edge flag is on
//
// XLIB_DRAW_LINES(xglpt_type, xglpts, numpts, xpoints, geom_step)
//     Process points list and draw all lines at the same time
//
// XLIB_STIPPLE_SETUP(p_new_surf)
//     Process stipple data, create the Pixmap as p_new_surf->stipple
//
// SET_X_STIPPLE(p_new_surf)
//     Call XLIB_STIPPLE_SETUP(p_new_surf), and set stipple and TSOrigin
//     through X.  This cannot be a function of DpCtxXlib because 
//     p_new_surf points to different structures in 2D and 3D.  
//
// XLIB_FILL_POLYGON(Xgl_pt_type pt_type, XPoint* xpts,
//                int num_pts, int shape)
//     Fill one polygon for Xgl_pt_type pt_type, in shape mode
//


#define  GET_MAX_NUMPTS(numpts, numpl, ipt_lists)                   \
{                                                                   \
    Xgli_point_list* tmp_ipt_lists = ipt_lists + 1;                 \
    numpts = ipt_lists->current_num_points;                         \
    for (long i = 1; i < numpl; i++, tmp_ipt_lists++) {             \
        if (numpts < tmp_ipt_lists->current_num_points)             \
            numpts = tmp_ipt_lists->current_num_points;             \
    }                                                               \
}

#define  GET_TOTAL_NUMPTS(numpts, numpl, ipt_lists)                 \
{                                                                   \
    Xgli_point_list* tmp_ipt_lists = ipt_lists + 1;                     \
    numpts = ipt_lists->current_num_points;                         \
    for (long i = 1; i < numpl; i++, tmp_ipt_lists++) {             \
            numpts += tmp_ipt_lists->current_num_points;            \
    }                                                               \
}


#define GET_EDGE_ATTRIBUTES                                         \
  if (edge_flag) {                                                  \
        edge_color = ctx->getEdgeColor();                           \
        edge_style = ctx->getEdgeStyle();                           \
        edge_width = ctx->getEdgeWidthScaleFactor();                \
        edge_cap   = XGL_CAP_SQUARE;                                \
        edge_join = XGL_JOIN_MITER;                                 \
        edge_miter_limit = 10.0;                                    \
        if (edge_style != XGL_LINE_SOLID) {                         \
            edge_pattern = ctx->getLinePattern();                   \
            if (edge_style == XGL_LINE_ALT_PATTERNED) {             \
                edge_altcolor = ctx->getEdgeAltColor();             \
            }                                                       \
        }                                                           \
    }

#define CHECK_POINT_HAS_FLAG(pt_list)                               \
    if (pt_list->pt_type & XGL__FLG) {                              \
        pt_has_flag = TRUE;                                         \
        expFlag = XGL_DRAW_EDGE;                                    \
        flagMask = XGL_DRAW_EDGE|XGL_EDGE_IS_INTERNAL;              \
    }

#define SETUP_FLAG_POINTER(pt_list)                                 \
    if (pt_has_flag) {                                              \
        pt_flag = (Xgl_usgn32 *)pt_list->flag_ptr.base_ptr;         \
        flag_step_size = pt_list->flag_ptr.step_size;               \
    }

#define XLIB_DRAW_LINES(xglpt_type, xglpts, numpts, xpoints, geom_step) \
    for (long j = 0; j < numpts; j++,                               \
     XGLI_INCR(xglpts, xglpt_type*, geom_step)) {                   \
        xpoints[j].x = (short)xglpts->x;                            \
        xpoints[j].y = (short)xglpts->y;                            \
    }                                                               \
                                                                    \
    if (renderMode & XGL_RENDER_DRAW_BUFFER) {                      \
        if (closed && last_segment) {                               \
            xpoints[numpts] = xpt0;                                 \
            XDrawLines(display, *pDrawBuf, gc, xpoints, (int)numpts + 1, CoordModeOrigin); \
        } else {                                                    \
            XDrawLines(display, *pDrawBuf, gc, xpoints, (int)numpts, CoordModeOrigin); \
       }                                                            \
    }                                                               \
    if (renderMode & XGL_RENDER_DISPLAY_BUFFER) {                   \
        if (closed && last_segment) {                               \
            xpoints[numpts] = xpt0;                                 \
            XDrawLines(display, *pDisplayBuf, gc, xpoints, (int)numpts + 1, CoordModeOrigin); \
        } else {                                                    \
            XDrawLines(display, *pDisplayBuf, gc, xpoints, (int)numpts, CoordModeOrigin); \
       }                                                            \
    }
   

#ifdef XLIB_2D_SURF_SETUP

#define XLIB_CLEAR_SURF_FPAT_MASK                                   \
    udTable.clearSurfFrontGroup(XGLI_SURF_FPAT_MASK);

#else

#define XLIB_CLEAR_SURF_FPAT_MASK                                   \
    if (p_new_surf == &frontSurf)                                   \
        udTable.clearSurfFrontGroup(XGLI_SURF_FPAT_MASK);           \
    else                                                            \
        udTable.clearSurfBackGroup(XGLI_SURF_FPAT_MASK);            \

#endif

#define  XLIB_STIPPLE_SETUP(p_new_surf)                             \
{                                                                   \
    if (!p_new_surf->stipple ||     /* stipple not set-up yet */    \
    (p_new_surf->surfChangedBits & XGLI_SURF_FPAT_MASK)) {          \
        if (p_new_surf->faceAttr->fpat->getDepth() != 1) {          \
            /* TODO: ERROR!  fpat depth != 1 for stipple */         \
        }                                                           \
        else { /* if fpat of p_new_surf has changed */              \
            const Xgl_usgn8* fpat_data;                             \
            Xgl_usgn32 w_bytes, width, height, line_bytes;          \
            Xgl_usgn8* stipple_data;                                \
                                                                    \
            if (p_new_surf->stipple) {  /* free up the old stipple */   \
                XFreePixmap(display, p_new_surf->stipple);          \
            }                                                       \
                                                                    \
            width = p_new_surf->faceAttr->fpat->getWidth();         \
            w_bytes = (width + 7)/8;                                \
            height = p_new_surf->faceAttr->fpat->getHeight();       \
                                                                    \
            stipple_data = new Xgl_usgn8[w_bytes * height];         \
            if (!stipple_data) {                                    \
                /* TODO: Error */                                   \
                /* xgli_sys_error_report(XGL_ERR_NUM(-1), NULL); */ \
                return 0;                                           \
            }                                                       \
                                                                    \
            fpat_data = (const Xgl_usgn8*)p_new_surf->faceAttr->fpat->getImageBufferAddr(); \
            line_bytes = p_new_surf->faceAttr->fpat->getImgBufLineBytes(); \
                                                                    \
            Xgl_usgn32 k = 0, l = 0;                                \
            for (Xgl_usgn32 i = 0; i < height; i++) {               \
                 for (Xgl_usgn32 j = 0; j < w_bytes; j++) {         \
                      stipple_data[l++] = fpat_data[k + j];         \
                 }                                                  \
                 k += line_bytes;                                   \
            }                                                       \
                                                                    \
            /* NOTE: Casting usgn8 to sgn8! */                      \
            /* TODO: Need to check if stipple is created? - server error */ \
            p_new_surf->stipple = XCreateBitmapFromData(display, window,\
               (char*)stipple_data, (unsigned)width, (unsigned)height); \
                                                                    \
            XLIB_CLEAR_SURF_FPAT_MASK                               \
        }                                                           \
    }                                                               \
}


#define  SET_X_STIPPLE(p_new_surf)                                  \
{                                                                   \
    if (p_new_surf->stipple)                                        \
        XSetStipple(display, gc, p_new_surf->stipple);              \
                                                                    \
    if (xTSOrigin.x != p_new_surf->faceAttr->fpat_position.x ||     \
        xTSOrigin.y != p_new_surf->faceAttr->fpat_position.y) {     \
                                                                    \
        xTSOrigin.x = p_new_surf->faceAttr->fpat_position.x;        \
        xTSOrigin.y = p_new_surf->faceAttr->fpat_position.y;        \
        XSetTSOrigin(display, gc, (int)xTSOrigin.x, (int)xTSOrigin.y); \
    }                                                               \
}


#define  XLIB_TILE_SETUP(p_new_surf)                                \
{                                                                   \
    if (!p_new_surf->tile ||     /* stipple not set-up yet */       \
    (p_new_surf->surfChangedBits & XGLI_SURF_FPAT_MASK)) {          \
        if (p_new_surf->faceAttr->fpat->getDepth() != device->getDepth()) { \
            /* TODO: ERROR!  same depth for tile */                 \
        }                                                           \
        else { /* if fpat of p_new_surf has changed */              \
            GC               gc_tile;                               \
            XImage*          ximage;                                \
            int              line_bytes;                            \
            const Xgl_usgn8* fpat_data;                             \
            unsigned int     width, height, depth;                  \
                                                                    \
            if (p_new_surf->tile) {  /* free up the old tile */     \
                XFreePixmap(display, p_new_surf->tile);             \
            }                                                       \
                                                                    \
            width = (unsigned int) p_new_surf->faceAttr->fpat->getWidth(); \
            height = (unsigned int) p_new_surf->faceAttr->fpat->getHeight(); \
            depth = (unsigned int) device->getDepth();              \
                                                                    \
            p_new_surf->tile = XCreatePixmap(display, window, width, height, depth); \
            if (!p_new_surf->tile) {                                \
                /* Do in software */                                \
                return 0;                                           \
            }                                                       \
                                                                    \
            line_bytes = (int)p_new_surf->faceAttr->fpat->getImgBufLineBytes(); \
            fpat_data = (const Xgl_usgn8*)p_new_surf->faceAttr->fpat->getImageBufferAddr(); \
                                                                    \
            ximage = XCreateImage(display, visual, depth, ZPixmap, 0, \
                (char *)fpat_data, width, height, 32, line_bytes);  \
            if (!ximage) {                                          \
                /* Do in software */                                \
                return 0;                                           \
            }                                                       \
            ximage ->bitmap_bit_order = MSBFirst;                   \
            ximage ->byte_order = MSBFirst;                         \
                                                                    \
            gc_tile = XCreateGC(display, p_new_surf->tile, 0, 0);   \
            XPutImage(display, p_new_surf->tile, gc_tile, ximage, 0, 0, 0, 0, width, height); \
            ximage->data = NULL;                                    \
            XDestroyImage(ximage);                                  \
                                                                    \
            XFreeGC(display, gc_tile);                              \
                                                                    \
            XLIB_CLEAR_SURF_FPAT_MASK                               \
        }                                                           \
    }                                                               \
}


#define  SET_X_TILE(p_new_surf)                                     \
{                                                                   \
    if (p_new_surf->tile)                                           \
        XSetTile(display, gc, p_new_surf->tile);                    \
                                                                    \
    if (xTSOrigin.x != p_new_surf->faceAttr->fpat_position.x ||     \
        xTSOrigin.y != p_new_surf->faceAttr->fpat_position.y) {     \
                                                                    \
        xTSOrigin.x = p_new_surf->faceAttr->fpat_position.x;        \
        xTSOrigin.y = p_new_surf->faceAttr->fpat_position.y;        \
        XSetTSOrigin(display, gc, (int)xTSOrigin.x, (int)xTSOrigin.y); \
    }                                                               \
}


#define  XLIB_FILL_POLYGON(xpts, num_points, surf_fill_style, pt_flag, shape, drawBuf) \
{                                                                   \
    SET_X_FOREGROUND(fg_color)                                     \
    XFillPolygon(display, drawBuf, gc, xpts, (int)num_points,       \
        shape, CoordModeOrigin);                                    \
    if (edge_flag) {                                                \
        SET_X_LINE_ATTRIBUTES(edge_width, edge_style, edge_cap, edge_join) \
        if (surf_fill_style != XGL_SURF_FILL_SOLID) {               \
            fillStyle = XGL_SURF_FILL_SOLID;                        \
            XSetFillStyle(display, gc, FillSolid);                  \
        }                                                           \
        SET_X_FOREGROUND(edge_color)                                \
        if (edge_style == XGL_LINE_ALT_PATTERNED)                   \
             SET_X_BACKGROUND(edge_altcolor)                        \
        xpts[num_points].x = xpts[0].x;                             \
        xpts[num_points].y = xpts[0].y;                             \
                                                                    \
        if (pt_has_flag) {                                          \
            Xgl_usgn32* pt_flag0 = pt_flag;                         \
            XGLI_INCR(pt_flag, Xgl_usgn32*, flag_step_size);        \
            for (long j = 0; j < num_points - 1; j++) {             \
                if ((*pt_flag & flagMask) == expFlag) {             \
                    XDrawLine(display, drawBuf, gc, (int)xpts[j].x, \
                        (int)xpts[j].y, (int)xpts[j+1].x, (int)xpts[j+1].y); \
                }                                                   \
                XGLI_INCR(pt_flag, Xgl_usgn32*, flag_step_size);    \
            }                                                       \
            if ((*pt_flag0 & flagMask) == expFlag) {                \
                XDrawLine(display, drawBuf, gc,                     \
                    (int)xpts[num_points -1].x, (int)xpts[num_points -1].y, \
                    (int)xpts[num_points].x, (int)xpts[num_points].y); \
            }                                                       \
            pt_flag = pt_flag0;                                     \
        } else {                                                    \
            XDrawLines(display, drawBuf, gc, xpts, (int)num_points + 1, \
                CoordModeOrigin);                                   \
        }                                                           \
                                                                    \
        if (surf_fill_style != XGL_SURF_FILL_SOLID)                 \
            SET_X_FILL_STYLE(surf_fill_style)                       \
                                                                    \
        if ((surf_fill_style == XGL_SURF_FILL_OPAQUE_STIPPLE) &&    \
           (edge_style == XGL_LINE_ALT_PATTERNED))                  \
           SET_X_BACKGROUND(bg_color)                               \
        RESTORE_X_LINE_ATTRIBUTES                                   \
    }                                                               \
}

// TODO - Take care the case num_pts > xMaxLinePts
#define  XLIB_HOLLOW_POLYGON(xpts, num_points, pt_flag, drawBuf)    \
{                                                                   \
    SET_X_FOREGROUND(fg_color)                                      \
    if (pt_has_flag) {                                              \
        Xgl_usgn32* pt_flag0 = pt_flag;                             \
        XGLI_INCR(pt_flag, Xgl_usgn32*, flag_step_size);            \
        for (long j = 0; j < num_points; j++) {                     \
            if ((*pt_flag & flagMask) == expFlag)                   \
                XDrawLine(display, drawBuf, gc, (int)xpts[j].x,     \
                    (int)xpts[j].y, (int)xpts[j+1].x, (int)xpts[j+1].y); \
            XGLI_INCR(pt_flag, Xgl_usgn32*, flag_step_size);        \
        }                                                           \
        if ((*pt_flag0 & flagMask) == expFlag)                      \
            XDrawLine(display, drawBuf, gc, (int)xpts[num_points -1].x, \
                (int)xpts[num_points -1].y, (int)xpts[num_points].x, (int)xpts[num_points].y); \
        pt_flag = pt_flag0;                                         \
    } else {                                                        \
        XDrawLines(display, drawBuf, gc, xpts, (int)num_points + 1, \
            CoordModeOrigin);                                       \
    }                                                               \
    if (edge_flag) {                                                \
        SET_X_LINE_ATTRIBUTES(edge_width, edge_style, edge_cap, edge_join) \
        SET_X_FOREGROUND(edge_color)                                \
        if (edge_style == XGL_LINE_ALT_PATTERNED)                   \
            SET_X_BACKGROUND(edge_altcolor)                         \
        if (pt_has_flag) {                                          \
            Xgl_usgn32* pt_flag0 = pt_flag;                         \
            XGLI_INCR(pt_flag, Xgl_usgn32*, flag_step_size);        \
            for (long j = 0; j < num_points - 1; j++) {             \
                if ((*pt_flag & flagMask) == expFlag)               \
                    XDrawLine(display, drawBuf, gc, (int)xpts[j].x, \
                        (int)xpts[j].y, (int)xpts[j+1].x, (int)xpts[j+1].y); \
                XGLI_INCR(pt_flag, Xgl_usgn32*, flag_step_size);    \
            }                                                       \
            if ((*pt_flag0 & flagMask) == expFlag)                  \
                XDrawLine(display, drawBuf, gc, (int)xpts[num_points -1].x, \
                    (int)xpts[num_points -1].y, (int)xpts[num_points].x, (int)xpts[num_points].y); \
            pt_flag = pt_flag0;                                     \
        } else {                                                    \
            XDrawLines(display, drawBuf, gc, xpts,                  \
                (int)num_points + 1, CoordModeOrigin);              \
        }                                                           \
        XSetLineAttributes(display, gc, 0, LineSolid, CapButt, JoinMiter); \
    }                                                               \
}

// TODO - Take care the case num_pts > xMaxLinePts
#define  XLIB_POLYGON_EDGE(pt_type, xglpts, xpts, num_points, geom_step_size, pt_flag) \
    if (pt_has_flag) {                                              \
        Xgl_usgn32* pt_flag0 = pt_flag;                             \
        int        x0, y0, x1, y1, x2, y2;                          \
        x0 = x1 = (int)xglpts->x;                                   \
        y0 = y1 = (int)xglpts->y;                                   \
        XGLI_INCR(xglpts, pt_type*, geom_step_size);                \
        XGLI_INCR(pt_flag, Xgl_usgn32*, flag_step_size);            \
        for (long j = 0; j < num_points - 1; j++) {                 \
            x2 = (int)xglpts->x;                                    \
            y2 = (int)xglpts->y;                                    \
            if ((*pt_flag & flagMask) == expFlag) {                 \
                if (renderMode & XGL_RENDER_DRAW_BUFFER)            \
                    XDrawLine(display, *pDrawBuf, gc, x1, y1, x2, y2);  \
                if (renderMode & XGL_RENDER_DISPLAY_BUFFER)         \
                    XDrawLine(display, *pDisplayBuf, gc, x1, y1, x2, y2); \
            }                                                       \
            x1 = x2;                                                \
            y1 = y2;                                                \
            XGLI_INCR(xglpts, pt_type*, geom_step_size);            \
            XGLI_INCR(pt_flag, Xgl_usgn32*, flag_step_size);        \
        }                                                           \
        if ((*pt_flag0 & flagMask) == expFlag)                      \
            if (renderMode & XGL_RENDER_DRAW_BUFFER)                \
                XDrawLine(display, *pDrawBuf, gc, x1, y1, x0, y0);  \
            if (renderMode & XGL_RENDER_DISPLAY_BUFFER)             \
                XDrawLine(display, *pDisplayBuf, gc, x1, y1, x0, y0); \
    } else {                                                        \
        for (long j = 0; j < num_points; j++) {                     \
            xpts[j].x = (short)xglpts->x;                           \
            xpts[j].y = (short)xglpts->y;                           \
            XGLI_INCR(xglpts, pt_type*, geom_step_size);            \
        }                                                           \
        xpts[num_points].x = xpts[0].x;                             \
        xpts[num_points].y = xpts[0].y;                             \
                                                                    \
        if (renderMode & XGL_RENDER_DRAW_BUFFER)                    \
            XDrawLines(display, *pDrawBuf, gc, xpts, (int)num_points + 1, \
                CoordModeOrigin);                                   \
        if (renderMode & XGL_RENDER_DISPLAY_BUFFER)                 \
            XDrawLines(display, *pDisplayBuf, gc, xpts, (int)num_points + 1, \
                CoordModeOrigin);                                   \
    }

#define  XLIB_FILL_TRIANGLE_STRIP(xpts, surf_fill_style, pt_flag, drawBuf) \
{                                                                   \
    SET_X_FOREGROUND(fg_color)                                      \
    XFillPolygon(display, drawBuf, gc, xpts, 3, Convex, CoordModeOrigin); \
    if (edge_flag) {                                                \
        if (surf_fill_style != XGL_SURF_FILL_SOLID) {               \
            fillStyle = XGL_SURF_FILL_SOLID;                        \
            XSetFillStyle(display, gc, FillSolid);                  \
        }                                                           \
        SET_X_FOREGROUND(edge_color)                                \
        if (edge_style == XGL_LINE_ALT_PATTERNED)                   \
             SET_X_BACKGROUND(edge_altcolor)                        \
        xpts[3].x = xpts[0].x;                                      \
        xpts[3].y = xpts[0].y;                                      \
                                                                    \
        if (pt_has_flag) {                                          \
            Xgl_usgn32* pt_flag0 = pt_flag;                         \
            XGLI_INCR(pt_flag, Xgl_usgn32*, flag_step_size);        \
            if ((*pt_flag & flagMask) == XGL_DRAW_EDGE)             \
                XDrawLine(display, drawBuf, gc, (int)xpts[0].x,     \
                    (int)xpts[0].y, (int)xpts[1].x, (int)xpts[1].y); \
            XGLI_INCR(pt_flag, Xgl_usgn32*, flag_step_size);        \
            if ((*pt_flag & flagMask) == XGL_DRAW_EDGE)             \
                XDrawLine(display, drawBuf, gc, (int)xpts[1].x,     \
                    (int)xpts[1].y, (int)xpts[2].x, (int)xpts[2].y); \
            if ((*pt_flag & prevFlagMask) == XGL_DRAW_PREV_EDGE)    \
                XDrawLine(display, drawBuf, gc, (int)xpts[2].x,     \
                    (int)xpts[2].y, (int)xpts[3].x, (int)xpts[3].y); \
            pt_flag = pt_flag0;                                     \
        } else {                                                    \
            XDrawLines(display, drawBuf, gc, xpts, 4, CoordModeOrigin); \
        }                                                           \
                                                                    \
        if (surf_fill_style != XGL_SURF_FILL_SOLID)                 \
            SET_X_FILL_STYLE(surf_fill_style)                       \
                                                                    \
        if ((surf_fill_style == XGL_SURF_FILL_OPAQUE_STIPPLE) &&    \
           (edge_style == XGL_LINE_ALT_PATTERNED))                  \
           SET_X_BACKGROUND(bg_color)                               \
    }                                                               \
}

#define  XLIB_HOLLOW_TRIANGLE_STRIP(xpts, pt_flag, drawBuf)         \
{                                                                   \
    SET_X_FOREGROUND(fg_color)                                      \
    if (pt_has_flag) {                                              \
        Xgl_usgn32* pt_flag0 = pt_flag;                             \
        XGLI_INCR(pt_flag, Xgl_usgn32*, flag_step_size);            \
        if ((*pt_flag & flagMask) == XGL_DRAW_EDGE)                 \
            XDrawLine(display, drawBuf, gc, (int)xpts[0].x,         \
                (int)xpts[0].y, (int)xpts[1].x, (int)xpts[1].y);    \
        XGLI_INCR(pt_flag, Xgl_usgn32*, flag_step_size);            \
        if ((*pt_flag & flagMask) == XGL_DRAW_EDGE)                 \
            XDrawLine(display, drawBuf, gc, (int)xpts[1].x,         \
                (int)xpts[1].y, (int)xpts[2].x, (int)xpts[2].y);    \
        if ((*pt_flag & prevFlagMask) == XGL_DRAW_PREV_EDGE)        \
            XDrawLine(display, drawBuf, gc, (int)xpts[2].x,         \
                (int)xpts[2].y, (int)xpts[3].x, (int)xpts[3].y);    \
        pt_flag = pt_flag0;                                         \
    } else {                                                        \
        XDrawLines(display, drawBuf, gc, xpts, 4, CoordModeOrigin); \
    }                                                               \
    if (edge_flag) {                                                \
        SET_X_LINE_ATTRIBUTES(edge_width, edge_style, edge_cap, edge_join) \
        SET_X_FOREGROUND(edge_color)                                \
        if (edge_style == XGL_LINE_ALT_PATTERNED)                   \
            SET_X_BACKGROUND(edge_altcolor)                         \
        if (pt_has_flag) {                                          \
            Xgl_usgn32* pt_flag0 = pt_flag;                         \
            XGLI_INCR(pt_flag, Xgl_usgn32*, flag_step_size);        \
            if ((*pt_flag & flagMask) == XGL_DRAW_EDGE)             \
                XDrawLine(display, drawBuf, gc, (int)xpts[0].x,     \
                    (int)xpts[0].y, (int)xpts[1].x, (int)xpts[1].y); \
            XGLI_INCR(pt_flag, Xgl_usgn32*, flag_step_size);        \
            if ((*pt_flag & flagMask) == XGL_DRAW_EDGE)             \
                XDrawLine(display, drawBuf, gc, (int)xpts[1].x,     \
                    (int)xpts[1].y, (int)xpts[2].x, (int)xpts[2].y); \
            if ((*pt_flag & prevFlagMask) == XGL_DRAW_PREV_EDGE)    \
                XDrawLine(display, drawBuf, gc, (int)xpts[2].x,     \
                    (int)xpts[2].y, (int)xpts[3].x, (int)xpts[3].y); \
            pt_flag = pt_flag0;                                     \
        } else {                                                    \
            XDrawLines(display, drawBuf, gc, xpts, 4, CoordModeOrigin); \
        }                                                           \
        XSetLineAttributes(display, gc, 0, LineSolid, CapButt, JoinMiter); \
    }                                                               \
}

#define  XLIB_TRIANGLE_STRIP_EDGE(xpts, pt_flag, flag_step_size, drawBuf) \
    if (pt_has_flag) {                                              \
        Xgl_usgn32* pt_flag0 = pt_flag;                             \
        XGLI_INCR(pt_flag, Xgl_usgn32*, flag_step_size);            \
        if ((*pt_flag & flagMask) == XGL_DRAW_EDGE)                 \
            XDrawLine(display, drawBuf, gc, (int)xpts[0].x,         \
                (int)xpts[0].y, (int)xpts[1].x, (int)xpts[1].y);    \
        XGLI_INCR(pt_flag, Xgl_usgn32*, flag_step_size);            \
        if ((*pt_flag & flagMask) == XGL_DRAW_EDGE)                 \
            XDrawLine(display, drawBuf, gc, (int)xpts[1].x,         \
                (int)xpts[1].y, (int)xpts[2].x, (int)xpts[2].y);    \
        if ((*pt_flag & prevFlagMask) == XGL_DRAW_PREV_EDGE)        \
            XDrawLine(display, drawBuf, gc, (int)xpts[2].x,         \
                (int)xpts[2].y, (int)xpts[0].x, (int)xpts[0].y);    \
        pt_flag = pt_flag0;                                         \
    } else                                                          \
        XDrawLines(display, drawBuf, gc, xpts, 4, CoordModeOrigin);

#define XLIB_FILL_FIRST_TRIANGLE_STAR(xpts, surf_fill_style, pt_flag, drawBuf) \
{                                                                   \
    XFillPolygon(display, drawBuf, gc, xpts, 3, Convex, CoordModeOrigin); \
    if (edge_flag) {                                                \
        if (surf_fill_style != XGL_SURF_FILL_SOLID) {               \
            fillStyle = XGL_SURF_FILL_SOLID;                        \
            XSetFillStyle(display, gc, FillSolid);                  \
        }                                                           \
        SET_X_FOREGROUND(edge_color)                                \
        if (edge_style == XGL_LINE_ALT_PATTERNED)                   \
            SET_X_BACKGROUND(edge_altcolor)                         \
                                                                    \
        if (pt_has_flag) {                                          \
            if ((*pt_flag & flagMask) == XGL_DRAW_EDGE)             \
                XDrawLine(display, drawBuf, gc, (int)xpts[0].x,     \
                    (int)xpts[0].y, (int)xpts[1].x, (int)xpts[1].y);\
        } else {                                                    \
            xpts[3] = xpts[0];                                      \
            XDrawLines(display, drawBuf, gc, xpts, 4, CoordModeOrigin); \
        }                                                           \
        if (surf_fill_style != XGL_SURF_FILL_SOLID)                 \
            SET_X_FILL_STYLE(surf_fill_style)                       \
        if ((surf_fill_style == XGL_SURF_FILL_OPAQUE_STIPPLE) &&    \
            (edge_style == XGL_LINE_ALT_PATTERNED))                 \
            SET_X_BACKGROUND(bg_color)                              \
        SET_X_FOREGROUND(fg_color)                                  \
    }                                                               \
}

#define XLIB_FILL_TRIANGLE_STAR(xpts, surf_fill_style, pt_flag, drawBuf) \
{                                                                   \
    XFillPolygon(display, drawBuf, gc, xpts, 3, Convex,             \
        CoordModeOrigin);                                           \
    if (edge_flag) {                                                \
        if (surf_fill_style != XGL_SURF_FILL_SOLID) {               \
            fillStyle = XGL_SURF_FILL_SOLID;                        \
            XSetFillStyle(display, gc, FillSolid);                  \
        }                                                           \
        SET_X_FOREGROUND(edge_color)                                \
        if (edge_style == XGL_LINE_ALT_PATTERNED)                   \
            SET_X_BACKGROUND(edge_altcolor)                         \
                                                                    \
        if (pt_has_flag) {                                          \
            if ((*pt_flag & flagMask) == XGL_DRAW_EDGE)             \
                XDrawLine(display, drawBuf, gc, (int)xpts[1].x,     \
                    (int)xpts[1].y, (int)xpts[2].x, (int)xpts[2].y); \
            if ((*pt_flag & prevFlagMask) == XGL_DRAW_PREV_EDGE)    \
                XDrawLine(display, drawBuf, gc, (int)xpts[1].x,     \
                    (int)xpts[1].y, (int)xpts[2].x, (int)xpts[2].y);\
        } else {                                                    \
            xpts[3] = xpts[0];                                      \
            XDrawLines(display, drawBuf, gc, xpts, 4, CoordModeOrigin); \
        }                                                           \
                                                                    \
        if (surf_fill_style != XGL_SURF_FILL_SOLID)                 \
            SET_X_FILL_STYLE(surf_fill_style)                       \
        if ((surf_fill_style == XGL_SURF_FILL_OPAQUE_STIPPLE) &&    \
            (edge_style == XGL_LINE_ALT_PATTERNED))                 \
            SET_X_BACKGROUND(bg_color)                              \
        SET_X_FOREGROUND(fg_color)                                  \
    }                                                               \
}

#define XLIB_HOLLOW_FIRST_TRIANGLE_STAR(xpts, pt_flag, drawBuf) \
{                                                                   \
    if (pt_has_flag) {                                              \
        if ((*pt_flag & flagMask) == XGL_DRAW_EDGE)                 \
            XDrawLine(display, drawBuf, gc, (int)xpts[0].x,         \
                (int)xpts[0].y, (int)xpts[1].x, (int)xpts[1].y);    \
    } else {                                                        \
        xpts[3] = xpts[0];                                          \
        XDrawLines(display, drawBuf, gc, xpts, 4, CoordModeOrigin); \
    }                                                               \
    if (edge_flag) {                                                \
        SET_X_LINE_ATTRIBUTES(edge_width, edge_style, edge_cap, edge_join) \
        SET_X_FOREGROUND(edge_color)                                \
        if (edge_style == XGL_LINE_ALT_PATTERNED)                   \
            SET_X_BACKGROUND(edge_altcolor)                         \
                                                                    \
        if (pt_has_flag) {                                          \
            if ((*pt_flag & flagMask) == XGL_DRAW_EDGE)             \
                XDrawLine(display, drawBuf, gc, (int)xpts[0].x,     \
                    (int)xpts[0].y, (int)xpts[1].x, (int)xpts[1].y);\
        } else {                                                    \
            xpts[3] = xpts[0];                                      \
            XDrawLines(display, drawBuf, gc, xpts, 4, CoordModeOrigin); \
        }                                                           \
        SET_X_FOREGROUND(fg_color)                                  \
        XSetLineAttributes(display, gc, 0, LineSolid, CapButt, JoinMiter); \
    }                                                               \
}

#define XLIB_HOLLOW_TRIANGLE_STAR(xglpts, xpts, drawBuf)            \
{                                                                   \
    if (pt_has_flag) {                                              \
        if ((*pt_flag & flagMask) == XGL_DRAW_EDGE)                 \
            XDrawLine(display, drawBuf, gc, (int)xpts[1].x,         \
                (int)xpts[1].y, (int)xpts[2].x, (int)xpts[2].y);    \
        if ((*pt_flag & prevFlagMask) == XGL_DRAW_PREV_EDGE)        \
            XDrawLine(display, drawBuf, gc, (int)xpts[2].x,         \
                (int)xpts[2].y, (int)xpts[0].x, (int)xpts[0].y);    \
    } else {                                                        \
        xpts[3] = xpts[0];                                          \
        XDrawLines(display, drawBuf, gc, xpts, 4, CoordModeOrigin); \
    }                                                               \
    if (edge_flag) {                                                \
        SET_X_LINE_ATTRIBUTES(edge_width, edge_style, edge_cap, edge_join) \
        SET_X_FOREGROUND(edge_color)                                \
        if (edge_style == XGL_LINE_ALT_PATTERNED)                   \
            SET_X_BACKGROUND(edge_altcolor)                         \
        if (pt_has_flag) {                                          \
            if ((*pt_flag & flagMask) == XGL_DRAW_EDGE)             \
                XDrawLine(display, drawBuf, gc, (int)xpts[1].x,     \
                    (int)xpts[1].y, (int)xpts[2].x, (int)xpts[2].y); \
            if ((*pt_flag & prevFlagMask) == XGL_DRAW_PREV_EDGE)    \
                XDrawLine(display, drawBuf, gc, (int)xpts[1].x,     \
                    (int)xpts[1].y, (int)xpts[2].x, (int)xpts[2].y);\
        } else {                                                    \
            xpts[3] = xpts[0];                                      \
            XDrawLines(display, drawBuf, gc, xpts, 4, CoordModeOrigin); \
        }                                                           \
        SET_X_FOREGROUND(fg_color)                                  \
        XSetLineAttributes(display, gc, 0, LineSolid, CapButt, JoinMiter); \
    }                                                               \
}

#define XLIB_FIRST_TRIANGLE_STAR_EDGE(xpts, pt_flag, drawBuf)       \
{                                                                   \
    if (pt_has_flag) {                                              \
        if ((*pt_flag & flagMask) == XGL_DRAW_EDGE)                 \
            XDrawLine(display, drawBuf, gc, (int)xpts[0].x,         \
                (int)xpts[0].y, (int)xpts[1].x, (int)xpts[1].y);    \
    } else {                                                        \
        xpts[3] = xpts[0];                                          \
        XDrawLines(display, drawBuf, gc, xpts, 4, CoordModeOrigin); \
    }                                                               \
}

#define XLIB_TRIANGLE_STAR_EDGE(xglpts, xpts, drawBuf)              \
{                                                                   \
    if (pt_has_flag) {                                              \
        if ((*pt_flag & flagMask) == XGL_DRAW_EDGE)                 \
            XDrawLine(display, drawBuf, gc, (int)xpts[1].x,         \
                (int)xpts[1].y, (int)xpts[2].x, (int)xpts[2].y);    \
        if ((*pt_flag & prevFlagMask) == XGL_DRAW_PREV_EDGE)        \
            XDrawLine(display, drawBuf, gc, (int)xpts[1].x,         \
                (int)xpts[1].y, (int)xpts[2].x, (int)xpts[2].y);    \
    } else {                                                        \
        xpts[3] = xpts[0];                                          \
        XDrawLines(display, drawBuf, gc, xpts, 4, CoordModeOrigin); \
    }                                                               \
}

//
//  Macros for Circles, Ellipse, Arcs & Elliptic Arcs
//
#define XLIB_CIRC_PTRS_INCR                                         \
    XGLI_INCR(center, Xgl_pt_flag_f2d*, center_step);               \
    XGLI_INCR(radius, Xgl_usgn32*, radius_step);

#define XLIB_ARC_PTRS_INCR                                          \
    XLIB_CIRC_PTRS_INCR                                             \
    XGLI_INCR(start_angle, float*, start_angle_step);               \
    XGLI_INCR(stop_angle, float*, stop_angle_step);

#define XLIB_ELL_PTRS_INCR                                          \
    XGLI_INCR(center, Xgl_pt_flag_f2d*, center_step);               \
    XGLI_INCR(major_axis, Xgl_usgn32*, major_axis_step);            \
    XGLI_INCR(minor_axis, Xgl_usgn32*, major_axis_step);            \
    XGLI_INCR(rot_angle, float*, rot_angle_step);

#define XLIB_ELLARC_PTRS_INCR                                       \
    XLIB_ELL_PTRS_INCR                                              \
    XGLI_INCR(start_angle, float*, start_angle_step);               \
    XGLI_INCR(stop_angle, float*, stop_angle_step);                 \
    XGLI_INCR(start_point, Xgl_pt_f2d*, start_point_step);          \
    XGLI_INCR(stop_point, Xgl_pt_f2d*, stop_point_step);


#define XLIB_ELL_FILL_EDGE(xarcsj, drawBuf)                         \
{                                                                   \
    XFillArc(display, drawBuf, gc, (int)xarcsj.x, (int)xarcsj.y,    \
        (unsigned int)xarcsj.width, (unsigned int)xarcsj.height,    \
        (int)xarcsj.angle1, (int)xarcsj.angle2);                    \
    if (center->flag) {                                             \
        if (surf_fill_style != XGL_SURF_FILL_SOLID) {               \
            fillStyle = XGL_SURF_FILL_SOLID;                        \
            XSetFillStyle(display, gc, FillSolid);                  \
        }                                                           \
        SET_X_FOREGROUND(edge_color)                                \
        if (edge_style == XGL_LINE_ALT_PATTERNED)                   \
            SET_X_BACKGROUND(edge_altcolor)                         \
                                                                    \
        XDrawArc(display, drawBuf, gc, (int)xarcsj.x, (int)xarcsj.y, \
            (unsigned int)xarcsj.width, (unsigned int)xarcsj.height, \
            (int)xarcsj.angle1, (int)xarcsj.angle2);                \
                                                                    \
        if (surf_fill_style != XGL_SURF_FILL_SOLID)                 \
            SET_X_FILL_STYLE(surf_fill_style)                       \
        SET_X_FOREGROUND(surf_color)                                \
        if (surf_fill_style == XGL_SURF_FILL_OPAQUE_STIPPLE)        \
            SET_X_BACKGROUND(bg_color)                              \
    }                                                               \
}

#define XLIB_ELL_HOLLOW_EDGE(xarcsj, drawBuf)                       \
{                                                                   \
    XDrawArc(display, drawBuf, gc, (int)xarcsj.x, (int)xarcsj.y,    \
        (unsigned int)xarcsj.width, (unsigned int)xarcsj.height,    \
        (int)xarcsj.angle1, (int)xarcsj.angle2);                    \
    if (center->flag) {                                             \
        SET_X_LINE_ATTRIBUTES(edge_width, edge_style, edge_cap, edge_join) \
        SET_X_FOREGROUND(edge_color)                                \
                                                                    \
        XDrawArc(display, drawBuf, gc, (int)xarcsj.x, (int)xarcsj.y, \
            (unsigned int)xarcsj.width, (unsigned int)xarcsj.height, \
            (int)xarcsj.angle1, (int)xarcsj.angle2);                \
                                                                    \
        SET_X_FOREGROUND(surf_color)                                \
        XSetLineAttributes(display, gc, 0, LineSolid, CapButt, JoinMiter); \
    }                                                               \
}

#define XLIB_ELLARC_FILL_EDGE(xarcsj, drawBuf)                      \
{                                                                   \
    XFillArc(display, drawBuf, gc, (int)xarcsj.x, (int)xarcsj.y,    \
        (unsigned int)xarcsj.width, (unsigned int)xarcsj.height,    \
        (int)xarcsj.angle1, (int)xarcsj.angle2);                    \
                                                                    \
    if (center->flag) {                                             \
        if (surf_fill_style != XGL_SURF_FILL_SOLID) {               \
            fillStyle = XGL_SURF_FILL_SOLID;                        \
            XSetFillStyle(display, gc, FillSolid);                  \
        }                                                           \
        SET_X_FOREGROUND(edge_color)                                \
        if (edge_style == XGL_LINE_ALT_PATTERNED)                   \
            SET_X_BACKGROUND(edge_altcolor)                         \
                                                                    \
        XDrawArc(display, drawBuf, gc, (int)xarcsj.x, (int)xarcsj.y, \
            (unsigned int)xarcsj.width, (unsigned int)xarcsj.height, \
            (int)xarcsj.angle1, (int)xarcsj.angle2);                \
                                                                    \
        if (arc_fill_style == XGL_ARC_SECTOR) {                     \
            XPoint xpts[3];                                         \
            xpts[0].x = (short)start_point->x;                      \
            xpts[0].y = (short)start_point->y;                      \
            xpts[1].x = (short)center->x;                           \
            xpts[1].y = (short)center->y;                           \
            xpts[2].x = (short)stop_point->x;                       \
            xpts[2].y = (short)stop_point->y;                       \
            XDrawLines(display, drawBuf, gc, xpts, 3, CoordModeOrigin); \
        } else {                                                    \
            XPoint xpts[2];                                         \
            xpts[0].x = (short)start_point->x;                      \
            xpts[0].y = (short)start_point->y;                      \
            xpts[1].x = (short)stop_point->x;                       \
            xpts[1].y = (short)stop_point->y;                       \
            XDrawLines(display, drawBuf, gc, xpts, 2, CoordModeOrigin); \
        }                                                           \
        if (surf_fill_style != XGL_SURF_FILL_SOLID)                 \
            SET_X_FILL_STYLE(surf_fill_style)                       \
        SET_X_FOREGROUND(surf_color)                                \
        if (surf_fill_style == XGL_SURF_FILL_OPAQUE_STIPPLE)        \
            SET_X_BACKGROUND(bg_color)                              \
    }                                                               \
}


#define XLIB_ELLARC_HOLLOW(x, y, width, height, angle1, angle2, drawBuf) \
{                                                                   \
    XDrawArc(display, drawBuf, gc, x, y, width, height, angle1, angle2); \
    if (arc_fill_style == XGL_ARC_SECTOR) {                         \
        xpts[0].x = (short)start_point->x;                          \
        xpts[0].y = (short)start_point->y;                          \
        xpts[2].x = (short)stop_point->x;                           \
        xpts[2].y = (short)stop_point->y;                           \
        xpts[1].x = (short )center->x;                              \
        xpts[1].y = (short )center->y;                              \
                                                                    \
        XDrawLines(display, drawBuf, gc, xpts, 3, CoordModeOrigin); \
                                                                    \
        if (edge_flag && center->flag) {                            \
            SET_X_FOREGROUND(edge_color)                            \
            SET_X_LINE_ATTRIBUTES(edge_width, edge_style, edge_cap, edge_join) \
            XDrawArc(display, drawBuf, gc,                          \
                x, y, width, height, angle1, angle2);               \
            XDrawLines(display, drawBuf, gc,                        \
                xpts, 3, CoordModeOrigin);                          \
            SET_X_FOREGROUND(surf_color)                            \
            XSetLineAttributes(display, gc, 0, LineSolid, CapButt, JoinMiter); \
        }                                                           \
    } else {                                                        \
        xpts[0].x = (short)start_point->x;                          \
        xpts[0].y = (short)start_point->y;                          \
        xpts[1].x = (short)stop_point->x;                           \
        xpts[1].y = (short)stop_point->y;                           \
                                                                    \
        XDrawLines(display, drawBuf, gc, xpts, 1, CoordModeOrigin); \
                                                                    \
        if (edge_flag && center->flag) {                            \
           SET_X_FOREGROUND(edge_color)                             \
           SET_X_LINE_ATTRIBUTES(edge_width, edge_style, edge_cap, edge_join) \
           XDrawArc(display, drawBuf, gc,                           \
               x, y, width, height, angle1, angle2);                \
           XDrawLines(display, drawBuf, gc,                         \
               xpts, 1, CoordModeOrigin);                           \
           SET_X_FOREGROUND(surf_color)                             \
           XSetLineAttributes(display, gc, 0, LineSolid, CapButt, JoinMiter); \
        }                                                           \
    }                                                               \
}

#define XLIB_ELLARC_EMPTY_EDGE(x, y, width, height, angle1, angle2, drawBuf) \
{                                                                   \
    XDrawArc(display, drawBuf, gc, x, y, width, height, angle1, angle2); \
                                                                    \
    if (arc_fill_style == XGL_ARC_SECTOR) {                         \
        xpts[0].x = (short)start_point->x;                          \
        xpts[0].y = (short)start_point->y;                          \
        xpts[2].x = (short)stop_point->x;                           \
        xpts[2].y = (short)stop_point->y;                           \
        xpts[1].x = (short )center->x;                              \
        xpts[1].y = (short )center->y;                              \
                                                                    \
        XDrawLines(display, drawBuf, gc, xpts, 3, CoordModeOrigin); \
    } else {                                                        \
        xpts[0].x = (short)start_point->x;                          \
        xpts[0].y = (short)start_point->y;                          \
        xpts[1].x = (short)stop_point->x;                           \
        xpts[1].y = (short)stop_point->y;                           \
                                                                    \
        XDrawLines(display, drawBuf, gc, xpts, 1, CoordModeOrigin); \
    }                                                               \
}

#endif  _XGLI_XLIBMACRO_H
