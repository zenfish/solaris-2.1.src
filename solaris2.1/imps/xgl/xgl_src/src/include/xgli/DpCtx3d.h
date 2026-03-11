/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DPCTX3D_H
#define _XGLI_DPCTX3D_H

#pragma ident	"@(#)DpCtx3d.h	1.32	92/10/23 SMI"

#include "xgli/PipeCtx3d.h"
#include "xgli/Li3Structs3d.h"

class XglPrimData;
class XglConicData3d;
class XglRectData3d;
class XglPixRectMem;


class XglDpCtx3d : public XglPipeCtx3d {
    friend XglItfMgr3d;
 
//the wrapper functions below are friends to support shortcutting
friend void xgl_multipolyline(Xgl_ctx, Xgl_bbox*, Xgl_usgn32, Xgl_pt_list*);
friend void xgl_multi_simple_polygon(Xgl_ctx, Xgl_facet_flags, Xgl_facet_list*,
    Xgl_bbox*, Xgl_usgn32, Xgl_pt_list*);
friend void xgl_multimarker(Xgl_ctx, Xgl_pt_list*);
friend void xgl_triangle_strip(Xgl_ctx, Xgl_facet_list*, Xgl_pt_list*);

protected:
    inline   XglDpCtx3d(XglContext3d*);
    virtual  ~XglDpCtx3d();

private:
    //
    // Override default Functions for LI-1 and 2 Primitives -
    //     No need to override if not implementing the Primitives
    //     Default LI-3 functions remain as errors
    //

    // ********** LI1 ********** //

    //    Accumulation Operations
    virtual int li1Accumulate(Xgl_bounds_i2d*,Xgl_pt_i2d*,float,float,
                              Xgl_buffer_sel);
    virtual int li1ClearAccumulation(Xgl_color*);

    //    Raster Operations
    virtual int li1NewFrame(void);
    virtual int li1CopyBuffer(Xgl_bounds_i2d*, Xgl_pt_i2d*,XglRaster*);
    virtual int li1GetPixel(Xgl_pt_i2d*, Xgl_color*, Xgl_boolean*);
    virtual int li1Image(Xgl_pt_f3d*, Xgl_bounds_i2d*, XglRaster*);
    virtual int li1SetMultiPixel(Xgl_usgn32, Xgl_pt_i2d*, Xgl_color*);
    virtual int li1SetPixel(Xgl_pt_i2d*, Xgl_color*);
    virtual int li1SetPixelRow(Xgl_usgn32 stcol, Xgl_usgn32 row,
                               Xgl_usgn32 count, Xgl_color* colors);

    //    Rendering Primitives
    virtual int li1AnnotationText(void*, Xgl_pt_f3d*, Xgl_pt_f3d*);
    virtual int li1MultiArc(XglConicData3d*);
    virtual int li1MultiCircle(XglConicData3d*);
    virtual int li1MultiEllipticalArc(XglConicData3d*);
    virtual int li1MultiMarker(XglPrimData*);
    virtual int li1MultiPolyline(XglPrimData*);
    virtual int li1MultiRectangle(XglRectData3d*);
    virtual int li1MultiSimplePolygon(XglPrimData*);
    virtual int li1NurbsCurve(XglNurbsCurveData*, void*);
    virtual int li1NurbsSurf(XglNurbsSurfData*, void*);
    virtual int li1Polygon(XglPrimData*);
    virtual int li1QuadrilateralMesh(Xgl_usgn32 row_dim,
                                     Xgl_usgn32 col_dim, XglPrimData*);
    virtual int li1StrokeText(void*, Xgl_pt_f3d*, Xgl_pt_f3d*);
    virtual int li1TriangleList(XglPrimData*);
    virtual int li1TriangleStrip(XglPrimData*);

    //    Flush/Post operation
    virtual int li1Flush(Xgl_usgn32);
    virtual int li1PickBufferFlush();
 
    // ********** LI2 ********** //

    virtual int li2GeneralPolygon(XglPrimData*);
    virtual int li2MultiDot(XglPrimData*);
    virtual int li2MultiPolyline(XglPrimData*);
    virtual int li2MultiSimplePolygon(XglPrimData*);
    virtual int li2TriangleList(XglPrimData*);
    virtual int li2TriangleStrip(XglPrimData*);

    // ********** LI3 ********** //
    // LI3 only defined here; not inherited from PipeCtx
    virtual void li3CopyFromDpBuffer(const Xgl_bounds_i2d* ,
                                     const Xgl_pt_i2d*,
                                     Xgl_buffer_sel,
                                     XglPixRectMem*);

    virtual void li3CopyToDpBuffer(const Xgl_bounds_i2d*,
                                   const Xgl_pt_i2d*,
                                   Xgl_buffer_sel,
                                   const XglPixRectMem*);

    virtual void li3MultiDot(const XglPrimData* 	pd,
			     const Xgl_color*   	color,
			     Xgl_boolean*	picked);
    
    virtual Xgl_usgn32 li3Vector(const Xgli_vector_3d*	vector,
				 const Xgl_color*	color,
				 Xgl_boolean*		picked);

    virtual void li3MultiSpan(const Xgli_span_list_3d*	span_list,
			      const Xgl_color*		color,
			      Xgl_boolean*		picked);

    virtual const Xgli_dot_control_3d&		li3GetDotControl() const;
    virtual const Xgli_vector_control_3d&	li3GetVectorControl() const;
    virtual const Xgli_span_control_3d&		li3GetSpanControl() const;
    virtual void li3SetDotControl(const Xgli_dot_control_3d&);
    virtual void li3SetVectorControl(const Xgli_vector_control_3d&);
    virtual void li3SetSpanControl(const Xgli_span_control_3d&);
    
};


XglDpCtx3d::XglDpCtx3d(XglContext3d* context) : XglPipeCtx3d(context)
{
    TRACE("XglDpCtx3d::XglDpCtx3d");
}

#endif  /* _XGLI_DPCTX3D_H */
