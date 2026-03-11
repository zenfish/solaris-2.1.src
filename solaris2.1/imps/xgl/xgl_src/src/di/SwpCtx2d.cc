/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)SwpCtx2d.cc	1.10	92/10/23 SMI"

#include "xgli/SwpCtx2d.h"
#include "xgli/SysState.h"


// dummy destructor to get rid of 'cannot be inlined' warning

XglSwpCtx2d::~XglSwpCtx2d() {}

//
// Default Functions for LI-1, 2 and 3 Primitives -
//     Override in Software Pipeline - Default to errors
//

// TODO: error processing: revisit di-2 (XGL internal) errors, also
// change the (XglSysState *)NULL to the appropriate sysState and XGL_OBJ
// to the correct object type

// All those functions should never be called
// them being called means swp doesn't implement it !!!


// ********** LI1 ********** //

//    Raster Operations

int XglSwpCtx2d::li1NewFrame(Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx2d::li1NewFrame()", NULL);
    return 0;
}

int XglSwpCtx2d::li1CopyBuffer(Xgl_bounds_i2d*, Xgl_pt_i2d*, XglRaster*, 
			       Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx2d::li1CopyBuffer()", NULL);
    return 0;
}

int XglSwpCtx2d::li1GetPixel(Xgl_pt_i2d*, Xgl_color*, Xgl_boolean*, 
			     Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx2d::li1GetPixel()", NULL);
    return 0;
}

int XglSwpCtx2d::li1Image(Xgl_pt_f2d*, Xgl_bounds_i2d*, XglRaster*, 
			  Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx2d::li1Image()", NULL);
    return 0;
}

int XglSwpCtx2d::li1SetMultiPixel(Xgl_usgn32, Xgl_pt_i2d*, Xgl_color*, 
				  Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx2d::li1SetMultiPixel()", NULL);
    return 0;
}

int XglSwpCtx2d::li1SetPixel(Xgl_pt_i2d*, Xgl_color*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx2d::li1SetPixel()", NULL);
    return 0;
}

int XglSwpCtx2d::li1SetPixelRow(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32, 
				Xgl_color*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx2d::li1SetPixelRow()", NULL);
    return 0;
}


//    Rendering Primitives

int XglSwpCtx2d::li1AnnotationText(void*, Xgl_pt_f2d*, Xgl_pt_f2d*, 
				   Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx2d::li1AnnotationText()", NULL);
    return 0;
}

int XglSwpCtx2d::li1MultiArc(XglConicData2d*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx2d::li1MultiArc()", NULL);
    return 0;
}

int XglSwpCtx2d::li1MultiCircle(XglConicData2d*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx2d::li1MultiCircle()", NULL);
    return 0;
}

int XglSwpCtx2d::li1MultiMarker(XglPrimData*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx2d::li1MultiMarker()", NULL);
    return 0;
}

int XglSwpCtx2d::li1MultiPolyline(XglPrimData*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx2d::li1MultiPolyline()", NULL);
    return 0;
}

int XglSwpCtx2d::li1MultiRectangle(XglRectData2d*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx2d::li1MultiRectangle()", NULL); 
    return 0;
}

int XglSwpCtx2d::li1MultiSimplePolygon(XglPrimData*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx2d::li1MultiSimplePolygon()", NULL);
    return 0;
}

int XglSwpCtx2d::li1NurbsCurve(XglNurbsCurveData*, void*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx2d::li1NurbsCurve()",  NULL);
    return 0;
}

int XglSwpCtx2d::li1Polygon(XglPrimData*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx2d::li1Polygon()",  NULL);
    return 0;
}

int XglSwpCtx2d::li1StrokeText(void*, Xgl_pt_f2d*, Xgl_pt_f3d*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx2d::li1StrokeText()", NULL);
    return 0;
}

//    Flush/Post operation

int XglSwpCtx2d::li1Flush(Xgl_usgn32, Xgl_boolean)
{
// TODO: error processing : looks like most pipelines are not implementing this
// so this hsould be a NOP for now

    return 0;
}

int XglSwpCtx2d::li1PickBufferFlush(Xgl_boolean)
{
// TODO: error processing : looks like most pipelines are not implementing this
// so this hsould be a NOP for now

    return 0;
}


// ********** LI2 ********** //

int XglSwpCtx2d::li2MultiSimplePolygon(XglPrimData*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx2d::li2MultiSimplePolygon()", NULL);
    return 0;
}

int XglSwpCtx2d::li2GeneralPolygon(XglPrimData*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx2d::li2GeneralPolygon()", NULL);
    return 0;
}

int XglSwpCtx2d::li2MultiPolyline(XglPrimData*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx2d::li2MultiPolyline()", NULL);
    return 0;
}

int XglSwpCtx2d::li2MultiDot(XglPrimData*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx2d::li2MultiDot()", NULL);
    return 0;
}

int XglSwpCtx2d::li2MultiRect(XglRectData2d*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx2d::li2MultiRect()", NULL);
    return 0;
}

int XglSwpCtx2d::li2MultiEllipse(XglConicData2d*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx2d::li2MultiEllipse()", NULL);
    return 0;
}

int XglSwpCtx2d::li2MultiEllipticalArc(XglConicData2d*, Xgl_boolean)
{
    XGLI_DI_ERROR((XglSysState *)NULL, "di-2", XGL_OBJ, 
		  "XglSwpCtx2d::li2MultiEllipticalArc()", NULL);
    return 0;
}


