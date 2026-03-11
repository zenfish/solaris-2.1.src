/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)RasterWin.cc	1.75	92/10/23 SMI"             

#include <stdlib.h>
#include <string.h>
#include "xgli/Cmap.h"
#include "xgli/CmapDrawable.h"
#include "xgli/DpDevWinRas.h"
#include "xgli/Drawable.h"
#include "xgli/DrawableFb.h"
#include "xgli/DrawableXlib.h"
#include "xgli/DrawableSvr.h"
#include "xgli/GlobalState.h"
#include "xgli/RasterWin.h"
#include "xgli/SysState.h"
#include "xgli/XServer.h"
#include "xgli/utils.h"


//
// Constructors
//

// Note: desc will be assumed non-null

XglRasterWin::XglRasterWin(XglSysState* sys_st, Xgl_obj_desc* desc)
	: XglRaster(sys_st)
{
    //
    // Initialize objType
    //

    objType = XGL_WIN_RAS;

    //
    // Create the drawable
    //
    // Note: all the relevant information in the "desc" will be saved
    //       in the Drawable class and retrievable upon request

    type = desc->win_ras.type & XGL_WIN_MASK;
    drawable = XglDrawable::grabWindow(desc, this);
    if (drawable == NULL) {
        XGLI_DI_ERROR(sys_st, "di-2", XGL_WIN_RAS,
		      "XglRasterWin::XglRasterWin()", "drawable");
	return;
    }

    //
    // Initialize device independent Attributes with XGL default values
    //

    backingStore = FALSE;
    doRetained = FALSE;
    shadowDevice = NULL;
    bufDisplay = 0;
    bufDraw = 0;
    bufMinDelay = 0;
    buffersAllocated = 1;
    buffersRequested = 1;
    stereoMode = XGL_STEREO_NONE;

    // Lock the shared Drawable and get all the drawable-dependent
    // info we need
    drawable->winLock();
    position.x     = drawable->getWindowX();
    position.y     = drawable->getWindowY();
    height         = drawable->getWindowHeight();
    width          = drawable->getWindowWidth();
    realColorType  = drawable->getRealColorType();
    drawable->winUnLock();

    colorType            = realColorType;
    maximumCoordinates.x = float(width - 1);
    maximumCoordinates.y = float(height - 1);

    // create the cmapDrawable
    cmapDrawable = new XglCmapDrawable(this, cmap);
    if (cmapDrawable == NULL) {
        XGLI_DI_ERROR(sys_st, "di-2", XGL_WIN_RAS,
		      "XglRasterWin::XglRasterWin()", "cmapDrawable");
	return;
    }
    cmapDrawable->addUser();
    pixelMapping = cmapDrawable->getPixelMapping();
    // Just to have a cmapDrawable set before DpDev creation
    cmap->setColorMapping(cmapDrawable, colorType, realColorType);

    // Create device-dependent object
    dpDev = sysState->getGlobalState()->createDpDev(this, desc);

    if (!dpDev) {
        XGLI_DI_ERROR(sys_st, "di-2", XGL_WIN_RAS,
		      "XglRasterWin::XglRasterWin()", "dpDev");
	return;
    }

    // Get all the (possibly) device dependent information
    dcOrientation        = dpDev->getDcOrientation();
    maximumCoordinates.z = dpDev->getMaxZ();
    depth                = ((XglDpDevWinRas*)dpDev)->getDepth();
    realColorType        = ((XglDpDevWinRas*)dpDev)->getRealColorType();
    colorType            = realColorType;

    cmap->setColorMapping(cmapDrawable, colorType, realColorType);
    pixelMapping = cmapDrawable->getPixelMapping();

    // Set-up all the correct color information
    dpDev->setCmap(cmap);
    ((XglDpDevWinRas*)dpDev)->setPixelMapping(pixelMapping);

    // get Accumulation buffer depth
    accumBufferDepth = ((XglDpDevWinRas*)dpDev)->getAccumBufferDepth();
    sourceIsBufNum = FALSE;
}


XglRasterWin::~XglRasterWin()
{
    if (cmapDrawable) cmapDrawable->removeUser();
    
    if (shadowDevice) {
        // leave drawableRtn to unGrabRetainedWindow()
        // so that it won't be destroyed twice
        shadowDevice->setDrawable(NULL);

        sysState->objectDestroy(shadowDevice);
    }

    if (drawable)
        drawable->unGrabWindow();
}


//
// External Functions: Map to API
//


