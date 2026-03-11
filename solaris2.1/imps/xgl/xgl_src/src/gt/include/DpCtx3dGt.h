
// Copyright (c) 1992 by Sun Microsystems, Inc.

#pragma ident "@(#)DpCtx3dGt.h 1.13 92/10/23"

#ifndef _DPCTX3DGT_H
#define _DPCTX3DGT_H

#include "hk_public.h"
#include "xgli/DpCtx3d.h"
#include "DpCtxShareGt.h"

class XglSysState;
class XglDpMgrGt;
class XglContext3d;
class XglViewConcern3d;
class XglStrokeGroup3d;

// Update this number when adding point types
#define N3DPtTypes 42

// Indices
#define F3D 						0
#define COLOR_F3D 					1
#define NORMAL_F3D 					2
#define COLOR_NORMAL_F3D 			3
#define FLAG_F3D 					4
#define COLOR_FLAG_F3D 				5
#define NORMAL_FLAG_F3D 			6
#define COLOR_NORMAL_FLAG_F3D 		7
#define F3H 						8
#define F3D_PTR 					9
#define COLOR_F3D_PTR 				10
#define NORMAL_F3D_PTR 				11
#define COLOR_NORMAL_F3D_PTR 		12
#define DATA_F3D 					13
#define COLOR_DATA_F3D 				14
#define NORMAL_DATA_F3D 			15
#define COLOR_NORMAL_DATA_F3D 		16
#define FLAG_DATA_F3D 				17
#define COLOR_FLAG_DATA_F3D			18
#define NORMAL_FLAG_DATA_F3D 		19
#define COLOR_NORMAL_FLAG_DATA_F3D 	20
#define D3D 						21
#define COLOR_D3D 					22
#define NORMAL_D3D 					23
#define COLOR_NORMAL_D3D 			24
#define FLAG_D3D 					25
#define COLOR_FLAG_D3D 				26
#define NORMAL_FLAG_D3D 			27
#define COLOR_NORMAL_FLAG_D3D 		28
#define D3H 						29
#define D3D_PTR 					30
#define COLOR_D3D_PTR 				30
#define NORMAL_D3D_PTR 				30
#define COLOR_NORMAL_D3D_PTR 		30
#define DATA_D3D 					30
#define COLOR_DATA_D3D 				30
#define NORMAL_DATA_D3D				30
#define COLOR_NORMAL_DATA_D3D 		30
#define FLAG_DATA_D3D 				30
#define COLOR_FLAG_DATA_D3D 		30
#define NORMAL_FLAG_DATA_D3D		40
#define COLOR_NORMAL_FLAG_DATA_D3D	41


class XglDpCtx3dGt : public XglDpCtx3d, public XglDpCtxShareGt {

    friend XglDpDevGt;

private:

    XglSysState *sysSt;
	const XglViewConcern3d* checkXforms;
    Xgli_dot_control_3d    dotCtrl;
    Xgli_vector_control_3d vecCtrl;
    Xgli_span_control_3d   spanCtrl;

	// Renderers
	int (*polyline[N3DPtTypes])(XglPrimData*);

    XglDpCtx3dGt(XglContext3d*,XglDpDevGt*);
    ~XglDpCtx3dGt(void);
    //
    // Device-pipelines Dependent Functions - 
    //
	
    // ********** LI1 ********** //

	//    Accumulation Operations
	//int li1Accumulate(Xgl_bounds_i2d*,Xgl_pt_i2d*,float,float,
    //                        Xgl_buffer_sel);
    //int li1ClearAccumulationBuffer(Xgl_color*);
    int li1ClearAccumulation(Xgl_color*);

	//    Raster Operations
    int li1NewFrame(void);
    int li1CopyBuffer(Xgl_bounds_i2d*, Xgl_pt_i2d*,XglRaster*);

	int li1GetPixel(Xgl_pt_i2d*, Xgl_color*, Xgl_boolean*);

