/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _DPCTXXLIB_H
#define _DPCTXXLIB_H

#pragma ident  "@(#)DpCtxXlib.h 1.50 92/10/23 SMI"

#include <malloc.h>
#include <X11/Xlib.h>
#include "xgl/xgl.h"
#include "xgli/Context.h"
#include "xgli/Context3d.h"
#include "xgli/Context2d.h"
#include "xgli/StrokeGroup3d.h"
#include "xgli/Cmap.h"
#include "XlibMacro.h"
#include "DpLibXlib.h"

class XglRasterWin;


//
// Purpose:
//  Used to share common data and functions for XglDpCtx[23]dXlib.
//
// Derived Classes:
//  XglDpCtx[23]dXlib
//
// 
// Macros instead of inline member functions of XglDpCtxXlib are used 
// because switch statements cannot be inlined.
//
// GET_X_CAP_STYLE(xgl_cap_style, xCapStyle)
//     Set xCapStyle as the cooresponding X cap style to xgl_cap_style
//
// GET_X_JOIN_STYLE(xgl_join_style, xJoinStyle)     
//     Set xJoinStyle as the cooresponding X join style to xgl_join_style
//
// GET_X_LINE_STYLE(xgl_line_style, xLineStyle) 
//     Set xLineStyle as the cooresponding X line style to xgl_line_style
//
// GET_X_LINE_WIDTH(xgl_width_scale_factor, xLineWidth)
//     Set xLineWidth as the cooresponding X line width to xgl_line_width
//
// SET_X_LINE_ATTRIBUTES(xgl_width_scale_factort, xgl_line_style,
//                       xgl_cap_style, xgl_join_style)
//     Set X line attributes in GC without updating xCached attrs.
//
// RESTORE_X_LINE_ATTRIBUTES
//     Restore X line attributes (after use for edges, etc)
//
// SET_X_FILL_STYLE(xgl_surf_fill_style)    
//     Call XSetFillStyle if xgl_surf_fill_style is different from fillStyle
//
// SET_X_FILL_RULE(xgl_surf_interior_rule)
//     Call XSetFillRule if xgl_surf_interior_rule is different from fillRule
//
// SET_X_ARC_MODE(xgl_arc_fill_style)
//     Call XSetArcMode if xgl_arc_fill_style is different from arcFillStyle
//
// SET_X_FOREGROUND(new_xgl_fg_color)
//     Set X Foreground Color if new_xgl_fg_color is different from the 
//     current fgColor
//
// SET_X_BACKGROUND(new_xgl_bg_color)
//     Set X Background Color if new_xgl_bg_color is different from the 
//     current bgColor
//
// SET_X_WIN_BACKGROUND()
//     Set X Window Background Color if window background (context 
//     background) has changed
//

enum Xlib_color_selector { XLIB_CTX, XLIB_FACET, XLIB_1ST_VERTEX };

class XglDpCtxXlib {
protected:
    XglDpCtxXlib(XglContext*, XglRasterWin*);
    ~XglDpCtxXlib();

    // Functions used by 2d/3d Li1 functions
    int                sharedLi1NewFrame(const Xgl_bounds_d2d*, Xgl_ctx_new_frame_action,XglUpdateTable&);
    int                sharedLi1CopyBuffer(Xgl_bounds_i2d*, Xgl_pt_i2d*, XglRaster*, XglUpdateTable&);
    int                sharedLi1SetPixel(Xgl_pt_i2d*, Xgl_color*, XglUpdateTable&);
    int                sharedLi1GetPixel(Xgl_pt_i2d*, Xgl_color*, Xgl_boolean*);
    int                sharedLi1Flush(Xgl_usgn32);

    // Attributes Mapping Functions
    //     Map XGL Context attributes to X GC attributes
    int             getXFunction(const Xgl_rop_mode) const;

    // Internal functions for Multipolyline
    void                handleMplineChanges(const XglStrokeGroup*, XglUpdateTable&);
    void                handleLinePatternChanges(const XglStrokeGroup*);
    void                restoreMplineChanges();

    // Cached object handles
    XglContext*         baseCtx;       // cached Context, can be 2D or 3D
    XglRasterWin*       device;        // TODO: Do we need to cache this?
    GC                  gc;            // xlib graphics context

