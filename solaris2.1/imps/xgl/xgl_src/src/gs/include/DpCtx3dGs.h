//
// Copyright (c) 1992 by Sun Microsystems, Inc.
//

#ifndef _XGLI_DPCTX3DGS_H
#define _XGLI_DPCTX3DGS_H

#pragma ident  "@(#)DpCtx3dGs.h 1.46     92/10/23 SMI"        // SOURCE

#include "xgli/DpCtx3d.h"
#include "xgli/RefDpCtx3d.h"
#include "DpCtxGs.h"

class XglRasterWin;
class XglPrimData;
class XglLight;

class XglDpCtx3dGs : public XglDpCtx3d, public XglDpCtxGs {
    friend XglDpDevGs;

private:
    XglDpCtx3dGs(XglContext3d*, XglRasterWin*, Cg12_info*, Gpsi_dev_info*, 
		 Gpsi_ctx_cache*, XglDpDevGs*);
   ~XglDpCtx3dGs();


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
    virtual int li1Image(Xgl_pt_f3d*, Xgl_bounds_i2d*, XglRaster*);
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

    virtual int li1QuadrilateralMesh(Xgl_usgn32 row_dim, Xgl_usgn32 
				     col_dim, XglPrimData*);
    virtual int li1TriangleList(XglPrimData*);
    virtual int li1TriangleStrip(XglPrimData*);


    //
    // ********** LI3 **********
    //
    virtual void li3CopyFromDpBuffer(const Xgl_bounds_i2d*, const Xgl_pt_i2d*,
                                     Xgl_buffer_sel, XglPixRectMem*);

    virtual void li3CopyToDpBuffer(const Xgl_bounds_i2d*, const Xgl_pt_i2d*,
                                   Xgl_buffer_sel, const XglPixRectMem*);

    virtual void       li3MultiDot(const XglPrimData*, const Xgl_color*, 
                                   Xgl_boolean*);
    virtual Xgl_usgn32 li3Vector(const Xgli_vector_3d*, const Xgl_color*, 
                                 Xgl_boolean*);
    virtual void       li3MultiSpan(const Xgli_span_list_3d*, const Xgl_color*, 
                                    Xgl_boolean*);

    virtual const Xgli_dot_control_3d&		li3GetDotControl() const;
    virtual const Xgli_vector_control_3d&	li3GetVectorControl() const;
    virtual const Xgli_span_control_3d&		li3GetSpanControl() const;

    virtual void li3SetDotControl(const Xgli_dot_control_3d&);
    virtual void li3SetVectorControl(const Xgli_vector_control_3d&);
    virtual void li3SetSpanControl(const Xgli_span_control_3d&);



    //
    // Utilities used by primatives
    //
    // Update any changed attributes as necessary.
    //
    void updateChangedAttrs3d(void (XglDpCtx3dGs::*)(), Xgl_usgn32);

    //
    // Update specific attribute changes.
    //
    void updateDepthCueAttrs3d(Xgl_usgn32);
    void updateGeneralAttrs3d(Xgl_usgn32);
    void updateSurfFaceAttrs3d(const Xgli_surf_attr_3d*);
    void updateSurfGeneralAttrs3d(Xgl_usgn32);
    void updateLightAttrs3d(void);
    void updateViewAttrs3d(void);

    //
    // Handle all attribute changes for the specified primatives.
    //
    void handleMmarkerChanges(void);
    void handleMplineChanges(void);
    void handlePgonChanges(void);
    void handleCopyBufferChanges(void);
    void handleGeneralAttrChanges(void);


    //
    // View Group concerns for all primatives.
    //
    Xgli_view_flag_3d   viewConcernBits;
    XglViewConcern3d*   viewConcern;

    //
    // LI3 reference port
    //
    XglRefDpCtx3d  refDpCtx;
    XglDpDevGs*    dpDev;
    XglDrawable*   dr;
};

#endif  /* _XGLI_DPCTX3DGS_H */
