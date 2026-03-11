/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpCtx2dXlib.cc	1.31	92/10/23 SMI"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include "xgl/xgl.h"
#include "xgli/Context.h"
#include "xgli/Context2d.h"
#include "xgli/Cmap.h"
#include "xgli/ViewCache2d.h"
#include "xgli/Transform.h"
#include "xgli/Drawable.h"
#include "DpDevXlib.h"
#include "DpCtx2dXlib.h"
#include "XlibGroupChanges.h"


XglDpCtx2dXlib::XglDpCtx2dXlib(XglDpDevXlib* dD, XglContext2d* contx) :
    XglDpCtx2d(contx),
    XglDpCtxXlib(contx, (XglRasterWin *)dD->getDevice()),  // pass context to base constructor
    refDpCtx((XglRaster*)dD->getDevice(), contx),
    frontSurf(contx->getSurfFrontFaceAttr())
{
    TRACE("XglDpCtx2dXlib::XglDpCtx2dXlib");

    dpDev= dD;
    dr = dpDev->getDevice()->getDrawable();

    refDpCtx.setImagePixRect(dpDev->getWinPixRect());

    refDpCtx.SetDoMaskAndRop(FALSE);
}


XglDpCtx2dXlib::~XglDpCtx2dXlib()
{
    TRACE("XglDpCtx2dXlib::~XglDpCtx2dXlib");

    // free up any pixmap
    if (frontSurf.stipple)
        XFreePixmap(display, frontSurf.stipple);
 
    if (frontSurf.tile)
        XFreePixmap(display, frontSurf.tile);
 
}

int XglDpCtx2dXlib::setUpLock()
{
    refDpCtx.cmapChanged();

    XglPixRectXlib* winPixRect = dpDev->getWinPixRect();

    winPixRect->setMaskAndRop(baseCtx->getRop(), baseCtx->getRealPlaneMask());

    if (dr->clipChanged()) {
        dpDev->reactToWindowChange();
    }
    return 1;
}

void XglDpCtx2dXlib::setSrcBuf(Xgl_buffer_sel buffer_sel)
{
    (dpDev->getWinPixRect())->setSrcBuf(buffer_sel);
 
}
 
 
void XglDpCtx2dXlib::setRenderBuf(Xgl_render_mode render_mode) 
{
    (dpDev->getWinPixRect())->setRenderBuf(render_mode);
}                 

//
// Implement void xgl_context_new_frame(ctx)
//

int XglDpCtx2dXlib::li1NewFrame()
{
    TRACE("XglDpCtx2dXlib::li1NewFrame");

    Xgl_ctx_new_frame_action  action = ctx->getNewFrameAction();

    if (action == XGL_CTX_NEW_FRAME_NONE) return 1; // successful

    if(!setUpLock())
        return 0;

    Xgl_bounds_d2d  dcBounds;

    if (viewGrpItf->getApiVdcMap() == XGL_VDC_MAP_OFF) {
        dcBounds = viewGrpItf->getViewportDc();
    } else {
        dcBounds.xmin = dcBounds.ymin = 0;
        dcBounds.xmax = device->getWidth() - 0.5;
        dcBounds.ymax = device->getHeight() - 0.5;
    }

    return (sharedLi1NewFrame(&dcBounds, action,udTable));

}


