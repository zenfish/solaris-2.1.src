/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DPDEVCG4_H
#define _XGLI_DPDEVCG4_H

#pragma ident	"@(#)DpDevMem.h	1.9	92/10/23 SMI"	/* SOURCE	*/


#include "xgli/DpDevMemRas.h"
#include "xgli/PixRectMemAssigned.h"
#include "xgli/PixRectMemAllocated.h"

class XglRasterMem;
class XglDevice;
class XglDpMgrMem;
class XglDrawable;
class XglContext;
class XglContext3d;
class XglContext2d;

enum BufferSource {SRC_ALLOCATED, SRC_APP, SRC_OTHER_PR};

class XglDpDevMem : public XglDpDevMemRas {
  private:
    XglPixRectMemAllocated	allocatedMemPixRect;
    XglPixRectMemAllocated	allocatedZBufferPixRect;
    XglPixRectMemAllocated	allocatedAccumBufferPixRect;
    
    XglPixRectMemAssigned	appMemPixRect;
    XglPixRectMemAssigned	appZBufferPixRect;
    XglPixRectMemAssigned	appAccumBufferPixRect;
    
    XglPixRectMem*		memPixRectPtr;
    XglPixRectMem*		zBufferPixRectPtr;
    XglPixRectMem*		accumBufferPixRectPtr;

    BufferSource		memSource;
    BufferSource		zBufferSource;
    BufferSource		accumBufferSource;

    Xgl_boolean			allocatedZBuffer;
    Xgl_boolean			allocatedAccumBuffer;
    
    Xgl_usgn32*			appMemAddress;
    Xgl_usgn32			appMemLineBytes;
    Xgl_usgn32*			appZBufferAddress;
    Xgl_usgn32*			appAccumBufferAddress;
    
    Xgl_usgn32			curWidth;
    Xgl_usgn32			curHeight;
    Xgl_usgn32			curDepth;	// of image buffer!

    XglDpMgrMem*		dpMgr;

    XglDrawable*		drawable;

    void	adjustMemSize();
    void	adjustZBufferSize();
    void	adjustAccumBufferSize();
    void	doLock();
    int		sharedCopyBuffer(XglContext*,
				 Xgl_bounds_i2d*,
				 Xgl_pt_i2d*);
						 

  public:
    XglDpDevMem(XglDpMgrMem* dpMgr, XglRasterMem* dev);
    ~XglDpDevMem();


    XglRasterMem*	getDevice() { return device;}
    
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
    
    void	reactToMemdowChange();	// must be called from within WIN_LOCK
    
    virtual XglDpCtx2d*		createDpCtx(XglContext2d* ctx);
    virtual XglDpCtx3d*		createDpCtx(XglContext3d* ctx);
    virtual XglPixRectMem*	getImageBufferPixRect();
    virtual XglPixRectMem*	getZBufferPixRect();
    virtual XglPixRectMem*	getAccumBufferPixRect();
    virtual void		setImageBufferAddr(Xgl_usgn32*);
    virtual void		setZBufferAddr(Xgl_usgn32*);
    virtual void		setAccumBufferAddr(Xgl_usgn32*);
    virtual void        	setLineBytes(Xgl_usgn32);
    virtual void 		setSwZBuffer(XglPixRectMem*);
    virtual void  		setSwAccumBuffer(XglPixRectMem*);


    virtual int copyBuffer(
	XglContext3d*,		// 3D context associated with dst mem_ras
	Xgl_bounds_i2d*,	// Rectangle
	Xgl_pt_i2d*);		// Position

    virtual int copyBuffer(
	XglContext2d*,		// 2D context associated with dst mem_ras
	Xgl_bounds_i2d*,	// Rectangle
	Xgl_pt_i2d*);		// Position
};


#endif  /* _XGLI_DPDEVCG4_H */
