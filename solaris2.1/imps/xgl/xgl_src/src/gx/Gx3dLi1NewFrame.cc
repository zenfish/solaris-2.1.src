/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gx3dLi1NewFrame.cc	1.36	92/10/23 SMI"	/* SOURCE	*/


#include "xgli/SysState.h"
#include "xgli/utils.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PipeCtx3d.h"
#include "xgli/StrokeGroup3d.h"
#include "xgli/RasterWin.h"
#include "xgli/Device.h" //for getCmap()
#include "DpCtx3dGx.h" 
#ifdef _SOLARIS1
#include <sys/ioctl.h> //for ioctl()
#include <sun/fbio.h> //for ioctl()
#else // otherwise SVR4
#include <unistd.h>    // for ioctl()
#include <sys/fbio.h> // for ioctl()
#endif

//
// Device-pipelines Dependent LI Primitives -
//     Default functions in XglDpCtx3d
//     No need to overwrite if not implementing the primitives
//

int XglDpCtx3dGx::li1NewFrame(void)
{
    TRACE("XglDpCtx3dGx::li1NewFrame");

    XglDrawable*	drawable = itfMgr->getDevice()->getDrawable();

    //this attribute is a bit vector; 0 means do nothing
    Xgl_ctx_new_frame_action action = ctx->getNewFrameAction();
    WIN_LOCK(drawable);
    if(drawable->clipChanged() || (hardware->getLastDrawable() != drawable)) {
	updateWinPixRect(drawable);
	lineRenderer = NULL; //invalidate line renderer (depends on cliplist)
	hardware->setLastDrawable(drawable);
    }
    sharedLi1NewFrame(drawable, action);
    if(action & XGL_CTX_NEW_FRAME_HLHSR_ACTION) {
	TRACE("	XGL_CTX_NEW_FRAME_HLHSR_ACTION");
	//TODO: must clear software zbuffer
	TRACE("	reset zbuffer");

	TRACE("	see if window is obscured");
	if(drawable->windowIsObscured()) { //window covered or closed
	    //do nothing, window is obscured
	} else {
	    Xgl_usgn32 win_wid = drawable->getWindowWidth();
	    Xgl_usgn32 win_ht = drawable->getWindowHeight();
	    Xgl_hlhsr_data zdata = ctx->getHlhsrData();
	    Xgl_usgn32 zval = (Xgl_usgn32)zdata.z_buffer.z_value;
	    dpDev->getZbufferPixRect()->fillRectangle(0, win_wid,
						      0, win_ht,
						      zval); 
	}
    }
    WIN_UNLOCK(drawable);
    return 1;
}