int XglDpCtx2dXlib::li1CopyBuffer(Xgl_bounds_i2d* rect, Xgl_pt_i2d* point, XglRaster* src_ras)
{
    Xgl_render_mode destBuf;
    Xgl_buffer_sel  srcBufId;
    Xgl_usgn32      srcDepth;
    Xgl_usgn32      destDepth;
    Xgl_boolean     z_buffer_copy;
    XglPixRectXlib* winPixRect;

    if ((destBuf = ctx->getRenderBuffer()) == XGL_RENDER_NONE)
        return 1;

    srcBufId = src_ras->getSourceBuffer();
    srcDepth = src_ras->getDepth();
    destDepth = device->getDepth();

    // Do in softawre if
    //      z_buffer copy or
    //      source and dest (xlib) raster depths are different or
    //      raster fill style is not XGL_RAS_FILL_COPY
    z_buffer_copy =(srcBufId == XGL_BUFFER_SEL_Z);
 
    if (!z_buffer_copy &&
        (baseCtx->getRasterFillStyle() == XGL_RAS_FILL_COPY) &&
        ((srcDepth == 1) || (srcDepth == destDepth)))
        return (sharedLi1CopyBuffer(rect, point, src_ras, udTable));
    else {
        int l;

        l = setUpLock();

        if (l) {
            if(z_buffer_copy) {
                refDpCtx.li1CopyBufferMemToFB((XglContext*)ctx, rect, point, src_ras);
                return 1;
            }

            if (src_ras->getObjType() == XGL_WIN_RAS) {   // win_to_win copy
                winPixRect = ((XglDpDevXlib*)src_ras->getDpDev())->getWinPixRect();

                winPixRect->setSrcBuf(srcBufId);
                winPixRect->getSrcXImage();
            }

            if (*pDrawBuf == *pDisplayBuf)               // single buffer dest
                destBuf = XGL_RENDER_DRAW_BUFFER;

            if (destBuf & XGL_RENDER_DRAW_BUFFER) {
                setRenderBuf(XGL_RENDER_DRAW_BUFFER);
                refDpCtx.li1CopyBufferMemToFB((XglContext*)ctx, rect, point, src_ras);
            }

            if (destBuf & XGL_RENDER_DISPLAY_BUFFER) {
                setRenderBuf(XGL_RENDER_DISPLAY_BUFFER);
                refDpCtx.li1CopyBufferMemToFB((XglContext*)ctx, rect, point, src_ras);
            }

            if (src_ras->getObjType() == XGL_WIN_RAS)
                winPixRect->destroySrcXImage();

            if (ctx->getDeferralMode() == XGL_DEFER_ASAP)
                XFlush(display);
        }
        return 1;
    }

}


int XglDpCtx2dXlib:: li1SetMultiPixel(Xgl_usgn32 count, Xgl_pt_i2d* pos, Xgl_color* val)
{
    for (long i = 0; i < count; i++)
        sharedLi1SetPixel(&pos[i], &val[i], udTable);

    return 1;
}


int XglDpCtx2dXlib:: li1SetPixel(Xgl_pt_i2d* pos, Xgl_color* val)
{
    return(sharedLi1SetPixel(pos, val, udTable));
}


int XglDpCtx2dXlib:: li1SetPixelRow(Xgl_usgn32 stcol, Xgl_usgn32 row,
    Xgl_usgn32 count, Xgl_color* val)
{
    Xgl_pt_i2d  pos;

    pos.x = stcol;
    pos.y = row;

    for (long i = 0; i < count; i++) {
        sharedLi1SetPixel(&pos, &val[i], udTable);
        (pos.x)++;
    }

    return 1;
}


int XglDpCtx2dXlib:: li1GetPixel(Xgl_pt_i2d* pos, Xgl_color* val,
    Xgl_boolean* obscured)
{
    return(sharedLi1GetPixel(pos, val, obscured));
}


