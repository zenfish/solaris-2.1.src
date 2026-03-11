/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DPDEVCFB_H
#define _XGLI_DPDEVCFB_H

#pragma ident	"@(#)DpDevCfb.h	1.9	92/10/23 SMI"	/* SOURCE	*/


#include "xgli/DpDevWinRas.h"
#include "xgli/PixRectMemAssigned.h"
#include "xgli/PixRectMemAllocated.h"

class XglRasterWin;
class XglDevice;
class XglDpMgrCfb;
class XglContext;
class XglContext3d;
class XglContext2d;
class XglCmap;

class XglDpDevCfb : public XglDpDevWinRas {
  private:
    XglPixRectMemAssigned	winPixRect;
    XglPixRectMemAllocated	zBufferPixRect;
    XglPixRectMemAllocated	accumBufferPixRect;
    
    Xgl_boolean			allocatedZBuffer;
    Xgl_boolean			allocatedAccumBuffer;

    XglCmap*			cmap;
    
    XglDpMgrCfb*		dpMgr;

    int				sharedCopyBuffer(XglContext*,
						 Xgl_bounds_i2d*,
						 Xgl_pt_i2d*);
    void	adjustZBufferSize() {
	zBufferPixRect.reallocate(winPixRect.getWidth(),
				  winPixRect.getHeight(), 32);
    };

    void	adjustAccumBufferSize(){
	accumBufferPixRect.reallocate(winPixRect.getWidth(),
				      winPixRect.getHeight(), 48);
    };

  public:
    XglDpDevCfb(XglDpMgrCfb* dpMgr, XglRasterWin* dev);
    ~XglDpDevCfb();

    XglPixRectMem*	getWinPixRect()
	{ return (XglPixRectMem*) &winPixRect;}
    
    XglPixRectMem*	getZbufferPixRect()
	{ return (XglPixRectMem*) &zBufferPixRect;}
    
    XglPixRectMem*	getAccumBufferPixRect()
	{ return (XglPixRectMem*) &accumBufferPixRect;}
    
    Xgl_boolean		getAllocatedZBuffer() const
	{return allocatedZBuffer;}
    void		turnOnZBuffer() {
	allocatedZBuffer = TRUE;
	adjustZBufferSize();
    }

    Xgl_boolean		getAllocatedAccumBuffer()const
	{ return allocatedAccumBuffer;}
    
    void		turnOnAccumBuffer() {
	allocatedAccumBuffer = TRUE;
	adjustAccumBufferSize();
    }

    XglRasterWin*	getDevice()
	{ return device; }
    
    void	reactToWindowChange();	// must be called from within WIN_LOCK
    
    XglDpCtx2d* createDpCtx(XglContext2d* ctx);
    XglDpCtx3d* createDpCtx(XglContext3d* ctx);
    
    virtual int copyBuffer(
	XglContext3d*,		// 3D context associated with dst mem_ras
	Xgl_bounds_i2d*,	// Rectangle
	Xgl_pt_i2d*);		// Position

    virtual int copyBuffer(
	XglContext2d*,		// 2D context associated with dst mem_ras
	Xgl_bounds_i2d*,	// Rectangle
	Xgl_pt_i2d*);		// Position
	

    virtual XglPixRectMem*	getSwZBuffer();
    virtual XglPixRectMem*	getSwAccumBuffer();

};


#endif  /* _XGLI_DPDEVCFB_H */
