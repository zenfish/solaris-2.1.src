/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gs3dLi3.cc	1.9	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/Drawable.h"
#include "xgli/RasterWin.h"
#include "DpDevGs.h"
#include "DpCtx3dGs.h"
#include "GsMac.h" 


const Xgli_dot_control_3d&
XglDpCtx3dGs::li3GetDotControl() const
{
    TRACE("XglDpCtx3dGs::li3GetDotControl()");
    return refDpCtx.li3GetDotControl();
}


void  
XglDpCtx3dGs::li3SetDotControl(
    const Xgli_dot_control_3d& vc)
{
    TRACE("XglDpCtx3dGs::li3SetDotControl()");
    refDpCtx.li3SetDotControl(vc);
}


void 
XglDpCtx3dGs::li3MultiDot(
    const XglPrimData* 	pd,
    const Xgl_color*   	color,
    int*		picked)
{
    TRACE("XglDpCtx3dGs::li3MultiDot()");

    //
    // Update necessary changed attributes.
    //
    updateChangedAttrs3d(&XglDpCtx3dGs::handleGeneralAttrChanges,
                         XGLI_GS_USE_VIEW_DC_TO_CC);

    XGLI_GS_LI3_HANDLE_WIN(dr, dpDev, ; );

    refDpCtx.li3MultiDot((XglPrimData*)pd, color, picked);
}
				

const Xgli_vector_control_3d&
XglDpCtx3dGs::li3GetVectorControl() const
{
    TRACE("XglDpCtx3dGs::li3GetVectorControl()");
    return refDpCtx.li3GetVectorControl();
}


void  
XglDpCtx3dGs::li3SetVectorControl(
    const Xgli_vector_control_3d& vc)
{
    TRACE("XglDpCtx3dGs::li3SetVectorControl()");
    refDpCtx.li3SetVectorControl(vc);
}


Xgl_usgn32 
XglDpCtx3dGs::li3Vector(
    const Xgli_vector_3d*	vector,
    const Xgl_color*		color,
    int*			picked)
{
    TRACE("XglDpCtx3dGs::li3Vector()");

    Xgl_usgn32 count = 0;

    //
    // Update necessary changed attributes.
    //
    updateChangedAttrs3d(&XglDpCtx3dGs::handleGeneralAttrChanges,
                         XGLI_GS_USE_VIEW_DC_TO_CC);

    XGLI_GS_LI3_HANDLE_WIN(dr, dpDev, 0; );

    count = refDpCtx.li3Vector(vector, color, picked);

    return count;
}


const Xgli_span_control_3d&
XglDpCtx3dGs::li3GetSpanControl() const
{
    TRACE("XglDpCtx3dGs::li3GetSpanControl()");
    return refDpCtx.li3GetSpanControl();
}


void  
XglDpCtx3dGs::li3SetSpanControl(
    const Xgli_span_control_3d& sc)
{
    TRACE("XglDpCtx3dGs::li3SetSpanControl()");
    refDpCtx.li3SetSpanControl(sc);
}


void 
XglDpCtx3dGs::li3MultiSpan(
    const Xgli_span_list_3d*	span_list,
    const Xgl_color* 		color,
    int*			picked)
{
    TRACE("XglDpCtx3dGs::li3MultiSpan()");

    //
    // Update necessary changed attributes.
    //
    updateChangedAttrs3d(&XglDpCtx3dGs::handleGeneralAttrChanges,
                         XGLI_GS_USE_VIEW_DC_TO_CC);

    XGLI_GS_LI3_HANDLE_WIN(dr, dpDev, ; );

    refDpCtx.li3MultiSpan(span_list, color, picked);
}


void
XglDpCtx3dGs::li3CopyFromDpBuffer(
    const Xgl_bounds_i2d* src_rect,
    const Xgl_pt_i2d*	  dest_pos,
    Xgl_buffer_sel	  sel,
    XglPixRectMem*	  buf)
{
    TRACE("XglDpCtx3dGs::li3CopyFromDpBuffer()");

    if ((sel == XGL_BUFFER_SEL_ACCUM) &&
	(dpDev->getAllocatedAccumBuffer() == FALSE)) {
	dpDev->turnOnAccumBuffer();

    } else if ((sel == XGL_BUFFER_SEL_Z) &&
	       (dpDev->getAllocatedZBuffer() == FALSE)) {
	dpDev->turnOnZBuffer();
    }

    refDpCtx.li3CopyFromDpBuffer(src_rect, dest_pos, sel, buf);
}


void
XglDpCtx3dGs::li3CopyToDpBuffer(
    const Xgl_bounds_i2d* src_rect,
    const Xgl_pt_i2d*	  dest_pos,
    Xgl_buffer_sel	  sel,
    const XglPixRectMem*  buf)
{
    TRACE("XglDpCtx3dGs::li3CopyToDpBuffer()");

    if ((sel == XGL_BUFFER_SEL_ACCUM) &&
	(dpDev->getAllocatedAccumBuffer() == FALSE)) {
	dpDev->turnOnAccumBuffer();

    } else if ((sel == XGL_BUFFER_SEL_Z) &&
	(dpDev->getAllocatedZBuffer() == FALSE)) {
	dpDev->turnOnZBuffer();
    }

    refDpCtx.li3CopyToDpBuffer(src_rect, dest_pos, sel, (XglPixRectMem*)buf);
}

