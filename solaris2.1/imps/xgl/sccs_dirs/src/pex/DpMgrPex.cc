
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)DpMgrPex.cc 1.5     92/10/23 SMI"
 
#include "xgli/utils.h"
#include "DpMgrPex.h" 
#include "DpDevPex.h"
#include "PexDbg.h"


XglDpDev* XglDpMgrPex::createDpDev(XglDevice* device, Xgl_obj_desc*)
{
    PEX_TRACE("XglDpMgrPex::createDpDev");

    return new XglDpDevPex((XglRasterWin*)device);
}

// TODO: replace default XglDpMgrPex constructor with a call to PEXInitialize
// TODO: XglDpMgrPex constructor returns null if PEXInitialize fails and then
// TODO:   the xgl core has to deal with loading Xlib dp or aborting...
