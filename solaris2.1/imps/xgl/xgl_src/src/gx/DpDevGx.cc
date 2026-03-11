
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)DpDevGx.cc 1.38 92/10/23 SMI"

#include "xgli/utils.h"
#include "xgli/Context3d.h"
#include "xgli/Context2d.h"
#include "xgli/RasterWin.h"
#include "xgli/RasterMem.h"
#include "xgli/Drawable.h"
#include "xgli/Cmap.h"
#include "xgli/SysState.h" //for XGLI_*ERROR()
#include "xgli/CopyBuffer.h"
#include "DpMgrGx.h"
#include "DpDevGx.h"
#include "DpCtx3dGx.h"
#include "DpCtx2dGx.h"
#include "GxRegs.h"
#include "GxMac.h"

 
class XglDpCtx2dGx;

XglDpDevGx::XglDpDevGx(XglDpMgrGx* mgr, XglDevice* device) : 
                       XglDpDevWinRas(device)
{
    TRACE("XglDpDevGx::XglDpDevGx");
    sysSt = device->getSysState();
    hardware = mgr; //cache pointer to dpMgr (GX hardware)
    XglDrawable* drawable = device->getDrawable();
    //TODO: Don't think I need to call updateWinPixRect here... do I?

    //backing store stuff
    myzbuff = TRUE;
    myabuff = TRUE;
    zBufferPixRect = new XglPixRectMemAllocated; //create a zbuffer
    aBufferPixRect = new XglPixRectMemAllocated; //create an accum buffer
}

XglDpDevGx::~XglDpDevGx()
{
    TRACE("XglDpDevGx::~XglDpDevGx");
}

XglDpCtx3d* XglDpDevGx::createDpCtx(XglContext3d* context)
{
    TRACE("XglDpDevGx::createDpCtx(XglDpDevGx*, XglContext3d*)");

    XglDpCtx3dGx *dpctx = new XglDpCtx3dGx(this, context);

    dpctx->hardware = this->hardware; // Pass pointer to XglDpMgrGx
    dpctx->dpDev = this; // Pass pointer to XglDpDev

    //save system state for error handling
    this->sysSt = dpctx->sysSt = context->getSysState(); 

    return dpctx;
}

void XglDpDevGx::setCmap(XglCmap* cmap)
{
    TRACE("get colormap");
    cMap = cmap; //current cmap
}

//Since setBufDraw and setBufDisplay are so similar, this function does
//the work for both. It updates where the draw (read/write) buffer should
//be. If the draw and display buffers are equal, read/write to the front.
//Otherwise, read/write to the back.

