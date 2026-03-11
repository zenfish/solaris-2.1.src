/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DPCTX2DGS_H
#define _XGLI_DPCTX2DGS_H

#pragma ident	"@(#)DpCtx2dGs.h	1.20	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/DpCtx2d.h"
#include "xgli/RefDpCtx2d.h"
#include "DpCtxGs.h"

class XglRasterWin;
class XglPrimData;

class XglDpCtx2dGs : public XglDpCtx2d, public XglDpCtxGs {
    friend XglDpDevGs;
private:
    XglDpCtx2dGs(XglContext2d*, XglRasterWin*, Cg12_info*, Gpsi_dev_info*, 
		 Gpsi_ctx_cache*, XglDpDevGs*);
   ~XglDpCtx2dGs();


    //
    // Device-pipelines Dependent Functions - Redefine in Device Pipelines
    //

    //
    //    Raster Operations
    //
    virtual int li1NewFrame(void);
    virtual int li1Flush(Xgl_usgn32);

    virtual int li1GetPixel(Xgl_pt_i2d*, Xgl_color*, Xgl_boolean*);
    virtual int li1SetPixel(Xgl_pt_i2d*, Xgl_color*);
    virtual int li1CopyBuffer(Xgl_bounds_i2d*, Xgl_pt_i2d*,XglRaster*);
    virtual int li1Image(Xgl_pt_f2d*, Xgl_bounds_i2d*, XglRaster*);
    virtual int li1SetMultiPixel(Xgl_usgn32, Xgl_pt_i2d*, Xgl_color*);
    virtual int li1SetPixelRow(Xgl_usgn32, Xgl_usgn32,
                               Xgl_usgn32, Xgl_color*);

    //
    //    Rendering Primitives
    //
    // ********** LI1 **********
    //
    virtual int li1MultiMarker(XglPrimData*);
    virtual int li1MultiPolyline(XglPrimData*);
    virtual int li1Polygon(XglPrimData*);
    virtual int li1MultiSimplePolygon(XglPrimData*);


    //
    // ********** LI3 **********
    //
    virtual void li3CopyFromDpBuffer(const Xgl_bounds_i2d*, const Xgl_pt_i2d*,
                                     Xgl_buffer_sel, XglPixRectMem*);
    virtual void li3CopyToDpBuffer(const Xgl_bounds_i2d*, const Xgl_pt_i2d*,
                                   Xgl_buffer_sel, const XglPixRectMem*);

    virtual void       li3MultiDot(const XglPrimData*, const Xgl_color*);
    virtual Xgl_usgn32 li3Vector(const Xgli_vector_2d*, const Xgl_color*);
    virtual void       li3MultiSpan(const Xgli_span_list_2d*, const Xgl_color*);

    virtual const Xgli_vector_control_2d&   li3GetVectorControl() const;
    virtual const Xgli_span_control_2d&	    li3GetSpanControl() const;
    virtual void  li3SetVectorControl(const Xgli_vector_control_2d&);
    virtual void  li3SetSpanControl(const Xgli_span_control_2d&);


    //
    // Utilities used by primatives.
    //
    // Update any changed attributes as necessary.
    //
    void updateChangedAttrs(void (XglDpCtx2dGs::*)(), Xgl_usgn32);

    //
    // Handle all attribute changes for the specified primative.
    //
    void handleMmarkerChanges(void);
    void handleMplineChanges(void);
    void handlePgonChanges(void);
    void handleCopyBufferChanges(void);
    void handleGeneralAttrChanges(void);

    //
    // Update specific attribute changes.
    //
    void updateViewAttrs();


    //
    // View Group concerns for all primatives.
    //
    XglViewConcern2d*   viewConcern;
    Xgl_usgn32          viewConcernBits;

    //
    // LI3 reference port
    //
    XglRefDpCtx2d  refDpCtx;
    XglDpDevGs*    dpDev;
    XglDrawable*   dr;
};

#endif  /* _XGLI_DPCTX3DGS_H */
