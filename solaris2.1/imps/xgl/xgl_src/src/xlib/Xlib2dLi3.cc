/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)Xlib2dLi3.cc 1.7 92/10/23 SMI"

#include "xgl/xgl.h"
#include "DpCtx2dXlib.h"


void XglDpCtx2dXlib::li3MultiDot(const XglPrimData* pd,
                                 const Xgl_color* color)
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
            setRenderBuf(XGL_RENDER_DRAW_BUFFER);
            refDpCtx.li3MultiDot((XglPrimData *)pd, color);
        }

        if (renderMode & XGL_RENDER_DISPLAY_BUFFER) {
            setRenderBuf(XGL_RENDER_DISPLAY_BUFFER);
            refDpCtx.li3MultiDot((XglPrimData *)pd, color);
        }

        if (ctx->getDeferralMode() == XGL_DEFER_ASAP)
            XFlush(display);
    }
}

const Xgli_vector_control_2d&
XglDpCtx2dXlib::li3GetVectorControl() const
{
    return refDpCtx.li3GetVectorControl();
}

void  XglDpCtx2dXlib::li3SetVectorControl(const Xgli_vector_control_2d& vc)
{
    refDpCtx.li3SetVectorControl(vc);
}


Xgl_usgn32 XglDpCtx2dXlib::li3Vector(const Xgli_vector_2d* vector,
                                     const Xgl_color* color)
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
            setRenderBuf(XGL_RENDER_DRAW_BUFFER);
            count = refDpCtx.li3Vector(vector, color);
        }

        if (renderMode & XGL_RENDER_DISPLAY_BUFFER) {
            setRenderBuf(XGL_RENDER_DISPLAY_BUFFER);
            count = refDpCtx.li3Vector(vector, color);
        }

        if (ctx->getDeferralMode() == XGL_DEFER_ASAP)
            XFlush(display);
     } else
        count = 0;

    return count;
}

const Xgli_span_control_2d&
XglDpCtx2dXlib::li3GetSpanControl() const
{
    return refDpCtx.li3GetSpanControl();
}

void  XglDpCtx2dXlib::li3SetSpanControl(const Xgli_span_control_2d& sc)
{
    refDpCtx.li3SetSpanControl(sc);
}


void XglDpCtx2dXlib::li3MultiSpan(const Xgli_span_list_2d* span_list,
                                  const Xgl_color* color)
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
            setRenderBuf(XGL_RENDER_DRAW_BUFFER);
            refDpCtx.li3MultiSpan(span_list, color);
        }

        if (renderMode & XGL_RENDER_DISPLAY_BUFFER) {
            setRenderBuf(XGL_RENDER_DISPLAY_BUFFER);
            refDpCtx.li3MultiSpan(span_list, color);
        }

        if (ctx->getDeferralMode() == XGL_DEFER_ASAP)
            XFlush(display);
    }
}

void XglDpCtx2dXlib::li3CopyFromDpBuffer(const Xgl_bounds_i2d* src_rect,
    const Xgl_pt_i2d* dest_pos, Xgl_buffer_sel sel, XglPixRectMem* buf)

{
    int        l;
 
    l = setUpLock();
 
    if (l)
        refDpCtx.li3CopyFromDpBuffer(src_rect, dest_pos, sel, buf);
 
}
 
void XglDpCtx2dXlib::li3CopyToDpBuffer(const Xgl_bounds_i2d* src_rect,
    const Xgl_pt_i2d* dest_pos, Xgl_buffer_sel sel, const XglPixRectMem* buf)
 
{
    int        l;
 
    l = setUpLock();
 
    if (l)
        refDpCtx.li3CopyToDpBuffer(src_rect, dest_pos, sel, (XglPixRectMem*)buf);
 
}
