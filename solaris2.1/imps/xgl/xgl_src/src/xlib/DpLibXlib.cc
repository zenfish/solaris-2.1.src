/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpLibXlib.cc	1.9	92/10/23 SMI"

#include "xgli/utils.h"
#include "DpLibXlib.h"
#include "DpMgrXlib.h"

class XglDrawable;

extern "C" XglPipeLib* xgl_create_PipeLib();

// define and initialize static member data
int XglDpLibXlib::xRop[XGL_ROP_NUM];


XglDpLibXlib::XglDpLibXlib()
{
    initXRop();
}


XglDpLibXlib::~XglDpLibXlib()
{
    // This function is here to avoid the generation of a default
    // offline static destructor by the compiler
}


//
// Interface routine called after pipeline loading
//

XglPipeLib* xgl_create_PipeLib()
{
    TRACE("xgl_create_PipeLib() - XglDpLibXlib");

    return new XglDpLibXlib;
}


XglDpMgr* XglDpLibXlib::getDpMgr(Xgl_obj_type, XglDrawable*)
{
    // I can only create one type of device, so I don't care about
    // Xgl_obj_type.

    // I would only have one DpMgr and I don't care about XglDrawable info
    return &dpMgr;
}

