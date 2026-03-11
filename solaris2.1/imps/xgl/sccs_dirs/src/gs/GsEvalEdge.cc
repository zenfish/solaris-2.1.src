/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GsEvalEdge.cc	1.11	92/10/23 SMI"	/* SOURCE	*/

//
// Filename:	GsEvalEdge.cc
//
// Purpose:	This is a C++ source file that contains routines used
//		to handle context updates to the Edge attribute group.
//

#include "xgli/UpdateTable.h"
#include "DpCtxGs.h"
#include "GsMac.h"

//
// XglDpCtxGs::updateEdgeAttrs
//
//	This 3D function is called whenever the update table indicates that
//	an attribute in the edge attribute group has changed.
//

void
XglDpCtxGs::updateEdgeAttrs(
    Xgl_usgn32		upd_bits,	// Attributes which have changed
    XglUpdateTable&	udTable)        // Passed to handle both 2D and 3D case
{
    TRACE("XglDpCtxGs::updateEdgeAttrs()");

    if ((upd_bits & XGLI_EDGE_AA_BLEND_EQ_MASK) ||
        (upd_bits & XGLI_EDGE_AA_FILTER_WIDTH_MASK)) {
        //
        // We don't do any AntiAliasing.
        //
        if ((gs_ctx->getEdgeAaBlendEq() != XGL_BLEND_NONE) ||
            (gs_ctx->getEdgeAaFilterWidth() > 1.0))
	    cache->no_accel_edge |= GS_ACCEL_EDGE_ANTI_ALIASING;
	else
	    cache->no_accel_edge &= ~GS_ACCEL_EDGE_ANTI_ALIASING;

	TRACE("\t\t- Edge antialiasing");
    }

    if (upd_bits & XGLI_EDGE_WIDTH_SCALE_FACTOR_MASK) {
        //
        // Set new GS edge width.
        //
        short edge_width = (short)gs_ctx->getEdgeWidthScaleFactor();
	if (edge_width == 0) edge_width = 1;

        XGLI_GS_GPSI_MAKE_ROOM (gpsiDevInfo, WORD_SIZE * 3);
        *gpsiDevInfo->current_ptr++ = GP1_SET_LINE_WIDTH;
        *gpsiDevInfo->current_ptr++ = edge_width;
        *gpsiDevInfo->current_ptr++ = 0;

        // Keep vector_width available TODO possbily remove?
        cache->vector_width = edge_width;

	TRACE("\t\t- Edge width");
    }

    if (upd_bits & XGLI_EDGE_COLOR_MASK) {
	//
        // Set cache to indicate that no line color is loaded
	// so next time context color is requested, it is retreived from
	// the edge. Setting ..._COLOR_UNDEFINED here will set the
	// color in the primative. We could have set the color here,
	// but we will deferr until in primative. This way, color is
	// set in one place.
	//
        XGLI_GS_GPSI_SET_COLOR_FLAG(cache, XGLI_GS_GP_COLOR_UNDEFINED);

	TRACE("\t\t- Edge color");
    }

    //
    // Clear the attributes that have been processed.
    // Or, could clear all attrs: udTable.clearEdgeGroup(-1)
    //
    udTable.clearEdgeGroup(XGLI_GS_EDGE_CONCERN_ATTRS);

} // End of XglDpCtxGs::updateEdgeAttrs
