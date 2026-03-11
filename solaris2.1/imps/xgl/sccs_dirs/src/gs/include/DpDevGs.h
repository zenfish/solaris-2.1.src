//
// Copyright (c) 1992 by Sun Microsystems, Inc.
//

#ifndef _XGLI_DPDEVGS_H
#define _XGLI_DPDEVGS_H

#pragma ident	"@(#)DpDevGs.h	1.23	92/10/08 SMI"	// SOURCE

#include "xgli/DpDevWinRas.h"
#include "xgli/Device.h"
// #include "xgli/PixRectMemAssigned.h"  // If LI3 is memory mapped.
#include "xgli/PixRectMemAllocated.h"    // LI3 reference port
#include "PixRectGs.h"
#include "GsInfo.h"

class XglDpCtx2d;
class XglDpCtx3d;
class XglContext2d;
class XglContext3d;
class XglDrawable;
class XglDpMgrGs;


class XglDpDevGs : public XglDpDevWinRas {
    friend XglDpMgrGs;

private:

    //
    // LI3 reference port specific
    //
    XglPixRectGs            winPixRect;
    XglPixRectMemAllocated  zBufferPixRect;
    XglPixRectMemAllocated  accumBufferPixRect;
    Xgl_boolean             allocatedZBuffer;
    Xgl_boolean             allocatedAccumBuffer;
    XglDpMgrGs*             dpMgr;

    //
    // LI1, LI2 necessities
    //
    XglDpDevGs(XglDevice*, Cg12_info*, Gpsi_dev_info*, Gpsi_ctx_cache*,
	       XglDpMgrGs*);

   ~XglDpDevGs(void);

    //
    // Override device independent (di) layer with
    // GS relative information given from below routines.
    //
    virtual float getMaxZ(void);
    virtual Xgl_vdc_orientation getDcOrientation(void);
    virtual void setCmap(XglCmap*);
    virtual void setColorType(Xgl_color_type);

    //
    // Device-pipelines Dependent Functions - Redefine in Device Pipelines
    //
    virtual XglDpCtx3d* createDpCtx(XglContext3d*);
    virtual XglDpCtx2d* createDpCtx(XglContext2d*);

    virtual Xgl_usgn32  setBuffersRequested(Xgl_usgn32);

    //
    // Pointers to current context:
    //
    // GS specific
    //
    Cg12_info*        fbInfo;          // GS frame buffer hardware specifics,
    Gpsi_dev_info*    gpsiDevInfo;     // GPSI relative information,
    Gpsi_ctx_cache*   cache;           // cached info of gpsiDevInfo,

    //
    // di specific
    //
    XglRasterWin*     ras;             // raster,
    XglDrawable*      drawable;        // link to DGA drawable,

    //
    // Double buffering info.
    //
    Xgl_usgn32        drawBuffer;
    Xgl_usgn32        displayBuffer;
  
private:
    //
    // LI3 utilities (reference port)
    //
    virtual int sharedCopyBuffer(XglContext*, Xgl_bounds_i2d*, Xgl_pt_i2d*);
    void adjustZBufferSize() 
    { 
	zBufferPixRect.reallocate(winPixRect.getWidth(), 
			          winPixRect.getHeight(),
				  32); 
    }

    void adjustAccumBufferSize() 
    { 
	accumBufferPixRect.reallocate(winPixRect.getWidth(), 
			              winPixRect.getHeight(),
				      48); 
    }

public:
    Cg12_info* getFbInfo() { return fbInfo; }

    //
    // LI3 utilities (reference port)
    //
    virtual int copyBuffer(XglContext2d*, Xgl_bounds_i2d*, Xgl_pt_i2d*);
    virtual int copyBuffer(XglContext3d*, Xgl_bounds_i2d*, Xgl_pt_i2d*);

    void reactToWindowChange();
    XglPixRectGs*  getWinPixRect() { return (XglPixRectGs*) &winPixRect; }
    XglPixRectMem* getZbufferPixRect()
			      { return (XglPixRectMem*) &zBufferPixRect; }
    XglPixRectMem* getAccumBufferPixRect()
			      { return (XglPixRectMem*) &accumBufferPixRect; }

    Xgl_boolean    getAllocatedZBuffer() const { return allocatedZBuffer; }
    void           turnOnZBuffer()
			      { allocatedZBuffer = TRUE;
				adjustZBufferSize();
                              }

    Xgl_boolean    getAllocatedAccumBuffer() const 
			      { return allocatedAccumBuffer; }
    void           turnOnAccumBuffer()
			      { allocatedAccumBuffer = TRUE;
				adjustAccumBufferSize();
                              }
};

#endif  /* _XGLI_DPDEVGS_H */
