/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)DpCtx3dPex.cc 1.5     92/10/23 SMI"

#include "xgl/xgl.h"
#include "DpCtx3dPex.h"
#include "xgli/Context.h"
#include "xgli/Context3d.h"
//#include "xgli/ViewCache3d.h"
#include "PexDbg.h"


XglDpCtx3dPex::XglDpCtx3dPex(XglContext3d* contx, XglRasterWin* dev)
               : XglDpCtx3d(contx), XglDpCtxPex(contx,dev)  // pass context to base constructor
{
    PEX_TRACE("XglDpCtx3dPex::XglDpCtx3dPex");
}

XglDpCtx3dPex::~XglDpCtx3dPex()
{
    PEX_TRACE("XglDpCtx3dPex::~XglDpCtx3dPex");

}

//
// Implement void xgl_context_new_frame(ctx)
//

/*int XglDpCtx3dPex::li1ContextNewFrame()
{
    PEX_TRACE("XglDpCtx3dPex::li1ContextNewFrame");

    Xgl_ctx_new_frame_action  action = ctx->getNewFrameAction();

    return 0;	// punt for now
}*/


