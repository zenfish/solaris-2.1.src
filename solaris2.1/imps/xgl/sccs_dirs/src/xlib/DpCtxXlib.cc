/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)DpCtxXlib.cc 1.39 92/07/27 SMI"

#include <stdlib.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include "xgli/RasterWin.h"
#include "xgli/RasterMem.h"
#include "xgli/StrokeGroup.h"
#include "xgli/UpdateTable.h"
#include "xgli/LinePattern.h"
#include "xgli/Cmap.h"
#include "xgli/CmapDrawable.h"
#include "DpCtxXlib.h"
#include "DpDevXlib.h"
#include "XlibGroupChanges.h"
 
const int NPTS = 512;               // For xPts array allocation
const int NARCS = 512;              // For xArcs array allocation
const int NRECTS = 512;             // For xRects array allocation

//
// Create the XglDpCtxXlib object:
//      - initialize xgl/xlib rop mapping
//      - create xlib graphics context
//

XglDpCtxXlib::XglDpCtxXlib(XglContext* ctx, XglRasterWin* dev) 
{
    TRACE("XglDpCtxXlib::XglDpCtxXlib");

    Xgl_X_window win_desc;

    dev->getDescriptor(&win_desc);     

    // since we use them so often we may as well cache it
    display = (Display*)win_desc.X_display; // pointer to X display
    window  = win_desc.X_window;        // X window or drawable from
    screen  = win_desc.X_screen;        // X screen number TODO: Do we need this?
    visual  = dev->getCmap()->getCmapDrawable()->getXVisual();  // X window visual

    pDrawBuf    = &(((XglDpDevXlib*)dev->getDpDev())->drawBuf);
    pDisplayBuf = &(((XglDpDevXlib*)dev->getDpDev())->displayBuf);
    baseCtx     = ctx;          // cached Context, can be 2D or 3D
    device      = dev;          // TODO: Do we need to cache this?

    // initialization of cached data happens in the first rendering call

    // TODO:
    //      I can optimize GC creation by sharing the same GC for
    //      DpCtx with the same display and same window depth (see
    //      createXGC) and put it in DpLibXlib.  
    //      But since most application does not switch device on the
    //      same context, it's not worth doing it for now
    // create Xlib graphics context: initialization and update of GC 
    // will be done during the rendering calls
    if (!(gc = XCreateGC(display, window, 0, NULL))) {
        // TODO: xgli_sys_error_report(XGL_ERR_NUM(2), "XCreateGC");
        TRACE("ERROR: GC not Created!");
        // TODO: what else?
        return;
    }

    // Initialize foreground & background colors
    unsigned long   x_pixel;
    XglCmap*        c_map = device->getCmap();
    fgColor = baseCtx->getSurfFrontColor();
    c_map->getColorMapper()(c_map, &fgColor, &x_pixel, TRUE);
    XSetForeground(display, gc, x_pixel);

    bgColor = baseCtx->getBackgroundColor();
    c_map->getColorMapper()(c_map, &bgColor, &x_pixel, TRUE);
    XSetBackground(display, gc, x_pixel);

    // XGL values corresponding to X GC defaults
    rop = XGL_ROP_COPY;
    plane_mask = 0xffffffff;
    fillStyle = XGL_SURF_FILL_SOLID;
    fillRule = XGL_EVEN_ODD;   
    arcFillStyle = XGL_ARC_SECTOR;
    xglCapStyle = XGL_CAP_BUTT;
    xglLineJoin = XGL_JOIN_MITER;
    xglLineStyle = XGL_LINE_SOLID;
    xglLineWidthScaleFactor = 1.0;

    // initialize with default GC values
    xFillStyle = FillSolid;
    xCapStyle = CapButt;    
    xJoinStyle = JoinMiter;
    xLineStyle = LineSolid;
    xLineWidth = 0;

    xDashDataSize = 0;      
    xDashList = NULL;       // initialize xDash list
    xTSOrigin.x = 0;
    xTSOrigin.y = 0;

    // TODO: test with a smaller number to double-check
    // xMaxPts = max number of points in one XDrawPoints call
    xMaxPts = XMaxRequestSize(display) - 3;
    // xMaxLinePts = max number of lines in one XDrawLines call + 1
    xMaxLinePts = (XMaxRequestSize(display) - 3)/2 + 1; 
    // xMaxArcs = max number of arcs in one XDrawArcs (XFillArcs) call
    xMaxArcs = (XMaxRequestSize(display) - 3)/3; 
    // xMaxRects = max number of rects in one XDraw(Fill)Rectangles call
    xMaxRects = (XMaxRequestSize(display) - 3)/2; 

    // allocate xPts - Note: xMaxLinePts < xMaxPts
    xNPts = (xMaxLinePts < NPTS) ? xMaxLinePts : NPTS;
    xPts = new XPoint[xNPts];
    while (!xPts) {
        xNPts /= 2;
        if (xNPts == 0) {
            // TODO error message
           return;
        }
        xPts = new XPoint[xNPts];
    }

    // allocate xArcs
    xNArcs = (xMaxArcs < NARCS) ? xMaxArcs : NARCS; 
    xArcs = new XArc[xNArcs];
    while (!xArcs) {
        xNArcs /= 2;
        if (xNArcs == 0) {
            // TODO error message
           return;
        }
        xArcs = new XArc[xNArcs];
    }

    // allocate xRects
    xNRects = (xMaxRects < NRECTS) ? xMaxRects : NRECTS; 
    xRects = new XRectangle[xNRects];
    while (!xRects) {
        xNRects /= 2;
        if (xNRects == 0) {
            // TODO error message
           return;
        }
        xRects = new XRectangle[xNRects];
    }
}


