/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)Xlib3dLi3.cc 1.7 92/10/23 SMI"

#include "xgl/xgl.h"
#include "DpCtx3dXlib.h"
#include "DpDevXlib.h"


const Xgli_dot_control_3d&
XglDpCtx3dXlib::li3GetDotControl() const
{
    return refDpCtx.li3GetDotControl();
}

void  XglDpCtx3dXlib::li3SetDotControl(const Xgli_dot_control_3d& vc)
{
    refDpCtx.li3SetDotControl(vc);
}


void XglDpCtx3dXlib::li3MultiDot(const XglPrimData* 	pd,
				const Xgl_color*   	color,
				int*			picked)
{
    int l;
    Xgl_render_mode renderMode = ctx->getRenderBuffer();

    if (renderMode == XGL_RENDER_NONE)
        return;


    l = setUpLock();

    if (l) {
        if (*pDrawBuf == *pDisplayBuf)  // single buffer display
            renderMode = XGL_RENDER_DRAW_BUFFER;

        if (renderMode & XGL_RENDER_DRAW_BUFFER) {
            setSrcBuf(XGL_BUFFER_SEL_DRAW);
            setRenderBuf(XGL_RENDER_DRAW_BUFFER);
            refDpCtx.li3MultiDot((XglPrimData*)pd, color, picked);
        }

        if (renderMode & XGL_RENDER_DISPLAY_BUFFER) {
            setSrcBuf(XGL_BUFFER_SEL_DISPLAY);
            setSrcBuf(XGL_RENDER_DISPLAY_BUFFER);
            setRenderBuf(XGL_RENDER_DISPLAY_BUFFER);
            refDpCtx.li3MultiDot((XglPrimData*)pd, color, picked);
        }

        if (ctx->getDeferralMode() == XGL_DEFER_ASAP)
            XFlush(display);
    }
}
				


const Xgli_vector_control_3d&
XglDpCtx3dXlib::li3GetVectorControl() const
{
    return refDpCtx.li3GetVectorControl();
}

void  XglDpCtx3dXlib::li3SetVectorControl(const Xgli_vector_control_3d& vc)
{
    refDpCtx.li3SetVectorControl(vc);
}


Xgl_usgn32 XglDpCtx3dXlib::li3Vector(const Xgli_vector_3d*	vector,
				    const Xgl_color*		color,
				    int*			picked)
{
    int         l;
    Xgl_usgn32  count;
    Xgl_render_mode renderMode = ctx->getRenderBuffer();

    if (renderMode == XGL_RENDER_NONE)
        return 0;


    l = setUpLock();

    if (l) {
        if (*pDrawBuf == *pDisplayBuf)  // single buffer display
            renderMode = XGL_RENDER_DRAW_BUFFER;

        if (renderMode & XGL_RENDER_DRAW_BUFFER) {
            setSrcBuf(XGL_BUFFER_SEL_DRAW);
            setRenderBuf(XGL_RENDER_DRAW_BUFFER);
            count = refDpCtx.li3Vector(vector, color, picked);
        }

        if (renderMode & XGL_RENDER_DISPLAY_BUFFER) {
            setSrcBuf(XGL_BUFFER_SEL_DISPLAY);
            setRenderBuf(XGL_RENDER_DISPLAY_BUFFER);
            count = refDpCtx.li3Vector(vector, color, picked);
        }

        if (ctx->getDeferralMode() == XGL_DEFER_ASAP)
            XFlush(display);
    } else
        count = 0;

    return count;
}



const Xgli_span_control_3d&
XglDpCtx3dXlib::li3GetSpanControl() const
{
    return refDpCtx.li3GetSpanControl();
}

void  XglDpCtx3dXlib::li3SetSpanControl(const Xgli_span_control_3d& sc)
{
    refDpCtx.li3SetSpanControl(sc);
}


void XglDpCtx3dXlib::li3MultiSpan(const Xgli_span_list_3d*	span_list,
				 const Xgl_color* 		color,
				 int*				picked)
{
    int l;
    Xgl_render_mode renderMode = ctx->getRenderBuffer();

    if (renderMode == XGL_RENDER_NONE)
        return;


    l = setUpLock();

    if (l) {
        if (*pDrawBuf == *pDisplayBuf)  // single buffer display
            renderMode = XGL_RENDER_DRAW_BUFFER;

        if (renderMode & XGL_RENDER_DRAW_BUFFER) {
            setSrcBuf(XGL_BUFFER_SEL_DRAW);
            setRenderBuf(XGL_RENDER_DRAW_BUFFER);
            refDpCtx.li3MultiSpan(span_list, color, picked);
        }

        if (renderMode & XGL_RENDER_DISPLAY_BUFFER) {
            setSrcBuf(XGL_BUFFER_SEL_DISPLAY);
            setRenderBuf(XGL_RENDER_DISPLAY_BUFFER);
            refDpCtx.li3MultiSpan(span_list, color, picked);
        }

        if (ctx->getDeferralMode() == XGL_DEFER_ASAP)
            XFlush(display);
    }
}

void XglDpCtx3dXlib::li3CopyFromDpBuffer(const Xgl_bounds_i2d* src_rect,
    const Xgl_pt_i2d* dest_pos, Xgl_buffer_sel sel, XglPixRectMem* buf)
{
    int        l;
 
    l = setUpLock();
 
    if ((sel == XGL_BUFFER_SEL_ACCUM) &&
        (dpDev->getAllocatedAccumBuffer() == FALSE)){
        dpDev->turnOnAccumBuffer();
    }
    else if ((sel == XGL_BUFFER_SEL_Z) &&
        (dpDev->getAllocatedZBuffer() == FALSE)){
        dpDev->turnOnZBuffer();
    }
    if (l)
        refDpCtx.li3CopyFromDpBuffer(src_rect, dest_pos, sel, buf);
 
}

void XglDpCtx3dXlib::li3CopyToDpBuffer(const Xgl_bounds_i2d* src_rect,
    const Xgl_pt_i2d* dest_pos, Xgl_buffer_sel sel, const XglPixRectMem* buf)
 
{
    int        l;
 
    l = setUpLock();
    if ((sel == XGL_BUFFER_SEL_ACCUM) &&
        (dpDev->getAllocatedAccumBuffer() == FALSE)){
        dpDev->turnOnAccumBuffer();
    }
    else if ((sel == XGL_BUFFER_SEL_Z) &&
        (dpDev->getAllocatedZBuffer() == FALSE)){
        dpDev->turnOnZBuffer();
    }
 
    if (l)
        refDpCtx.li3CopyToDpBuffer(src_rect, dest_pos, sel,
                                   (XglPixRectMem*)buf);
 
}
