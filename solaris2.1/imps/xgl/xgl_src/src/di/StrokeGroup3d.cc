/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)StrokeGroup3d.cc	1.20	92/10/23 SMI"

#include "xgli/StrokeGroup3d.h"
#include "xgli/Context3d.h"


//
// Constructor Definition
//
#ifdef XGL_CC21
XglStrokeGroup3d::XglStrokeGroup3d(XglContext3d* ctx, XglStrokeGroup::Xgli_stroke_ids id):XglStrokeGroup((XglContext*)ctx, id)
#else
XglStrokeGroup3d::XglStrokeGroup3d(XglContext3d* ctx, Xgli_stroke_ids id):XglStrokeGroup((XglContext*)ctx, id)
#endif
{
    TRACE("XglStrokeGroup3d::XglStrokeGroup3d");

    // NOTE: Hollow surf back StrokeGroup is only used in LI2
    if (strokeId == XGLI_HOLLOW_SURF_BACK) {
        altColor         = ctx->getSurfBackColor();
        aaBlendEq        = ctx->getSurfAaBlendEq();
        aaFilterWidth    = ctx->getSurfAaFilterWidth();
        aaFilterShape    = ctx->getSurfAaFilterShape();
        cap              = ctx->getLineCap(); 
        color            = ctx->getSurfBackColor();
        // changed to correct value before using this group
        colorSelector    = XGL_LINE_COLOR_CONTEXT;
        flagMask         = XGL_EDGE_IS_INTERNAL;
        expectedFlagValue=0;
        join             = ctx->getLineJoin(); 
        miterLimit       = ctx->getLineMiterLimit();
        pattern          = NULL;
        style            = ctx->getLineStyle();
        widthScaleFactor = ctx->getLineWidthScaleFactor();
    }

    if (id == XGLI_LINE) {
        colorInterp = ctx->getLineColorInterp();
    }
    else {
        colorInterp = FALSE;
    }
    if (id != XGLI_EDGE) {
        dcOffset = XGLI_DC_OFFSET_NONE;
    }
    else {
       dcOffset = XGLI_DC_OFFSET_FRONT;
    }
}




