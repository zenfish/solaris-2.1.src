/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpCtx2dCfb.cc	1.7	92/10/23 SMI"	/* SOURCE	*/

#include "DpCtx2dCfb.h"
#include "DpDevCfb.h"
#include "xgli/Drawable.h"
#include "xgli/RasterWin.h"


XglDpCtx2dCfb::XglDpCtx2dCfb(XglDpDevCfb* dD,
			     XglContext2d* c) :
	     XglDpCtx2d(c),
	     refDpCtx((XglRaster*)dD->getDevice(), c)
{
    dpDev = dD;
    dr = dpDev->getDevice()->getDrawable();

    refDpCtx.setImagePixRect(dpDev->getWinPixRect());

}

XglDpCtx2dCfb::~XglDpCtx2dCfb()
{

}

int XglDpCtx2dCfb::setUpLock()
{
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