XglDpCtxXlib::~XglDpCtxXlib()
{
    TRACE("XglDpCtxXlib::~XglDpCtxXlib");

    // free the graphics context
    XFreeGC(display, gc);

    free(xDashList);

    delete xArcs;

    delete xRects;
}


//
// Used by 2d/3d Li1 Functions
//


int XglDpCtxXlib::sharedLi1NewFrame(const Xgl_bounds_d2d* dcBounds, Xgl_ctx_new_frame_action action, XglUpdateTable& ud_table)
{
    TRACE("XglDpCtxXlib::newFrame");

    if (action & XGL_CTX_NEW_FRAME_VRETRACE) {
        // wait for vertical retarce
    }

    if (action & XGL_CTX_NEW_FRAME_SWITCH_BUFFER) {
        // switch draw and display buffers if different
        // conceivably they can be the same even when double-buffering
        if (*pDrawBuf != *pDisplayBuf) {
            Xgl_usgn32 orig_draw    = device->getBufDraw();
            Xgl_usgn32 orig_display = device->getBufDisplay();

            device->setBufDisplay(orig_draw);
            device->setBufDraw(orig_display);
        }
    }

    if (action & XGL_CTX_NEW_FRAME_CLEAR) {
        Xgl_boolean     change_flag = False;
        Xgl_color       bg_color = baseCtx->getBackgroundColor();

        // Set fill style to solid
        if (fillStyle != XGL_SURF_FILL_SOLID) {
            change_flag = True;
            XSetFillStyle(display, gc, FillSolid);
        }

        Xgl_usgn32            new_frame_plane_mask;
        // Set new frame plane_mask to prepare surface
        if (device->getRealColorType() == XGL_COLOR_INDEX) {
            XglCmap*           c_map;                                   
            c_map = device->getCmap();   
            Xgl_usgn32 cmap_size = c_map->getColorTableSize();
            // Add the pixel_mapping array offset to the new frame planemask
            // to prepare the surface
            new_frame_plane_mask = baseCtx->getRealPlaneMask() | ~(cmap_size-1);
        }
        else {
            new_frame_plane_mask = baseCtx->getRealPlaneMask();
        }
        if (plane_mask != new_frame_plane_mask) {
            change_flag = True;
            XSetPlaneMask(display, gc, new_frame_plane_mask);
        }

        // Set ROP to COPY
        if (rop != XGL_ROP_SRC) {
            change_flag = True;
            XSetFunction(display, gc, GXcopy);
        }
        
        // If pixel mapping array changed, re-evaluate the
        // foreground and backgroud x pixel
        if (ud_table.getGeneralGroup() & XGLI_DEVICE_MASK) {
            unsigned long      x_pixel;                                 
            XglCmap*           c_map;                                   
            c_map = device->getCmap();                                  
            c_map->getColorMapper()(c_map, &fgColor, &x_pixel, TRUE);   
            XSetForeground(display, gc, x_pixel);			
            c_map->getColorMapper()(c_map, &bgColor, &x_pixel, TRUE);   
            XSetBackground(display, gc, x_pixel);   
            ud_table.clearGeneralGroup(XGLI_DEVICE_MASK);
        }                    


        // Set background color to fore ground
        SET_X_FOREGROUND(bg_color)

        XFillRectangle(display, *pDrawBuf, gc, (int)dcBounds->xmin,
            (int)dcBounds->ymin, (int)(dcBounds->xmax - dcBounds->xmin +1),
            (int)(dcBounds->ymax - dcBounds->ymin +1));

        if (change_flag) {
            XSetFillStyle(display, gc, xFillStyle);
            XSetFunction(display, gc, getXFunction(rop));
            XSetPlaneMask(display, gc, plane_mask);
        }
    }

    if (baseCtx->getDeferralMode() == XGL_DEFER_ASAP)
        XFlush(display);

    return 1;   // successful
}


