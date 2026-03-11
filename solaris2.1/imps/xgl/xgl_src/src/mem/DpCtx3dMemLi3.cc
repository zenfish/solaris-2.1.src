/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpCtx3dMemLi3.cc	1.6	92/10/23 SMI"	/* SOURCE	*/


#include "DpCtx3dMem.h"
#include "DpDevMem.h"
#include "xgli/Drawable.h"
#include "xgli/RasterMem.h"


const Xgli_dot_control_3d&
XglDpCtx3dMem::li3GetDotControl() const
{
    return refDpCtx.li3GetDotControl();
}

void  XglDpCtx3dMem::li3SetDotControl(const Xgli_dot_control_3d& vc)
{
    refDpCtx.li3SetDotControl(vc);
}


void XglDpCtx3dMem::li3MultiDot(const XglPrimData* 	pd,
				const Xgl_color*   	color,
				int*			picked)
{

    int	       l;

    l = setUpLock();

    if (l)
        refDpCtx.li3MultiDot((XglPrimData*)pd, color, picked);
    
    WIN_UNLOCK(dr);


}
				


const Xgli_vector_control_3d&
XglDpCtx3dMem::li3GetVectorControl() const
{
    return refDpCtx.li3GetVectorControl();
}

void  XglDpCtx3dMem::li3SetVectorControl(const Xgli_vector_control_3d& vc)
{
    refDpCtx.li3SetVectorControl(vc);
}


Xgl_usgn32 XglDpCtx3dMem::li3Vector(const Xgli_vector_3d*	vector,
				    const Xgl_color*		color,
				    int*			picked)
{
    int			l;
    Xgl_usgn32		count;


    l = setUpLock();

    if (l)
	count = refDpCtx.li3Vector(vector, color, picked);
    else
	count = 0;
    
    WIN_UNLOCK(dr);

    return count;
}



const Xgli_span_control_3d&
XglDpCtx3dMem::li3GetSpanControl() const
{
    return refDpCtx.li3GetSpanControl();
}

void  XglDpCtx3dMem::li3SetSpanControl(const Xgli_span_control_3d& sc)
{
    refDpCtx.li3SetSpanControl(sc);
}


void XglDpCtx3dMem::li3MultiSpan(const Xgli_span_list_3d*	span_list,
				 const Xgl_color* 		color,
				 int*				picked)
{
    int	       l;

    l = setUpLock();

    if (l)
	refDpCtx.li3MultiSpan(span_list, color, picked);
    
    WIN_UNLOCK(dr);

}



void
XglDpCtx3dMem::li3CopyFromDpBuffer(const Xgl_bounds_i2d* 	src_rect,
				   const Xgl_pt_i2d*		dest_pos,
				   Xgl_buffer_sel		sel,
				   XglPixRectMem*		buf)

{
    int	       l;

    l = setUpLock();

    if ((sel == XGL_BUFFER_SEL_ACCUM) &&
	(dpDev->getAllocatedAccumBuffer() == FALSE)){
	dpDev->turnOnAccumBuffer();
    }
    else if ((sel == XGL_BUFFER_SEL_Z) &&
	(dpDev->getAllocatedZBuffer() == FALSE)){
	dpDev->turnOnZBuffer();
    }
    if (l)
	refDpCtx.li3CopyFromDpBuffer(src_rect, dest_pos, sel, buf);
    
    WIN_UNLOCK(dr);

}



void
XglDpCtx3dMem::li3CopyToDpBuffer(const Xgl_bounds_i2d* 	src_rect,
				 const Xgl_pt_i2d*		dest_pos,
				 Xgl_buffer_sel		sel,
				 const XglPixRectMem*	buf)

{
    int	       l;

    l = setUpLock();
    if ((sel == XGL_BUFFER_SEL_ACCUM) &&
	(dpDev->getAllocatedAccumBuffer() == FALSE)){
	dpDev->turnOnAccumBuffer();
    }
    else if ((sel == XGL_BUFFER_SEL_Z) &&
	(dpDev->getAllocatedZBuffer() == FALSE)){
	dpDev->turnOnZBuffer();
    }

    if (l)
	refDpCtx.li3CopyToDpBuffer(src_rect, dest_pos, sel,
				   (XglPixRectMem*)buf);
    
    WIN_UNLOCK(dr);

}



