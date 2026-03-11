
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DPDEVMEMRAS_H
#define _XGLI_DPDEVMEMRAS_H

#pragma ident	"@(#)DpDevMemRas.h	1.19	92/10/23 SMI"

#include "xgli/DpDevRaster.h"

class XglDevice;
class XglRasterMem;
class XglPixRectMem;


class XglDpDevMemRas : public XglDpDevRaster {

    //  Only callers of the protected functions.
    friend XglRasterMem;

public:
    XglRasterMem*       getDevice() const { return device; }

protected:
    XglDpDevMemRas(XglDevice* dev) { device = (XglRasterMem*)dev; }

    // Empty funciton: force virtual destruction and prevent static definition 
    virtual ~XglDpDevMemRas();

  //
  // Device-dependent Operations - overridable by device-pipelines
  //
    virtual void        setCmap(XglCmap*); // defaults to using the XglDrawable
    virtual void        setImageBufferAddr(Xgl_usgn32*); // defaults to no-op
    virtual void        setZBufferAddr(Xgl_usgn32*); // defaults to no-op
    virtual void        setLineBytes(Xgl_usgn32);    // defaults to no-op
    
    virtual XglPixRectMem*	getImageBufferPixRect();
    virtual XglPixRectMem*	getZBufferPixRect();
    virtual XglPixRectMem*	getAccumBufferPixRect();
    virtual Xgl_accum_depth     getAccumBufferDepth();


    XglRasterMem*       device;
};


#endif  /* _XGLI_DPDEVMEMRAS_H */
