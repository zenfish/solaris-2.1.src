/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpCtx2dMem.cc	1.6	92/10/23 SMI"	/* SOURCE	*/

#include "DpCtx2dMem.h"
#include "DpDevMem.h"
#include "xgli/Drawable.h"
#include "xgli/RasterMem.h"


XglDpCtx2dMem::XglDpCtx2dMem(XglDpDevMem* dD,
			     XglContext2d* c) :
	     XglDpCtx2d(c),
	     refDpCtx((XglRaster*)dD->getDevice(), c)
{
    dpDev = dD;
    dr = dpDev->getDevice()->getDrawable();

    refDpCtx.setImagePixRect(dpDev->getImageBufferPixRect());

}

XglDpCtx2dMem::~XglDpCtx2dMem()
{

}

int XglDpCtx2dMem::setUpLock()
{
    refDpCtx.checkUpdate(&udTable);
    
    WIN_LOCK(dr);

    if (dr->clipChanged()) {
	dpDev->reactToMemdowChange();
    }
    return 1;

}