void XglDpDevGx::updateGxBuf(Xgl_usgn32 disp, Xgl_usgn32 draw)
{
    TRACE("XglDpDevGx::updateGxBuf");
    MiscReg misc; //contents of miscellaneous registers
    misc.value = hardware->fbc[L_FBC_MISC];
    if (disp == draw) { //drawBuf != dispBuf -> drawBuf == dispBuf, write front
	switch(hardware->getFrontBuf()) { //which is front buffer?
	case 0: //read and write front (0) buffer
	    misc.gx_lsc.l_fbc_misc_bwrite0 = L_FBC_MISC_BWRITE0_ENABLE;
	    misc.gx_lsc.l_fbc_misc_bwrite1 = L_FBC_MISC_BWRITE1_DISABLE;
	    misc.gx_lsc.l_fbc_misc_bread = L_FBC_MISC_BREAD_0;
	    hardware->dbFrameBuf = hardware->frameBuf0;
	    hardware->setBuffs(0); //write with buffer 0
	    break;
	case 1: //read and write front (1) buffer
	    misc.gx_lsc.l_fbc_misc_bwrite0 = L_FBC_MISC_BWRITE0_DISABLE;
	    misc.gx_lsc.l_fbc_misc_bwrite1 = L_FBC_MISC_BWRITE1_ENABLE;
	    misc.gx_lsc.l_fbc_misc_bread = L_FBC_MISC_BREAD_1;
	    hardware->dbFrameBuf = hardware->frameBuf1;
	    hardware->setBuffs(1); //write with buffer 1
	    break;
	}
    } else { //drawBuf == dispBuf -> drawBbuf != dispBuf, write to back buffer
	switch(hardware->getFrontBuf()) { //which is front buffer?
	case 0: //front = 0; read and write back (1) buffer
	    misc.gx_lsc.l_fbc_misc_bwrite0 = L_FBC_MISC_BWRITE0_DISABLE;
	    misc.gx_lsc.l_fbc_misc_bwrite1 = L_FBC_MISC_BWRITE1_ENABLE;
	    misc.gx_lsc.l_fbc_misc_bread = L_FBC_MISC_BREAD_1;
	    hardware->dbFrameBuf = hardware->frameBuf1;
	    hardware->setBuffs(1); //write with buffer 1
	    break;
	case 1: //front = 1; read and write back (0) buffer
	    misc.gx_lsc.l_fbc_misc_bwrite0 = L_FBC_MISC_BWRITE0_ENABLE;
	    misc.gx_lsc.l_fbc_misc_bwrite1 = L_FBC_MISC_BWRITE1_DISABLE;
	    misc.gx_lsc.l_fbc_misc_bread = L_FBC_MISC_BREAD_0;
	    hardware->dbFrameBuf = hardware->frameBuf0;
	    hardware->setBuffs(0); //write with buffer 0
	    break;
	}
    }
    hardware->waitforidle();
    hardware->fbc[L_FBC_MISC] = misc.value;
}


//Set the draw buffer. If draw != display -> draw == display, draw to front
//buffer else, draw to back buffer. Update the fbc MISC registers, and update
//the variables.

void XglDpDevGx::setBufDraw(Xgl_usgn32 buf)
{
    if(buf == drawBuf) return;
    if(buf >= dbufWin) {
	XGLI_ERROR(sysSt, XGL_ERROR_RECOVERABLE, XGL_ERROR_USER,
		   "gx-6", XGL_WIN_RAS, NULL, NULL);
	return;
    }
    updateGxBuf(dispBuf, buf); //update gx misc reg to set read/write buffer
    drawBuf = buf; //update draw (read/write) buffer state
}



//Set the display buffer. If display changes, rop back to front (since 
//you've changed the displayed buffer, and it must have changed to the 
//invisible (back) one. If draw != display -> draw == display, the draw
//register should draw on the front else, draw on the back. update the 
//fbc MISC registers, and update the variables.

void XglDpDevGx::setBufDisplay(Xgl_usgn32 buf)
{
    TRACE("XglDpDevGx::setBufDisplay");
    if(buf == dispBuf) return;
    if(buf >= dbufWin) {
	XGLI_ERROR(sysSt, XGL_ERROR_RECOVERABLE, XGL_ERROR_USER,
		   "gx-6", XGL_WIN_RAS, NULL, NULL);
	return;
    }
    
    //Connect to drawable
    XglDrawable*	drawable = ((XglDevice *)rasWin)->getDrawable();

    WIN_LOCK(drawable);

    if(drawable->windowIsObscured()) { //window covered or closed
	WIN_UNLOCK(drawable);
	return;
    }

    register GxAddr		fbc = hardware->getFbc() ;
    const Xgl_irect_list &cliplist = drawable->getMergeClipList();
    const Xgl_irect* rect = cliplist.rects;
    if(drawable->clipChanged() || //we used this drawable last time?
       (hardware->getLastDrawable() != drawable)) {
	//compensate for window offset
	fbc[L_FBC_RASTEROFFX] = (Xgl_usgn32)drawable->getWindowX();
	fbc[L_FBC_RASTEROFFY] = (Xgl_usgn32)drawable->getWindowY();

	if(cliplist.num_irects == 1) { //unobscured window
	    fbc[L_FBC_CLIPMINX] = (Xgl_usgn32) rect->xmin;
	    fbc[L_FBC_CLIPMAXX] = (Xgl_usgn32) rect->xmax - 1;
	    fbc[L_FBC_CLIPMINY] = (Xgl_usgn32) rect->ymin;
	    fbc[L_FBC_CLIPMAXY] = (Xgl_usgn32) rect->ymax - 1;
	}
	//can't invalidate dpCtx data from here
	//don't update, so line renderer can be properly invalidated
	//even though this will cause an unnecessary 2nd Gx update
	//TODO: a better way?
	//hardware->setLastDrawable(drawable);
    }
    dbufRop(drawable); //display changed; rop back->front, write front buff
    WIN_UNLOCK(drawable);
    updateGxBuf(buf, drawBuf); //update gx misc reg to set read/write buffer
    dispBuf = buf; //update display buffer state
}