int XglDpCtx2dXlib::li1Image(Xgl_pt_f2d* pt_ref, Xgl_bounds_i2d* rect, XglRaster* src_ras)
{
    Xgli_matrix_f3x3*   m;
    float               x, y;

    //
    //  Map the ref point to DC
    //
    m = (Xgli_matrix_f3x3*) viewGrpItf->getMcToDc()->getMatrix();
    x = pt_ref->x * (*m)[0][0] + pt_ref->y * (*m)[1][0] + (*m)[2][0];
    y = pt_ref->x * (*m)[0][1] + pt_ref->y * (*m)[1][1] + (*m)[2][1];

    //
    //  Don't copy if starting point is larger than the clip plane
    //
    if (ctx->getRenderBuffer() != XGL_BUFFER_SEL_NONE) {
        const Xgl_bounds_d2d&   bounds = viewGrpItf->getVclipBoundsDc();
        Xgl_pt_i2d              point;
        Xgl_bounds_i2d          src_rect;
        Xgl_sgn32               deltax, deltay;

        if (x > bounds.xmax)
            return 1;
        if (x < bounds.xmin) {
            deltax = (Xgl_sgn32)(bounds.xmin - x);
            point.x = (Xgl_sgn32)bounds.xmin;
        } else {
            deltax = 0;
            point.x = (Xgl_sgn32)x;
        }

        if (y > bounds.ymax)
            return 1;
        if (y < bounds.ymin) {
            deltay = (Xgl_sgn32)(bounds.ymin - y);
            point.y = (Xgl_sgn32)y;
        } else {
            deltay = 0;
            point.y = (Xgl_sgn32)y;
        }

        if (rect) {
            Xgl_sgn32   j;

            src_rect = *rect;
            if ((j = rect->xmin + deltax + (Xgl_sgn32)bounds.xmax - point.x) <
                src_rect.xmax)
                src_rect.xmax = j;
            if ((j = rect->ymin + deltay + (Xgl_sgn32)bounds.ymax - point.y) <
                src_rect.ymax)
                src_rect.ymax = j;
        } else {
            src_rect.xmin = deltax;
            src_rect.ymin = deltay;
            src_rect.xmax = bounds.xmax - point.x;
            src_rect.ymax = bounds.ymax - point.y;
        }

        if ((src_rect.xmin > src_rect.xmax) ||
            (src_rect.ymin > src_rect.ymax))
            return 1;

        return (li1CopyBuffer(&src_rect, &point, src_ras));
    }

    return 1;
}


int XglDpCtx2dXlib::li1Flush(Xgl_usgn32 flush_action)
{
    TRACE("XglDpCtx2dXlib::li1Flush");

    return (sharedLi1Flush(flush_action));
}



//
// Internal Functions
//

 
#ifdef XGL_CC21
typedef XglDpCtx2dXlib::XlibSurfAttr XglSurfAttrInCtx2dXlib;
 
XglSurfAttrInCtx2dXlib::XlibSurfAttr
#else
XglDpCtx2dXlib::XlibSurfAttr::XlibSurfAttr
#endif
    (const Xgli_surf_face_attr* face_attr) :
                 faceAttr(face_attr),
                 surfChangedBits(0), stipple(NULL), tile(NULL) {}
 

// Functions for Rendering Lines

// 
// The functions are used for drawing line by line
//  for the following situations:
//          XLIB_VERTEX_COLOR   vertex color is used
//          XLIB_VERTEX_FLAG    vertex flag is used
// These three functions rely on the variation of one macro.
//
//


// Vertex Color is Used, Vertex Flag is not


void XglDpCtx2dXlib::drawLineWithVColor( Xgl_pt_i2d*& xglpts, Xgli_point_list*& ipt_lists,
     long numpl, Xgl_boolean closed, Drawable drawBuf)
{
    int             x0, y0;
    Xgl_pt_i2d*     prev_xglpts;
    long            numpts;
    Xgl_usgn32      geom_step;
    Xgl_color*      p_v_color;
    Xgl_color*      p_v_color0;

    for (long i = 0; i < numpl; i++, ipt_lists++) {
        p_v_color = (Xgl_color*)ipt_lists->color_ptr.base_ptr;
        p_v_color0 = p_v_color;

        xglpts = (Xgl_pt_i2d*) ipt_lists->geom_ptr.base_ptr;
        geom_step = ipt_lists->geom_ptr.step_size;

        x0 = (int)xglpts->x;
        y0 = (int)xglpts->y;

        numpts = ipt_lists->current_num_points;
        for (long j = 1; j < numpts; j++) {
            prev_xglpts = xglpts;
            XGLI_INCR(xglpts, Xgl_pt_i2d*, geom_step);
            XGLI_INCR(p_v_color, Xgl_color*, ipt_lists->color_ptr.step_size);
            SET_X_FOREGROUND((*p_v_color));

            XDrawLine(display, drawBuf, gc,
                (int)prev_xglpts->x, (int)prev_xglpts->y, (int)xglpts->x, (int)xglpts->y);
        }
        if (closed) { 
            SET_X_FOREGROUND((*p_v_color0));
            XDrawLine(display, drawBuf, gc,
                (int)xglpts->x, (int)xglpts->y, x0, y0);
        }
    }
}
 

// Vertex Color and Vertex Flag are used


