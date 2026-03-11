
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)DpDevPex.cc 1.5     92/10/23 SMI"
 
#include "xgli/utils.h"
#include "DpDevPex.h"
#include "DpCtx3dPex.h"
#include "DpCtx2dPex.h"
#include "xgli/RasterWin.h"
#include "PexDbg.h"


XglDpDevPex::XglDpDevPex(XglRasterWin* dev) : XglDpDevWinRas(dev)
{
    PEX_TRACE("XglDpDevPex::XglDpDevPex");

    Xgl_X_window win_desc;
    int		 status;
    char	 errstr[PEXErrorStringLength];
    PEXExtensionInfo *ext_info;

    dev->getDescriptor(&win_desc);
    display    = (Display*)win_desc.X_display;
    window     = win_desc.X_window;

    // set default displayBuf and drawBuf
    displayBuf = window;
    drawBuf    = window;

    // initialize PEX  (TODO: move this to the XglDpMgrPex constructor.)
    status = PEXInitialize( display, &ext_info, PEXErrorStringLength, errstr );
    if (status != 0) {
	PEX_TRACE("XglDpDevPex::XglDpDevPex - Error Initializing PEX!!");
	fprintf(stderr, "Status: %d, Error: %s\n", status, errstr);
	return; 	// TODO: deal with PEXInit error in a nicer way
    }

    extensionInfo = PEXGetExtensionInfo(display);
    // TODO: evaluate extension/enum info & cache vital data, perhaps
    //	     even setting up different ctx functions for different servers
    //	     (NB: this caching may have to be done at ctx creation time, at
    //	     least to have various ctxes sharing the server info in one dev.)

    // TODO: init PEX Float format, visual info? PEXMatchRenderingTargets?

}

XglDpDevPex::~XglDpDevPex()
{
    PEX_TRACE("XglDpDevPex::~XglDpDevPex");
}


XglDpCtx3d* XglDpDevPex::createDpCtx(XglContext3d* context)
{
    PEX_TRACE("XglDpDevPex::createDpCtx(XglContext3d*)");

    return new XglDpCtx3dPex(context,this->device);
}

// TODO: do same for 2D
XglDpCtx2d* XglDpDevPex::createDpCtx(XglContext2d* context)
{
    PEX_TRACE("XglDpDevPex::createDpCtx(XglContext2d*)");

    return new XglDpCtx2dPex(context,this->device);
}