    // X window descriptor information
    Display*            display;       // pointer to X display
    int                 screen;        // X screen number
    Drawable            window;        // X window or drawable from server
    Visual*             visual;        // X Visual info
    Drawable*           pDrawBuf;      // pointer to DpDev's draw buffer
    Drawable*           pDisplayBuf;   // pointer to DpDev's draw buffer
                                       // <=> window when single buffering
    

    // Cached XGL attributes - current values in GC
    // Cache these color states for comparison between primitive calls
    Xgl_color           fgColor;       // current GC foreground color
    Xgl_color           bgColor;       // current GC background color
    Xgl_rop_mode        rop;           // current GC rop
    Xgl_usgn32          plane_mask;    // current GC plane_mask
    Xgl_surf_fill_style fillStyle;     // always set to FillSolid for multipolyline with width > 0
    int                 xFillStyle;
    Xgl_interior_rule   fillRule;      // better cache it than check from update table
    Xgl_arc_fill_style  arcFillStyle;

    int                 xDashDataSize; // XGL_LPAT_DATA_SIZE: memory allocated
    char*               xDashList;     // XGL_LPAT_DATA
                                       // Keep it around, don't malloc and free every time

    // Cached X attributes: 1-to-1 match to those in Context
    // The first four need to be set through XSetLineAttributes() together
    Xgl_line_cap        xglCapStyle;
    int                 xCapStyle;     // CapNotLast, CapButt, CapRound, CapProjecting 
    Xgl_line_join       xglLineJoin;
    int                 xJoinStyle;    // JoinMiter, JoinRound, JoinBevel
    Xgl_line_style      xglLineStyle;
    int                 xLineStyle;    // LineSolid, LineOnOffDash, LineDoubleDash
    float               xglLineWidthScaleFactor;
    int                 xLineWidth;    // line width

    Xgl_pt_i2d          xTSOrigin;     // current TSOrigin in GC

    long                xMaxArcs;      // max no of arcs in one XDrawArcs call
                                       // max no of arcs in one XFillArcs call
    long                xMaxLinePts;   // max no of pts in one XDrawLines call
    long                xMaxPts;       // max no of pts in one XDrawPoints call
    long                xMaxRects;     // max no of rects in one XDrawRectangles call
                                       // max no of rects in one XFillRevtangles call

    XPoint*             xPts;         // Array of XPoint's
    long                xNPts;        // No. of points in xPts

    XArc*               xArcs;        // Array of XArc's
    long                xNArcs;       // No. of arcs in xArcs

    XRectangle*         xRects;       // Array of XRectangles's
    long                xNRects;      // No. of Rectangles in xArcs

};



inline
int XglDpCtxXlib::getXFunction(const Xgl_rop_mode rop_mode) const
{
    return XglDpLibXlib::xRop[rop_mode];
}


//
// Restore any setting to the X GC that is different from what's in
// the current context.  Normally these settings were done to handle
// semantic difference between XGL and Xlib line drawing behavior
//
inline 
void XglDpCtxXlib::restoreMplineChanges()
{
    TRACE("XglDpCtxXlib::restoreMplineChanges - if any"); 
 
    // restored fillStyle setting changes from handleMplineChanges()
    if (xLineWidth != 0 && fillStyle != XGL_SURF_FILL_SOLID)
        XSetFillStyle(display, gc, fillStyle);
 
    // TODO: restore background color for XGL_LINE_ALT_PATTERNED
    //       See X GC LineDoubleDash
    if (xLineStyle == LineDoubleDash) {
/*  TODO: 2.0 xlib_mpline.cpp/xgli_xlib_3d_mpline():
  // restore background color
  if (attrs->line_style == XGL_LINE_ALT_PATTERNED) {
    XSetBackground(display, gc, xlib_ctx_info->background);
  }
*/
    }
}


//
// Macros instead of inline member functions are used below as switch 
// statements cannot be inlined
//

// 
// Operators to map XGL Context attributes to X GC attributes
//

// map cur_stroke cap style to X GC cap_style
#define  GET_X_CAP_STYLE(xgl_cap_style, xCapStyle)                  \
{                                                                   \
    switch (xgl_cap_style) {                                        \
        case XGL_CAP_BUTT:                                          \
        default:            /* default to CapButt */                \
                xCapStyle = CapButt;                                \
                break;                                              \
        case XGL_CAP_ROUND:                                         \
                xCapStyle = CapRound;                               \
                break;                                              \
        case XGL_CAP_SQUARE:                                        \
                xCapStyle = CapProjecting;                          \
                break;                                              \
    }                                                               \
}
        