void XglRasterWin::resize()
{
    // Note: resize() fetches the new data
    drawable->resize();
    height = drawable->getWindowHeight();
    width = drawable->getWindowWidth();

    // Update this as well
    maximumCoordinates.x = float(width - 1);
    maximumCoordinates.y = float(height - 1);

    // Call a device dependent function
    ((XglDpDevWinRas*)dpDev)->resize();

    XglMsg msg;
    msg.flag = XGLI_MSG_STANDARD;
    send(msg);

    // TODO: Do I really need to do that?
    if (shadowDevice && shadowDevice->getObjType() == XGL_WIN_RAS)
        ((XglRasterWin*)shadowDevice)->resize();
}


//
// Get functions
//

void XglRasterWin::getDescriptor(void* var) const
{
    drawable->getDescriptor(var);
}


void XglRasterWin::getPixelMapping(Xgl_usgn32 pixel_mapping[]) const
{
    if (sysState->getErrorDetection()) {
        if (!pixel_mapping) {
	    XGLI_DI_ERROR(sysState, "di-183", XGL_WIN_RAS,
			  "XGL_WIN_RAS_PIXEL_MAPPING", NULL);
	    return;
	}
    }
    if (cmapDrawable) {
        cmapDrawable->getPixelMapping(pixel_mapping);
    }
    else {
        XGLI_DI_ERROR(sysState, "di-2", XGL_WIN_RAS,
		      "XglRasterWin::getPixelMapping()",
		      "cmapDrawable");
    }
}

// Note: getPosition() is not a const function
//       because it is updating a member data (position)
//       The right thing to do would be to push "position"
//       inside the drawable and make getPosition() const.
const Xgl_pt_i2d& XglRasterWin::getPosition()
{
    drawable->winLock();
    position.x = drawable->getWindowX();
    position.y = drawable->getWindowY();
    drawable->winUnLock();

    return position;
}


//
// Set functions
//


void XglRasterWin::setBackingStore(Xgl_boolean bs_mode)
{
    TRACE("XglRasterWin::setBackingStore");

    if (bs_mode == backingStore)  return;       // do nothing

    if (bs_mode) { // user set to TRUE (TRUE may not be the same)

        if (backingStore) return;  // backing store aleady set

        // no backing store in server mode or w/ double buffering
        // return if window system is not X
        if (buffersAllocated > 1 || XglXServer::isXServerMode()
            || type != XGL_WIN_X)
            return;

        if (((XglDpDevWinRas*)dpDev)->needRtnDevice())
            backingStore = createRtnDevice();
        else {
            // TODO: should we check for X setting??
            //backingStore = ((XglDpDevWinRas*)dpDev)->backingStoreOn();
            backingStore = TRUE;
        }
    }
    else {                         // user set to FALSE
        if (shadowDevice) {        // supporting backing store

            ((XglDrawableClient*)drawable)->unGrabRetainedWindow();

            // free backing store device components, reset pointer(s) to 
            // NULL, free all shadow interface managers from existing 
            // interface managers corresponding to the parent device;
            destroyRtnDevice();
        }
        doRetained = FALSE;
        backingStore = FALSE;
    }    

}


void XglRasterWin::setCmap(XglCmap* color_map)
{
    Xgl_boolean result;
    result = exchange(color_map, (XglObject**)&cmap);

    // If nothing changed, NOP
    if (result) {
        XglCmapDrawable* cmap_cmapDrawable;

        cmap_cmapDrawable = cmap->getCmapDrawable();

        // if this cmap has never been associated with a window raster
        if (cmap_cmapDrawable == NULL) {
            // set the cmap cmapDrawable to this window raster
            cmap->setColorMapping(cmapDrawable, colorType, realColorType);
            cmapDrawable->updateFromCmap(cmap);
        }
        // if this cmap was associated with this window raster
        // (cmap double buffering)
        else if (cmap_cmapDrawable == cmapDrawable) {
            // just get the colors loaded
            cmapDrawable->updateFromCmap(cmap);
        }
        // This cmap was associated with an other window raster
        else {
            // same cmapDrawable on many window rasters
            if (cmapDrawable) cmapDrawable->removeUser();
            cmapDrawable = cmap_cmapDrawable;
            if (cmapDrawable) cmapDrawable->addUser();
            cmapDrawable->updateFromRaster(this);
        }

        pixelMapping = cmapDrawable->getPixelMapping();

        // Call the dpDev to let him know about the change
        // (used to be utils->color_map in 2.0)
        // According to the Manual, it could also apparently be posponed
        // until the next xgl_context_new_frame() ??????
        dpDev->setCmap(cmap);
    
        XglMsg msg;
        msg.flag = XGLI_MSG_STANDARD;
        send(msg);

        // pass the setting to the shadow device
        if (shadowDevice && shadowDevice->getObjType() == XGL_WIN_RAS) {
            ((XglRasterWin*)shadowDevice)->setCmap(color_map);
        }
    }
}


