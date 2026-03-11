/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpCtx2dLi3Gs.cc	1.4	92/10/23 SMI"	/* SOURCE	*/

#include "DpCtx2dGs.h"
#include "DpDevGs.h"
#include "xgli/Drawable.h"
#include "xgli/RasterWin.h"


void 
XglDpCtx2dGs::li3MultiDot(
    const XglPrimData* 	pd,
    const Xgl_color*   	color)
{
    if (setUpLock())
        refDpCtx.li3MultiDot((XglPrimData*)pd, color);
    
    WIN_UNLOCK(dr);
}
				


const Xgli_vector_control_2d&
XglDpCtx2dGs::li3GetVectorControl() const
{
    return refDpCtx.li3GetVectorControl();
}


void  XglDpCtx2dGs::li3SetVectorControl(
    const Xgli_vector_control_2d& vc)
{
    refDpCtx.li3SetVectorControl(vc);
}


Xgl_usgn32 
XglDpCtx2dGs::li3Vector(
    const Xgli_vector_2d*	vector,
    const Xgl_color*		color)
{
    Xgl_usgn32 count = 0;

    if (setUpLock())
	count = refDpCtx.li3Vector(vector, color);
    
    WIN_UNLOCK(dr);

    return count;
}


const Xgli_span_control_2d&
XglDpCtx2dGs::li3GetSpanControl() const
{
    return refDpCtx.li3GetSpanControl();
}


void  
XglDpCtx2dGs::li3SetSpanControl(
    const Xgli_span_control_2d& sc)
{
    refDpCtx.li3SetSpanControl(sc);
}


void 
XglDpCtx2dGs::li3MultiSpan(
    const Xgli_span_list_2d*	span_list,
    const Xgl_color* 		color)
{
    if (setUpLock())
	refDpCtx.li3MultiSpan(span_list, color);
    
    WIN_UNLOCK(dr);
}