// map cur_stroke join style to X GC join_style
#define  GET_X_JOIN_STYLE(xgl_join_style, xJoinStyle)               \
{                                                                   \
    switch (xgl_join_style) {                                       \
        case XGL_JOIN_MITER:                                        \
        default:            /* default to JoinMiter */              \
                xJoinStyle = JoinMiter;                             \
                break;                                              \
        case XGL_JOIN_ROUND:                                        \
                xJoinStyle = JoinRound;                             \
                break;                                              \
        case XGL_JOIN_BEVEL:                                        \
                xJoinStyle = JoinBevel;                             \
                break;                                              \
    }                                                               \
}


// map cur_stroke line style to X GC line_style
#define  GET_X_LINE_STYLE(xgl_line_style, xLineStyle)               \
{                                                                   \
    switch (xgl_line_style) {                                       \
        case XGL_LINE_SOLID:                                        \
        default:            /* default to LineSolid */              \
                xLineStyle = LineSolid;                             \
                break;                                              \
        case XGL_LINE_PATTERNED:                                    \
                xLineStyle = LineOnOffDash;                         \
                break;                                              \
        case XGL_LINE_ALT_PATTERNED:                                \
                xLineStyle = LineDoubleDash;                        \
                break;                                              \
    }                                                               \
}


// translate line width to X GC line_width
#define  GET_X_LINE_WIDTH(xgl_width_scale_factor, xLineWidth)       \
{                                                                   \
    /* TODO: is this the correct translation?? */                   \
    xLineWidth =(int) (xgl_width_scale_factor + 0.5);               \
                                                                    \
    if (xLineWidth <= 1)    xLineWidth = 0;                         \
}


// set line attributes to X GC without updating X cached attrs
#define SET_X_LINE_ATTRIBUTES(xgl_width_scale_factor, xgl_line_style, xgl_cap_style, xgl_join_style) { \
    int    lineWidth, lineStyle, capStyle, joinStyle;               \
                                                                    \
    GET_X_LINE_WIDTH(xgl_width_scale_factor, lineWidth)             \
                                                                    \
    GET_X_LINE_STYLE(xgl_line_style, lineStyle)                     \
                                                                    \
    GET_X_CAP_STYLE(xgl_cap_style, capStyle)                        \
                                                                    \
    GET_X_JOIN_STYLE(xgl_join_style, joinStyle)                     \
                                                                    \
    XSetLineAttributes(display, gc, lineWidth, lineStyle, capStyle, joinStyle); \
}

// restore gc line attributes
#define RESTORE_X_LINE_ATTRIBUTES                                   \
    XSetLineAttributes(display, gc, xLineWidth, xLineStyle, xCapStyle, xJoinStyle);

// set surface fill style as X GC fill style
#define  SET_X_FILL_STYLE(xgl_surf_fill_style)                      \
{                                                                   \
    if (fillStyle != xgl_surf_fill_style) {                         \
        fillStyle = xgl_surf_fill_style; /* reset current fill style */ \
        switch (fillStyle) {    /* both for 2D & 3D */              \
            case XGL_SURF_FILL_SOLID:                               \
            default:            /* default to FillSolid */          \
                xFillStyle = FillSolid;                             \
                XSetFillStyle(display, gc, FillSolid);              \
                break;                                              \
            case XGL_SURF_FILL_STIPPLE:                             \
                xFillStyle = FillStippled;                          \
                XSetFillStyle(display, gc, FillStippled);           \
                break;                                              \
            case XGL_SURF_FILL_OPAQUE_STIPPLE:                      \
                xFillStyle = FillOpaqueStippled;                    \
                XSetFillStyle(display, gc, FillOpaqueStippled);     \
                break;                                              \
            case XGL_SURF_FILL_PATTERN:                             \
                xFillStyle = FillTiled;                             \
                XSetFillStyle(display, gc, FillTiled);              \
                break;                                              \
        }                                                           \
    }                                                               \
}