void XglDpCtx2dXlib::drawLineWithVColorNFlag( Xgl_pt_i2d*& xglpts, Xgli_point_list*& ipt_lists,
     long numpl, Xgl_boolean closed, Drawable drawBuf)
{
    const XglStrokeGroup* curr_stroke = ctx->getCurrentStroke();
    int                   flagmask = (int)curr_stroke->getFlagMask();
    int                   expflag = (int)curr_stroke->getExpectedFlagValue();
    int                   x0, y0;
    Xgl_boolean           close;
    Xgl_pt_i2d*           prev_xglpts;
    long                  numpts;
    Xgl_usgn32            geom_step;
    int*                  p_v_flag;
    Xgl_color*            p_v_color;
    Xgl_color*            p_v_color0;

    for (long i = 0; i < numpl; i++, ipt_lists++) {
        p_v_flag = (int*)ipt_lists->flag_ptr.base_ptr;
        close = closed && ((*p_v_flag & flagmask) == expflag);

        p_v_color = (Xgl_color*)ipt_lists->color_ptr.base_ptr;
        p_v_color0 = p_v_color;

        xglpts = (Xgl_pt_i2d*) ipt_lists->geom_ptr.base_ptr; 
        geom_step = ipt_lists->geom_ptr.step_size;

        x0 = (int)xglpts->x;
        y0 = (int)xglpts->y;

        numpts = ipt_lists->current_num_points;
        for (long j = 1; j < numpts; j++) {
            prev_xglpts = xglpts;
            XGLI_INCR(xglpts, Xgl_pt_i2d*, geom_step);
            XGLI_INCR(p_v_flag, int*, ipt_lists->flag_ptr.step_size);
            if (!(*p_v_flag & expflag))
                continue;

            XGLI_INCR(p_v_color, Xgl_color*, ipt_lists->color_ptr.step_size);
            SET_X_FOREGROUND((*p_v_color));
            XDrawLine(display, drawBuf, gc,
                (int)prev_xglpts->x, (int)prev_xglpts->y, (int)xglpts->x, (int)xglpts->y);
        }
        if (close) {
            SET_X_FOREGROUND((*p_v_color0));
            XDrawLine(display, drawBuf, gc,
                (int)xglpts->x, (int)xglpts->y, x0, y0);
        }
    }
}


// Vertex Flag is used, Vertex Color is not


void XglDpCtx2dXlib::drawLineWithVFlag(Xgl_pt_i2d*& xglpts, Xgli_point_list*& ipt_lists,
    long numpl, Xgl_boolean closed, Drawable drawBuf)
{
    const XglStrokeGroup* curr_stroke = ctx->getCurrentStroke();
    int                   flagmask = (int)curr_stroke->getFlagMask();
    int                   expflag = (int)curr_stroke->getExpectedFlagValue();

    int                   x0, y0;
    Xgl_boolean           close;
    Xgl_pt_i2d*           prev_xglpts;
    long                  numpts;
    Xgl_usgn32            geom_step;
    int*                  p_v_flag;

    for (long i = 0; i < numpl; i++, ipt_lists++) {
        p_v_flag = (int*)ipt_lists->flag_ptr.base_ptr;
        close = closed && ((*p_v_flag & flagmask) == expflag);
        xglpts = (Xgl_pt_i2d*) ipt_lists->geom_ptr.base_ptr; 
        geom_step = ipt_lists->geom_ptr.step_size;

        x0 = (int)xglpts->x;
        y0 = (int)xglpts->y;

        numpts = ipt_lists->current_num_points;
        for (long j = 1; j < numpts; j++) {
            prev_xglpts = xglpts;
            XGLI_INCR(xglpts, Xgl_pt_i2d*, geom_step);
            XGLI_INCR(p_v_flag, int*, ipt_lists->flag_ptr.step_size);
            if (!(*p_v_flag & expflag))
                continue;

            XDrawLine(display, drawBuf, gc,
                (int)prev_xglpts->x, (int)prev_xglpts->y, (int)xglpts->x, (int)xglpts->y);
        }
        if (close) 
            XDrawLine(display, drawBuf, gc,
                (int)xglpts->x, (int)xglpts->y, x0, y0);
    }
}
