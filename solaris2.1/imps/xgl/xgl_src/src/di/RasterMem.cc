/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident   "@(#)RasterMem.cc 1.40     92/10/27 SMI"

#include "xgli/Cmap.h"
#include "xgli/GlobalState.h"
#include "xgli/RasterMem.h"
#include "xgli/RasterWin.h"
#include "xgli/SysState.h"
#include "xgli/DpDevMemRas.h"
#include "xgli/Drawable.h"
#include "xgli/DrawableMem.h"
#include "xgli/DrawableRtn.h"
#include "xgli/PixRectMem.h"
#include "xgli/utils.h"

#define XGLI_DEFAULT_MEM_RAS_SIZE (256)

#ifndef XGLI_DEFAULT_MAX_Z_DEPTH
#define XGLI_DEFAULT_MAX_Z_DEPTH  ((1<<24)-1)
#endif /* XGLI_DEFAULT_MAX_Z_DEPTH */

//
// Constructors
//

XglRasterMem::XglRasterMem(XglSysState*  sys_state,
                           Xgl_obj_desc* bkstore_desc) 
            : XglRaster(sys_state)
{
    TRACE("XglRasterMem::XglRasterMem");

    //
    // Initialize objType
    //
    objType = XGL_MEM_RAS;

    //
    // Initialize Device Attributes with XGL default values
    //
    colorType = XGL_COLOR_INDEX;
    maximumCoordinates.x = XGLI_DEFAULT_MEM_RAS_SIZE - 1;
    maximumCoordinates.y = XGLI_DEFAULT_MEM_RAS_SIZE - 1;

    drawable = XglDrawable::grabWindow(bkstore_desc, this);

    // drawableRtn's width, height and depth are set during update
    if (!bkstore_desc) {  // TODO: a better way to handle this?
        //
        // Initialize Raster Attributes with XGL default values
        //
        depth  = 8;
        height = XGLI_DEFAULT_MEM_RAS_SIZE;
        width  = XGLI_DEFAULT_MEM_RAS_SIZE;

        drawable->setSize(width, height, depth);
    }
    else {
        // set the correct width, height and depth from the retained drawable 
        depth = drawable->getWindowDepth();
        height = drawable->getWindowHeight();
        width  = drawable->getWindowWidth();
        maximumCoordinates.x = width - 1;
        maximumCoordinates.y = height - 1;
    }
    
    //
    // Initialize device independent Attributes with XGL default values
    //


    // since the drawble is only used by this Device, no need to lock.
    realColorType  = drawable->getRealColorType();
    


    dpDev = sys_state->getGlobalState()->createDpDev(this, bkstore_desc);
    
    // TODO: destroy objects created 
    if (!dpDev)
      return;

    //
    //    Get device-dependent information
    //
    maximumCoordinates.z = dpDev->getMaxZ();
    accumBufferDepth     = ((XglDpDevMemRas*) dpDev)->getAccumBufferDepth();
    dcOrientation        = dpDev->getDcOrientation();


    dpDev->setCmap(cmap);
    

}


XglRasterMem::~XglRasterMem()
{
    TRACE("XglRasterMem::~XglRasterMem");
        
}


//
// External Functions: Map to API
//


//
// Set functions
//


void XglRasterMem::setCmap(XglCmap* color_map)
{
    TRACE("XglRasterMem::setCmap");

    Xgl_boolean result;
    result = exchange(color_map, (XglObject**)&cmap);

    // If nothing changed, NOP
    if (result) {
        // Call the dpDev to let him know about the change
        // (used to be utils->color_map in 2.0)
        // According to the Manual, it could also apparently be posponed
        // until the next xgl_context_new_frame() ??????
        dpDev->setCmap(cmap);
    
        XglMsg msg;
        msg.flag = XGLI_MSG_STANDARD;
        send(msg);
    }
}



void XglRasterMem::setColorType(Xgl_color_type color_type)
{
    if (readOnlyColorType) {
        if (sysState->getErrorDetection()) {
	    XGLI_DI_ERROR(sysState, "di-158", XGL_WIN_RAS,
			  "XGL_DEV_COLOR_TYPE", NULL);
	}
	return;
    }
    else {
        if (colorType != color_type) {
            colorType = color_type;
            readOnlyColorType = TRUE;
            // TODO: all the messy things regarding the cmap changes ...
            // Note: the colorType can be set only at creation time
            // therefore there is no user yet and no need to send a msg
	    cmap->setColorMapping(NULL, colorType, realColorType);
	    dpDev->setColorType(colorType);
        }
    }
}


void XglRasterMem::setImageBufferAddr(Xgl_usgn32* memory_address)
{
    ((XglDpDevMemRas*)dpDev)->setImageBufferAddr(memory_address);

    // Note: the context might be especially interested
    // if the memory raster is a stipple or a stipple pattern
    XglMsg msg;
    msg.flag = XGLI_MSG_STANDARD;
    send(msg);
}