//Request for double buffering. Return 2 if you can (h/w supports it)
//or 1 if you can't. Set the fbc MISC register to indicate double buffering

Xgl_usgn32 XglDpDevGx::setBuffersRequested(Xgl_usgn32 buf)
{
    TRACE("XglDpDevGx::setBuffersRequested");
    XglDrawable* drawable = rasWin->getDrawable(); //connect to dga
    MiscReg misc;
    misc.value = hardware->fbc[L_FBC_MISC];
    switch(buf) {
    case 0:
	XGLI_ERROR(sysSt, XGL_ERROR_RECOVERABLE, XGL_ERROR_USER, "gx-7",
		   XGL_WIN_RAS, NULL, NULL);
	return dbufWin; //don't change anything
    case 1: //requesting single buffered window
	dbufWin = 1;
	drawable->grabBuffers(1); //tell dga we want only 1 buffer now
	if(hardware->getHwDbuf()) { //Gx type affects misc reg (dbuf == lsc?)
	    misc.gx_lsc.l_fbc_misc_win_t = L_FBC_MISC_WIN_T_SINGLE; 
	    hardware->waitforidle();
	    hardware->fbc[L_FBC_MISC] = misc.value;
	    hardware->dbFrameBuf = hardware->frameBuf;
	} else { //no h/w dbuf support...
	    //do nothing here (nothing to undo)
	}
	return 1;
    case 2: //requesting double buffered window...
	if(hardware->getHwDbuf()) { //...and this Gx supports double buffering
	    if(drawable->grabBuffers(2)) { //tell dga we need 2 dbuffers
		dbufWin = 2;
		misc.gx_lsc.l_fbc_misc_win_t = L_FBC_MISC_WIN_T_DOUBLE; 
		hardware->waitforidle();
		hardware->fbc[L_FBC_MISC] = misc.value;
		hardware->dbFrameBuf = hardware->frameBuf0;
		return 2;
	    } else { //dga won't give us 2 buffers
		dbufWin = 1;
		return 1;
	    }
	} else { //...but this gx doesn't support double buffering
	    dbufWin = 1;
	    return 1;
	}
	break;
    default: //asked for more than 2 buffers
	XGLI_DI_ERROR(sysSt, "di-216", XGL_WIN_RAS, NULL, NULL);
	return dbufWin; //don't change anything
    }
}


XglDpCtx2d* XglDpDevGx::createDpCtx(XglContext2d* context)
{
    TRACE("XglDpDevGx::createDpCtx");

    XglDpCtx2dGx *dpctx = new XglDpCtx2dGx(this, context);

    dpctx->hardware = this->hardware; // Pass pointer to XglDpMgrGx
    dpctx->dpDev = this; // Pass pointer to XglDpDev

    //save system state for error handling
    this->sysSt = dpctx->sysSt = context->getSysState(); 

    return dpctx;
}

//Stripped down version, only used to handle dpDev's copyBuffer()
//everywhere else, use DpCtx*dGx version
void XglDpDevGx::updateWinPixRect(XglDrawable* drawable)
{
    TRACE("XglDpDevGx::updateWinPixRect");
    
    Xgl_usgn32 win_x = drawable->getWindowX();
    Xgl_usgn32 win_y = drawable->getWindowY();
    Xgl_usgn32 win_width = drawable->getWindowWidth();
    Xgl_usgn32 win_height = drawable->getWindowHeight();
    
    winPixRect.reassign(hardware->getFbPixRect()->getMemoryAddress(win_x, 
								   win_y),
			win_width,
			win_height,
			hardware->getFbPixRect()->getDepth(),
			hardware->getFbPixRect()->getLineBytes());
}

