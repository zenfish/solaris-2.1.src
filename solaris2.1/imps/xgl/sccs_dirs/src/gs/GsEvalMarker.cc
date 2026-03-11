/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GsEvalMarker.cc	1.14	92/10/23 SMI"	/* SOURCE	*/

//
// Filename:	GsEvalMarker.cc
//
// Purpose:	This is a C++ source file that contains routines used
//		to handle context updates to the Marker attribute group.
//

#include "xgli/UpdateTable.h"
#include "xgli/Marker.h"
#include "DpCtxGs.h"
#include "GsMac.h"


int xgli_gs_gpsi_map_marker_desc(XglMarker*);

//
// XglDpCtxGs::updateMarkerAttrs
//
//	This shared 2/3D function is called whenever the update table 
//      indicates that an attribute in the marker attribute group has changed.
//

void
XglDpCtxGs::updateMarkerAttrs(
    Xgl_usgn32		   upd_bits,	// Attributes which have changed
    XglUpdateTable&        udTable)     // Passed to handle both 2D and 3D case
{
    TRACE("XglDpCtxGs::updateMarkerAttrs()");

    // 
    // These are *not* checked since we can get them from the context 
    // just as fast as if we cached them here.
    //   - marker color selector
    // 

    if (upd_bits & (XGLI_MARKER_AA_BLEND_EQ_MASK | 
		    XGLI_MARKER_AA_FILTER_WIDTH_MASK)) {
	//
	// We don't do any AntiAliasing.
	//
	if ((gs_ctx->getMarkerAaBlendEq() != XGL_BLEND_NONE) ||
	    (gs_ctx->getMarkerAaFilterWidth() > 1.0))
	    cache->no_accel_marker |= GS_ACCEL_MARKER_ANTI_ALIASING;
	else
	    cache->no_accel_marker &= ~GS_ACCEL_MARKER_ANTI_ALIASING;

	TRACE("\t\t- Marker antialiasing");
    }

    if (upd_bits & (XGLI_MARKER_MASK | XGLI_MARKER_SCALE_FACTOR_MASK)) {

        XglMarker* marker = gs_ctx->getMarker();
        cache->marker_type = xgli_gs_gpsi_map_marker_desc(marker);

        //
        // Unaccelerated markers handled by software:
        //   - User defined markers causes system hangs
        //     (bugid: ?) ucode bug?
        //     User defined markers are defined as GP1_MARKER_LINE
        //
        if (cache->marker_type == GP1_MARKER_LINE) {
            cache->no_accel_marker |= GS_ACCEL_MARKER_USER_DEFINED;
	    cache->marker_size = 0;
        } else {
            cache->no_accel_marker &= ~GS_ACCEL_MARKER_USER_DEFINED;
            cache->marker_size = 2;        // Size specified by GS
	}

        if (cache->marker_type == GP1_MARKER_LINE)
	    cache->marker_scale = 1;
        else {
            cache->marker_scale = (int)(gs_ctx->getMarkerScaleFactor() +1) >> 1;
	    if (cache->marker_scale == 0) cache->marker_scale = 1;
        }

        //
        // Workaround for ucode bug where scale 0 markers don't render.
        // This is a GS microcode bug: 1065672.
        cache->marker_type = cache->marker_scale > 0 ? cache->marker_type
				                         :
				                       GP1_MARKER_PHIGS_DOT;
	TRACE("\t\t- Marker change | marker scale");
    }

    if (upd_bits & XGLI_MARKER_COLOR_MASK) {

	//
        // Set cache to indicate that no line color is loaded
	// so next time context color is requested, it is retreived from
	// the stroke. Setting ..._COLOR_UNDEFINED here will set the
	// color in the primative. We could have set the color here,
	// but we will deferr until in primative. This way, color is
	// set in one place.
	//
        XGLI_GS_GPSI_SET_COLOR_FLAG(cache, XGLI_GS_GP_COLOR_UNDEFINED);

	TRACE("\t\t - Marker color");
    }

    //
    // Clear markerGroup attributes which changed.
    // Or, could clear all attrs: udTable.clearMarkerGroup(-1)
    //
    udTable.clearMarkerGroup(XGLI_GS_MARKER_CONCERN_ATTRS);
}


//
// xgli_gs_gpsi_map_marker_desc -
//  Convert marker description from XGL to GP format.
//
int xgli_gs_gpsi_map_marker_desc(XglMarker* desc)
{
    if (desc == xgl_marker_dot)
        return(GP1_MARKER_PHIGS_DOT);
    else if (desc == xgl_marker_plus)
        return(GP1_MARKER_PHIGS_PLUS);
    else if (desc == xgl_marker_asterisk)
        return(GP1_MARKER_PHIGS_STAR);
    else if (desc == xgl_marker_circle)
        return(GP1_MARKER_PHIGS_CIRCLE);
    else if (desc == xgl_marker_cross)
        return(GP1_MARKER_PHIGS_CROSS);
    else if (desc == xgl_marker_square)
        return(GP1_MARKER_PHIGS_SQUARE);
    else if (desc == xgl_marker_bowtie_ne)
        return(GP1_MARKER_PHIGS_BOW_NE);
    else if (desc == xgl_marker_bowtie_nw)
        return(GP1_MARKER_PHIGS_BOW_NW);
    else
        return(GP1_MARKER_LINE);
}
