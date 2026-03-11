/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpCtx3dCfb.cc	1.6	92/10/23 SMI"	/* SOURCE	*/

#include "DpCtx3dCfb.h"
#include "DpDevCfb.h"
#include "xgli/RasterWin.h"
#include "xgli/Drawable.h"
#include "xgli/Context3d.h"

XglDpCtx3dCfb::XglDpCtx3dCfb(XglDpDevCfb* dD,
			     XglContext3d* c) :
	     XglDpCtx3d(c),
	     refDpCtx((XglRaster*)dD->getDevice(), c)
{
    dpDev = dD;
    dr = dpDev->getDevice()->getDrawable();

    refDpCtx.setImagePixRect(dpDev->getWinPixRect());
    refDpCtx.setZbufferPixRect(dpDev->getZbufferPixRect());
    refDpCtx.setAccumBufferPixRect(dpDev->getAccumBufferPixRect());
}

XglDpCtx3dCfb::~XglDpCtx3dCfb()
{

}

int XglDpCtx3dCfb::setUpLock()
{
    if ((((XglContext3d*)ctx)->getHlhsrMode() == XGL_HLHSR_Z_BUFFER) &&
	(dpDev->getAllocatedZBuffer() == FALSE)) {
	dpDev->turnOnZBuffer();
    }
    
    refDpCtx.checkUpdate(&udTable);
    
    WIN_LOCK(dr);
    if (dr->windowIsObscured()) {
	/* window covered or closed; don't do anything */
	return 0;
    }
    if (dr->clipChanged()) {
	dpDev->reactToWindowChange();
    }
    return 1;

}