void XglDpDevGx::syncRtnDevice(XglRasterWin* /*win*/)
{
    TRACE("XglDpDevGx::syncRtnDevice");
}


    // Copy buffer functionality where the destination device is
    // a memory raster and is the device associated with the context
    // parameter and the source device is us.

int
XglDpDevGx::copyBuffer(
	XglContext3d* dest_ctx,	// 3D context associated with dst mem_ras
	Xgl_bounds_i2d* rect,	// Rectangle
	Xgl_pt_i2d* pos)	// Position
{
	TRACE("XglDpDevGx::copyBuffer(XglContext3d*,...)");

	//Needed since we can't call XglDpCtx*d::updateWinPixRect() function
	XglDrawable*		drawable = device->getDrawable() ;
	Xgl_usgn32 win_width = drawable->getWindowWidth();
	Xgl_usgn32 win_height = drawable->getWindowHeight();

	if(myzbuff)
	    zBufferPixRect->reallocate(win_width, win_height, 32);
	
	return sharedCopyBuffer(dest_ctx, rect, pos) ;
}

int
XglDpDevGx::copyBuffer(
	XglContext2d* dest_ctx,	// 2D context associated with dst mem_ras
	Xgl_bounds_i2d* rect,	// Rectangle
	Xgl_pt_i2d* pos)	// Position
{
	TRACE("XglDpDevGx::copyBuffer(XglContext2d*,...)");

	return sharedCopyBuffer(dest_ctx, rect, pos) ;
}

int
XglDpDevGx::sharedCopyBuffer(
	XglContext* dest_ctx,	// context associated with dst mem_ras
	Xgl_bounds_i2d* rect,	// Rectangle
	Xgl_pt_i2d* pos)	// Position
{
	TRACE("XglDpDevGx::sharedCopyBuffer");

	XglDrawable*		drawable = device->getDrawable() ;

	register GxAddr		fbc = hardware->getFbc() ;

	// lock source drawable.

	// TODO: what if there's a *lot* of data to transfer?  There should
	// be a mechanism to batch these in 1/10 second batches.

	WIN_LOCK(drawable) ;
	if( drawable->windowIsObscured() ) {
	  WIN_UNLOCK(drawable) ;
	  return 0 ;		// failed, nothing to read
	}

	//don't update, since clip mask not set
	updateWinPixRect(drawable);
	WAIT_FOR_IDLE(fbc) ;

	XgliUtFbToMemCopyBuffer(dest_ctx,
				rect,
				pos,
				rasWin,
				&winPixRect,
				zBufferPixRect,
				drawable->getMergeClipMask());

	WIN_UNLOCK(drawable) ;

	return 1;   // Was successful
}

//This function rops from the back buffer to the front buffer (which is set by
//the window system). This code assumes that it's only called when working with
//a LSC. otherwise, the MISC and CONFIG registers are different (and it not
//have DB_MODE_N).

