/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gx3dLi1GetPixel.cc	1.12	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/SysState.h"
#include "xgli/utils.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PipeCtx3d.h"
#include "xgli/StrokeGroup3d.h"
#include "xgli/RasterWin.h"
#include "xgli/ViewCache3d.h"
#include "DpCtx3dGx.h" 

int XglDpCtx3dGx::li1GetPixel(Xgl_pt_i2d* pos, Xgl_color* color, Xgl_boolean* obscured)
{
    //TODO:This version doesn't take double buffering into account
    TRACE("XglDpCtx3dGx::li1GetPixel");

    *obscured = TRUE; //assume it's invisible until proven otherwise
    XglDrawable* drawable = itfMgr->getDevice()->getDrawable();
    sharedLi1GetPixel(drawable, pos, color, obscured); //get the pixel
    return(1);
}
