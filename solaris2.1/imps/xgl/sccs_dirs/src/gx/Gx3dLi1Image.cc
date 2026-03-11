/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gx3dLi1Image.cc	1.5	92/10/23 SMI"	/* SOURCE	*/


#include "xgli/SysState.h"
#include "xgli/utils.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PipeCtx3d.h"
#include "xgli/UpdateTableMasks.h"
#include "xgli/UpdateTableMasks3d.h"
#include "xgli/Device.h"
#include "xgli/PgonClass.h"
#include "xgli/Utils3d.h"  //for utility definitions
#include "xgli/PrimData.h" //for edges
#include "DpCtx3dGx.h" 

extern Xgl_boolean XgliUtModelClipPoint(XglContext3d*,
					XglViewGrp3dItf*, 
					Xgl_pt_f3d*);

int XglDpCtx3dGx::li1Image(Xgl_pt_f3d* pos, Xgl_bounds_i2d* rect, 
			   XglRaster* srcras)
{

    TRACE("XglDpCtx3dGx::li1Image");

    if (udTable.primOrUpdateTableChanged() ||
	prevPtType != XGL_PT_F3D ||
	hardware->getLastDpCtx() != this) { //last context wasn't this one
	updateGeneral(udTable, refDpCtx);
	updateXform(XGL_PT_F3D);
	//update state
	hardware->setLastDpCtx(this);
	prevPtType = XGL_PT_F3D;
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

    if(ctx->getModelClipPlaneNum()) {
	if(!XgliUtModelClipPoint(ctx, viewGrpItf, pos)) {
	    WIN_UNLOCK(drawable);
	    return 1; //point clipped out; you're done
	}
    }
    GxAddr tec = hardware->getTec();
    GxAddr fbc = hardware->getFbc();

    //Transform the point and view clip
    TEC_FLOAT(tec, L_TEC_FPOINTABSZ) = pos->z;
    TEC_FLOAT(tec, L_TEC_FPOINTABSY) = pos->y;
    TEC_FLOAT(tec, L_TEC_FPOINTABSX) = pos->x;

    if(!(tec[L_TEC_CLIPCHECK] & L_TEC_ACC_Z_INSIDE)) {
	WIN_UNLOCK(drawable);
	return 1; //point zclipped, done
    }

    if(tec[L_TEC_CLIPCHECK] & L_TEC_TEC_EXCEPTION){
	hardware->restoreGxStatus(tec_clipcheck);
	WIN_UNLOCK(drawable);

	return 0;
    }

    //read back transformed point

    Xgl_pt_i2d xformpos; //transformed point
    xformpos.y = fbc[L_FBC_Y0];
    xformpos.x = fbc[L_FBC_X0];

    Xgl_z_comp_method zcomp = ctx->getZBufferCompMethod();

    if(zcomp != XGL_Z_COMP_NEVER || //if you need to zcompare
       zcomp != XGL_Z_COMP_ALWAYS) {
	WIN_UNLOCK(drawable);// lock before getting cliplists
	return 0; //zcompare not supported TODO: error message
    }    


    //call copy buffer with transformed point
    //NOTE: double level of WINLOCK during copybuffer call
    li1CopyBuffer(rect, &xformpos, srcras);

    WIN_UNLOCK(drawable);// lock before getting cliplists
    return 1; //successful completion
}
