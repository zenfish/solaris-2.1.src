/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gs2dLi3.cc	1.10	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/Drawable.h"
#include "xgli/RasterWin.h"
#include "DpDevGs.h"
#include "DpCtx2dGs.h"
#include "GsMac.h"


void 
XglDpCtx2dGs::li3MultiDot(
    const XglPrimData* 	pd,
    const Xgl_color*   	color)
{
    TRACE("XglDpCtx2dGs::li3MultiDot()");

    //
    // Update necessary changed attributes.
    //
    updateChangedAttrs(&XglDpCtx2dGs::handleGeneralAttrChanges,
                       XGLI_GS_USE_VIEW_DC_TO_CC);

    XGLI_GS_LI3_HANDLE_WIN(dr, dpDev, ; );

    refDpCtx.li3MultiDot((XglPrimData*)pd, color);
}
				


const Xgli_vector_control_2d&
XglDpCtx2dGs::li3GetVectorControl() const
{
    TRACE("XglDpCtx2dGs::li3GetVectorControl()");
    return refDpCtx.li3GetVectorControl();
}


void  XglDpCtx2dGs::li3SetVectorControl(
    const Xgli_vector_control_2d& vc)
{
    TRACE("XglDpCtx2dGs::li3SetVectorControl()");
    refDpCtx.li3SetVectorControl(vc);
}


Xgl_usgn32 
XglDpCtx2dGs::li3Vector(
    const Xgli_vector_2d*	vector,
    const Xgl_color*		color)
{
    TRACE("XglDpCtx2dGs::li3Vector()");

    Xgl_usgn32 count = 0;

    //
    // Update necessary changed attributes.
    //
    updateChangedAttrs(&XglDpCtx2dGs::handleGeneralAttrChanges,
                       XGLI_GS_USE_VIEW_DC_TO_CC);

    XGLI_GS_LI3_HANDLE_WIN(dr, dpDev, 0; );

    count = refDpCtx.li3Vector(vector, color);
    
    return count;
}


const Xgli_span_control_2d&
XglDpCtx2dGs::li3GetSpanControl() const
{
    TRACE("XglDpCtx2dGs::li3GetSpanControl()");
    return refDpCtx.li3GetSpanControl();
}


void  
XglDpCtx2dGs::li3SetSpanControl(
    const Xgli_span_control_2d& sc)
{
    TRACE("XglDpCtx2dGs::li3SetSpanControl()");
    refDpCtx.li3SetSpanControl(sc);
}


void 
XglDpCtx2dGs::li3MultiSpan(
    const Xgli_span_list_2d*	span_list,
    const Xgl_color* 		color)
{
    TRACE("XglDpCtx2dGs::li3MultiSpan()");

    //
    // Update necessary changed attributes.
    //
    updateChangedAttrs(&XglDpCtx2dGs::handleGeneralAttrChanges,
                       XGLI_GS_USE_VIEW_DC_TO_CC);

    XGLI_GS_LI3_HANDLE_WIN(dr, dpDev, ; );

    refDpCtx.li3MultiSpan(span_list, color);
}


void
XglDpCtx2dGs::li3CopyFromDpBuffer(
    const Xgl_bounds_i2d* src_rect,
    const Xgl_pt_i2d*	  dest_pos,
    Xgl_buffer_sel	  sel,
    XglPixRectMem*	  buf)

{
    TRACE("XglDpCtx2dGs::li3CopyFromDpBuffer()");

    //
    // Update necessary changed attributes.
    //
    updateChangedAttrs(&XglDpCtx2dGs::handleGeneralAttrChanges,
                       XGLI_GS_USE_VIEW_DC_TO_CC);

    XGLI_GS_LI3_HANDLE_WIN(dr, dpDev, ; );

    refDpCtx.li3CopyFromDpBuffer(src_rect, dest_pos, sel, buf);
}


void
XglDpCtx2dGs::li3CopyToDpBuffer(
    const Xgl_bounds_i2d* src_rect,
    const Xgl_pt_i2d*	  dest_pos,
    Xgl_buffer_sel	  sel,
    const XglPixRectMem*  buf)

{
    TRACE("XglDpCtx2dGs::li3CopyToDpBuffer()");

    //
    // Update necessary changed attributes.
    //
    updateChangedAttrs(&XglDpCtx2dGs::handleGeneralAttrChanges,
                       XGLI_GS_USE_VIEW_DC_TO_CC);

    XGLI_GS_LI3_HANDLE_WIN(dr, dpDev, ; );

    refDpCtx.li3CopyToDpBuffer(src_rect, dest_pos, sel, (XglPixRectMem*)buf);
}