int XglDpCtxXlib::sharedLi1CopyBuffer(Xgl_bounds_i2d* rect, Xgl_pt_i2d* position, XglRaster* src_ras, XglUpdateTable& udTable)
{
    Xgl_sgn32   sx1, sy1, dx1, dy1;
    Xgl_sgn32   xlen, ylen;
    XImage      *ximage;
    Xgl_usgn32  changeBits;
    Xgl_buffer_sel  srcBufId = src_ras->getSourceBuffer();
    Xgl_render_mode destBuf = baseCtx->getRenderBuffer();

    if (srcBufId == XGL_BUFFER_SEL_Z)
        return 0;

    if (destBuf == XGL_RENDER_NONE)
        return 1;

    if (*pDrawBuf == *pDisplayBuf)  // single buffered destination
        destBuf = XGL_RENDER_DRAW_BUFFER;

    // get source & destination starting position
    if (rect) {
        if (rect->xmax < 0 || rect->ymax < 0)
            return 1;
        sx1 = rect->xmin;
        sy1 = rect->ymin;
    } else
        sx1 = sy1 = 0;

    if (position) {
        dx1 = position->x;
        dy1 = position->y;
    } else
        dx1 = dy1 =0;

    if (dx1 < 0) {
        sx1 = abs((int)dx1);
        dx1 = 0;
    }
    if (dy1 < 0) {
        sy1 = abs((int)dy1);
        dy1 = 0;
    }

    if ((sx1 > rect->xmax) || (sy1 > rect->ymax))
        return 1;

    if (sx1 < 0)
        sx1 = abs((int)sx1);
    if (sy1 < 0)
        sy1 = abs((int)sy1);

    // get width of the copy region
    xlen = rect->xmax - sx1 + 1;
    if (rect->xmax >= src_ras->getWidth()) 
        xlen -= (rect->xmax - src_ras->getWidth() + 1);
    if (dx1 + xlen >= device->getWidth())
        xlen = device->getWidth() - dx1;

    // get height of the copy region
    ylen = rect->ymax - sy1 + 1;
    if (rect->ymax >= src_ras->getHeight()) 
        ylen -= (rect->ymax - src_ras->getHeight() + 1);
    if (dy1 + ylen >= device->getHeight())
        ylen = device->getHeight() - dy1;

    HANDLE_GENERAL_GROUP(changeBits);

    if (src_ras->getObjType() == XGL_WIN_RAS) {     // win_to_win copy

        Display*    srcDisplay = (((XglDpDevXlib*)src_ras->getDpDev())->display);
        Drawable    srcBuf;

        if ((((XglDpDevXlib*)src_ras->getDpDev())->drawBuf) ==
            (((XglDpDevXlib*)src_ras->getDpDev())->displayBuf))
            srcBuf = ((XglDpDevXlib*)src_ras->getDpDev())->drawBuf;
        else {
            if (srcBufId == XGL_BUFFER_SEL_DRAW)
                srcBuf = ((XglDpDevXlib*)src_ras->getDpDev())->drawBuf;
            else
                srcBuf = ((XglDpDevXlib*)src_ras->getDpDev())->buffersUpdate[srcBufId];
        }

        ximage = XGetImage(srcDisplay, srcBuf, 
            (int)sx1, (int)sy1, (int)xlen, (int)ylen,
            baseCtx->getRealPlaneMask(),
            ZPixmap);

        if (!ximage) {
            // TODO - error message
            return 0;
        }
        ximage->bitmap_bit_order = MSBFirst;
        ximage->byte_order = MSBFirst;

        if (destBuf & XGL_RENDER_DRAW_BUFFER)
            XPutImage(display, *pDrawBuf, gc, ximage, 0, 0,
                (int)dx1, (int)dy1, (int)xlen, (int)ylen);

        if (destBuf & XGL_RENDER_DISPLAY_BUFFER)
            XPutImage(display, *pDisplayBuf, gc, ximage, 0, 0,
                (int)dx1, (int)dy1, (int)xlen, (int)ylen);

        XDestroyImage(ximage);
    } else if (src_ras->getDepth() == 1) {         // mem1_to_win copy

        SET_X_FOREGROUND(baseCtx->getSurfFrontColor());

        SET_X_BACKGROUND(baseCtx->getBackgroundColor());

        int lineBytes = (int )((XglRasterMem *)src_ras)->getImgBufLineBytes();
        int offset = (int)(sy1 * lineBytes + sx1);

        ximage = XCreateImage(display, visual, 1, XYBitmap, offset,
            (char *)(((XglRasterMem *)src_ras)->getImageBufferAddr()),
            (unsigned int)(src_ras->getWidth()),
            (unsigned int)(src_ras->getHeight()),
            32, lineBytes);

        if (!ximage) {
            // TODO - error message
            return 0;
        }
        ximage->bitmap_bit_order = MSBFirst;
        ximage->byte_order = MSBFirst;

        if (destBuf & XGL_RENDER_DRAW_BUFFER)
            XPutImage(display, *pDrawBuf, gc, ximage, (int)sx1, (int)sy1,
                (int)dx1, (int)dy1, (int)xlen, (int)ylen);

        if (destBuf & XGL_RENDER_DISPLAY_BUFFER)
            XPutImage(display, *pDisplayBuf, gc, ximage, (int)sx1, (int)sy1,
                (int)dx1, (int)dy1, (int)xlen, (int)ylen);

        ximage->data = NULL;
        XDestroyImage(ximage);
    } else {    // src & dest rasters have same depth
        int lineBytes = (int )((XglRasterMem *)src_ras)->getImgBufLineBytes();
        int offset = (int)(sy1 * lineBytes + sx1);

        ximage = XCreateImage(display, visual,
            (unsigned int)(src_ras->getDepth()),
            ZPixmap,
            offset,
            (char *)(((XglRasterMem *)src_ras)->getImageBufferAddr()),
            (unsigned int)(src_ras->getWidth()),
            (unsigned int)(src_ras->getHeight()),
            32, lineBytes);

        if (!ximage) {
            // TODO - error message
            return 0;
        }
        ximage->bitmap_bit_order = MSBFirst;
        ximage->byte_order = MSBFirst;

        if (destBuf & XGL_RENDER_DRAW_BUFFER)
            XPutImage(display, *pDrawBuf, gc, ximage, (int)sx1, (int)sy1,
                (int)dx1, (int)dy1, (int)xlen, (int)ylen);

        if (destBuf & XGL_RENDER_DISPLAY_BUFFER)
            XPutImage(display, *pDisplayBuf, gc, ximage, (int)sx1, (int)sy1,
                (int)dx1, (int)dy1, (int)xlen, (int)ylen);

        ximage->data = NULL;
        XDestroyImage(ximage);
    }

    if (baseCtx->getDeferralMode() == XGL_DEFER_ASAP)
        XFlush(display);

    return 1;   // successful
}



