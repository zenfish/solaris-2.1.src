/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)SwpCtx3d.cc	1.13	92/10/23 SMI"

#include "xgli/SwpCtx3d.h"
#include "xgli/SysState.h"

 
// dummy destructor to get rid of 'cannot be inlined' warning 
 
XglSwpCtx3d::~XglSwpCtx3d() {} 


// 
// Default Functions for LI-1, 2 and 3 Primitives - 
//     Override in Software Pipeline - Default to errors
//

// TODO: error processing: revist all di-2 (XGL internal) errors

// All those functions should never be called them being called means swp 
// doesn't implement it !!!
// 

// ********** LI1 ********** //


int XglSwpCtx3d::li1Accumulate(Xgl_bounds_i2d*, Xgl_pt_i2d*, float, float,
                              Xgl_buffer_sel, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx3d::li1Accumulate()", NULL);
    return 0;
}


int XglSwpCtx3d::li1ClearAccumulation(Xgl_color* color, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx3d::li1ClearAccumulation()", NULL);
    return 0;
}

int XglSwpCtx3d::li1NewFrame(Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx3d::li1NewFrame()",  NULL);
    return 0;
}

int XglSwpCtx3d::li1CopyBuffer(Xgl_bounds_i2d*, Xgl_pt_i2d*, XglRaster*, 
			       Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx3d::li1CopyBuffer()", NULL);
    return 0;
}

int XglSwpCtx3d::li1GetPixel(Xgl_pt_i2d*, Xgl_color*, Xgl_boolean*, 
			     Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx3d::li1GetPixel()", NULL);
    return 0;
}

int XglSwpCtx3d::li1Image(Xgl_pt_f3d*, Xgl_bounds_i2d*, XglRaster*, 
			  Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx3d::li1Image()", NULL);
    return 0;
}

int XglSwpCtx3d::li1SetMultiPixel(Xgl_usgn32, Xgl_pt_i2d*, Xgl_color*, 
				  Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx3d::li1SetMultiPixel()", NULL);
    return 0;
}

int XglSwpCtx3d::li1SetPixel(Xgl_pt_i2d*, Xgl_color*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx3d::li1SetPixel()", NULL);
    return 0;
}

int XglSwpCtx3d::li1SetPixelRow(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32, 
				Xgl_color*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx3d::li1SetPixelRow()", NULL);
    return 0;
}

int XglSwpCtx3d::li1AnnotationText(void*, Xgl_pt_f3d*, Xgl_pt_f3d*, 
				   Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx3d::li1AnnotationText()", NULL);
    return 0;
}

int XglSwpCtx3d::li1MultiArc(XglConicData3d*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx3d::li1MultiArc()", NULL);
    return 0;
}

int XglSwpCtx3d::li1MultiCircle(XglConicData3d*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx3d::li1MultiCircle()", NULL);
    return 0;
}

int XglSwpCtx3d::li1MultiEllipticalArc(XglConicData3d*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx3d::li1MultiEllipticalArc()", NULL);
    return 0;
}

int XglSwpCtx3d::li1MultiMarker(XglPrimData*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx3d::li1MultiMarker()", NULL);
    return 0;
}

int XglSwpCtx3d::li1MultiPolyline(XglPrimData*, Xgl_boolean)
{    
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx3d::li1MultiPolyline()", NULL);
    return 0;
}

int XglSwpCtx3d::li1MultiRectangle(XglRectData3d*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx3d::li1MultiRectangle()", NULL); 
    return 0;
}

int XglSwpCtx3d::li1MultiSimplePolygon(XglPrimData*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx3d::li1MultiSimplePolygon()", NULL);
    return 0;
}

int XglSwpCtx3d::li1NurbsCurve(XglNurbsCurveData*, void*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx3d::li1NurbsCurve()",  NULL);
    return 0;
}

int XglSwpCtx3d::li1NurbsSurf(XglNurbsSurfData*, void*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx3d::li1NurbsSurf()", NULL);
    return 0;
}

int XglSwpCtx3d::li1Polygon(XglPrimData*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx3d::li1Polygon()",  NULL);
    return 0;
}

int XglSwpCtx3d::li1QuadrilateralMesh(Xgl_usgn32, Xgl_usgn32, XglPrimData*, 
				      Xgl_boolean)
{    
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx3d::li1QuadrilateralMesh()", NULL);
    return 0;
}

int XglSwpCtx3d::li1StrokeText(void* , Xgl_pt_f3d* , Xgl_pt_f3d*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx3d::li1StrokeText()", NULL);
    return 0;
}

int XglSwpCtx3d::li1TriangleList(XglPrimData*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx3d::li1TriangleList()", NULL);
    return 0;
}

int XglSwpCtx3d::li1TriangleStrip(XglPrimData*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx3d::li1TriangleStrip()", NULL);
    return 0;
}

int XglSwpCtx3d::li1Flush(Xgl_usgn32, Xgl_boolean)
{
// TODO: error processing : looks like most pipelines are not implementing this
// so this hsould be a NOP for now

    return 0;
}

int XglSwpCtx3d::li1PickBufferFlush(Xgl_boolean)
{
// TODO: error processing : looks like most pipelines are not implementing this
// so this hsould be a NOP for now

    return 0;
}


// ********** LI2 ********** //

int XglSwpCtx3d::li2GeneralPolygon(XglPrimData*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx3d::li2GeneralPolygon()", NULL);
    return 0;
}

int XglSwpCtx3d::li2MultiDot(XglPrimData*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx3d::li2MultiDot()", NULL);
    return 0;
}

int XglSwpCtx3d::li2MultiPolyline(XglPrimData*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx3d::li2MultiPolyline()", NULL);
    return 0;
}

int XglSwpCtx3d::li2MultiSimplePolygon(XglPrimData*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx3d::li2MultiSimplePolygon()", NULL);
    return 0;
}

int XglSwpCtx3d::li2TriangleList(XglPrimData*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx3d::li2TriangleList()", NULL);
    return 0;
}

int XglSwpCtx3d::li2TriangleStrip(XglPrimData*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx3d::li2TriangleStrip()", NULL);
    return 0;
}


