/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpLibCfb.cc	1.5	92/10/23 SMI"	/* SOURCE	*/


#include "xgli/utils.h"
#include "DpLibCfb.h"
#include "DpMgrCfb.h"
#include "xgli/Drawable.h"

extern "C" XglPipeLib* xgl_create_PipeLib();


//
// Interface routine called after pipeline loading
//

XglPipeLib* xgl_create_PipeLib()
{
    TRACE("xgl_create_PipeLib() - XglDpLibCfb");

    return new XglDpLibCfb;
}


XglDpLibCfb::XglDpLibCfb()
{
}

XglDpLibCfb::~XglDpLibCfb()
{
}

// I can only create one type of device, so I don't care about
// Xgl_obj_type.

XglDpMgr* XglDpLibCfb::getDpMgr(Xgl_obj_type, XglDrawable* drawable)
{
    XglDpMgr*	dpMgr;
    

    dpMgr = dpMgrList.getDpMgr(drawable->getDevFd());
    if (dpMgr == NULL) {
	dpMgr = new XglDpMgrCfb(drawable->getDevFd());
	
	dpMgrList.addDpMgr(drawable->getDevFd(), dpMgr);
    }
    return dpMgr;
}

