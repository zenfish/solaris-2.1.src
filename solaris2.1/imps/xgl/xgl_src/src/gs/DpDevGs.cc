/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpDevGs.cc	1.28	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/Device.h"
#include "xgli/utils.h"             // TODO remove: required by CopyBuffer.h
#include "xgli/CopyBuffer.h"        // LI3 reference port
#include "DpLibGs.h"
#include "DpDevGs.h"
#include "DpCtx2dGs.h"
#include "DpCtx3dGs.h"
#include "GsMac.h"
 
extern void xgliCursorRopGs(XglDevice*, int, int, int, int, int, int, 
                            caddr_t, caddr_t);


// 
// Constructor
// 
XglDpDevGs::XglDpDevGs(
    XglDevice*      device,
    Cg12_info*      fb_info_ptr,
    Gpsi_dev_info*  gpsi_dev_ptr,
    Gpsi_ctx_cache* cache_ptr,
    XglDpMgrGs*     dpMgr_ptr) :    // LI3 reference port

    XglDpDevWinRas(device),
    fbInfo(fb_info_ptr),
    gpsiDevInfo(gpsi_dev_ptr),
    cache(cache_ptr),
    ras((XglRasterWin *)device),

    //
    // LI3
    //
    winPixRect(fb_info_ptr, gpsi_dev_ptr, cache_ptr), // TODO change
    drawable(device->getDrawable()),
    dpMgr(dpMgr_ptr),
    allocatedZBuffer(FALSE),
    allocatedAccumBuffer(FALSE)
{

    //
    // Assign drawable my cursor rop function.
    // Second argument could be any client data.
    //
    drawable->setCursorRopFunc(xgliCursorRopGs, (caddr_t)NULL);

    //
    // Setup LI3 winPixRect for the first time.
    //
    // WIN_LOCK(device->getDrawable());
    reactToWindowChange(); // Setup winPixRect for the first time LI3
    // WIN_UNLOCK(device->getDrawable());
}


// 
// Destructor
// 
XglDpDevGs::~XglDpDevGs(void)
{
    XGLI_GS_TRACE("XglDpDevGs::~XglDpDevGs -- freeing gpsiDevInfo, ", "");
    XGLI_GS_FREE(Gpsi_dev_info, gpsiDevInfo);

    XGLI_GS_TRACE("cache, hw ctx# %d\n", gpsiDevInfo->hw_context);
    XGLI_GS_FREE(Gpsi_ctx_cache, cache);

    //
    // GS supports up to 10 hw contexts.
    // 
    (fbInfo->hw_ctx_count)--;

    //
    // Ungrab Z buffer.
    //
    /* TODO - unGrabZbuff()
    if (!fbInfo->hw_ctx_count) {
	TRACE("\t\tGs: unGrabZbuf()");
        if ((XDgaUnGrabZbuf(w->x_info.x_display,w->x_info.x_window,1)) == FALSE)
            XGLI_DI_ERROR((XglSysState*)NULL,"di-9",XGL_WIN_RAS,NULL,NULL);
    }    
    */
}


// 
// Override di default getMaxZ(). Define *our* maximum Z depth here.
// 
float XglDpDevGs::getMaxZ(void)
{
    TRACE("XglDpDevGs::getMaxZ(): Setting GS defined XGLI_MAX_Z_DEPTH");
    return XGLI_GS_MAX_Z_DEPTH;
}

// 
// Override di default getDcOrientation(). 
// Define *our* hardware DC orientation here.
// 
Xgl_vdc_orientation XglDpDevGs::getDcOrientation(void)
{
    TRACE("XglDpDevGs::getDcOrientation(): Setting GS defined XGL_Y_DOWN_Z_AWAY");
    return XGL_Y_DOWN_Z_AWAY;
}

