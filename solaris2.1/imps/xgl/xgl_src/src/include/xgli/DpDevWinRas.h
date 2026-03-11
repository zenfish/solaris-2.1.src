
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DPDEVWINRAS_H
#define _XGLI_DPDEVWINRAS_H

#pragma ident	"@(#)DpDevWinRas.h	1.27	92/10/23 SMI"

#include "xgli/DpDevRaster.h"

class XglDevice;
class XglPixRectMem;
class XglRasterWin;

class XglDpDevWinRas : public XglDpDevRaster {

    //  Only callers of the protected functions.
    friend XglRasterWin;

public:
    XglRasterWin*          getDevice() const { return device; }

protected:
    XglDpDevWinRas(XglDevice* dev) { device = (XglRasterWin*)dev; }

    // Empty function: force virtual destruction and prevent static definition 
    virtual ~XglDpDevWinRas();

    //
    // Device-dependent functions - Overridable by device pipelines
    //

    virtual Xgl_usgn32      getDepth();	// Default to using the XglDrawable
    virtual Xgl_accum_depth getAccumBufferDepth(); 
    virtual Xgl_color_type  getRealColorType();

    // Default to no-op
    virtual void            resize();
    virtual void            setBackingStore(Xgl_boolean);
    virtual void            setBufDisplay(Xgl_usgn32);
    virtual void            setBufDraw(Xgl_usgn32);
    virtual void            setBufMinDelay(Xgl_usgn32);
    virtual void            setCmap(XglCmap*);
    virtual void            setPixelMapping(const Xgl_usgn32[]);
    virtual void            setStereoMode(Xgl_stereo_mode);

    // Defaults to return 1;
    virtual Xgl_usgn32	    setBuffersRequested(Xgl_usgn32);

  // 
  // Internal Interface for Backing Store Support
  // 

    // getSwZBuffer() and getSwAccumBuffer()
    // should be overriden by all dpDev's that have s/w implementation
    //
    virtual XglPixRectMem*  getSwZBuffer();     // Default returns NULL
    virtual XglPixRectMem*  getSwAccumBuffer(); // Default rerurns NULL

    // override to return FALSE if a device can handle backing store 
    // internally (e.g. Xlib) - defaults to TRUE
    virtual Xgl_boolean     needRtnDevice();

    XglRasterWin*           device;
};


#endif  /* _XGLI_DPDEVWINRAS_H */
