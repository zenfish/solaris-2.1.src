/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gx2dLi1NewFrame.cc	1.25	92/10/27 SMI"	/* SOURCE	*/


#include "xgli/SysState.h"
#include "xgli/utils.h"
#include "xgli/Context2d.h"
#include "xgli/ItfMgr2d.h"
#include "xgli/PipeCtx2d.h"
#include "xgli/StrokeGroup.h"//TODO: shouldn't this be StrokeGroup2d.h? (di)
#include "xgli/RasterWin.h"
#include "DpCtx2dGx.h" 
#ifdef _SOLARIS1
#include <sys/ioctl.h> //for ioctl()
#include <sun/fbio.h> //for ioctl()
#else // otherwise SVR4
#include <unistd.h>    // for ioctl()
#include <sys/fbio.h> // for ioctl()
#endif

//
// Device-pipelines Dependent LI Primitives -
//     Default functions in XglDpCtx2d
//     No need to overwrite if not implementing the primitives
//

int XglDpCtx2dGx::li1NewFrame(void)
{
    TRACE("XglDpCtx2dGx::li1NewFrame");

    XglDrawable*	drawable = itfMgr->getDevice()->getDrawable();

    //this attribute is a bit vector 0 means do nothing
    Xgl_ctx_new_frame_action action = ctx->getNewFrameAction();
    WIN_LOCK(drawable);
    if(drawable->clipChanged() || (hardware->getLastDrawable() != drawable)) {
	updateWinPixRect(drawable);
	lineRenderer = NULL; //invalidate line renderer (depends on cliplist)
	mspRenderer = NULL; //invalidate msp renderer (depends on cliplist)
	hardware->setLastDrawable(drawable);
    }
    sharedLi1NewFrame(drawable, action);
    WIN_UNLOCK(drawable);
    return 1;
}

