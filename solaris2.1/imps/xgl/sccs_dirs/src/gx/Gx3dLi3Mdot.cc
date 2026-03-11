/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gx3dLi3Mdot.cc	1.11	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/utils.h"
#include "xgli/Li3Structs3d.h"
#include "xgli/PrimData.h"
#include "xgli/Drawable.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/RasterWin.h"
#include "DpCtx3dGx.h"
#include "DpDevGx.h"

void XglDpCtx3dGx::li3MultiDot(const XglPrimData* pd,
			       const Xgl_color* color,
			       Xgl_boolean* picked)
{
    TRACE("XglDpCtx3dGx::li3MultiDot");

    XglDrawable* drawable = itfMgr->getDevice()->getDrawable();
    WIN_LOCK(drawable);//lock before rendering

    if(drawable->windowIsObscured()) { //window covered or closed
	WIN_UNLOCK(drawable);
	return;
    }
    if (udTable.primOrUpdateTableChanged() || //prim or attrs changed
	hardware->getLastDpCtx() != this) { //last ctx used not this one
	updateGeneral(udTable, refDpCtx);
	hardware->setLastDpCtx(this);
    }

    if(drawable->clipChanged() || //if window changed
       hardware->getLastDrawable() != drawable) { //or switch windows
	updateWinPixRect(drawable); //update win Pixrect with win coords
	hardware->setLastDrawable(drawable);
    }
    hardware->waitforidle(); //must be idle before accessing dumb frame buffer
    refDpCtx.li3MultiDot((XglPrimData*)pd, color, picked);

    WIN_UNLOCK(drawable);
}

void XglDpCtx3dGx::li3SetDotControl(const Xgli_dot_control_3d& dc)
{
    TRACE("XglDpCtx3dGx::li3SetDotControl");
    refDpCtx.li3SetDotControl(dc);
}

const Xgli_dot_control_3d& XglDpCtx3dGx::li3GetDotControl() const
{
    TRACE("XglDpCtx3dGx::li3GetDotControl");
    return refDpCtx.li3GetDotControl();
}
