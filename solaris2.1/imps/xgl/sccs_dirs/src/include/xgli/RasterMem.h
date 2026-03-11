/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_RASTERMEM_H
#define _XGLI_RASTERMEM_H

#pragma ident	"@(#)RasterMem.h	1.23	92/10/23 SMI"

//
// The class XglRasterMem holds the device independent elements
// -attributes and operators- of an XGL Window Raster. This includes
// the XGL object elements found in the parent class XglRaster.
//

#include "xgli/Raster.h"
#include "xgli/DpDevMemRas.h"
#include "xgli/PixRectMem.h"

class XglSysState;

class XglRasterMem : public XglRaster {

    // XglSysState is a friend because it should be the only
    // creator of an XglRasterMem.
    friend XglSysState;

public:

  ////////////////////////////////////
  // External Functions: Map to API //
  ////////////////////////////////////

  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

    /////////////////////
    // Get() functions //
    /////////////////////

    Xgl_usgn32*          getImageBufferAddr() const;
    Xgl_usgn32*          getZBufferAddr() const;

    /////////////////////
    // Set() functions //
    /////////////////////

    void                 setCmap(XglCmap*);
    void                 setColorType(Xgl_color_type);

    void                 setImageBufferAddr(Xgl_usgn32*);
    void                 setZBufferAddr(Xgl_usgn32*);
    void                 setDepth(Xgl_usgn32);
    void                 setHeight(Xgl_usgn32);
    void                 setWidth(Xgl_usgn32);
    void                 setSourceBuffer(Xgl_buffer_sel);

  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

  ////////////////////////
  // Internal Functions //
  ////////////////////////

    // This function handles any incoming message from the
    // associated colormap.
    // It then forwards it to the Raster.
    virtual void         receive(XglObject* obj, const XglMsg& msg);

    XglPixRectMem*	getImageBufferPixRect() const {
	return ((XglDpDevMemRas*)dpDev)->getImageBufferPixRect();
    }
    
    XglPixRectMem*	getZBufferPixRect() const {
	return ((XglDpDevMemRas*)dpDev)->getZBufferPixRect();
    }
    
    XglPixRectMem*     getAccumBufferPixRect() const {
	return ((XglDpDevMemRas*)dpDev)->getAccumBufferPixRect();
    }
	
  
    Xgl_usgn32		getImgBufLineBytes() const 
    {
    	return getImageBufferPixRect()->getLineBytes();
    }

    virtual void syncRtnDevice(XglRasterWin*);   // sync up with the base device

private:
	
    // The creation of an XglRasterMem can be done only by the
    // friend XglSysState
    XglRasterMem(XglSysState*, Xgl_obj_desc* bkstore_desc = NULL);

    // The destruction can be done only by the object itself
    //     see XglObject::destroy()
    ~XglRasterMem();

};


#endif  /* _XGLI_RASTERMEM_H */
