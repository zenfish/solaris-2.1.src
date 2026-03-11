/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)PixRectXlib.cc 1.11 92/10/23 SMI"

#include <stdlib.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include "xgli/RasterWin.h"
#include "DpDevXlib.h"
#include "PixRectXlib.h"


//
// Create the XglPixRectXlib object:
// 

XglPixRectXlib::XglPixRectXlib(XglRasterWin* dev)
{
    TRACE("XglPixRectXlib::XglPixRectXlib");

    Xgl_X_window win_desc;

    dev->getDescriptor(&win_desc);
    display = (Display *)win_desc.X_display;
    window = win_desc.X_window;
    screen = win_desc.X_screen;
    srcBuf = window;
    renderBuf = window;
    pDrawBuf = &window;
    pDisplayBuf = &window;
    xImage = NULL;

    if (!(gc = XCreateGC(display, window, 0, NULL))) {
        // TODO: Error
        return;
    }
    rop = XGL_ROP_COPY;
    plane_mask = 0xffffffff;
}

Xgl_usgn32
XglPixRectXlib::getValue(Xgl_usgn32 x, Xgl_usgn32 y) const
{
    Xgl_usgn32  x_pixel;

    if (xImage)
        x_pixel = (Xgl_usgn32)XGetPixel(xImage, (int)x, (int)y);
    else {
        XImage*     ximage = XGetImage(display, srcBuf,
            (int)x, (int)y, 1, 1, (unsigned long) (-1), ZPixmap);

        if (!ximage) {
            // TODO - error
            return 0;
        }

        x_pixel = (Xgl_usgn32)XGetPixel(ximage, 0, 0);

        XDestroyImage(ximage);
    }

    return x_pixel;
}

void
XglPixRectXlib::setValue(Xgl_usgn32 x, Xgl_usgn32 y, Xgl_usgn32 value)
{
    XSetForeground(display, gc, (unsigned long)value);

    XDrawPoint(display, renderBuf, gc, (int)x, (int)y);
}

 
void
XglPixRectXlib::getValueByPointer(Xgl_usgn32 x,
                                 Xgl_usgn32 y,
                                 void* p)
{
}

 
void
XglPixRectXlib::setValueByPointer(Xgl_usgn32 x,
                                 Xgl_usgn32 y,
                                 const void* p)
{
}


void
XglPixRectXlib::setSrcBuf(Xgl_buffer_sel buf_sel)
{
    if (buf_sel == XGL_BUFFER_SEL_Z)
        return;

    if (buf_sel == XGL_BUFFER_SEL_DRAW)
        srcBuf = *pDrawBuf;
    else if (buf_sel == XGL_BUFFER_SEL_DISPLAY)
        srcBuf = *pDisplayBuf;
    else
        srcBuf = buffersUpdate[buf_sel];
}

void
XglPixRectXlib::setRenderBuf(Xgl_render_mode render_mode)
{
    if (render_mode == XGL_RENDER_DISPLAY_BUFFER)
        renderBuf = *pDisplayBuf;
    else 
        renderBuf = *pDrawBuf;
}

void
XglPixRectXlib::reassign(Xgl_usgn32 w_width, Xgl_usgn32 w_height)
{
    width = w_width;
    height = w_height;
}

void
XglPixRectXlib::setMaskAndRop(Xgl_rop_mode rop_mode, Xgl_usgn32 pmask)
{
    if (rop != rop_mode) {
        rop = rop_mode;
        XSetFunction(display, gc, getXFunction(rop));
    }
    if (plane_mask != pmask) {
        plane_mask = pmask;
        XSetPlaneMask(display, gc, plane_mask);
    }
}

void
XglPixRectXlib::getSrcXImage()
{
    if (xImage) {
        XDestroyImage(xImage);
    }
    xImage = XGetImage(display, srcBuf, 0, 0,
        (unsigned int)width, (unsigned int)height, (unsigned long)(-1), ZPixmap);
}

void
XglPixRectXlib::destroySrcXImage()
{
    if (xImage) {
        XDestroyImage(xImage);
        xImage = NULL;
    }
}
