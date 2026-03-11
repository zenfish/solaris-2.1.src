
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _DPDEVXLIB_H
#define _DPDEVXLIB_H

#pragma ident  "@(#)DpDevXlib.h 1.12	92/10/23 SMI"

#include <stdio.h>
#include <X11/Xlib.h>
#include <X11/extensions/multibuf.h>
#include "xgli/DpDevWinRas.h"
#include "xgli/PixRectMemAllocated.h"
#include "PixRectXlib.h"

// only support double buffering for now, 
// but use 4 (unsigned long) anyway
#define MAX_BUFFER_NUM  4

// multibuf.h is not ANSI-fied yet, need to declare prototype locally
extern "C" {

Bool XmbufQueryExtension (
    Display *dpy,
    int* event_base_return, 
    int* error_base_return
    );

Status XmbufGetVersion (
    Display *dpy,
    int* major_version_return, 
    int* minor_version_return
    );

int XmbufCreateBuffers (
    Display *dpy,
    Window window,
    int count,
    int update_action, 
    int update_hint,
    Multibuffer* buffers_update
    );

void XmbufDestroyBuffers (
    Display *dpy,
    Window window
    );

void XmbufDisplayBuffers (
    Display *dpy,
    int count,
    Multibuffer *buffers,
    int min_delay, 
    int max_delay
    );

Status XmbufGetWindowAttributes (
    Display *dpy,
    Window window,
    XmbufWindowAttributes *attributes
    );

void XmbufChangeWindowAttributes (
    Display *dpy,
    Window window,
    unsigned long valuemask,
    XmbufSetWindowAttributes *attributes
    );

void XmbufChangeBufferAttributes (
    Display *dpy,
    Multibuffer buffer,
    unsigned long valuemask,
    XmbufSetBufferAttributes *attributes
    );

}

class XglSysState;
class XglDpCtx2d;
class XglDpCtx3d;
class XglContext2d;
class XglContext3d;


class XglDpDevXlib : public XglDpDevWinRas {
    friend XglDpMgrXlib;
    friend XglDpCtxXlib;    // for assigning drawBuf - avoid this??
private:
    XglPixRectXlib          winPixRect;
    XglPixRectMemAllocated  zBufferPixRect;
    XglPixRectMemAllocated  accumBufferPixRect;

    Xgl_boolean             allocatedZBuffer;
    Xgl_boolean             allocatedAccumBuffer;

    // X window descriptor information
    Display*                display;    // pointer to X display
    Drawable                displayBuf; // display buffer - defaults to window
    Drawable                drawBuf;    // draw buffer - defaults to window
    Drawable                window;     // X window or drawable from server
    Multibuffer             buffersUpdate[MAX_BUFFER_NUM];  // array of multi buffers
    Xgl_usgn32              xmbufCreated;   // TRUE if Xmbuf created


  //
  // Device-pipelines Dependent Functions - Redefine in Device Pipelines
  //
    virtual XglDpCtx3d*     createDpCtx(XglContext3d*);
    virtual XglDpCtx2d*     createDpCtx(XglContext2d*);

    virtual Xgl_boolean     needRtnDevice();
    virtual void            setBufDisplay(Xgl_usgn32);
    virtual void            setBufDraw(Xgl_usgn32);
    virtual Xgl_usgn32      setBuffersRequested(Xgl_usgn32);

  //
  // copy buffer function when destination is a memory raster
  //
    int sharedCopyBuffer(XglContext*, Xgl_bounds_i2d*, Xgl_pt_i2d*);

    void        adjustZBufferSize() {
        zBufferPixRect.reallocate(winPixRect.getWidth(),
                                  winPixRect.getHeight(), 32);
    };
 
    void        adjustAccumBufferSize(){
        accumBufferPixRect.reallocate(winPixRect.getWidth(),
                                      winPixRect.getHeight(), 48);
    };

public:
    XglDpDevXlib(XglRasterWin*);
    ~XglDpDevXlib();

    XglPixRectXlib*         getWinPixRect()
        { return (XglPixRectXlib* ) &winPixRect; }

    XglPixRectMem*          getZbufferPixRect()
        { return (XglPixRectMem* ) &zBufferPixRect;}

    XglPixRectMem*          getAccumBufferPixRect()
        { return (XglPixRectMem* ) &accumBufferPixRect;}

 
    Xgl_boolean         getAllocatedZBuffer() const
        {return allocatedZBuffer;}

    void                turnOnZBuffer() {
        allocatedZBuffer = TRUE;
        adjustZBufferSize();
    }
       
    Xgl_boolean         getAllocatedAccumBuffer()const
        { return allocatedAccumBuffer;}
 
    void                turnOnAccumBuffer() {
        allocatedAccumBuffer = TRUE;
        adjustAccumBufferSize();
    }
 
    XglRasterWin*           getDevice()
        { return device;}

    void    reactToWindowChange();      // must be called from within WIN_LOCK

    virtual int copyBuffer(                     
        XglContext3d*,          // 3D context associated with dst mem_ras
        Xgl_bounds_i2d*,        // Rectangle
        Xgl_pt_i2d*);           // Position
 
    virtual int copyBuffer(
        XglContext2d*,          // 2D context associated with dst mem_ras
        Xgl_bounds_i2d*,        // Rectangle
        Xgl_pt_i2d*);           // Position
 
};


#endif  /* _DPDEVXLIB_H */