// 
// Always cache the Cmap.
// 
void XglDpDevGs::setCmap(XglCmap* cmap)
{
    TRACE("XglDpDevGs::setCmap()");

    //
    // Current color map.
    //
    gpsiDevInfo->cmap = cmap;

    //
    // Setup GS for proper color depth.
    //
    // The fbInfo initialized here is only used in the file PixRectGs.cc
    // That is the only place fbInfo should be used.
    //
    if (ras->getDepth() == 8) {
        fbInfo->depth     = 8;
        fbInfo->linebytes = fbInfo->width;
        fbInfo->fb_base = (Xgl_usgn8 *) (fbInfo->va + 
			                 (fbInfo->is_hr ? CG12_VOFF_COLOR8_HR 
							: CG12_VOFF_COLOR8));
	//
        // Set registers to 8 bit color.
	//
        CG12_SET_REG_TO_COLOR8(fbInfo)

    } else {
        fbInfo->depth     = 32;  // From FBIOGATTR ioctl().
        fbInfo->linebytes = 4 * fbInfo->width;
        fbInfo->fb_base = (Xgl_usgn8 *) (fbInfo->va + 
					 (fbInfo->is_hr ? CG12_VOFF_COLOR24_HR 
							: CG12_VOFF_COLOR24));
	//
        // Set registers to 24 bit color.
	//
        CG12_SET_REG_TO_COLOR24(fbInfo)
    }
    CG12_SAVE_REG(fbInfo)
}


// 
// Update our cache if either of the color mode cross cases occur: 
//   RGB/8bit or Index/24bit.
// 
void XglDpDevGs::setColorType(Xgl_color_type color_type)
{
    TRACE("XglDpDevGs::setColorType()");

    //
    // Color type has changed, save new type.
    //
    gpsiDevInfo->ras_colormap_type = color_type;
}


XglDpCtx3d* XglDpDevGs::createDpCtx(XglContext3d* ctx)
{
    TRACE("XglDpDevGs::createDpCtx(XglContext3d* ctx)");

    XglDpCtx3dGs *ctx3d = new XglDpCtx3dGs(ctx, device, fbInfo, gpsiDevInfo, 
					   cache, this);

    return (XglDpCtx3d*) ctx3d;
}


XglDpCtx2d* XglDpDevGs::createDpCtx(XglContext2d* ctx)
{
    TRACE("XglDpDevGs::createDpCtx(XglContext2d* ctx)");

    XglDpCtx2dGs *ctx2d = new XglDpCtx2dGs(ctx, device, fbInfo, gpsiDevInfo, 
					   cache, this);
    return (XglDpCtx2d*)ctx2d;
}


//
// LI3 reference port utility which handles window movement.
//
void
XglDpDevGs::reactToWindowChange()
{
    TRACE("XglDpDevGs::reactToWindowChange()");

    XglDrawable* drawable   = device->getDrawable();
    Xgl_usgn32	 win_x      = drawable->getWindowX();
    Xgl_usgn32   win_y      = drawable->getWindowY();
    Xgl_usgn32   win_width  = drawable->getWindowWidth();
    Xgl_usgn32	 win_height = drawable->getWindowHeight();
    

    win_x = drawable->getWindowX();
    win_y = drawable->getWindowY();
    win_width  = drawable->getWindowWidth();
    win_height = drawable->getWindowHeight();
    
    winPixRect.reassign(fbInfo->fb_base,
    			win_width,
    			win_height,
    			ras->getDepth(),
    			fbInfo->linebytes);
    
    if (allocatedZBuffer)
	adjustZBufferSize();
    
    if (allocatedAccumBuffer)
	adjustAccumBufferSize();
}


int 
XglDpDevGs::copyBuffer(
    XglContext2d*   dest_ctx,
    Xgl_bounds_i2d* rect,
    Xgl_pt_i2d*     pos)
{ 
    return sharedCopyBuffer((XglContext*)dest_ctx, rect, pos);
}


int 
XglDpDevGs::copyBuffer(
    XglContext3d*   dest_ctx,
    Xgl_bounds_i2d* rect,
    Xgl_pt_i2d*     pos)
{ 
    return sharedCopyBuffer((XglContext*)dest_ctx, rect, pos);
}


int
XglDpDevGs::sharedCopyBuffer(
    XglContext*     dest_ctx,
    Xgl_bounds_i2d* rect,
    Xgl_pt_i2d*	    pos)
{
    TRACE("XglDpDevGs::copyBuffer()");

    XglDrawable* dr = device->getDrawable();

    WIN_LOCK(dr);
    if (dr->windowIsObscured()) {
	WIN_UNLOCK(dr);
	return 1;
    }

    if (dr->clipChanged())
	reactToWindowChange();

    if ((device->getSourceBuffer() == XGL_BUFFER_SEL_Z) && !allocatedZBuffer)
	turnOnZBuffer();

    int rt = XgliUtFbToMemCopyBuffer(dest_ctx,
				     rect,
				     pos,
				     device,
				     &winPixRect,
				     &zBufferPixRect,
				     dr->getMergeClipMask());
				 
    WIN_UNLOCK(device->getDrawable());

    return rt;
}
