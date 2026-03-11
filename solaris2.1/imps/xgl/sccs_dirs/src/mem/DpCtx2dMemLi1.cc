/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */
#pragma ident   "@(#)DpCtx2dMemLi1.cc 1.6     92/10/23 SMI"        /* SOURCE       */

#include "DpCtx2dMem.h"
#include "DpDevMem.h"
#include "xgli/Drawable.h"
#include "xgli/RasterMem.h"
#include "xgli/Context2d.h"
#include "xgli/ViewCache2d.h"

int XglDpCtx2dMem::li1NewFrame(void)
{
    int	       l;

    l = setUpLock();

    if (l) 
        refDpCtx.li1NewFrame(&(viewGrpItf->getViewportDc()),
			     ctx->getNewFrameAction(),
			     (Xgl_color*) &(ctx->getBackgroundColor()));
    
    WIN_UNLOCK(dr);

    return 1;
}

int XglDpCtx2dMem::li1CopyBuffer(Xgl_bounds_i2d*	src_rect,
				 Xgl_pt_i2d*		dest_pos,
				 XglRaster*		src_ras)
{
    int	       l;

    if (src_ras->getObjType() == XGL_WIN_RAS) {

	return 1;
    }
    
    l = setUpLock();

    if (l)
	refDpCtx.li1CopyBufferMemToFB((XglContext*)ctx,
				      src_rect,
				      dest_pos,
				      src_ras);
    
    WIN_UNLOCK(dr);

    return 1;
}

int XglDpCtx2dMem::li1GetPixel(Xgl_pt_i2d* pt,
			       Xgl_color* color,
			       Xgl_boolean* vis)
{
    int	       l;

    l = setUpLock();

    if (l)
        *vis = refDpCtx.li1GetPixel(pt, color);
    
    WIN_UNLOCK(dr);

    return 1;			     
}
    
int XglDpCtx2dMem::li1SetPixel(Xgl_pt_i2d* pt, Xgl_color* c)
{
    int	       l;

    l = setUpLock();

    if (l)
        refDpCtx.li1SetPixel(pt, c);
    
    WIN_UNLOCK(dr);
    return 1;			     
}

int XglDpCtx2dMem::li1SetMultiPixel(Xgl_usgn32	count,
				    Xgl_pt_i2d* pt,
				    Xgl_color*	color)
{
    int	       l;

    l = setUpLock();

    if (l)
        refDpCtx.li1SetMultiPixel(count, pt, color);
    
    WIN_UNLOCK(dr);
    return 1;			     
}


int XglDpCtx2dMem::li1SetPixelRow(Xgl_usgn32 stcol, Xgl_usgn32 row,
				  Xgl_usgn32 count, Xgl_color* colors)
{
    int	       l;

    l = setUpLock();

    if (l)
        refDpCtx.li1SetPixelRow(stcol, row, count,colors);
    
    WIN_UNLOCK(dr);
    return 1;			     
}