void XglRasterMem::setZBufferAddr(Xgl_usgn32* z_addr)
{
    ((XglDpDevMemRas*)dpDev)->setZBufferAddr(z_addr);

    // TODO: Should we send a message to the Context?
    XglMsg msg;
    msg.flag = XGLI_MSG_STANDARD;
    send(msg);

}

void XglRasterMem::setDepth(Xgl_usgn32 d)
{
    if (d != depth) {
	if (d != 32 && d != 8 && d != 1) {
	    if (sysState->getErrorDetection()) {
	        XGLI_DI_ERROR(sysState, "di-145", XGL_MEM_RAS, 
			  "XGL_RAS_DEPTH", NULL);
	    }
            return;
        }
	depth = d;
	
	drawable->setSize(width, height, depth);

	// Note: the context might be especially interested if the
	//       memory raster is a stipple or a stipple pattern
	XglMsg msg;
	msg.flag = XGLI_MSG_STANDARD;
	send(msg);
    }
}


void XglRasterMem::setHeight(Xgl_usgn32 h)
{
    if (h != height) {
	height = h;
        maximumCoordinates.y = height - 1;

	drawable->setSize(width, height, depth);
    
 	XglMsg msg;
	msg.flag = XGLI_MSG_STANDARD;
	send(msg);
    }
}


void XglRasterMem::setWidth(Xgl_usgn32 w)
{
    if (w != width) {
	width = w;
        maximumCoordinates.x = width - 1;

	drawable->setSize(width, height, depth);
    	
	XglMsg msg;
	msg.flag = XGLI_MSG_STANDARD;
	send(msg);
    }
}

void XglRasterMem::setSourceBuffer(Xgl_buffer_sel var)
{
    if (sourceBuffer != var) {

        if (var == XGL_BUFFER_SEL_Z ||
            var == XGL_BUFFER_SEL_DRAW ||
            var == 0) {

            sourceBuffer = var;

            ((XglDpDevMemRas*)dpDev)->setSourceBuffer(var);
	
	    XglMsg msg;
	    msg.flag = XGLI_MSG_STANDARD;
	    send(msg);
        }
        else {
	    if (sysState->getErrorDetection()) {
	        XGLI_DI_ERROR(sysState, "di-102", XGL_MEM_RAS, 
			      "XGL_RAS_SOURCE_BUFFER", NULL);
	    }
        }
    }
}

//
// Get Functions
//

Xgl_usgn32*
XglRasterMem::getImageBufferAddr() const
{
    XglPixRectMem* pr = ((XglDpDevMemRas*)dpDev)->getImageBufferPixRect();

    return (Xgl_usgn32 *) pr->getMemoryAddress(0,0);
}

Xgl_usgn32*
XglRasterMem::getZBufferAddr() const
{
    XglPixRectMem* pr = ((XglDpDevMemRas*)dpDev)->getZBufferPixRect();

    return (Xgl_usgn32 *) pr->getMemoryAddress(0,0);
}

//
// Internal Functions
//

void XglRasterMem::receive(XglObject* obj, const XglMsg& msg)
{
    TRACE("XglRasterMem::receive");

    switch (obj->getObjType()) {
    case XGL_CMAP:
        // TODO: Process cmap messages
        if (obj == cmap) {
            TRACE("******Gosh! My cmap changed !!!!*****");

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


// TODO: see 2.0rc/fb/mem/mem_rtn.c, it tries to sync up with
//       window clip list and max dev coord here, should/need we?

void XglRasterMem::syncRtnDevice(XglRasterWin* win_ras)
{
     Xgl_sgn16 w, h; 
     Xgl_usgn32 linebytes;

    // TODO: Optimize sync-up: some may not be needed

    // set the same color type as the base device's color type   
    setColorType(win_ras->getColorType()); 
 
    // color type can only be set once at creation time 
    setReadOnlyColorType(); 
    
    // set the same colormap as the base device's colormap
    setCmap(win_ras->getCmap());

    /*
     *  Get the dimensions of the retained window.
     */  
    ((XglDrawableRtn*)drawable)->getRtnDimensions(&w, &h, &linebytes);

    // Set image buffer address
    Xgl_usgn32* image_buf = (Xgl_usgn32*) (((XglDrawableRtn*)drawable)->getRtnPixels());
    setImageBufferAddr(image_buf);

    // set linebytes
    // theoretically we need to send message for change, 
    // but it's done below anyway, well...
    ((XglDpDevMemRas*)dpDev)->setLineBytes(linebytes);

    // sync up the source buffer in case changed
    setSourceBuffer(win_ras->getSourceBuffer());

    setDepth(win_ras->getDepth());
    setHeight(h);
    setWidth(w);

    syncRaster(win_ras);	// sync up base class attributes
}