int XglDpCtxXlib::sharedLi1SetPixel(Xgl_pt_i2d* pos, Xgl_color* val, XglUpdateTable& udTable)
{
    Xgl_usgn32  changeBits;
    Xgl_render_mode destBuf = baseCtx->getRenderBuffer();

    if (destBuf == XGL_RENDER_NONE)
        return 1;

    if (*pDrawBuf == *pDisplayBuf)  // single buffered destination
        destBuf = XGL_RENDER_DRAW_BUFFER;

    HANDLE_GENERAL_GROUP(changeBits);

    // Set Foreground color
    SET_X_FOREGROUND(*val)

    // Draw
    if (destBuf & XGL_RENDER_DRAW_BUFFER)
        XDrawPoint(display, *pDrawBuf, gc, (int)pos->x, (int)pos->y);
    if (destBuf & XGL_RENDER_DISPLAY_BUFFER)
        XDrawPoint(display, *pDisplayBuf, gc, (int)pos->x, (int)pos->y);

    if (baseCtx->getDeferralMode() == XGL_DEFER_ASAP)
        XFlush(display);

    return 1;
}


int XglDpCtxXlib::sharedLi1GetPixel(Xgl_pt_i2d* pos, Xgl_color* val,
    Xgl_boolean* obscured)
{
    *obscured = TRUE;

    // Check if outside of window
    if ((pos->x >= 0) && (pos->x < device->getWidth()) &&
        (pos->y >= 0) && (pos->y < device->getHeight())) {
        Drawable         srcBuf;
        Xgl_buffer_sel   bufId = device->getSourceBuffer();

        if (bufId == XGL_BUFFER_SEL_DRAW)
              srcBuf = *pDrawBuf;
        else if (bufId == XGL_BUFFER_SEL_DISPLAY)
              srcBuf = *pDisplayBuf;
        else
              srcBuf = ((XglDpDevXlib*)device->getDpDev())->buffersUpdate[bufId];

        if (*pDrawBuf == *pDisplayBuf)
              srcBuf = *pDrawBuf;

        XImage* ximage = XGetImage(display, srcBuf,
            (int)pos->x, (int)pos->y, 1, 1, (unsigned long)(-1), ZPixmap);

        if (ximage) {
            unsigned long   x_pixel = XGetPixel(ximage, 0, 0);
            XglCmap*    cmap = device->getCmap();
            cmap->getInverseColorMapper()(cmap, val, &x_pixel, TRUE);
            XDestroyImage(ximage);

            *obscured = FALSE;
        }
    }

    return 1;
}


