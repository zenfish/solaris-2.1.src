
// Copyright (c) 1992 by Sun Microsystems, Inc.

#pragma ident "@(#)DpCtx2dGt.h 1.13 92/10/23"

#ifndef _DPCTX2DGT_H
#define _DPCTX2DGT_H

#include "hk_public.h"
#include <xgli/DpCtx2d.h>
#include "DpCtxShareGt.h"

class XglSysState;
class XglDpMgrGt;
class XglContext2d;
class XglViewConcern2d;

typedef struct {
	Xgl_boolean	append;
	Xgl_pt_list *pts;
	Xgl_usgn32	cumPts;
	Xgl_usgn32	prevFormat;
	Xgl_usgn32  *opLoc;
	Xgl_boolean	wrap;
} StreamState;


class XglDpCtx2dGt : public XglDpCtx2d, public XglDpCtxShareGt {

    friend XglDpDevGt;

private:

    XglSysState *sysSt;
	const XglViewConcern2d* checkXforms;
    Xgli_vector_control_2d vecCtrl;
    Xgli_span_control_2d   spanCtrl;

    XglDpCtx2dGt(XglContext2d*,XglDpDevGt*);
    ~XglDpCtx2dGt(void);

	// Renderers and utilities

	Xgl_usgn32 nextFlagSegment (Xgl_pt_list*, Xgl_usgn32);
	void streamPoints (StreamState*);
    //
    // Device-pipelines Dependent Functions - Redefine in Device Pipelines
    //

	// ********** LI1 ********** //

	//    Raster Operations
    int li1NewFrame(void);
    int li1CopyBuffer(Xgl_bounds_i2d*, Xgl_pt_i2d*, XglRaster*);

	int li1GetPixel(Xgl_pt_i2d*, Xgl_color*, Xgl_boolean*);

	int li1Image(Xgl_pt_f2d*, Xgl_bounds_i2d*, XglRaster*);
	int li1SetMultiPixel(Xgl_usgn32, Xgl_pt_i2d*, Xgl_color*);
	int li1SetPixel(Xgl_pt_i2d*, Xgl_color*);
	int li1SetPixelRow(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32, Xgl_color*);

	//    Rendering Primitives
    //int li1AnnotationText(void*, Xgl_pt_f2d*, Xgl_pt_f2d*);
    //int li1MultiArc(XglConicData2d*);
    //int li1MultiCircle(XglConicData2d*);
    //int li1MultiMarker(XglPrimData*);
    //int li1MultiPolyline(XglPrimData*);
    //int li1MultiRectangle(XglRectData2d*);
    //int li1MultiSimplePolygon(XglPrimData*);
    //int li1NurbsCurve(XglNurbsCurveData*);
    //int li1Polygon(XglPrimData*);
    //int li1StrokeText(void*, Xgl_pt_f2d*, Xgl_pt_f3d*);

	//    Flush/Post operation
    //int li1Flush(Xgl_usgn32);
    int li1PickBufferFlush();

    // ********** LI2 ********** //
 
    //int li2MultiSimplePolygon(XglPrimData*);
    //int li2GeneralPolygon(XglPrimData*);
    //int li2MultiPolyline(XglPrimData*);
    //int li2MultiDot(XglPrimData*);
    //int li2MultiRect(XglRectData2d*);
    //int li2MultiEllipse(XglConicData2d*);
    //int li2MultiEllipticalArc(XglConicData2d*);
 
	// ********** LI3 ********** //

    void li3MultiDot(const XglPrimData*     pd,
                 const Xgl_color*       color);

    Xgl_usgn32 li3Vector(const Xgli_vector_2d*  vector,
                 const Xgl_color*   color);

    void li3MultiSpan(const Xgli_span_list_2d*  span_list,
                  const Xgl_color*      color);

    const Xgli_vector_control_2d&   li3GetVectorControl() const;
    const Xgli_span_control_2d&     li3GetSpanControl() const;
    void  li3SetVectorControl(const Xgli_vector_control_2d&);
    void  li3SetSpanControl(const Xgli_span_control_2d&);

    // Function to handle ctx changes
	void handleViewChanges(void);
};


#endif  // _DPCTX2DGT_H
