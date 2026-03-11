/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpDevMem.cc	1.9	92/10/23 SMI"	/* SOURCE	*/


#include "DpMgrMem.h"
#include "DpDevMem.h"
#include "DpCtx3dMem.h"
#include "DpCtx2dMem.h"
#include "xgli/RasterMem.h"
#include "xgli/Drawable.h"
#include "xgli/utils.h"
#include "xgli/CopyBuffer.h"

class XglContext3d;
class XglContext2d;
class XglContext;

XglDpDevMem::XglDpDevMem(XglDpMgrMem* dpm, XglRasterMem* dev) : XglDpDevMemRas(dev)
{
    dpMgr = dpm;

    memSource = SRC_ALLOCATED;
    zBufferSource = SRC_ALLOCATED;
    accumBufferSource = SRC_ALLOCATED;

    
    memPixRectPtr 	  = &allocatedMemPixRect;
    zBufferPixRectPtr     = &allocatedZBufferPixRect;
    accumBufferPixRectPtr = &allocatedAccumBufferPixRect;
    
    allocatedZBuffer = FALSE;
    allocatedAccumBuffer = FALSE;
    
    drawable = device->getDrawable();
    curWidth = 0;
    curHeight = 0;
    curDepth = 0;
    
    WIN_LOCK(drawable);
    reactToMemdowChange();
    WIN_UNLOCK(drawable);
}
    
XglDpDevMem::~XglDpDevMem()
{

}

XglDpCtx2d*
XglDpDevMem::createDpCtx(XglContext2d* ctx)
{
    XglDpCtx2dMem*	dp;

    dp = new XglDpCtx2dMem(this, ctx);

    return (XglDpCtx2d*) dp;
}

XglDpCtx3d*
XglDpDevMem::createDpCtx(XglContext3d* ctx)
{
    XglDpCtx3dMem*	dp;

    dp = new XglDpCtx3dMem(this, ctx);

    return (XglDpCtx3d*) dp;
}
int
XglDpDevMem::copyBuffer(XglContext3d* 	dest_ctx,
			Xgl_bounds_i2d*	rect,
			Xgl_pt_i2d*	pos)
{
    return sharedCopyBuffer((XglContext*)dest_ctx, rect, pos);
}
 
int
XglDpDevMem::copyBuffer(XglContext2d* 	dest_ctx,
			Xgl_bounds_i2d*	rect,
			Xgl_pt_i2d*	pos)
{
    return sharedCopyBuffer((XglContext*)dest_ctx, rect, pos);
}

int
XglDpDevMem::sharedCopyBuffer(XglContext* 	dest_ctx,
			      Xgl_bounds_i2d*	rect,
			      Xgl_pt_i2d*	pos)
{
    XglDrawable*	dr;
    int			rt;
    
    dr = device->getDrawable();
    WIN_LOCK(dr);
    if (dr->windowIsObscured()) {
	WIN_UNLOCK(dr);
	return 1;
    }
    if (dr->clipChanged()) {
	reactToMemdowChange();
    }
    if ((device->getSourceBuffer() == XGL_BUFFER_SEL_Z) && !allocatedZBuffer) {
	turnOnZBuffer();
    }
    rt = XgliUtFbToMemCopyBuffer(dest_ctx,
				 rect,
				 pos,
				 device,
				 memPixRectPtr,
				 zBufferPixRectPtr,
				 dr->getMergeClipMask());
				 
    WIN_UNLOCK(device->getDrawable());

    return rt;
}

void
XglDpDevMem::doLock()
{
    WIN_LOCK(drawable);
    if (drawable->clipChanged()) {
	reactToMemdowChange();
    }
    WIN_UNLOCK(drawable);
}

XglPixRectMem*
XglDpDevMem::getImageBufferPixRect() 
{
    doLock();
    return memPixRectPtr;
}

XglPixRectMem*
XglDpDevMem::getZBufferPixRect()
{
    doLock();
    return zBufferPixRectPtr;
    
}

XglPixRectMem*
XglDpDevMem::getAccumBufferPixRect()
{
    doLock();
    return accumBufferPixRectPtr;
    
}

void
XglDpDevMem::setImageBufferAddr(Xgl_usgn32* addr)
{
    doLock();
    if (addr) {
	if (memSource == SRC_ALLOCATED) {
	    allocatedMemPixRect.deallocate();
	}
	appMemAddress = addr;
	appMemLineBytes = ((((curWidth * curDepth)+15)>>3)&~1);
	memSource = SRC_APP;
	memPixRectPtr = &appMemPixRect;
    }
    else {
	appMemAddress = NULL;
	appMemLineBytes = 0;
	memSource = SRC_ALLOCATED;
	memPixRectPtr = &allocatedMemPixRect;
    }
    adjustMemSize();
}