int XglDpCtxXlib::sharedLi1Flush(Xgl_usgn32 flush_action) 
{
    TRACE("XglDpCtxXlib::flush");

    if (flush_action & XGL_FLUSH_BUFFERS)
        XFlush(display);

    if (flush_action & XGL_FLUSH_SYNCHRONIZE)
        XSync(display, FALSE);

    return 1;
}


// 
// Handle context attributes changes pertinent to Mpline
// Called only if update table has changed
// source: 2.0 xlib_mpline.cpp/xgli_xlib_3d_mpline()
//  TODO: check for 2D!
//

void XglDpCtxXlib::handleMplineChanges(
    const XglStrokeGroup* cur_stroke, // passed to handle both 2D and 3D case
    XglUpdateTable& udTable
    )
{
    TRACE("XglDpCtxXlib::handleMplineChanges");

    Xgl_usgn32 changeBits;

    // ctx and cur_stroke is always non-NULL here


    HANDLE_GENERAL_GROUP(changeBits)


    if (changeBits = udTable.getLineGroup()) {

        // the following four attributes are set together
        // line_width, line_style, cap_style, join_style
        if (changeBits & 
            (XGLI_LINE_WIDTH_SCALE_FACTOR_MASK |
             XGLI_LINE_STYLE_MASK |
             XGLI_LINE_CAP_MASK |
             XGLI_LINE_JOIN_MASK)) {

            // check line width
            if (changeBits & XGLI_LINE_WIDTH_SCALE_FACTOR_MASK) {
                TRACE("XlibLi2Mpline: Stroke Width Changed!");
                GET_X_LINE_WIDTH(cur_stroke->getWidthScaleFactor(), xLineWidth);
            }
              
            // check line style
            if (changeBits & XGLI_LINE_STYLE_MASK) {
                TRACE("XlibLi2Mpline: Stroke Style changed!");
                GET_X_LINE_STYLE(cur_stroke->getStyle(), xLineStyle);
            }

            // check cap style
            if (changeBits & XGLI_LINE_CAP_MASK) {
                TRACE("XlibLi2Mpline: Stroke Cap Style Changed!");
                GET_X_CAP_STYLE(cur_stroke->getCap(), xCapStyle);
            }

            // check line join style
            // TODO: For JoinMiter in Xlib, if the angle between the two lines
            //       is less than 11 degrees, JoinBevel is used.  So do we need
            //       to worry about XGL_CTX_LINE_MITER_LIMIT?
            if (changeBits & XGLI_LINE_JOIN_MASK) {
                TRACE("XlibLi2Mpline: Stroke Join Style Changed!");
                GET_X_JOIN_STYLE(cur_stroke->getJoin(), xJoinStyle);
            }

            XSetLineAttributes(display, gc,
            xLineWidth, xLineStyle, xCapStyle, xJoinStyle);


            // line_width, line_style, cap_style, join_style changes (if any)
            // updated - clear bits to 0
            udTable.clearLineGroup(XGLI_LINE_WIDTH_SCALE_FACTOR_MASK |
                                   XGLI_LINE_STYLE_MASK |
                                   XGLI_LINE_CAP_MASK |
                                   XGLI_LINE_JOIN_MASK);
        }

        // handle line pattern if line style is not solid
        // and pattern changes
        if (xLineStyle != LineSolid &&
            (changeBits & XGLI_LINE_PATTERN_MASK)) {

            TRACE("XlibLi2Mpline: Stroke Pattern Changed!");

            if (xLineStyle == LineDoubleDash) {
                // TODO: handle setting of background color
                // Semantics of XGL_LINE_ALT_PATTERNED is
                // different from LineDoubleDash
                // NOTE: CapButt is always used for LineDoubleDash
        //   and LineOnOffDash
            }
                        
            handleLinePatternChanges(cur_stroke);

            // clear line pattern changed bit
            udTable.clearLineGroup(XGLI_LINE_PATTERN_MASK);
        }
    }
 
    // check fill_style for line_width != 0
    if (xLineWidth != 0) {
        // Xlib is different from XGL in that if fill style is not solid
        // the lines drawn will be affected - this setting in X GC 
        // is restored to the actual value in restoreMplineChanges
        if (fillStyle != XGL_SURF_FILL_SOLID)
            XSetFillStyle(display, gc, FillSolid);
    }

    // TODO: check for any pertaining fields below:
    // fill_rule, arc_mode, tile, stipple, ts_x_origin
    // ts_y_origin, font, subwindow_mode, graphics_exposures,
    // clip_x_origin, clip_y_origin, clip_mask
}


