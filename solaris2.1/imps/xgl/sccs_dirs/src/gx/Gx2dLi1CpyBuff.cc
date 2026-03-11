/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gx2dLi1CpyBuff.cc	1.10	92/10/23 SMI"	/* SOURCE	*/

#include "DpCtx2dGx.h" 
#include "xgli/ItfMgr2d.h"
#include "xgli/Context2d.h"

int XglDpCtx2dGx::li1CopyBuffer(Xgl_bounds_i2d* bounds, Xgl_pt_i2d* pt,
				XglRaster* ras)
{
    TRACE("XglDpCtx2dGx::li1CopyBuffer");

    XglDrawable* drawable = itfMgr->getDevice()->getDrawable();

    //Update relevant attributes
    if(udTable.primOrUpdateTableChanged() || //prim or attrs changed
       hardware->getLastDpCtx() != this) {
	updateGeneral(udTable, refDpCtx);
	hardware->setBlitRop(gctx->getRop());
	hardware->setLastDpCtx(this);
    }

    WIN_LOCK(drawable);
    if(drawable->clipChanged() || (hardware->getLastDrawable() != drawable)) {
	updateWinPixRect(drawable);
	hardware->setLastDrawable(drawable);
    }
    //if not a fb->fb copy, do with refDpCtx
    if(!sharedLi1CopyBuffer(drawable, bounds, pt, ras)) {
	hardware->waitforidle();
	refDpCtx.li1CopyBufferMemToFB((XglContext*)ctx, bounds, pt, ras);
    }
    WIN_UNLOCK(drawable);
    return 1; //done, one way or another
}
