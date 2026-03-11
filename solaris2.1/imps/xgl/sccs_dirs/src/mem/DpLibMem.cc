/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpLibMem.cc	1.7	92/10/23 SMI"	/* SOURCE	*/


#include "xgli/utils.h"
#include "DpLibMem.h"
#include "DpMgrMem.h"
#include "xgli/Drawable.h"

extern "C" XglPipeLib* xgl_create_PipeLib();


//
// Interface routine called after pipeline loading
//

#ifdef XGL_NODL
XglPipeLib* xgl_create_MemLib()
#else
XglPipeLib* xgl_create_PipeLib()
#endif
{
    TRACE("xgl_create_PipeLib() - XglDpLibMem");

    return new XglDpLibMem;
}

static XglDpMgr*	dpMgr = NULL;

XglDpLibMem::XglDpLibMem()
{
}

XglDpLibMem::~XglDpLibMem()
{
    if (dpMgr)
	XGLI_DELETE(dpMgr);
}

// I can only create one type of device, so I don't care about
// Xgl_obj_type.


XglDpMgr* XglDpLibMem::getDpMgr(Xgl_obj_type, XglDrawable*)
{

    
    if (!dpMgr)
	dpMgr = new XglDpMgrMem();
	
    return dpMgr;
}

