/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpCtx3d.cc	1.28	92/10/23 SMI"

#include "xgli/DpCtx3d.h"
#include "xgli/Context3d.h"
#include "xgli/SysState.h"
#include "xgli/ErrorMacros.h"

//
// Destructor
//

XglDpCtx3d::~XglDpCtx3d()
{
    // This function is here to avoid the generation of a default
    // offline static destructor by the compiler
}


//   
// Default Functions for LI-1, 2 Primitives -   
//     No need to override if not implementing the Primitives   
//     Default LI-3 functions remain as errors
// 


int XglDpCtx3d::li1Accumulate(Xgl_bounds_i2d*, Xgl_pt_i2d*, float, float,
                              Xgl_buffer_sel)
{
    return 0;
}

int XglDpCtx3d::li1ClearAccumulation(Xgl_color*)
{
    return 0;
}

int XglDpCtx3d::li1NewFrame(void)
{
    return 0;
}

int XglDpCtx3d::li1CopyBuffer(Xgl_bounds_i2d*, Xgl_pt_i2d*, XglRaster*)
{
    return 0;
}

int XglDpCtx3d::li1GetPixel(Xgl_pt_i2d*, Xgl_color*, Xgl_boolean*)
{
    return 0;
}

int XglDpCtx3d::li1Image(Xgl_pt_f3d*, Xgl_bounds_i2d*, XglRaster*)
{
    return 0;
}

int XglDpCtx3d::li1SetMultiPixel(Xgl_usgn32,
                                 Xgl_pt_i2d*,
                                 Xgl_color*)
{
    return 0;
}

int XglDpCtx3d::li1SetPixel(Xgl_pt_i2d*,
                            Xgl_color*)
{
    return 0;
}

int XglDpCtx3d::li1SetPixelRow(Xgl_usgn32,
                               Xgl_usgn32,
                               Xgl_usgn32,
                               Xgl_color*)
{
    return 0;
}

int XglDpCtx3d::li1AnnotationText(void*, Xgl_pt_f3d*, Xgl_pt_f3d*)
{
    return 0;
}

int XglDpCtx3d::li1MultiArc(XglConicData3d*)
{
    return 0;
}

int XglDpCtx3d::li1MultiCircle(XglConicData3d*)
{
    return 0;
}

int XglDpCtx3d::li1MultiEllipticalArc(XglConicData3d*)
{
    return 0;
}

int XglDpCtx3d::li1MultiMarker(XglPrimData*)
{
    return 0;
}

int XglDpCtx3d::li1MultiPolyline(XglPrimData*)
{
    return 0;
}

int XglDpCtx3d::li1MultiRectangle(XglRectData3d*)
{
    return 0;
}

int XglDpCtx3d::li1MultiSimplePolygon(XglPrimData*)
{
    return 0;
}

int XglDpCtx3d::li1NurbsCurve(XglNurbsCurveData*, void*)
{
    return 0;
}

int XglDpCtx3d::li1NurbsSurf(XglNurbsSurfData*, void*)
{
    return 0;
}

int XglDpCtx3d::li1Polygon(XglPrimData*)
{
    return 0;
}

int XglDpCtx3d::li1QuadrilateralMesh(Xgl_usgn32, Xgl_usgn32, XglPrimData*)
{
    return 0;
}

int XglDpCtx3d::li1TriangleList(XglPrimData*)
{
    return 0;
}

int XglDpCtx3d::li1TriangleStrip(XglPrimData*)
{
    return 0;
}

int XglDpCtx3d::li1StrokeText(void* ,
                              Xgl_pt_f3d* ,
                              Xgl_pt_f3d* )
{
    return 0;
}

int XglDpCtx3d::li1Flush(Xgl_usgn32)
{
    return 0;
}

int XglDpCtx3d::li1PickBufferFlush()
{
    return 0;
}


//
// LI-2
//

int XglDpCtx3d::li2GeneralPolygon(XglPrimData*)
{
    return 0;
}

int XglDpCtx3d::li2MultiDot(XglPrimData*)
{
    return 0;
}