void XglDpDevGx::dbufRop(XglDrawable* drawable)
{
    TRACE("XglDpDevGx::dbufRop");
    
    register GxAddr fbc = hardware->getFbc() ;

    MiscReg misc;

    hardware->waitforidle();
    misc.value = hardware->fbc[L_FBC_MISC];
    switch(hardware->getFrontBuf()) {
    case 0: //front buffer is buffer 0; rop from 1 -> 0
	misc.gx_lsc.l_fbc_misc_bread = L_FBC_MISC_BREAD_1;
	misc.gx_lsc.l_fbc_misc_bwrite0 = L_FBC_MISC_BWRITE0_ENABLE;
	misc.gx_lsc.l_fbc_misc_bwrite1 = L_FBC_MISC_BWRITE1_DISABLE;
	break;
    case 1: //front buffer is buffer 1; rop from 0 -> 1
	misc.gx_lsc.l_fbc_misc_bread = L_FBC_MISC_BREAD_0;
	misc.gx_lsc.l_fbc_misc_bwrite0 = L_FBC_MISC_BWRITE0_DISABLE;
	misc.gx_lsc.l_fbc_misc_bwrite1 = L_FBC_MISC_BWRITE1_ENABLE;
	break;
    }
    hardware->fbc[L_FBC_MISC] = misc.value;

    //TODO: what about small colormaps? Should rop with all ones?
    Xgl_usgn32 saverop = fbc[L_FBC_RASTEROP]; //save original rop

    fbc[L_FBC_RASTEROP] = //setup for fast blit
	L_FBC_ROP_PLANES_ONES | //use all ones plane mask
	L_FBC_ROP_PIXMASK_ONES | //use all ones pixel mask
	L_FBC_ROP_PAT_ONES | // use all ones pattern mask
	L_FBC_ROP_PGON_OVERLAP | //allow overlapping polygons
	L_FBC_ROP3(L_FBC_ROP_SRC) | //must be this for fast blit
	L_FBC_ROP2(L_FBC_ROP_SRC) | //must be this for fast blit
	L_FBC_ROP1(L_FBC_ROP_SRC) | //must be this for fast blit
	L_FBC_ROP0(L_FBC_ROP_SRC); //boolean/plot (both are 0 settings)

    register Xgl_usgn32 winx; //min x,y corner of window
    register Xgl_usgn32 winy;
    //Set up the blit here

    fbc[L_FBC_X0] = fbc[L_FBC_X2] = winx = (Xgl_usgn32)drawable->getWindowX();
    fbc[L_FBC_Y0] = fbc[L_FBC_Y2] = winy = (Xgl_usgn32)drawable->getWindowY();

    fbc[L_FBC_X1] = fbc[L_FBC_X3] = winx + drawable->getWindowWidth();
    fbc[L_FBC_Y1] = fbc[L_FBC_Y3] = winy + drawable->getWindowHeight();

    const Xgl_irect_list &cliplist = drawable->getMergeClipList();
    Xgl_usgn32 nrect = cliplist.num_irects; // for each clip rect in cliplist
    const Xgl_irect* rect = cliplist.rects;

    int blitstat; //status of blit operation
    if(nrect == 1) { //unobscured window
	XGLI_GX_BLIT(fbc, &blitstat);
	if(blitstat < 0); //TODO: handle a blit failure
    } else {
	for(;nrect--; rect++) { 
	    // load clip rect into hardware.  TODO: cache this stuff?
	    fbc[L_FBC_CLIPMINX] = (Xgl_usgn32) rect->xmin;
	    fbc[L_FBC_CLIPMAXX] = (Xgl_usgn32) rect->xmax - 1;
	    fbc[L_FBC_CLIPMINY] = (Xgl_usgn32) rect->ymin;
	    fbc[L_FBC_CLIPMAXY] = (Xgl_usgn32) rect->ymax - 1;
	    XGLI_GX_BLIT(fbc, &blitstat);
	    if(blitstat < 0); //TODO: handle a blit failure
	}
    }
    hardware->waitforidle(); //TODO: can we remove this?
    fbc[L_FBC_RASTEROP] = saverop; //replace original rop
}

//Replace current zbuffer with somebody else's
void XglDpDevGx::setSwZBuffer(XglPixRectMem* zbuff)
{
    
    delete zBufferPixRect; //get rid of old zbuffer
    zBufferPixRect = (XglPixRectMemAllocated *)zbuff; //get new one
    myzbuff = FALSE; //remember that it's not yours
}

//Replace current accumulation buffer with somebody else's
void XglDpDevGx::setSwAccumBuffer(XglPixRectMem* abuff)
{
    delete aBufferPixRect; //get rid of old accum buffer
    aBufferPixRect = (XglPixRectMemAllocated *)abuff; //get new one
    myabuff = FALSE; //remember that it's not yours
}

//Don't worry about SyncReturnDevice() for now... handled in drawable