void XglRasterWin::setColorType(Xgl_color_type color_type)
{
    if (sysState->getErrorDetection()) {  
        if (color_type != XGL_COLOR_INDEX &&
	    color_type != XGL_COLOR_RGB) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_WIN_RAS,
			  "XGL_DEV_COLOR_TYPE", NULL);
	    return;
	}
	if (readOnlyColorType) {
	    XGLI_DI_ERROR(sysState, "di-158", XGL_WIN_RAS,
			  "XGL_DEV_COLOR_TYPE", NULL);	    
	    return;
	}
    }

    if (readOnlyColorType) 
        return;

    if (colorType != color_type) {
        colorType = color_type;
        readOnlyColorType = TRUE;
        // Note: the colorType can be set only at creation time
        // therefore there is no user yet and no need to send a msg
        cmap->setColorMapping(cmapDrawable, colorType, realColorType);
        dpDev->setColorType(colorType);
    }

    // This can only be done at creation time
    // - no need to pass this setting to the shadow device
}


void XglRasterWin::setBufDisplay(Xgl_usgn32 buf_display)
{
    if (bufDisplay != buf_display) {
        if (buf_display < buffersAllocated) {
	    bufDisplay = buf_display;

            // TODO: open issue: what do we do with dga drawable
	    // Call the dpDev to let him know about the change
	    // (used to be utils->display_buffer in 2.0)
	    ((XglDpDevWinRas*)dpDev)->setBufDisplay(buf_display);
	
	    XglMsg msg;
	    msg.flag = XGLI_MSG_STANDARD;
	    send(msg);
        }
        else {
	    if (sysState->getErrorDetection()) {
	        XGLI_DI_ERROR(sysState, "di-102", XGL_WIN_RAS,
			      "XGL_WIN_RAS_BUF_DISPLAY", NULL);	    
		return;
	    }
        }

        // Backing store and double buffering won't co-exist
        // - no need to pass this setting to the shadow device
    }
}


void XglRasterWin::setBufDraw(Xgl_usgn32 buf_draw)
{
    if (bufDraw != buf_draw) {
        if (buf_draw < buffersAllocated) {
	    bufDraw = buf_draw;
	
            // TODO: open issue: what do we do with dga drawable
	    // Call the dpDev to let him know about the change
	    // (used to be utils->draw_buffer in 2.0)
	    ((XglDpDevWinRas*)dpDev)->setBufDraw(buf_draw);
	
	    XglMsg msg;
	    msg.flag = XGLI_MSG_STANDARD;
	    send(msg);
        }
        else {
	    if (sysState->getErrorDetection()) {
	        XGLI_DI_ERROR(sysState, "di-102", XGL_WIN_RAS,
			      "XGL_WIN_RAS_BUF_DRAW", NULL);	    
		return;
	    }
        }

        // Backing store and double buffering won't co-exist
        // - no need to pass this setting to the shadow device
    }
}


void XglRasterWin::setBufMinDelay(Xgl_usgn32 buf_min_delay)
{
    if (bufMinDelay != buf_min_delay) {
	bufMinDelay = buf_min_delay;
    
	// Call the dpDev to let him know about the change
	// (used to be utils->min_delay in 2.0)
	((XglDpDevWinRas*)dpDev)->setBufMinDelay(buf_min_delay);
    
	XglMsg msg;
	msg.flag = XGLI_MSG_STANDARD;
	send(msg);

        // Pertains only to double bufferring
        // - no shadow device in this case
    }
}


// TODO: Sean - don't do if backing store on
void XglRasterWin::setBuffersRequested(Xgl_usgn32 buffers_requested)
{
    buffersRequested = buffers_requested; // update, regardless
    if (buffersRequested != buffersAllocated) {
        // If draw buffer is less than buffer requested and display
        // buffer is less then buffer requested  and
        // either the source buffer is a buffer number and this this number
        // is less than buffer requsted or source buffer is not a buffer #
        if (bufDraw < buffersRequested && bufDisplay < buffersRequested &&
            ((sourceIsBufNum && (sourceBuffer < buffersRequested)) ||
              !sourceIsBufNum)) {
	    // TODO: open issue: what do we do with dga drawable
	    // Call the dpDev to let him know about the change AND
	    // get buffersAllocated
	    // (used to be utils->buffers_requested in 2.0)
	    buffersAllocated = ((XglDpDevWinRas*)dpDev)->setBuffersRequested(buffers_requested);
    
	    // TODO: call only if buffersAllocated has changed ???
	    XglMsg msg;
	    msg.flag = XGLI_MSG_STANDARD;
	    send(msg);
        }
    }
}


