/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GsEvalStroke.cc	1.3	92/10/23 SMI"	/* SOURCE	*/

//
// Filename:	GsEvalStroke.cc
//
// Purpose:	This is a C++ source file that contains routines used
//		to handle context updates to the Stroke attribute group.
//

#include "xgli/StrokeGroup.h"
#include "xgli/UpdateTable3d.h"
#include "xgli/LinePattern.h"
#include "DpCtxGs.h"
#include "GsMac.h"


//
// Only accelerate 1 GS pixel width lines.
// No accel if line>=2 and ((cap not BUTT)or(cap not JOIN_DEVICE)).
//
#define XGLI_GS_NOT_ACCEL_STROKE(cur_stroke)		\
    ((cur_stroke->getWidthScaleFactor() >= 2.0) && 	\
     ((cur_stroke->getCap()  != XGL_CAP_BUTT) || 	\
      (cur_stroke->getJoin() != XGL_JOIN_DEVICE)))	\


//
// XglDpCtxGs::updateStrokeAttrs
//
//	This 3D function is called whenever the update table indicates that
//	an attribute in the line attribute group has changed.
//

void
XglDpCtxGs::updateStrokeAttrs(
    Xgl_usgn32		   upd_bits,	// Attributes which have changed
    const XglStrokeGroup*  cur_stroke,
    XglUpdateTable&        udTable)     // Passed to handle both 2D and 3D case
{
    TRACE("XglDpCtxGs::updateStrokeAttrs()");

    if (upd_bits & (XGLI_LINE_AA_BLEND_EQ_MASK | 
		    XGLI_LINE_AA_FILTER_WIDTH_MASK)) {
        //
        // We don't do any AntiAliasing.
        //
        if ((cur_stroke->getAaBlendEq() != XGL_BLEND_NONE) ||
            (cur_stroke->getAaFilterWidth() > 1.0))
	    cache->no_accel_stroke |= GS_ACCEL_STROKE_ANTI_ALIASING;
	else
	    cache->no_accel_stroke &= ~GS_ACCEL_STROKE_ANTI_ALIASING;

	TRACE("\t\t- Stroke antialiasing");
    }

    if (upd_bits & (XGLI_LINE_WIDTH_SCALE_FACTOR_MASK | XGLI_LINE_JOIN_MASK | 
	            XGLI_LINE_CAP_MASK)) {

        if (XGLI_GS_NOT_ACCEL_STROKE(cur_stroke) && ! XGLI_GS_DO_EDGES(cache))
	    cache->no_accel_stroke |= GS_ACCEL_STROKE_WIDTH;
        else {
	    cache->no_accel_stroke &= ~GS_ACCEL_STROKE_WIDTH;

            // Set new GS stroke width.
            short stroke_width = (short)cur_stroke->getWidthScaleFactor();
	    if (stroke_width == 0) stroke_width = 1;

            XGLI_GS_GPSI_MAKE_ROOM (gpsiDevInfo, WORD_SIZE * 3);
            *gpsiDevInfo->current_ptr++ = GP1_SET_LINE_WIDTH;
            *gpsiDevInfo->current_ptr++ = stroke_width;
            *gpsiDevInfo->current_ptr++ = 0;

            // Keep vector_width available TODO possbily remove?
            cache->vector_width = stroke_width;
	}

	TRACE("\t\t- Stroke (width | join | cap)");
    }

    if (upd_bits & XGLI_LINE_COLOR_MASK) {
	//
        // Set cache to indicate that no line color is loaded
	// so next time context color is requested, it is retreived from
	// the stroke. Setting ..._COLOR_UNDEFINED here will set the
	// color in the primative. We could have set the color here,
	// but we will deferr until in primative. This way, color is
	// set in one place.
	//
        XGLI_GS_GPSI_SET_COLOR_FLAG(cache, XGLI_GS_GP_COLOR_UNDEFINED);

	TRACE("\t\t- Stroke color");
    }

    //
    // Clear the attributes that have been processed.
    // Or, could clear all attrs: udTable.clearStrokeGroup(-1)
    //
    udTable.clearLineGroup(XGLI_GS_STROKE_CONCERN_ATTRS);

} // End of XglDpCtxGs::updateStrokeAttrs


//
// xgli_gs_gpsi_set_line_pattern - Sets the current line pattern in the GS
//
// Given the current Gpsi_dev_info and an XglLinePattern, set the GS to the
// specified line pattern and updates the cache to point to the line
// pattern object.
//
int xgli_gs_gpsi_set_line_pattern(Gpsi_dev_info   *gpsi_dev_info,
                                  Gpsi_ctx_cache  *cache,
				  XglLinePattern*  lpat_obj)
{
    register Gpsi_dev_info   *gpsiDevInfo = gpsi_dev_info;
    register int              i;            // Counter
    register int              lpat_length;  // Number of line pattern segments
    register int              tmp_length;
    register Shmem_t         *ptr;

    //
    // Assign object to cache
    //
    cache->lpat = (Xgl_lpat)lpat_obj;

    //
    // A NULL object means no line pattern - set to solid
    //
    if (lpat_obj == NULL) {
        // Make room for the four GPSI commands
        XGLI_GS_GPSI_MAKE_ROOM (gpsiDevInfo, 4 * WORD_SIZE);

        ptr = gpsiDevInfo->current_ptr;

        *ptr++ = GP1_SET_LINE_TEX;
        *ptr++ = 0;
        *ptr++ = 0;
        *ptr++ = 0;

        gpsiDevInfo->current_ptr = ptr;

        return (0);
    }

    //
    // See if pattern will fit - GPSI can hold pattern with 16 segments */
    //
    tmp_length = (int)lpat_obj->getActualDataSize();
    if ((lpat_length = tmp_length) > 16) { 
        // !! truncate for now
        lpat_length = 16;
        // Set flag used for determine if need to use HW or SW renderer
        // cache->update_flags |= XGLI_GP_UPDATE_LPAT_OVR_FLW;
        // return 0;
    }
    //
    // Reset flag used for to determine if need to use HW or SW renderer
    // cache->update_flags &= ~XGLI_GP_UPDATE_LPAT_OVR_FLW;
    //

    //
    // Make room for the four GPSI commands and the pattern
    //
    XGLI_GS_GPSI_MAKE_ROOM (gpsiDevInfo, (4 + lpat_length) * WORD_SIZE);

    ptr = gpsiDevInfo->current_ptr;

    *ptr++ = GP1_SET_LINE_TEX;

    const float *user_data = lpat_obj->getActualData();

    for (i = 0; i < tmp_length; i++)
        *ptr++ = (short)user_data[i];

    *ptr++ = NULL;
    *ptr++ = (short)lpat_obj->getOffset();

    //
    // Check for line angle correction
    //
    if (lpat_obj->getStyle() == XGL_LPAT_BALANCED_SEGMENT)
        *ptr++ = 0x2000;
    else
        *ptr++ = 0x0000;

    gpsiDevInfo->current_ptr = ptr;

  return 1;
}
