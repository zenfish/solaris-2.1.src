/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpDevCfb.cc	1.11	92/10/23 SMI"	/* SOURCE	*/


#include "DpMgrCfb.h"
#include "DpDevCfb.h"
#include "DpCtx3dCfb.h"
#include "DpCtx2dCfb.h"
#include "xgli/RasterWin.h"
#include "xgli/Drawable.h"
#include "xgli/utils.h"
#include "xgli/CopyBuffer.h"

class XglContext3d;
class XglContext2d;
class XglContext;

XglDpDevCfb::XglDpDevCfb(XglDpMgrCfb* dpm, XglRasterWin* dev) : XglDpDevWinRas(dev)
{
    dpMgr = dpm;
    
    allocatedZBuffer = FALSE;
    allocatedAccumBuffer = FALSE;
    
    WIN_LOCK(device->getDrawable());
    reactToWindowChange();
    WIN_UNLOCK(device->getDrawable());
}
    
XglDpDevCfb::~XglDpDevCfb()
{
    
}

XglDpCtx2d*
XglDpDevCfb::createDpCtx(XglContext2d* ctx)
{
    XglDpCtx2dCfb*	dp;

    dp = new XglDpCtx2dCfb(this, ctx);

    return (XglDpCtx2d*) dp;
}

XglDpCtx3d*
XglDpDevCfb::createDpCtx(XglContext3d* ctx)
{
    XglDpCtx3dCfb*	dp;

    dp = new XglDpCtx3dCfb(this, ctx);

    return (XglDpCtx3d*) dp;
}

int
XglDpDevCfb::copyBuffer(XglContext3d* 	dest_ctx,
			Xgl_bounds_i2d*	rect,
			Xgl_pt_i2d*	pos)
{
    return sharedCopyBuffer((XglContext*)dest_ctx, rect, pos);
}
 
int
XglDpDevCfb::copyBuffer(XglContext2d* 	dest_ctx,
			Xgl_bounds_i2d*	rect,
			Xgl_pt_i2d*	pos)
{
    return sharedCopyBuffer((XglContext*)dest_ctx, rect, pos);
}

int
XglDpDevCfb::sharedCopyBuffer(XglContext* 	dest_ctx,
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
	reactToWindowChange();
    }
    if ((device->getSourceBuffer() == XGL_BUFFER_SEL_Z) && !allocatedZBuffer) {
	turnOnZBuffer();
    }
    rt = XgliUtFbToMemCopyBuffer(dest_ctx,
				 rect,
				 pos,
				 device,
				 &winPixRect,
				 &zBufferPixRect,
				 dr->getMergeClipMask());
				 
    WIN_UNLOCK(device->getDrawable());

    return rt;
}

XglPixRectMem*
XglDpDevCfb::getSwZBuffer()
{
	return &zBufferPixRect;
}

XglPixRectMem*
XglDpDevCfb::getSwAccumBuffer()
{
	return &accumBufferPixRect;
}

void
XglDpDevCfb::reactToWindowChange()
{
    XglDrawable*	dr;
    Xgl_usgn32		win_x, win_y;
    Xgl_usgn32		win_height, win_width;
    
    dr = device->getDrawable();

    win_x = dr->getWindowX();
    win_y = dr->getWindowY();
    win_width = dr->getWindowWidth();
    win_height = dr->getWindowHeight();
    
    winPixRect.reassign(dpMgr->getFbPixRect()->getMemoryAddress(win_x, win_y),
			win_width,
			win_height,
			dpMgr->getFbPixRect()->getDepth(),
			dpMgr->getFbPixRect()->getLineBytes());
    
    if (allocatedZBuffer)
	adjustZBufferSize();
    
    if (allocatedAccumBuffer)
	adjustAccumBufferSize();
	
}
    