void XglRasterWin::setPixelMapping(const Xgl_usgn32 pixel_mapping[])
{
    if (cmapDrawable && pixel_mapping) {

        // The pixel mapping is actually in the cmapDrawable
        cmapDrawable->updateFromRaster(this, pixel_mapping);
        pixelMapping = cmapDrawable->getPixelMapping();

	// Call the dpDev to let him know about the change
	((XglDpDevWinRas*)dpDev)->setPixelMapping(pixelMapping);
    
	XglMsg msg;
	msg.flag = XGLI_MSG_STANDARD;
	send(msg);

        // Pass the setting to the backing store device
        // TODO: do we really need to do that??
        if (shadowDevice && shadowDevice->getObjType() == XGL_WIN_RAS) 
            ((XglRasterWin*)shadowDevice)->setPixelMapping(pixel_mapping);
    }
    else {
        if (!cmapDrawable) {
	    XGLI_DI_ERROR(sysState, "di-2", XGL_WIN_RAS,
 			  "XglRasterWin::setPixelMapping()", "cmapDrawable");
	}
	if (sysState->getErrorDetection()) {
	    if (!pixel_mapping) {
	        XGLI_DI_ERROR(sysState, "di-102", XGL_WIN_RAS,
 			      "XGL_WIN_RAS_PIXEL_MAPPING", "NULL");
	    }
	}
    }
}


void XglRasterWin::setStereoMode(Xgl_stereo_mode stereo_mode)
{
    if (stereo_mode == stereoMode) return;

    if (sysState->getErrorDetection()) {
        if (stereo_mode != XGL_STEREO_NONE &&
	    stereo_mode != XGL_STEREO_LEFT &&
	    stereo_mode != XGL_STEREO_RIGHT ) {
	    XGLI_DI_ERROR(sysState, "di-102", XGL_WIN_RAS, 
			  "XGL_WIN_RAS_STEREO_MODE", NULL);
	    return;
	}
    }

    stereoMode = stereo_mode;
    // Call the dpDev to let him know about the change
    ((XglDpDevWinRas*)dpDev)->setStereoMode(stereoMode);

    XglMsg msg;
    msg.flag = XGLI_MSG_STANDARD;
    send(msg);

    // Pass the setting to the shadow device
    if (shadowDevice && shadowDevice->getObjType() == XGL_WIN_RAS) 
        ((XglRasterWin*)shadowDevice)->setStereoMode(stereo_mode);
}


void XglRasterWin::setSourceBuffer(Xgl_buffer_sel var)
{
    Xgl_boolean  changed = FALSE;
    if (sourceBuffer != var) {
        if (var == XGL_BUFFER_SEL_Z ||
            var == XGL_BUFFER_SEL_DRAW) {
            changed = TRUE;
            sourceIsBufNum = FALSE;
        }
        else {
            // If var is an absolute buffer Number
            if (var >= 0 && var < buffersAllocated) {
                changed = TRUE;
                sourceIsBufNum = TRUE;
            }
            else {
	        if (sysState->getErrorDetection()) {
		    XGLI_DI_ERROR(sysState, "di-102", XGL_WIN_RAS,
				  "XGL_RAS_SOURCE_BUFFER", NULL);
		 }
            }
        }
        if (changed) {
            sourceBuffer = var;
            ((XglDpDevWinRas*)dpDev)->setSourceBuffer(var);
	
	    XglMsg msg;
	    msg.flag = XGLI_MSG_STANDARD;
	    send(msg);

            // TODO: Sean ask Uma, need to pass to shadow device????
            if (shadowDevice && shadowDevice->getObjType() == XGL_WIN_RAS)
                ((XglRasterWin*)shadowDevice)->setSourceBuffer(var);
        }                
    }
}


//
// Internal Functions
//

XglPixRectMem* XglRasterWin::getSwZBuffer() const
{
    return ((XglDpDevWinRas*)dpDev)->getSwZBuffer();
}


XglPixRectMem* XglRasterWin::getSwAccumBuffer() const
{
    return ((XglDpDevWinRas*)dpDev)->getSwAccumBuffer();
}

void XglRasterWin::receive(XglObject* obj, const XglMsg& msg)
{
    switch (obj->getObjType()) {
    case XGL_CMAP:
        if (obj == cmap) {
            // TODO: review this
            pixelMapping = cmapDrawable->getPixelMapping();

            // This used to be xgli_ras_update() in di/ras.c
            // Call the dpDev to let him know about the change
            dpDev->setCmap(cmap);

            // Forward to users
            XglMsg local_msg;
            local_msg.flag = msg.flag;
            send(local_msg);
        }
        break;
    default:
        break;
    }

    // Forward to Parent class
    XglRaster::receive(obj, msg);
}
