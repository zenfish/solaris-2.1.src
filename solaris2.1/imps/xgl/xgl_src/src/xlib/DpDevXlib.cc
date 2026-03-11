
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)DpDevXlib.cc 1.16     92/10/23 SMI"
 
#include "xgli/utils.h"
#include "DpDevXlib.h"
#include "DpCtx3dXlib.h"
#include "DpCtx2dXlib.h"
#include "xgli/RasterWin.h"
#include "xgli/Drawable.h"
#include "xgli/CopyBuffer.h"

 
class XglDpCtx2dXlib;


XglDpDevXlib::XglDpDevXlib(XglRasterWin* dev) : XglDpDevWinRas(dev),
    winPixRect(dev)
{
    TRACE("XglDpDevXlib::XglDpDevXlib");

    allocatedZBuffer = FALSE;
    allocatedAccumBuffer = FALSE;

    Xgl_X_window win_desc;

    dev->getDescriptor(&win_desc);
    display    = (Display*)win_desc.X_display;
    window     = win_desc.X_window;

    // set default displayBuf and drawBuf
    displayBuf = window;
    drawBuf    = window;
    xmbufCreated = 0;

    // set pDrawable & pDisplayBuf of winPixRect
    winPixRect.pDrawBuf = &drawBuf;
    winPixRect.pDisplayBuf = &displayBuf;
    winPixRect.buffersUpdate = buffersUpdate;

   reactToWindowChange();
}


XglDpDevXlib::~XglDpDevXlib()
{
    TRACE("XglDpDevXlib::~XglDpDevXlib");

    if (xmbufCreated) { // Destroy any outstanding buffers
    // TODO: XmbufDestroyBuffers(display, window); 
    }
}
   
XglDpCtx3d* XglDpDevXlib::createDpCtx(XglContext3d* context)
{
    TRACE("XglDpDevXlib::createDpCtx(XglContext3d*)");

    return new XglDpCtx3dXlib(this, context);
}


// TODO: do same for 2D
XglDpCtx2d* XglDpDevXlib::createDpCtx(XglContext2d* context)
{
    TRACE("XglDpDevXlib::createDpCtx(XglContext2d*)");

    return new XglDpCtx2dXlib(this, context);
}


// FALSE - Xlib can handle backing store directly through the server
Xgl_boolean XglDpDevXlib::needRtnDevice()
{
    return FALSE;
}


void XglDpDevXlib::setBufDisplay(Xgl_usgn32 buf_id) 
{
    TRACE("XglDpDevXlib::setBufDisplay");
    
    // errors checked in RasterWin

    displayBuf = buffersUpdate[buf_id];

    // If MBX is not available, buffersAllocated will always be 1
    // and this function will never be called by RasterWin
    XmbufDisplayBuffers(display, 1, (Multibuffer*)&displayBuf, (int)device->getBufMinDelay(), 0);
}


void XglDpDevXlib::setBufDraw(Xgl_usgn32 buf_id)
{
    TRACE("XglDpDevXlib::setBufDraw");
    
    // errors checked in RasterWin 
 
    drawBuf = buffersUpdate[buf_id];
}


Xgl_usgn32 XglDpDevXlib::setBuffersRequested(Xgl_usgn32 buffers_requested)
{
    TRACE("XglDpDevXlib::setBuffersRequested");

    // buffersRequested != buffersAllocated checked in RasterWin

    // TODO: what to do with these?  See mutlibuf.h
    int event_base, error_base;
    int buffers_created = 1;    // number of buffers created

    // 4.x libXext doesn't have .so!

    // Note: handle differently when XGL support multiple buffers
    if (XmbufQueryExtension(display, &event_base, &error_base)) {
        // server support MBX 
    
#ifdef XGL_DBG
        fprintf(xgli_err,"Server supports MBX\n");
#endif

        if (buffers_requested < device->getBuffersAllocated()) {

#ifdef XGL_DBG
            fprintf(xgli_err,"Double -> single buffering\n");
#endif

            // double -> single buffering 
            // destroyed the extra buffers created
            XmbufDestroyBuffers(display, window); 
            xmbufCreated = 0;

            displayBuf = window; // set window as for draw and display
            drawBuf    = window;
        }
        else {  // buffers_requested > device->getBuffersAllocated()
#ifdef XGL_DBG
            fprintf(xgli_err,"single -> double buffering\n");
#endif
            // single -> double buffering
            
            buffers_created = XmbufCreateBuffers (display, window, 2, MultibufferUpdateActionUndefined, MultibufferUpdateHintFrequent, buffersUpdate);
           
#ifdef XGL_DBG
            fprintf(xgli_err,"buffers_created = %d\n", buffers_created);
#endif
            switch (buffers_created) {
            case 2: // double buffers allocated
            case 1: // single buffer
                drawBuf    = buffersUpdate[0];
                displayBuf = buffersUpdate[0];
                xmbufCreated = buffers_created;
                break;  
            case 0: // error in X
                // TODO: should we exit?
                break;
            }
        }
    }

    // else do nothing 

    return buffers_created;

}


int
XglDpDevXlib::copyBuffer(XglContext3d*   dest_ctx,
                        Xgl_bounds_i2d* rect,
                        Xgl_pt_i2d*     pos)
{
    return sharedCopyBuffer((XglContext*)dest_ctx, rect, pos);
}

int
XglDpDevXlib::copyBuffer(XglContext2d*   dest_ctx,
                        Xgl_bounds_i2d* rect,
                        Xgl_pt_i2d*     pos)
{
    return sharedCopyBuffer((XglContext*)dest_ctx, rect, pos);
}

 
int
XglDpDevXlib::sharedCopyBuffer(XglContext*       dest_ctx,
                              Xgl_bounds_i2d*   rect,
                              Xgl_pt_i2d*       pos)
{
    Xgl_buffer_sel      bufId;
    XglDrawable*        dr;
    int                 rt;

    dr = device->getDrawable();
    if (dr->clipChanged()) {
        reactToWindowChange();
    }

    bufId = device->getSourceBuffer();
    winPixRect.setSrcBuf(bufId);
    winPixRect.getSrcXImage();

    rt = XgliUtFbToMemCopyBuffer(dest_ctx,
                                 rect,
                                 pos,
                                 device,
                                 &winPixRect,
                                 &zBufferPixRect,
                                 dr->getMergeClipMask());

    winPixRect.destroySrcXImage();

    return rt;
}  
 
        
    
void
XglDpDevXlib::reactToWindowChange()
{
    XglDrawable*    dr;
    Xgl_usgn32      win_height, win_width;
    
    dr = device->getDrawable();

    win_width = dr->getWindowWidth();
    win_height = dr->getWindowHeight();
    
    winPixRect.reassign(win_width, win_height);
    
    // TODO: optimize Zbuffer allocation; only do it if it needed
    zBufferPixRect.reallocate(win_width,
                  win_height,
                  32);

    if (allocatedZBuffer)
        adjustZBufferSize();

    if (allocatedAccumBuffer)
        adjustAccumBufferSize();
}
    


