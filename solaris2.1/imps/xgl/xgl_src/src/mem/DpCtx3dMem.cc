/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpCtx3dMem.cc	1.6	92/10/23 SMI"	/* SOURCE	*/

#include "DpCtx3dMem.h"
#include "DpDevMem.h"
#include "xgli/RasterMem.h"
#include "xgli/Drawable.h"
#include "xgli/Context3d.h"

XglDpCtx3dMem::XglDpCtx3dMem(XglDpDevMem* dD,
			     XglContext3d* c) :
	     XglDpCtx3d(c),
	     refDpCtx((XglRaster*)dD->getDevice(), c)
{
    dpDev = dD;
    dr = dpDev->getDevice()->getDrawable();

    refDpCtx.setImagePixRect(dpDev->getImageBufferPixRect());
    refDpCtx.setZbufferPixRect(dpDev->getZBufferPixRect());
    refDpCtx.setAccumBufferPixRect(dpDev->getAccumBufferPixRect());

}

XglDpCtx3dMem::~XglDpCtx3dMem()
{

}

int XglDpCtx3dMem::setUpLock()
{
    if ((((XglContext3d*)ctx)->getHlhsrMode() == XGL_HLHSR_Z_BUFFER) &&
	(dpDev->getAllocatedZBuffer() == FALSE)) {
	dpDev->turnOnZBuffer();
    }
	    
    refDpCtx.checkUpdate(&udTable);
    
    WIN_LOCK(dr);
    if (dr->clipChanged()) {
	dpDev->reactToMemdowChange();
    }
    return 1;

}
