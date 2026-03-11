/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gx2dLi1SetPixel.cc	1.13	92/10/23 SMI"	/* SOURCE	*/


#include "xgli/SysState.h"
#include "xgli/utils.h"
#include "xgli/Context2d.h"
#include "xgli/ItfMgr2d.h"
#include "xgli/PipeCtx2d.h"
#include "xgli/StrokeGroup.h"
#include "xgli/RasterWin.h"
#include "xgli/ViewCache2d.h"
#include "xgli/Cmap.h"
#include "DpMgrGx.h"
#include "DpDevGx.h"
#include "DpCtx2dGx.h" 
#include "GxRegs.h"
#include "GxMac.h"

int XglDpCtx2dGx::li1SetPixel(Xgl_pt_i2d* pos, Xgl_color* color)
{
    TRACE("XglDpCtx2dGx::li1SetPixel");

    //connect to DGA
    XglDrawable* drawable = itfMgr->getDevice()->getDrawable();

    //Update relevant attributes
    if(udTable.primOrUpdateTableChanged() || //prim or attrs changed
       hardware->getLastDpCtx() != this) {
	updateGeneral(udTable, refDpCtx);
	hardware->setLineRop(gctx->getRop());
	hardware->setLastDpCtx(this);
    }

    if(rendermode == XGL_RENDER_NONE) return 1;

    WIN_LOCK(drawable);
    if(drawable->clipChanged() || (hardware->getLastDrawable() != drawable)) {
	updateWinPixRect(drawable);
	hardware->setLastDrawable(drawable);
    }
    sharedLi1SetPixel(drawable, pos, color);
    WIN_UNLOCK(drawable);
    return 1;
}
