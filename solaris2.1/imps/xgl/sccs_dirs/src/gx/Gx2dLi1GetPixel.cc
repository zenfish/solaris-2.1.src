/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gx2dLi1GetPixel.cc	1.11	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/SysState.h"
#include "xgli/utils.h"
#include "xgli/Context2d.h"
#include "xgli/ItfMgr2d.h"
#include "xgli/PipeCtx2d.h"
#include "xgli/StrokeGroup.h"
#include "xgli/RasterWin.h"
#include "xgli/ViewCache2d.h"
#include "DpCtx2dGx.h" 

int XglDpCtx2dGx::li1GetPixel(Xgl_pt_i2d* pos, Xgl_color* color, Xgl_boolean* obscured)
{
    //TODO:This version doesn't take double buffering into account
    TRACE("XglDpCtx2dGx::li1GetPixel");

    *obscured = TRUE; //assume it's invisible until proven otherwise
    //connect to DGA
    XglDrawable* drawable = itfMgr->getDevice()->getDrawable();
    sharedLi1GetPixel(drawable, pos, color, obscured); //get pixel
    return(1);
}
