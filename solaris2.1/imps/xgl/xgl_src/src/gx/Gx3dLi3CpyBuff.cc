/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gx3dLi3CpyBuff.cc	1.3	92/10/23 SMI"	/* SOURCE	*/


#include "xgli/utils.h"
#include "xgli/Li3Structs3d.h"
#include "xgli/PrimData.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/RasterWin.h"
#include "DpCtx3dGx.h"
#include "DpDevGx.h"

void XglDpCtx3dGx::li3CopyFromDpBuffer(const Xgl_bounds_i2d* src_rect,
					   const Xgl_pt_i2d* dst_pos,
					   Xgl_buffer_sel sel,
					   XglPixRectMem* buf)
{
    TRACE("XglDpCtx3dGx::li3CopyFromDpBuffer");

    XglDrawable* drawable = itfMgr->getDevice()->getDrawable();
    WIN_LOCK(drawable);// lock before getting cliplists, window pos or render

    if(drawable->windowIsObscured()) { //window covered or closed; don't draw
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
    hardware->waitforidle();
    refDpCtx.li3CopyFromDpBuffer(src_rect, dst_pos, sel, buf);

    WIN_UNLOCK(drawable);
}

void XglDpCtx3dGx::li3CopyToDpBuffer(const Xgl_bounds_i2d* src_rect,
					   const Xgl_pt_i2d* dst_pos,
					   Xgl_buffer_sel sel,
					   const XglPixRectMem* buf)
{
    TRACE("XglDpCtx3dGx::li3CopyToDpBuffer");

    XglDrawable* drawable = itfMgr->getDevice()->getDrawable();
    WIN_LOCK(drawable);// lock before getting cliplists, window pos or render

    if(drawable->windowIsObscured()) { //window covered or closed; don't draw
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
    refDpCtx.li3CopyToDpBuffer(src_rect, dst_pos, sel, buf);

    WIN_UNLOCK(drawable);
}
