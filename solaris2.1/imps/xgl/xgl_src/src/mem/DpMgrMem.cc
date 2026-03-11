/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpMgrMem.cc	1.6	92/10/23 SMI"	/* SOURCE	*/


 
#include "xgli/SysState.h"
#include "xgli/Raster.h"
#include "xgli/utils.h"
#include "DpMgrMem.h" 
#include "DpDevMem.h"
class XglDpDev;



XglDpMgrMem::XglDpMgrMem()
{
    

}

XglDpMgrMem::~XglDpMgrMem()
{
    
}




XglDpDev* XglDpMgrMem::createDpDev(XglDevice* dev, Xgl_obj_desc* desc)
{
    TRACE("XglDpMgrMem::createDpDev");

    if (desc && desc->win_ras.type == XGL_WIN_BACKING_STORE)
	((XglRaster*)dev)->setDoPixelMapping(TRUE);
    else
	((XglRaster*)dev)->setDoPixelMapping(FALSE);
    
    XglDpDevMem*	mem = new XglDpDevMem(this, (XglRasterMem*)dev);
    return (XglDpDev*)mem;
}
