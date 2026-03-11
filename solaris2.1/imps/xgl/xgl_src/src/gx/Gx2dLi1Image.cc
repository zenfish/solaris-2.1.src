/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gx2dLi1Image.cc	1.4	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/SysState.h"
#include "xgli/utils.h"
#include "xgli/Context2d.h"
#include "xgli/ItfMgr2d.h"
#include "xgli/PipeCtx2d.h"
#include "xgli/UpdateTableMasks.h"
#include "xgli/Device.h"
#include "xgli/PgonClass.h"
#include "DpCtx2dGx.h" 
#include <string.h>

int XglDpCtx2dGx::li1Image(Xgl_pt_f2d* pos, Xgl_bounds_i2d* rect, 
			   XglRaster* srcras)
{

    TRACE("XglDpCtx2dGx::li1Image");

    if (udTable.primOrUpdateTableChanged() ||
	prevPtType != XGL_PT_F2D ||
	hardware->getLastDpCtx() != this) { //last context wasn't this one
	updateGeneral(udTable, refDpCtx);
	updateXform(XGL_PT_F2D);
	//update state
	hardware->setLastDpCtx(this);
	prevPtType = XGL_PT_F2D;
    }

    if(rendermode == XGL_RENDER_NONE) return 1; //don't draw anything

    XglDrawable* drawable = itfMgr->getDevice()->getDrawable();

    WIN_LOCK(drawable);// lock before getting cliplists

    if(drawable->windowIsObscured()) { //window covered or closed
	WIN_UNLOCK(drawable);
	return 1;
    }
    if(drawable->clipChanged() || (hardware->getLastDrawable() != drawable)) {
	updateWinPixRect(drawable);
	hardware->setLastDrawable(drawable);
    }

    GxAddr tec = hardware->getTec();
    GxAddr fbc = hardware->getFbc();

    //Transform the point and view clip
    TEC_FLOAT(tec, L_TEC_FPOINTABSY) = pos->y;
    TEC_FLOAT(tec, L_TEC_FPOINTABSX) = pos->x;

    if(tec[L_TEC_CLIPCHECK] & L_TEC_TEC_EXCEPTION){
	hardware->restoreGxStatus(tec_clipcheck);
	WIN_UNLOCK(drawable);

	return 0;
    }

    //read back transformed point

    Xgl_pt_i2d xformpos; //transformed point
    xformpos.y = fbc[L_FBC_Y0];
    xformpos.x = fbc[L_FBC_X0];

    //call copy buffer with transformed point
    //NOTE: double level of WINLOCK during copybuffer call
    li1CopyBuffer(rect, &xformpos, srcras);

    WIN_UNLOCK(drawable);// lock before getting cliplists
    return 1; //successful completion
}
