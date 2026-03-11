/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_SWPCTX3DDEFINLINE_H
#define _XGLI_SWPCTX3DDEFINLINE_H

#pragma ident	"@(#)SwpCtx3dDefInline.h 1.7     92/10/23 SMI"


// 
// This file is included by SwpCtx3dDef.h.
// It should never be included on its own.
//

// set vector control within MultiPolyline, set once per primitive call

#include "xgli/StrokeGroup3d.h"
#include "xgli/ItfMgr3d.h"

//
// Internal Functions
//

inline
void XglSwpCtx3dDef::setDotControl()
{
    Xgli_dot_control_3d dot_control;

    if ((dot_control.aa_info.blend_eq = ctx->getMarkerAaBlendEq()) == XGL_BLEND_NONE) 
        dot_control.do_aa = FALSE;
    else {
        dot_control.do_aa = TRUE;
        dot_control.aa_info.filter_shape = ctx->getMarkerAaFilterShape();
    }

    // this need to be set even for BLEND_NONE to properly "undraw" the marker if needed
    dot_control.aa_info.filter_width = ctx->getMarkerAaFilterWidth();

    itfMgr->li3SetDotControl(dot_control);
}


//
// XglSwpCtx3dDef::setVectorControl:
//     pass in vec_control so that the structure can be used to
//     set alt_color control for depth-cued non-interp lines
//     (depth-cue mode on but depth-cue interp FALSE).
//
inline 
void XglSwpCtx3dDef::setVectorControl(Xgli_vector_control_3d& vec_control) 
{
    const XglStrokeGroup3d*  curr_stroke = ctx->getCurrentStroke();

    if ((vec_control.line_style_info.line_style = curr_stroke->getStyle()) != XGL_LINE_SOLID) {
        vec_control.line_style_info.pattern = curr_stroke->getPattern();
        if (vec_control.line_style_info.line_style == XGL_LINE_ALT_PATTERNED) {
            vec_control.line_style_info.alt_color = &(curr_stroke->getAltColor()) ;
        }
    }

    // TODO: what to do with transparency for hollow

    if ((vec_control.blend_info.aa_info.blend_eq = curr_stroke->getAaBlendEq()) == XGL_BLEND_NONE) 
        vec_control.blend_type = XGLI_BLEND_TYPE_NONE;
    else {
        vec_control.blend_type = XGLI_BLEND_TYPE_AA;
        vec_control.blend_info.aa_info.filter_shape = curr_stroke->getAaFilterShape();
    }

    // this need to be set even for BLEND_NONE to properly "undraw" the line if needed
    vec_control.blend_info.aa_info.filter_width = curr_stroke->getAaFilterWidth();

    // TODO: handle do_dc_offset in LI2?

    itfMgr->li3SetVectorControl(vec_control);
}



#endif  /* _XGLI_SWPCTX3DDEFINLINE_H */
