/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpCtx2d.cc	1.19	92/10/23 SMI"

#include "xgli/DpCtx2d.h"
#include "xgli/Context2d.h"
#include "xgli/SysState.h"
#include "xgli/ErrorMacros.h"

//
// Destructor
//

XglDpCtx2d::~XglDpCtx2d()
{
    // This function is here to avoid the generation of a default
    // offline static destructor by the compiler
}


//
// Default Functions for LI-1, 2 Primitives -
//     No need to override if not implementing the Primitives
//     Default LI-3 functions remain as errors
//

// ********** LI1 ********** //

//    Raster Operations

int XglDpCtx2d::li1NewFrame(void)
{
    return 0;
}

int XglDpCtx2d::li1CopyBuffer(Xgl_bounds_i2d*, Xgl_pt_i2d*, XglRaster*)
{
    return 0;
}

int XglDpCtx2d::li1GetPixel(Xgl_pt_i2d*, Xgl_color*, Xgl_boolean*)
{
    return 0;
}

int XglDpCtx2d::li1Image(Xgl_pt_f2d*, Xgl_bounds_i2d*, XglRaster*)
{
    return 0;
}

int XglDpCtx2d::li1SetMultiPixel(Xgl_usgn32, Xgl_pt_i2d*, Xgl_color*)
{
    return 0;
}

int XglDpCtx2d::li1SetPixel(Xgl_pt_i2d*, Xgl_color*)
{
    return 0;
}

int XglDpCtx2d::li1SetPixelRow(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32, Xgl_color*)
{
    return 0;
}


//    Rendering Primitives

int XglDpCtx2d::li1AnnotationText(void*, Xgl_pt_f2d*, Xgl_pt_f2d*)
{
    return 0;
}

int XglDpCtx2d::li1MultiArc(XglConicData2d*)
{
    return 0;
}

int XglDpCtx2d::li1MultiCircle(XglConicData2d*)
{
    return 0;
}

int XglDpCtx2d::li1MultiMarker(XglPrimData*)
{
    return 0;
}

int XglDpCtx2d::li1MultiPolyline(XglPrimData*)
{
    return 0;
}

int XglDpCtx2d::li1MultiRectangle(XglRectData2d*)
{
    return 0;
}

int XglDpCtx2d::li1MultiSimplePolygon(XglPrimData*)
{
    return 0;
}

int XglDpCtx2d::li1NurbsCurve(XglNurbsCurveData*, void*)
{
    return 0;
}

int XglDpCtx2d::li1Polygon(XglPrimData*)
{
    return 0;
}

int XglDpCtx2d::li1StrokeText(void*, Xgl_pt_f2d*, Xgl_pt_f3d*)
{
    return 0;
}

int XglDpCtx2d::li1Flush(Xgl_usgn32)
{
    return 0;
}

int XglDpCtx2d::li1PickBufferFlush()
{
    return 0;
}


// ********** LI2 ********** //

int XglDpCtx2d::li2MultiSimplePolygon(XglPrimData*)
{
    return 0;
}

int XglDpCtx2d::li2GeneralPolygon(XglPrimData*)
{
    return 0;
}

int XglDpCtx2d::li2MultiPolyline(XglPrimData*)
{
    return 0;
}

int XglDpCtx2d::li2MultiDot(XglPrimData*)
{
    return 0;
}

int XglDpCtx2d::li2MultiRect(XglRectData2d*)
{
    return 0;
}

int XglDpCtx2d::li2MultiEllipse(XglConicData2d*)
{
    return 0;
}

int XglDpCtx2d::li2MultiEllipticalArc(XglConicData2d*)
{
    return 0;
}


// Li3 functions *must* be subclassed by Dp.
// Calling these default implementations is an error.

void XglDpCtx2d::li3CopyFromDpBuffer(const Xgl_bounds_i2d* ,
                                     const Xgl_pt_i2d*,
                                     Xgl_buffer_sel,
                                     XglPixRectMem*)
{

    XGLI_DI_ERROR(ctx->getSysState(), "di-40", XGL_2D_CTX,
		  "XglDpCtx2d::li3CopyFromDpBuffer", NULL);
}

void XglDpCtx2d::li3CopyToDpBuffer(const Xgl_bounds_i2d*,
                                   const Xgl_pt_i2d*,
                                   Xgl_buffer_sel,
                                   const XglPixRectMem*)
{
    XGLI_DI_ERROR(ctx->getSysState(), "di-40", XGL_2D_CTX,
		  "XglDpCtx2d::li3CopyToDpBuffer", NULL);

}

void XglDpCtx2d::li3MultiDot(const XglPrimData*, const Xgl_color*)
{
    XGLI_DI_ERROR(ctx->getSysState(), "di-40", XGL_2D_CTX,
		  "XglDpCtx2d::li3MultiDot", NULL);
}

Xgl_usgn32 XglDpCtx2d::li3Vector(const Xgli_vector_2d*, const Xgl_color*)
{
    XGLI_DI_ERROR(ctx->getSysState(), "di-40", XGL_2D_CTX,
		  "XglDpCtx2d::li3Vector", NULL);
    return 0;
}
    
void XglDpCtx2d::li3MultiSpan(const Xgli_span_list_2d*, const Xgl_color*)
{
    XGLI_DI_ERROR(ctx->getSysState(), "di-40", XGL_2D_CTX,
		  "XglDpCtx2d::li3MultiSpan", NULL);
}
    


static Xgli_vector_control_2d	vc;
static Xgli_span_control_2d	sc;

const Xgli_vector_control_2d&
XglDpCtx2d::li3GetVectorControl() const
{
    XGLI_DI_ERROR(ctx->getSysState(), "di-40", XGL_2D_CTX,
		  "XglDpCtx2d::li3GetVectorControl", NULL);
    return vc;

}

const Xgli_span_control_2d&
XglDpCtx2d::li3GetSpanControl() const
{
    XGLI_DI_ERROR(ctx->getSysState(), "di-40", XGL_2D_CTX,
		  "XglDpCtx2d::li3GetSpanControl", NULL);
    return sc;

}

void XglDpCtx2d::li3SetVectorControl(const Xgli_vector_control_2d&)
{
    XGLI_DI_ERROR(ctx->getSysState(), "di-40", XGL_2D_CTX,
		  "XglDpCtx2d::li3SetVectorControl", NULL);

}

void XglDpCtx2d::li3SetSpanControl(const Xgli_span_control_2d& )
{
    XGLI_DI_ERROR(ctx->getSysState(), "di-40", XGL_2D_CTX,
		  "XglDpCtx2d::li3SetSpanControl", NULL); 
}


