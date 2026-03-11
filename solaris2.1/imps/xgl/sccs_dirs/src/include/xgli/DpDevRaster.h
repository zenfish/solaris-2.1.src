
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DPDEVRASTER_H
#define _XGLI_DPDEVRASTER_H

#pragma ident	"@(#)DpDevRaster.h	1.18	92/10/23 SMI"

#include "xgli/DpDev.h"

class XglRasterWin;
class XglPixRectMem;

class XglDpDevRaster : public XglDpDev {

    //  Only callers of the protected and private functions.
    friend XglRaster;

protected:

  //
  // Device-dependent Operations - overridable by device-pipelines
  //
    virtual void  setRectList(const Xgl_irect[]);
    virtual void  setRectNum(Xgl_usgn32);
    virtual void  setSourceBuffer(Xgl_buffer_sel);

    // Empty funciton: force virtual destruction and prevent static definition 
    virtual ~XglDpDevRaster();

private:
  // 
  // Internal Interface for Backing Store Support
  //
    // overridden by dpDev's that have s/w buffer(s) and can itself 
    // be a backing store device (e.g. memory raster DpDevMem)
    virtual void  setSwZBuffer(XglPixRectMem*);      // Default to no-op
    virtual void  setSwAccumBuffer(XglPixRectMem*);  // Default to no-op
    virtual void  syncRtnDevice(XglRasterWin*);	     // Default to no-op
};


#endif  /* _XGLI_DPDEVRASTER_H */
