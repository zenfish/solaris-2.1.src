
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DPDEV_H
#define _XGLI_DPDEV_H

#pragma ident	"@(#)DpDev.h	1.20	92/10/23 SMI"

// The class DpDev holds the device dependent elements of an XglDevice.
// There is one DpDev object created for each XglDevice.  Class DpDev is
// created by XglDpMgr::createDpDev() and in turn is responsible for
// creating XglDpCtx2d and XglDpCtx3d objects via createDpCtx().


#include "xgli/DbgObject.h"

class XglDevice;
class XglDpCtx2d;
class XglDpCtx3d;
class XglContext2d;
class XglContext3d;
class XglCmap;


class XglDpDev : public XglDbgObject {

    //  Only callers of the protected functions.
    friend XglDevice;
    friend XglRasterMem;
    friend XglRasterWin;

protected:
  //  
  // Device-dependent functions - MUST be overidden by device pipelines
  //

    // create DpCtx depending on context
    virtual XglDpCtx2d*         createDpCtx(XglContext2d*); // defaults to error
    virtual XglDpCtx3d*         createDpCtx(XglContext3d*); // defaults to error

    // TODO: for now there is a default = no-op
    // This is here as a trial case for the functionality

    // Copy buffer functionality where the destination device is
    // a memory raster and is the device associated with the context
    // parameter and the source device is us.
    virtual int copyBuffer(
	XglContext3d*,		// 3D context associated with dst mem_ras
	Xgl_bounds_i2d*,	// Rectangle
	Xgl_pt_i2d*);		// Position

    virtual int copyBuffer(
	XglContext2d*,		// 2D context associated with dst mem_ras
	Xgl_bounds_i2d*,	// Rectangle
	Xgl_pt_i2d*);		// Position

  //  
  // Device-dependent functions - Overridable by device pipelines
  //

    // default returns XGL_Y_DOWN_Z_AWAY
    virtual Xgl_vdc_orientation getDcOrientation();
    // default returns XGLI_DEFAULT_MAX_Z_DEPTH
    virtual float               getMaxZ();


    // defaults to no-op. This function gets called at the most
    // once and warns a device pipeline of a color type change
    // (Index to RGB or RGB to Index)
    virtual void                setColorType(Xgl_color_type);

    // defaults defined in derived classes
    virtual void                setCmap(XglCmap*) = 0;

    // Empty function: force virtual destruction and prevent static definition 
    virtual ~XglDpDev();
};


#endif  /* _XGLI_DPDEV_H */
