
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _DPDEVGX_H
#define _DPDEVGX_H

#pragma ident	"@(#)DpDevGx.h 1.23 92/10/23 SMI"

// XglDpDevGx object.  There is one of these per XglDevice (window, memory
// raster, etc.).  This object contains a pointer to the color map
// and DpMgr object.



#include <stdio.h>
#include "xgli/DpDevWinRas.h"
#include "xgli/PixRectMemAssigned.h" //for Li3 3d
#include "xgli/PixRectMemAllocated.h" //for Li3 3d
#include "xgli/Drawable.h"
#include "GxRegs.h"


class XglSysState;
class XglDpMgrGx;

class XglDpDevGx : public XglDpDevWinRas {
    friend XglDpMgrGx;
private:
    XglDpDevGx(XglDpMgrGx* mgr, XglDevice* device) ;
    ~XglDpDevGx() ;

    //TODO: is this right? (ask rlh)
    XglPixRectMemAssigned	winPixRect; //pixrect frame buffer in window
    XglPixRectMemAllocated*	zBufferPixRect; //pixrect z buffer for Gx
    XglPixRectMemAllocated*	aBufferPixRect; //pixrect for accum buffer

    //
    // Device-pipelines Dependent Functions - Redefine in Device Pipelines
    //
    virtual XglDpCtx3d* createDpCtx(XglContext3d*);
    virtual XglDpCtx2d* createDpCtx(XglContext2d*);

    // Copy buffer functionality where the destination device is
    // a memory raster and is the device associated with the context
    // parameter and the source device is us.
    virtual int copyBuffer(
	XglContext3d*,		// 3D context associated with dst mem_ras
	Xgl_bounds_i2d*,	// Rectangle
	Xgl_pt_i2d*);		// Position

    virtual int copyBuffer(
	XglContext2d*,		// 2D context associated with dst mem_ras
	Xgl_bounds_i2d*,	// Rectangle
	Xgl_pt_i2d*);		// Position

    int sharedCopyBuffer( XglContext*, Xgl_bounds_i2d*, Xgl_pt_i2d*);


    //The following is for double buffering. These variables are attached
    //per window.
    //The draw and display buffers corresponds to the xgl concepts of
    //XGL_WIN_RAS_BUF_DISPLAY and XGL_WIN_RAS_BUF_DRAW. They are imperfectly
    //mapped to the Gx concept of back and front buffers stored in the 
    //DpMgrGx class


    Xgl_usgn32  dbufWin; //# of buffs for window (is dbl buffed? 1=no, 2=yes)
    Xgl_usgn32	drawBuf; //current read/draw buffer 
    Xgl_usgn32	dispBuf; //current display buffer


public:

    void		syncRtnDevice(XglRasterWin*);
#ifdef XGL_INTERNAL


    //RefDpCtx Pixrects
    XglPixRectMemAssigned* getWinPixRect() {return &winPixRect;}
    XglPixRectMemAllocated* getZbufferPixRect(){return zBufferPixRect;}
    XglPixRectMemAllocated* getAbufferPixRect(){return aBufferPixRect;}

    void updateWinPixRect(XglDrawable*); //update PixRect at winlock (render)

    //virtual functions for backing store
    virtual XglPixRectMem* getSwZBuffer() {return zBufferPixRect;}
    virtual XglPixRectMem* getSwAccumBuffer() {return aBufferPixRect;}
    Xgl_boolean myzbuff; //zbuffer given to me by set
    virtual void setSwZBuffer(XglPixRectMem*); //replace current zbuffer
    Xgl_boolean myabuff; //accum buffer given to me by set
    virtual void setSwAccumBuffer(XglPixRectMem*); //replace current zbuffer
    

    //overwrite set functions to recieve device updates
    virtual Xgl_usgn32 setBuffersRequested(Xgl_usgn32); //overwrite for Gx
    virtual void setBufDraw(Xgl_usgn32); //overwrite for Gx
    virtual void setBufDisplay(Xgl_usgn32); //overwrite for Gx
    virtual void setCmap(XglCmap*); //overwrite for Gx

    //helper function: update misc register to set read/write (draw) buffer
    void updateGxBuf(Xgl_usgn32, Xgl_usgn32); 

    //Dp functions for setting and clearing dbuf, draw and display buffer state
    Xgl_usgn32 getDbufWin() {return dbufWin;}
    Xgl_usgn32 getDispBuf() {return dispBuf;}
    Xgl_usgn32 getDrawBuf() {return drawBuf;}
    XglRasterWin* getRasWin() {return rasWin;}
    void setDispBuf(Xgl_usgn32 buf) {dispBuf = buf;}
    void setDrawBuf(Xgl_usgn32 buf) {drawBuf = buf;}


    //TODO make these private
    XglCmap*	  cMap; //pointer to current colormap
    XglRasterWin* rasWin; //pointer to current di rasterwin

    XglDpMgrGx*	  hardware; //pointer to XglDpMgrGx class
    XglSysState*  sysSt; //pointer to system state, for error handling

    //Double buffering state
    void dbufRop(XglDrawable*); //fast rop back to front buffer (dbl buffering)

    //TODO: handle writes to dumb frame buffer (Get Pixel, etc.)

#endif /* XGL_INTERNAL */
};



#endif  /* _DPDEVGX_H */




