/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_SWPCTX3D_H
#define _XGLI_SWPCTX3D_H

#pragma ident	"@(#)SwpCtx3d.h	1.14	92/10/23 SMI"

#include "xgli/PipeCtx3d.h"

class XglContext3d;
class XglPrimData;
class XglNurbsCurveData;
class XglNurbsSurfData;
class XglRaster;
class XglConicData3d;
class XglRectData3d;


class XglSwpCtx3d : public XglPipeCtx3d {
    friend XglItfMgr3d;
    friend XglContext3d;
protected:
  //
  // Default Functions for LI-1 and 2 Primitives -
  //     Override in Software Pipeline - Default to errors
  //

    // ********** LI1 ********** //

    //    Accumulate Operations
    virtual int li1Accumulate(Xgl_bounds_i2d*, Xgl_pt_i2d*, float, float,
                              Xgl_buffer_sel, Xgl_boolean do_retained = FALSE);
    virtual int li1ClearAccumulation(Xgl_color*, Xgl_boolean = FALSE);


    //    Raster Operations
    virtual int li1NewFrame(Xgl_boolean do_retained = FALSE);
    virtual int li1CopyBuffer(Xgl_bounds_i2d*, Xgl_pt_i2d*,XglRaster*,
                              Xgl_boolean do_retained = FALSE);
    virtual int li1GetPixel(Xgl_pt_i2d*, Xgl_color*, Xgl_boolean*,
                            Xgl_boolean do_retained = FALSE);
    virtual int li1Image(Xgl_pt_f3d*, Xgl_bounds_i2d*, XglRaster*,
                         Xgl_boolean do_retained = FALSE);
    virtual int li1SetMultiPixel(Xgl_usgn32, Xgl_pt_i2d*, Xgl_color*,
                                 Xgl_boolean do_retained = FALSE);
    virtual int li1SetPixel(Xgl_pt_i2d*, Xgl_color*,
                            Xgl_boolean do_retained = FALSE);
    virtual int li1SetPixelRow(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32, Xgl_color*,
                               Xgl_boolean do_retained = FALSE);

    //    Rendering Primitives
    virtual int li1AnnotationText(void*, Xgl_pt_f3d*, Xgl_pt_f3d*,
                                  Xgl_boolean do_retained = FALSE);
    virtual int li1MultiArc(XglConicData3d*,
                            Xgl_boolean do_retained = FALSE);
    virtual int li1MultiCircle(XglConicData3d*,
                               Xgl_boolean do_retained = FALSE);
    virtual int li1MultiEllipticalArc(XglConicData3d*,
                                      Xgl_boolean do_retained = FALSE);
    virtual int li1MultiMarker(XglPrimData*,
                               Xgl_boolean do_retained = FALSE);
    virtual int li1MultiPolyline(XglPrimData*,
                                 Xgl_boolean do_retained = FALSE);
    virtual int li1MultiRectangle(XglRectData3d*,
                                  Xgl_boolean do_retained = FALSE);
    virtual int li1MultiSimplePolygon(XglPrimData*,
                                      Xgl_boolean do_retained = FALSE);
    virtual int li1NurbsCurve(XglNurbsCurveData*,
			      void* gcache,
                              Xgl_boolean do_retained = FALSE);
    virtual int li1NurbsSurf(XglNurbsSurfData*,
			     void* gcache,
                             Xgl_boolean do_retained = FALSE);
    virtual int li1Polygon(XglPrimData*,
                           Xgl_boolean do_retained = FALSE);
    virtual int li1QuadrilateralMesh(Xgl_usgn32, Xgl_usgn32, XglPrimData*,
                                     Xgl_boolean do_retained = FALSE);
    virtual int li1StrokeText(void*, Xgl_pt_f3d*, Xgl_pt_f3d*,
                              Xgl_boolean do_retained = FALSE);
    virtual int li1TriangleList(XglPrimData*,
                                Xgl_boolean do_retained = FALSE);
    virtual int li1TriangleStrip(XglPrimData*,
                                 Xgl_boolean do_retained = FALSE);
 
    //    Flush/Post operation
    virtual int li1Flush(Xgl_usgn32,
                         Xgl_boolean do_retained = FALSE);
    virtual int li1PickBufferFlush(Xgl_boolean do_retained = FALSE); 
 
    // ********** LI2 ********** //
 
    virtual int li2GeneralPolygon(XglPrimData*,
                                  Xgl_boolean do_retained = FALSE);
    virtual int li2MultiDot(XglPrimData*,
                            Xgl_boolean do_retained = FALSE);
    virtual int li2MultiPolyline(XglPrimData*,
                                 Xgl_boolean do_retained = FALSE);
    virtual int li2MultiSimplePolygon(XglPrimData*,
                                      Xgl_boolean do_retained = FALSE);
    virtual int li2TriangleList(XglPrimData*,
                                Xgl_boolean do_retained = FALSE);
    virtual int li2TriangleStrip(XglPrimData*,
                                 Xgl_boolean do_retained = FALSE);

    // No software version of LI3

    // Just pass object to base class constructor
    XglSwpCtx3d(XglContext3d* context) : XglPipeCtx3d(context) {}
    virtual ~XglSwpCtx3d(); 

};

#endif  /* _XGLI_SWPCTX3D_H */

