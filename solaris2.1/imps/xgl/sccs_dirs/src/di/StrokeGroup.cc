/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)StrokeGroup.cc	1.28	92/10/23 SMI"

#include "xgli/utils.h"
#include "xgli/StrokeGroup.h"
#include "xgli/Context.h"


//
// Constructors
//
XglStrokeGroup::XglStrokeGroup(XglContext* ctx_ptr, Xgli_stroke_ids id)
{
    TRACE("XglStrokeGroup::XglStrokeGroup");
    // TODO: Check if to start with we need to mark everything as changed
    strokeMaskBits = Xgl_usgn32 (-1);
    strokeId = id;
    verNum   = Xgl_usgn32 (0);
    ctx              = ctx_ptr;

    // Set the defaults for stroke
    if (strokeId == XGLI_LINE) {
        altColor         = ctx->getLineAltColor();
        aaBlendEq        = ctx->getLineAaBlendEq();
        aaFilterWidth    = ctx->getLineAaFilterWidth();
        aaFilterShape    = ctx->getLineAaFilterShape();
        cap              = ctx->getLineCap();
        color            = ctx->getLineColor();
        colorSelector    = ctx->getLineColorSelector();
        flagMask         = XGL_DRAW_EDGE;
        expectedFlagValue= XGL_DRAW_EDGE;
        join             = ctx->getLineJoin();
        miterLimit       = ctx->getLineMiterLimit();
        pattern          = ctx->getLinePattern();
        style            = ctx->getLineStyle();
        widthScaleFactor = ctx->getLineWidthScaleFactor();
    }
    else if (strokeId == XGLI_EDGE) {
        altColor         = ctx->getEdgeAltColor();
        aaBlendEq        = ctx->getEdgeAaBlendEq();
        aaFilterWidth    = ctx->getEdgeAaFilterWidth();
        aaFilterShape    = ctx->getEdgeAaFilterShape();
        cap              = ctx->getEdgeCap(); 
        color            = ctx->getEdgeColor();
        colorSelector    = XGL_LINE_COLOR_CONTEXT;
        flagMask         = XGL_DRAW_EDGE|XGL_EDGE_IS_INTERNAL;
        expectedFlagValue=XGL_DRAW_EDGE;
        join             = ctx->getEdgeJoin(); 
        miterLimit       = ctx->getEdgeMiterLimit();
        pattern          = ctx->getEdgePattern();
        style            = ctx->getEdgeStyle();
        widthScaleFactor = ctx->getEdgeWidthScaleFactor();
    }
    // NOTE: Hollow surf front StrokeGroup is only used in LI2
    else if (strokeId == XGLI_HOLLOW_SURF_FRONT) {
        altColor         = ctx->getSurfFrontColor();
        aaBlendEq        = ctx->getSurfAaBlendEq();
        aaFilterWidth    = ctx->getSurfAaFilterWidth();
        aaFilterShape    = ctx->getSurfAaFilterShape();
        cap              = ctx->getLineCap(); 
        color            = ctx->getSurfFrontColor();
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
    else if (strokeId == XGLI_MARKER) {
        altColor         = ctx->getMarkerColor();
        aaBlendEq        = ctx->getMarkerAaBlendEq();
        aaFilterWidth    = ctx->getMarkerAaFilterWidth();
        aaFilterShape    = ctx->getMarkerAaFilterShape();
        cap              = ctx->getLineCap();
        color            = ctx->getMarkerColor();
        if (ctx->getMarkerColorSelector() == XGL_MARKER_COLOR_CONTEXT) {
            colorSelector  = XGL_LINE_COLOR_CONTEXT;
        }
        else {
            colorSelector = XGL_LINE_COLOR_VERTEX;
        }
        flagMask         = 0; // Should never be used
        expectedFlagValue= 0; // Should never be used
        join             = ctx->getLineJoin();
        miterLimit       = ctx->getLineMiterLimit();
        pattern          = NULL;
        style            = ctx->getLineStyle();
        widthScaleFactor = ctx->getLineWidthScaleFactor();
    }
    else if (strokeId == XGLI_TEXT) {
        altColor         = ctx->getStextColor();
        aaBlendEq        = ctx->getStextAaBlendEq();
        aaFilterWidth    = ctx->getStextAaFilterWidth();
        aaFilterShape    = ctx->getStextAaFilterShape();
        cap              = ctx->getLineCap();
        color            = ctx->getStextColor();
        colorSelector    = XGL_LINE_COLOR_CONTEXT;
        flagMask         = 0; // Should never be used
        expectedFlagValue= 0; // Should never be used
        join             = ctx->getLineJoin();
        miterLimit       = ctx->getLineMiterLimit();
        pattern          = NULL;
        style            = ctx->getLineStyle();
        widthScaleFactor = ctx->getLineWidthScaleFactor();
    }

}


