/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GsLi1CopyBuffer.cc	1.2	92/10/23 SMI"	/* SOURCE	*/

//
// Filename: GsLi1CopyBuffer.cc
//

#include "xgli/utils.h"
#include "DpCtx2dGs.h"
#include "DpCtx3dGs.h"
#include "GsMac.h"
 

int
XglDpCtxGs::sharedLi1CopyBuffer(
    Xgl_bounds_i2d* rect,
    Xgl_pt_i2d*	    pos)
{
    TRACE("XglDpCtxGs::sharedCopyBuffer()");

    // TODO: handle (reject) copy from other frame buffers

    //
    // Return if src raster is not our FB.
    //
    if (ras->getObjType() != XGL_WIN_RAS)
        return 0;

    // TODO: Set "do accum buffer" bit here, or in calling function?

    //
    // Check type of source buffer.
    //
    switch(ras->getSourceBuffer()) {
        case XGL_BUFFER_SEL_NONE:
        case XGL_BUFFER_SEL_Z:        // Z buffer handled through RefDpCtx.
        case XGL_BUFFER_SEL_ACCUM:    // Accum buffer handled through RefDpCtx.
	    return 0; 
    }
    //
    // Only operation left is XGL_BUFFER_SEL_DRAW or XGL_BUFFER_SEL_DISPLAY
    //

    //
    // Check destination type of rendering requested.
    //
    switch(gs_ctx->getRenderBuffer()) { //check type of rendering requested
        case XGL_RENDER_NONE:
        case XGL_BUFFER_SEL_Z:        // Z buffer rop through RefDpCtx.
        case XGL_BUFFER_SEL_ACCUM:    // Accum buffer rop through RefDpCtx.
	return 0;
    } 
    //
    // Only type left is XGL_RENDER_DRAW_BUFFER or XGL_RENDER_DISPLAY_BUFFER
    //

    TRACE("XglDpCtxGs::sharedLi1CopyBuffer() -- acceled. NOT IMPLEMENTED");

    // Use GP3_PR_ROP_FF for 24 bit, GP1_PR_ROP for 8 bit.

    return 1;
}
