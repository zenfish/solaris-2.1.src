/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_SWPCTX2D_H
#define _XGLI_SWPCTX2D_H

#pragma ident	"@(#)SwpCtx2d.h	1.11	92/10/23 SMI"

#include "xgli/PipeCtx2d.h"

class XglConicData2d;
class XglContext2d;
class XglDotList2d;
class XglNurbsCurveData;
class XglPrimData;
class XglRaster;
class XglRectData2d;
class XglSpanList2d;


class XglSwpCtx2d : public XglPipeCtx2d {
    friend XglItfMgr2d;
    friend XglContext2d;
protected:
  //
  // Default Functions for LI-1, and 2  Primitives -
  //     Override in Software Pipeline - Default to errors
  //
 
    // ********** LI1 ********** //
 
    //    Raster Operations
    virtual int li1NewFrame(Xgl_boolean do_retained = FALSE);
    virtual int li1CopyBuffer(Xgl_bounds_i2d*, Xgl_pt_i2d*,XglRaster*,
                              Xgl_boolean do_retained = FALSE);
    virtual int li1GetPixel(Xgl_pt_i2d*, Xgl_color*, Xgl_boolean*,
                            Xgl_boolean do_retained = FALSE);
    virtual int li1Image(Xgl_pt_f2d*, Xgl_bounds_i2d*, XglRaster*,
                         Xgl_boolean do_retained = FALSE);
    virtual int li1SetMultiPixel(Xgl_usgn32, Xgl_pt_i2d*, Xgl_color*,
                                 Xgl_boolean do_retained = FALSE);
    virtual int li1SetPixel(Xgl_pt_i2d*, Xgl_color*,
                            Xgl_boolean do_retained = FALSE);
    virtual int li1SetPixelRow(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32, Xgl_color*,
                               Xgl_boolean do_retained = FALSE);
 
    //    Rendering Primitives
    virtual int li1AnnotationText(void*, Xgl_pt_f2d*, Xgl_pt_f2d*,
                                  Xgl_boolean do_retained = FALSE);
    virtual int li1MultiArc(XglConicData2d*,
                            Xgl_boolean do_retained = FALSE);
    virtual int li1MultiCircle(XglConicData2d*,
                               Xgl_boolean do_retained = FALSE);
    virtual int li1MultiMarker(XglPrimData*,
                               Xgl_boolean do_retained = FALSE);
    virtual int li1MultiPolyline(XglPrimData*,
                                 Xgl_boolean do_retained = FALSE);
    virtual int li1MultiRectangle(XglRectData2d*,
                                  Xgl_boolean do_retained = FALSE);
    virtual int li1MultiSimplePolygon(XglPrimData*,
                                      Xgl_boolean do_retained = FALSE);
    virtual int li1NurbsCurve(XglNurbsCurveData*,
			      void* gcache,
                              Xgl_boolean do_retained = FALSE);
    virtual int li1Polygon(XglPrimData*,
                           Xgl_boolean do_retained = FALSE);
    virtual int li1StrokeText(void*, Xgl_pt_f2d*, Xgl_pt_f3d*,
                              Xgl_boolean do_retained = FALSE);

    //    Flush/Post operation
    virtual int li1Flush(Xgl_usgn32,
                         Xgl_boolean do_retained = FALSE);
    virtual int li1PickBufferFlush(Xgl_boolean do_retained = FALSE);

    // ********** LI2 ********** //

    virtual int li2MultiSimplePolygon(XglPrimData*,
                                      Xgl_boolean do_retained = FALSE);
    virtual int li2GeneralPolygon(XglPrimData*,
                                  Xgl_boolean do_retained = FALSE);
    virtual int li2MultiPolyline(XglPrimData*,
                                 Xgl_boolean do_retained = FALSE);
    virtual int li2MultiDot(XglPrimData*,
                            Xgl_boolean do_retained = FALSE);
    virtual int li2MultiRect(XglRectData2d*,
                             Xgl_boolean do_retained = FALSE);
    virtual int li2MultiEllipse(XglConicData2d*,
                                Xgl_boolean do_retained = FALSE);
    virtual int li2MultiEllipticalArc(XglConicData2d*,
                                      Xgl_boolean do_retained = FALSE);

    // No software version of LI3

    // Just pass object to base class constructor
    XglSwpCtx2d(XglContext2d* context) : XglPipeCtx2d(context) {}
    virtual ~XglSwpCtx2d();

};

#endif  /* _XGLI_SWPCTX2D_H */
