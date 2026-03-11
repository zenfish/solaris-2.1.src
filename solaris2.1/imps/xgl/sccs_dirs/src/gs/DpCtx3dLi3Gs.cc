/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpCtx3dLi3Gs.cc	1.4	92/10/23 SMI"	/* SOURCE	*/

#include "DpCtx3dGs.h"
#include "DpDevGs.h"
#include "xgli/Drawable.h"
#include "xgli/RasterWin.h"


const Xgli_dot_control_3d&
XglDpCtx3dGs::li3GetDotControl() const
{
    return refDpCtx.li3GetDotControl();
}


void  
XglDpCtx3dGs::li3SetDotControl(
    const Xgli_dot_control_3d& vc)
{
    refDpCtx.li3SetDotControl(vc);
}


void 
XglDpCtx3dGs::li3MultiDot(
    const XglPrimData* 	pd,
    const Xgl_color*   	color,
    int*		picked)
{
    if (setUpLock())
        refDpCtx.li3MultiDot((XglPrimData*)pd, color, picked);
    
    WIN_UNLOCK(dr);
}
				

const Xgli_vector_control_3d&
XglDpCtx3dGs::li3GetVectorControl() const
{
    return refDpCtx.li3GetVectorControl();
}


void  
XglDpCtx3dGs::li3SetVectorControl(
    const Xgli_vector_control_3d& vc)
{
    refDpCtx.li3SetVectorControl(vc);
}


Xgl_usgn32 
XglDpCtx3dGs::li3Vector(
    const Xgli_vector_3d*	vector,
    const Xgl_color*		color,
    int*			picked)
{
    Xgl_usgn32 count = 0;

    if (setUpLock())
	count = refDpCtx.li3Vector(vector, color, picked);
    
    WIN_UNLOCK(dr);

    return count;
}


const Xgli_span_control_3d&
XglDpCtx3dGs::li3GetSpanControl() const
{
    return refDpCtx.li3GetSpanControl();
}


void  
XglDpCtx3dGs::li3SetSpanControl(
    const Xgli_span_control_3d& sc)
{
    refDpCtx.li3SetSpanControl(sc);
}


void 
XglDpCtx3dGs::li3MultiSpan(
    const Xgli_span_list_3d*	span_list,
    const Xgl_color* 		color,
    int*			picked)
{
    if (setUpLock())
	refDpCtx.li3MultiSpan(span_list, color, picked);
    
    WIN_UNLOCK(dr);
}
