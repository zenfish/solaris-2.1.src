/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gx2dLi3Vec.cc	1.21	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/utils.h"
#include "xgli/Li3Structs2d.h"
#include "xgli/PrimData.h"
#include "xgli/Context2d.h"
#include "xgli/ItfMgr2d.h"
#include "DpCtx2dGx.h"
#include "xgli/RasterWin.h"
#include "DpCtx2dGx.h"
#include "DpDevGx.h"



Xgl_usgn32
XglDpCtx2dGx::li3Vector(const Xgli_vector_2d* vector, const Xgl_color* color)
{

    TRACE("XglDpCtx2dGx::li3Vector");

    Xgl_usgn32 count;

    XglDrawable* drawable = itfMgr->getDevice()->getDrawable();
    // lock before getting cliplists, window positions or rendering
    WIN_LOCK(drawable);

    if(drawable->windowIsObscured()) { //window covered or closed
	WIN_UNLOCK(drawable);
	return 0; //count 0 if nothing rendered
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
    hardware->waitforidle(); //before accessing dumb frame buffer
    count = refDpCtx.li3Vector(vector, color);
    WIN_UNLOCK(drawable);
    return count;

}

void XglDpCtx2dGx::li3SetVectorControl(const Xgli_vector_control_2d& vc)
{
    TRACE("XglDpCtx3dGx::li2SetVectorControl");
    refDpCtx.li3SetVectorControl(vc);
}

const Xgli_vector_control_2d& XglDpCtx2dGx::li3GetVectorControl() const
{
    TRACE("XglDpCtx3dGx::li3GetVectorControl");
    return refDpCtx.li3GetVectorControl();
}
