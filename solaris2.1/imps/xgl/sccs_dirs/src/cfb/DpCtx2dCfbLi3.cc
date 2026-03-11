/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpCtx2dCfbLi3.cc	1.6	92/10/23 SMI"	/* SOURCE	*/

#include "DpCtx2dCfb.h"
#include "DpDevCfb.h"
#include "xgli/Drawable.h"
#include "xgli/RasterWin.h"


void XglDpCtx2dCfb::li3MultiDot(const XglPrimData* 	pd,
				const Xgl_color*   	color)
{

    int	       l;

    l = setUpLock();

    if (l)
        refDpCtx.li3MultiDot((XglPrimData*)pd, color);
    
    WIN_UNLOCK(dr);


}
				


const Xgli_vector_control_2d&
XglDpCtx2dCfb::li3GetVectorControl() const
{
    return refDpCtx.li3GetVectorControl();
}

void  XglDpCtx2dCfb::li3SetVectorControl(const Xgli_vector_control_2d& vc)
{
    refDpCtx.li3SetVectorControl(vc);
}


Xgl_usgn32 XglDpCtx2dCfb::li3Vector(const Xgli_vector_2d*	vector,
				    const Xgl_color*	color)
{
    int			l;
    Xgl_usgn32		count;

    l = setUpLock();

    if (l)
	count = refDpCtx.li3Vector(vector, color);
    else
	count = 0;
    
    WIN_UNLOCK(dr);

    return count;
}



const Xgli_span_control_2d&
XglDpCtx2dCfb::li3GetSpanControl() const
{
    return refDpCtx.li3GetSpanControl();
}

void  XglDpCtx2dCfb::li3SetSpanControl(const Xgli_span_control_2d& sc)
{
    refDpCtx.li3SetSpanControl(sc);
}


void XglDpCtx2dCfb::li3MultiSpan(const Xgli_span_list_2d*	span_list,
				 const Xgl_color* 		color)
{
    int	       l;

    l = setUpLock();

    if (l)
	refDpCtx.li3MultiSpan(span_list, color);
    
    WIN_UNLOCK(dr);

}


void
XglDpCtx2dCfb::li3CopyFromDpBuffer(const Xgl_bounds_i2d* 	src_rect,
				   const Xgl_pt_i2d*		dest_pos,
				   Xgl_buffer_sel		sel,
				   XglPixRectMem*		buf)

{
    int	       l;

    l = setUpLock();

    if (l)
	refDpCtx.li3CopyFromDpBuffer(src_rect, dest_pos, sel, buf);
    
    WIN_UNLOCK(dr);

}



void
XglDpCtx2dCfb::li3CopyToDpBuffer(const Xgl_bounds_i2d* 	src_rect,
				 const Xgl_pt_i2d*		dest_pos,
				 Xgl_buffer_sel		sel,
				 const XglPixRectMem*		buf)

{
    int	       l;

    l = setUpLock();

    if (l)
	refDpCtx.li3CopyToDpBuffer(src_rect, dest_pos, sel, (XglPixRectMem*)buf);
    
    WIN_UNLOCK(dr);

}



