/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gx2dLi3Mdot.cc	1.22	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/utils.h"
#include "xgli/Li3Structs2d.h"
#include "xgli/PrimData.h"

#include "xgli/Context2d.h"
#include "xgli/ItfMgr2d.h"
#include "xgli/Drawable.h"
#include "xgli/RasterWin.h"
#include "DpCtx2dGx.h"
#include "DpDevGx.h"


void
XglDpCtx2dGx::li3MultiDot(const XglPrimData* pd, const Xgl_color* color)
{
    TRACE("XglDpCtx2dGx::li3MultiDot");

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
    refDpCtx.li3MultiDot((XglPrimData*)pd, color);

    WIN_UNLOCK(drawable);
}

