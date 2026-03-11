/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpLibPex.cc 1.5     92/10/23 SMI"

#include "xgli/utils.h"
#include "DpLibPex.h"
#include "DpMgrPex.h"
#include "PexDbg.h"

class XglDrawable;

extern "C" XglPipeLib* xgl_create_PipeLib();


//
// Interface routine called after pipeline loading
//

XglPipeLib* xgl_create_PipeLib()
{
    PEX_TRACE("xgl_create_PipeLib() - XglDpLibPex");

    return new XglDpLibPex;
// TODO: this routine or XglDpLibPex should dlopen libPEX5.so
}


XglDpMgr* XglDpLibPex::getDpMgr(Xgl_obj_type, XglDrawable*)
{
    // I can only create one type of device, so I don't care about
    // Xgl_obj_type.

    // TODO: Add in multiple frame buffer handling
    // I would only have one DpMgr for now
    if (dpMgr)
        return dpMgr;
    else
        return dpMgr = new XglDpMgrPex;
}