int XglDpCtx3d::li2MultiPolyline(XglPrimData*)
{
    return 0;
}

int XglDpCtx3d::li2MultiSimplePolygon(XglPrimData*)
{
    return 0;
}

int XglDpCtx3d::li2TriangleList(XglPrimData*)
{
    return 0;
}

int XglDpCtx3d::li2TriangleStrip(XglPrimData*)
{
    return 0;
}

//
// Li3
//


void XglDpCtx3d::li3CopyFromDpBuffer(const Xgl_bounds_i2d* ,
                                     const Xgl_pt_i2d*,
                                     Xgl_buffer_sel,
                                     XglPixRectMem*)
{

    XGLI_DI_ERROR(ctx->getSysState(), "di-40", XGL_3D_CTX,
		  "XglDpCtx3d::li3CopyFromDpBuffer", NULL);
}

void XglDpCtx3d::li3CopyToDpBuffer(const Xgl_bounds_i2d*,
                                   const Xgl_pt_i2d*,
                                   Xgl_buffer_sel,
                                   const XglPixRectMem*)
{
    XGLI_DI_ERROR(ctx->getSysState(), "di-40", XGL_3D_CTX,
		  "XglDpCtx3d::li3CopyToDpBuffer", NULL);

}


void XglDpCtx3d::li3MultiDot(const XglPrimData*, const Xgl_color*,
			     Xgl_boolean*)
{
    XGLI_DI_ERROR(ctx->getSysState(), "di-40", XGL_3D_CTX,
		  "XglDpCtx3d::li3MultiDot", NULL);
}
    
Xgl_usgn32 XglDpCtx3d::li3Vector(const Xgli_vector_3d*, const Xgl_color*,
				 Xgl_boolean*)
{
    XGLI_DI_ERROR(ctx->getSysState(), "di-40", XGL_3D_CTX,
		  "XglDpCtx3d::li3Vector", NULL);
    return 0;
}

void XglDpCtx3d::li3MultiSpan(const Xgli_span_list_3d*, const Xgl_color*,
			      Xgl_boolean*)
{
    XGLI_DI_ERROR(ctx->getSysState(), "di-40", XGL_3D_CTX,
		  "XglDpCtx3d::li3MultiSpan", NULL);
}


static Xgli_dot_control_3d	dc;
static Xgli_vector_control_3d	vc;
static Xgli_span_control_3d	sc;

const Xgli_dot_control_3d&
XglDpCtx3d::li3GetDotControl() const
{
    XGLI_DI_ERROR(ctx->getSysState(), "di-40", XGL_3D_CTX,
		  "XglDpCtx3d::li3GetDotControl", NULL);
    return dc;
}

const Xgli_vector_control_3d&
XglDpCtx3d::li3GetVectorControl() const
{
    XGLI_DI_ERROR(ctx->getSysState(), "di-40", XGL_3D_CTX,
		  "XglDpCtx3d::li3GetVectorControl", NULL);
    return vc;

}

const Xgli_span_control_3d&
XglDpCtx3d::li3GetSpanControl() const
{
    XGLI_DI_ERROR(ctx->getSysState(), "di-40", XGL_3D_CTX,
		  "XglDpCtx3d::li3GetSpanControl", NULL);
    return sc;

}

void XglDpCtx3d::li3SetDotControl(const Xgli_dot_control_3d&)
{
    XGLI_DI_ERROR(ctx->getSysState(), "di-40", XGL_3D_CTX,
		  "XglDpCtx3d::li3SetDotControl", NULL);
}

void XglDpCtx3d::li3SetVectorControl(const Xgli_vector_control_3d&)
{
    XGLI_DI_ERROR(ctx->getSysState(), "di-40", XGL_3D_CTX,
		  "XglDpCtx3d::li3SetVectorControl", NULL);

}

void XglDpCtx3d::li3SetSpanControl(const Xgli_span_control_3d&)
{
    XGLI_DI_ERROR(ctx->getSysState(), "di-40", XGL_3D_CTX,
		  "XglDpCtx3d::li3SetSpanControl", NULL); 
}



