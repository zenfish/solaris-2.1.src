/*
 * Copyright(c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DPCTX2D_H
#define _XGLI_DPCTX2D_H

#pragma ident	"@(#)DpCtx2d.h	1.23	92/10/23 SMI"

#include "xgli/PipeCtx2d.h"
#include "xgli/Li3Structs2d.h"

class XglConicData2d;
class XglDotList2d;
class XglNurbsCurveData;
class XglPrimData;
class XglRaster;
class XglRectData2d;
class XglSpanList2d;
class XglPixRectMem;


class XglDpCtx2d : public XglPipeCtx2d {
    friend XglItfMgr2d;

//the wrapper functions below are friends to support shortcutting
friend void xgl_multipolyline(Xgl_ctx, Xgl_bbox*, Xgl_usgn32, Xgl_pt_list*);
friend void xgl_multi_simple_polygon(Xgl_ctx, Xgl_facet_flags, Xgl_facet_list*,
    Xgl_bbox*, Xgl_usgn32, Xgl_pt_list*);
friend void xgl_multimarker(Xgl_ctx, Xgl_pt_list*);
friend void xgl_triangle_strip(Xgl_ctx, Xgl_facet_list*, Xgl_pt_list*);

  // TODO: member data and Internal functions NOT DEFINED YET!!
protected:
    inline    XglDpCtx2d(XglContext2d*);
    virtual  ~XglDpCtx2d();

private:
    //  
    // Override default Functions for LI-1 and 2 Primitives -
    //     No need to override if not implementing the Primitives
    //     Default LI-3 functions remain as errors
    //

    // ********** LI1 ********** //

    //    Raster Operations
    virtual int li1NewFrame(void);
    virtual int li1CopyBuffer(Xgl_bounds_i2d*, Xgl_pt_i2d*, XglRaster*);
    virtual int li1GetPixel(Xgl_pt_i2d*, Xgl_color*, Xgl_boolean*);
    virtual int li1Image(Xgl_pt_f2d*, Xgl_bounds_i2d*, XglRaster*);
    virtual int li1SetMultiPixel(Xgl_usgn32, Xgl_pt_i2d*, Xgl_color*);
    virtual int li1SetPixel(Xgl_pt_i2d*, Xgl_color*);
    virtual int li1SetPixelRow(Xgl_usgn32 stcol, Xgl_usgn32 row,
                               Xgl_usgn32 count, Xgl_color* colors);

    //    Rendering Primitives
    virtual int li1AnnotationText(void*, Xgl_pt_f2d*, Xgl_pt_f2d*);
    virtual int li1MultiArc(XglConicData2d*);
    virtual int li1MultiCircle(XglConicData2d*);
    virtual int li1MultiMarker(XglPrimData*);
    virtual int li1MultiPolyline(XglPrimData*);
    virtual int li1MultiRectangle(XglRectData2d*);
    virtual int li1MultiSimplePolygon(XglPrimData*);
    virtual int li1NurbsCurve(XglNurbsCurveData*, void*);
    virtual int li1Polygon(XglPrimData*);
    virtual int li1StrokeText(void*, Xgl_pt_f2d*, Xgl_pt_f3d*);

    //    Flush/Post operation
    virtual int li1Flush(Xgl_usgn32);
    virtual int li1PickBufferFlush();

    // ********** LI2 ********** //

    virtual int li2MultiSimplePolygon(XglPrimData*);
    virtual int li2GeneralPolygon(XglPrimData*);
    virtual int li2MultiPolyline(XglPrimData*);
    virtual int li2MultiDot(XglPrimData*);
    virtual int li2MultiRect(XglRectData2d*);
    virtual int li2MultiEllipse(XglConicData2d*);
    virtual int li2MultiEllipticalArc(XglConicData2d*);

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
			     const Xgl_color*   	color);
    
    virtual Xgl_usgn32 li3Vector(const Xgli_vector_2d*	vector,
				 const Xgl_color*	color);
    
    virtual void li3MultiSpan(const Xgli_span_list_2d*	span_list,
			      const Xgl_color* 		color);
    
    virtual const Xgli_vector_control_2d&	li3GetVectorControl() const;
    virtual const Xgli_span_control_2d&		li3GetSpanControl() const;
    virtual void  li3SetVectorControl(const Xgli_vector_control_2d&);
    virtual void  li3SetSpanControl(const Xgli_span_control_2d&);

};

XglDpCtx2d::XglDpCtx2d(XglContext2d* context) : XglPipeCtx2d(context)
{
    TRACE("XglDpCtx2d::XglDpCtx2d");
}

#endif  /* _XGLI_DPCTX2D_H */
