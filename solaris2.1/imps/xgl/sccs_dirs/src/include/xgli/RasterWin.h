/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_RASTERWIN_H
#define _XGLI_RASTERWIN_H

#pragma ident	"@(#)RasterWin.h	1.42	92/10/23 SMI"

//
// The class XglRasterWin holds the device independent elements
// -attributes and operators- of an XGL Window Raster. This includes
// the XGL object elements found in the parent class XglRaster.
//

#include "xgli/Raster.h"


class XglSysState;
class XglCmapDrawable;
class XglPixRectMem;


class XglRasterWin : public XglRaster {

    // XglSysState is a friend because it should be the only
    // creator of an XglRasterWin.
    friend XglSysState;

public:

  ////////////////////////////////////
  // External Functions: Map to API //
  ////////////////////////////////////

  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

    void                 resize();

    /////////////////////
    // Get() functions //
    /////////////////////

    Xgl_boolean          getBackingStore() const { return backingStore; }
    Xgl_usgn32           getBufDisplay() const { return bufDisplay;}
    Xgl_usgn32           getBufDraw() const { return bufDraw;}
    Xgl_usgn32           getBufMinDelay() const { return bufMinDelay;}
    Xgl_usgn32           getBuffersAllocated() const { return buffersAllocated;}
    Xgl_usgn32           getBuffersRequested() const { return buffersRequested;}
    void                 getDescriptor(void*) const;
    // Note: double definition of getPixelMapping(). 1st is for API
    //       2nd for dp. We might want to get rid of 1st later.
    void                 getPixelMapping(Xgl_usgn32[]) const;
    const Xgl_usgn32*    getPixelMapping() const { return pixelMapping;}
    const Xgl_pt_i2d&    getPosition();
    Xgl_stereo_mode      getStereoMode();
    Xgl_window_type      getType() const { return type;}

    /////////////////////
    // Set() functions //
    /////////////////////

    void                 setCmap(XglCmap*);
    void                 setColorType(Xgl_color_type);
    void                 setBackingStore(Xgl_boolean);
    void                 setBufDisplay(Xgl_usgn32);
    void                 setBufDraw(Xgl_usgn32);
    void                 setBufMinDelay(Xgl_usgn32);
    void                 setBuffersRequested(Xgl_usgn32);
    void                 setPixelMapping(const Xgl_usgn32[]);
    void                 setStereoMode(Xgl_stereo_mode);
    void                 setSourceBuffer(Xgl_buffer_sel);

  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

  ////////////////////////
  // Internal Functions //
  ////////////////////////

    // This function handles any incoming message from the
    // associated colormap.
    // It then forwards it to the Raster.
    virtual void         receive(XglObject* obj, const XglMsg& msg);

#ifdef XGL_INTERNAL
    //
    // Interface provided for Backing store
    // 
    // If the device uses software z buffer and/or Accumulation Buffer, 
    // then the corresponding XglPixRectMem* is returned;
    // otherwise NULL is returned.
    //

    XglPixRectMem*    getSwZBuffer() const;
    XglPixRectMem*    getSwAccumBuffer() const;
#endif

#ifdef XGL_CORE
    XglRaster*        getShadowDevice() const { return shadowDevice; }
    Xgl_boolean       updateRtnDevice();
#endif

private:
    // The creation of an XglRasterWin can be done only by the
    // friend XglSysState
    XglRasterWin(XglSysState*, Xgl_obj_desc*);

    // The destruction can be done only by the object itself
    //     see XglObject::destroy()
    virtual          ~XglRasterWin();

  //
  // Internal Functions
  //

    // Backing Store support
#ifdef XGL_CORE
    Xgl_boolean       createRtnDevice();
    void              destroyRtnDevice();
#endif
    virtual void      syncRtnDevice(XglRasterWin*);  // sync up with the base device

  //
  // Attributes
  //
    Xgl_boolean       backingStore;       // for API set and get
    //doRetained has been moved up to "device" class
    Xgl_usgn32        bufDisplay;
    Xgl_usgn32        bufDraw;
    Xgl_usgn32        bufMinDelay;
    Xgl_usgn32        buffersAllocated;   // gettable-only
    Xgl_usgn32        buffersRequested;
    Xgl_usgn32*       pixelMapping;
    Xgl_pt_i2d        position;           // gettable-only
    Xgl_stereo_mode   stereoMode;
    Xgl_window_type   type;               // XGL window type: gettable-only

  //
  // Cached Data
  //
    XglCmapDrawable*  cmapDrawable;
    XglRaster*        shadowDevice;       // either a MemRas or a WinRas
    Xgl_boolean       sourceIsBufNum;

};


inline Xgl_stereo_mode XglRasterWin::getStereoMode()
{
    return stereoMode;
}

#endif  /* _XGLI_RASTERWIN_H */