//
// handle line pattern changes for Mpline
//

void XglDpCtxXlib::handleLinePatternChanges(const XglStrokeGroup* cur_stroke)
{
    TRACE("XglDpCtxXlib::handleLinePatternChanges");

    // cur_stroke and its line pattern is always non-NULL here

    // TODO: Need to cache ALL Pattern info before clearing update table??
    // TODO: Get ACTUAL DATA!
    unsigned n = (unsigned)cur_stroke->getPattern()->getDataSize();
 
    if (n) {                    // has pattern data
        if (n > xDashDataSize) { // expand memory
            if (xDashList) {
#ifdef _SOLARIS1
                if (!(xDashList = (char*)realloc((malloc_t)xDashList, (size_t)(n * sizeof(char))))) {
#else
                if (!(xDashList = (char*)realloc((void*)xDashList, (size_t)(n * sizeof(char))))) {
#endif
                    // TODO: ERROR
                    // xgli_sys_error_report(XGL_ERR_NUM(-1), NULL);
                    TRACE("Can't allocate memory for pattern list");
                    return;
                }
            } else                      // initial memory allocation
                xDashList = (char*)malloc((size_t)(n * sizeof(char)));
        }
 
        // allocate temporary storage
        // TODO: can we assume that the two always have the same size?
        Xgl_data_type data_type = cur_stroke->getPattern()->getDataType();
        void* data_list;
        if (data_type == XGL_DATA_FLT)
            data_list = (void*)malloc(n * sizeof(float));
        else
            data_list = (void*)malloc(n * sizeof(Xgl_usgn32));
 
        if (!data_list) {
            // TODO: ERROR
            // xgli_sys_error_report(XGL_ERR_NUM(-1), NULL);
            return;
        }
 
        // TODO: get ACTUAL DATA!
        cur_stroke->getPattern()->getData(data_list);
     
        Xgl_sgn32* iptr;
        float*     fptr;
        Xgl_sgn8*  xDashptr=xDashList;
        Xgl_usgn32 i; 

        // convert XGL LPAT_DATA to X xDashes
            // TODO: will the offset be right?
            // TODO: is this accurate enough?  Test for overflow?
        if (data_type == XGL_DATA_FLT) {
            for (i=0, fptr=(float*)data_list; i<n; i++)
                 *xDashptr++ = (Xgl_sgn8)*fptr++;
        } else {
            for (i=0, iptr=(Xgl_sgn32*)data_list; i<n; i++)
                 *xDashptr++ = (Xgl_sgn8)*iptr++;
        }
                
        // TODO: float assigned to int (okay?)
        // TODO: Need to get ACTUAL Offset!! + account for clipping?
        // XGL_LPAT_OFFSET applies only when the LPAT_STYLE is LPAT_FIXED_OFFSET
        if (cur_stroke->getPattern()->getStyle() == XGL_LPAT_FIXED_OFFSET) 
            XSetDashes(display, gc, (int)cur_stroke->getPattern()->getOffset(), xDashList, (int)n);
        else
            XSetDashes(display, gc, 0, xDashList, (int)n);

#ifdef _SOLARIS1
        free((char*)data_list);     // free the data list
#else
        free((void*)data_list);
#endif
    }

    xDashDataSize = (int)n;             // update xDashDataSize
}