	int li1Image(Xgl_pt_f3d*, Xgl_bounds_i2d*, XglRaster*);
	int li1SetMultiPixel(Xgl_usgn32, Xgl_pt_i2d*, Xgl_color*);
	int li1SetPixel(Xgl_pt_i2d*, Xgl_color*);
	int li1SetPixelRow(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32, Xgl_color*);

	//    Rendering Primitives
	//int li1AnnotationText(void*, Xgl_pt_f3d*, Xgl_pt_f3d*);
	//int li1MultiArc(XglConicData3d*);
	//int li1MultiCircle(XglConicData3d*);
	//int li1MultiEllipticalArc(XglConicData3d*);
	//int li1MultiMarker(XglPrimData*);
    //int li1MultiPolyline(XglPrimData*);
	//int li1MultiRectangle(XglRectData3d*);
    //int li1MultiSimplePolygon(XglPrimData*);
    //int li1NurbsCurve(XglNurbsCurveData*);
    //int li1NurbsSurf(XglNurbsSurfData*);
    //int li1Polygon(XglPrimData*);
    //int li1QuadrilateralMesh(Xgl_usgn32 row_dim,
    //                       Xgl_usgn32 col_dim, XglPrimData*);
    //int li1StrokeText(void*, Xgl_pt_f3d*, Xgl_pt_f3d*);
    //int li1TriangleList(XglPrimData*);
	//int li1TriangleStrip(XglPrimData*);

	//    Flush/Post operation
	//int li1Flush(Xgl_usgn32);
    int li1PickBufferFlush();

	// ********** LI2 ********** //

	//int li2GeneralPolygon(XglPrimData*);
    //int li2MultiDot(XglPrimData*);
    //int li2MultiPolyline(XglPrimData*);
    //int li2MultiSimplePolygon(XglPrimData*);
    //int li2TriangleList(XglPrimData*);
    //int li2TriangleStrip(XglPrimData*);
 
    // ********** LI3 ********** //

    void li3MultiDot(const XglPrimData*     pd,
                 const Xgl_color*       color,
                 Xgl_boolean*   picked);

    Xgl_usgn32 li3Vector(const Xgli_vector_3d*  vector,
                 const Xgl_color*   color,
                 Xgl_boolean*       picked);

    void li3MultiSpan(const Xgli_span_list_3d*  span_list,
                  const Xgl_color*      color,
                  Xgl_boolean*      picked);

    const Xgli_dot_control_3d&      li3GetDotControl() const;
    const Xgli_vector_control_3d&   li3GetVectorControl() const;
    const Xgli_span_control_3d&     li3GetSpanControl() const;
    void li3SetDotControl(const Xgli_dot_control_3d&);
    void li3SetVectorControl(const Xgli_vector_control_3d&);
    void li3SetSpanControl(const Xgli_span_control_3d&);

    // Function to handle ctx changes
	void handleViewChanges();

	void handle3dChanges(
        Xgl_usgn32 grp,
        Xgl_usgn32 changeBits,
		const XglStrokeGroup3d *curStroke,
        void (XglDpCtx3dGt::*hdlFunc)(Xgl_usgn32,
			const XglStrokeGroup3d*));

	void handle3dGeneralChanges(Xgl_usgn32 changeBits,
		const XglStrokeGroup3d *curStroke);
	void handle3dLineChanges(Xgl_usgn32 changeBits,
		const XglStrokeGroup3d *curStroke);
	void handle3dDCueChanges(Xgl_usgn32 changeBits,
		const XglStrokeGroup3d *curStroke);
	void handle3dSurfBackChanges(Xgl_usgn32 changeBits,
		const XglStrokeGroup3d *curStroke);
	void handle3dSurfFrontChanges(Xgl_usgn32 changeBits,
		const XglStrokeGroup3d *curStroke);
	void handle3dSurfGeneralChanges(Xgl_usgn32 changeBits,
		const XglStrokeGroup3d *curStroke);
	void handle3dCurveGeneralChanges(Xgl_usgn32 changeBits,
		const XglStrokeGroup3d *curStroke);
};


#endif  // _DPCTX3DGT_H