// set surface interior fill rule as X GC file_rule
#define  SET_X_FILL_RULE(xgl_surf_interior_rule)                    \
{                                                                   \
    if (fillRule != xgl_surf_interior_rule) {                       \
        fillRule = xgl_surf_interior_rule; /* reset current fill rule */\
        switch (fillRule) {                                         \
            case XGL_EVEN_ODD:                                      \
            default:            /* default to EvenOddRule */        \
                XSetFillRule(display, gc, EvenOddRule);             \
                break;                                              \
            case XGL_NONZERO_WINDING_NUM:                           \
                XSetFillRule(display, gc, WindingRule);             \
                break;                                              \
        }                                                           \
    }                                                               \
}

//  Set arc mode if xgl_arc_fill_style is different from arcFillStyle
//  TODO - caching og arcFillStyle done after beta
#define SET_X_ARC_MODE(xgl_arc_fill_style)                          \
    if (arcFillStyle != xgl_arc_fill_style) {                       \
        arcFillStyle = xgl_arc_fill_style;                          \
        switch(arcFillStyle) {                                      \
            case XGL_ARC_SECTOR:                                    \
            default:                                                \
                XSetArcMode(display, gc, ArcPieSlice);              \
                break;                                              \
            case XGL_ARC_CHORD:                                     \
                XSetArcMode(display, gc, ArcChord);                 \
                break;                                              \
        }                                                           \
    }

//
//  Set X Foreground Color if new_xgl_fg_color is different from the current 
//  fgColor (<=> GC Foreground color)
//
#define  SET_X_FOREGROUND(new_xgl_fg_color)                         \
{                                                                   \
    if (XGLI_COLOR_NOT_EQUAL(fgColor,(new_xgl_fg_color),XGL_COLOR_RGB)) {\
        unsigned long      x_pixel;                                 \
        XglCmap*           c_map;                                   \
        fgColor = new_xgl_fg_color;                                 \
        c_map = device->getCmap();                                  \
        c_map->getColorMapper()(c_map, &fgColor, &x_pixel, TRUE);   \
        XSetForeground(display, gc, x_pixel);                       \
    }                                                               \
}



//
//  Set X Background Color if new_xgl_bg_color is different from the current 
//  bgColor (<=> GC Background color)
//
#define  SET_X_BACKGROUND(new_xgl_bg_color)                         \
{                                                                   \
    if (XGLI_COLOR_NOT_EQUAL(bgColor,(new_xgl_bg_color),XGL_COLOR_RGB)) { \
        unsigned long      x_pixel;                                 \
        XglCmap*           c_map;                                   \
        bgColor = new_xgl_bg_color;                                 \
        c_map = device->getCmap();                                  \
        c_map->getColorMapper()(c_map, &bgColor, &x_pixel, TRUE);   \
        XSetBackground(display, gc, x_pixel);                       \
    }                                                               \
}


//
// SET_X_WIN_BACKGROUND()
//     Probably should never be used
//     Set X Window Background Color if window background (context 
//     background) has changed
//
#define  SET_X_WIN_BACKGROUND()                                     \
{                                                                   \
    TRACE("SET_X_WIN_BACKGROUND");                                  \
                                                                    \
    Xgl_usgn32  changedBits = udTable.getGeneralGroup();            \
                                                                    \
    /* If context background color or pixel mapping has changed */  \
    /* TODO: get real XGL color type from device */                 \
    if (changedBits & (XGLI_BACKGROUND_COLOR_MASK|XGLI_WIN_RAS_PIXEL_MAPPING_MASK)) { \
        unsigned long      x_pixel;                                 \
        const Xgl_usgn32*  pixel_mapping = device->getPixelMapping();   \
        Xgl_color          new_ctx_bg = baseCtx->getBackgroundColor();  \
                                                                    \
        if (new_ctx_bg.index >= 0 && new_ctx_bg.index < device->getCmap()->getColorTableSize()) \
            x_pixel = pixel_mapping[new_ctx_bg.index];              \
        else                                                        \
            /* ERROR!  Exit?  Break?  check here? */                \
            fprintf(stderr,"illegal color index");                  \
                                                                    \
/* TODO: remove this! */                                            \
TRACE("Window background color changed!");                          \
fprintf(stderr, "index is %d  X pixel is = %d\n", bgColor.index, x_pixel); \
        XSetWindowBackground(display, window, x_pixel);             \
                                                                    \
        /* Aknowledge those changes */                              \
        udTable.clearGeneralGroup(XGLI_BACKGROUND_COLOR_MASK|XGLI_WIN_RAS_PIXEL_MAPPING_MASK);\
    }                                                               \
}


#endif  /* _DPCTXXLIB_H */