// Note: Line Bytes must be set after the Memory Address
void
XglDpDevMem::setLineBytes(Xgl_usgn32 lb)
{
    doLock();
    appMemLineBytes = lb;
    adjustMemSize();
}

void
XglDpDevMem::setZBufferAddr(Xgl_usgn32* addr)
{
    doLock();
    if (addr) {
	if (zBufferSource == SRC_ALLOCATED) {
	    allocatedZBufferPixRect.deallocate();
	    allocatedZBuffer = FALSE;
	}
	zBufferSource = SRC_APP;
	zBufferPixRectPtr = &appZBufferPixRect;
	appZBufferAddress = addr;
    }
    else {
	zBufferSource = SRC_ALLOCATED;
	zBufferPixRectPtr = &allocatedZBufferPixRect;
	appZBufferAddress = NULL;
    }
    adjustZBufferSize();
}

void
XglDpDevMem::setAccumBufferAddr(Xgl_usgn32* addr)
{
    doLock();
    if (addr) {
	if (accumBufferSource == SRC_ALLOCATED) {
	    allocatedAccumBufferPixRect.deallocate();
	    allocatedAccumBuffer = FALSE;
	}
	accumBufferSource = SRC_APP;
	accumBufferPixRectPtr = &appAccumBufferPixRect;
	appAccumBufferAddress = addr;
    }
    else {
	accumBufferSource = SRC_ALLOCATED;
	accumBufferPixRectPtr = &allocatedAccumBufferPixRect;
	appAccumBufferAddress = NULL;
    }
    adjustAccumBufferSize();
}


void
XglDpDevMem::setSwZBuffer(XglPixRectMem* zpr)
{
    zBufferSource = SRC_OTHER_PR;
    zBufferPixRectPtr = zpr;
}

void
XglDpDevMem::setSwAccumBuffer(XglPixRectMem* apr)
{
    accumBufferSource = SRC_OTHER_PR;
    accumBufferPixRectPtr = apr;
}

void
XglDpDevMem::adjustMemSize()
{
    if (memSource == SRC_APP) {
	appMemPixRect.reassign(appMemAddress,
			       curWidth, curHeight, curDepth,
			       appMemLineBytes);
    }
    else if (memSource == SRC_ALLOCATED) {
	allocatedMemPixRect.reallocate(curWidth, curHeight, curDepth);
    }
}

void
XglDpDevMem::adjustZBufferSize()
{
    if (zBufferSource == SRC_APP) {
	Xgl_usgn32 lineBytes;

	lineBytes = ((((curWidth * 32)+31)>>3)&~3);
	appZBufferPixRect.reassign(appZBufferAddress,
				   curWidth, curHeight, 32,
				   lineBytes);
    }	
    else if ((zBufferSource == SRC_ALLOCATED) && allocatedZBuffer) {
	allocatedZBufferPixRect.reallocate(curWidth, curHeight, 32);
    }    
}
void
XglDpDevMem::adjustAccumBufferSize()
{
    if (accumBufferSource == SRC_APP) {
	Xgl_usgn32 lineBytes;

	lineBytes = ((((curWidth * 48)+31)>>3)&~3);
	appAccumBufferPixRect.reassign(appAccumBufferAddress,
				       curWidth, curHeight, 48,
				       lineBytes);
    }
    else if ((accumBufferSource == SRC_ALLOCATED) && allocatedAccumBuffer) {
	allocatedAccumBufferPixRect.reallocate(curWidth, curHeight, 48);
    }
    
}

void
XglDpDevMem::reactToMemdowChange()
{
    Xgl_usgn32		new_height, new_width, new_depth;
    Xgl_boolean		adjust_mem, adjust_zbuffer;
    
    new_width = drawable->getWindowWidth();
    new_height = drawable->getWindowHeight();
    new_depth = drawable->getWindowDepth();
    
    adjust_mem = FALSE;
    adjust_zbuffer = FALSE;

    if (new_width != curWidth) {
	curWidth = new_width;
	adjust_mem = TRUE;
	adjust_zbuffer = TRUE;
    }
    if (new_height != curHeight) {
	curHeight = new_height;
	adjust_mem = TRUE;
	adjust_zbuffer = TRUE;
    }
    if (new_depth != curDepth) {
	curDepth = new_depth;
	adjust_mem = TRUE;
    }

    if (adjust_mem) {
	adjustMemSize();
    }
     
    if (adjust_zbuffer) {
	adjustZBufferSize();
	
	if (allocatedAccumBuffer)
	    adjustAccumBufferSize();
  	
    }
}
    
