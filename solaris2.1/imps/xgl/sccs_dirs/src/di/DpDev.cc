
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpDev.cc	1.15	92/10/23 SMI"

#include "xgli/DpDev.h"


// Empty funciton: force virtual destruction and prevent static definition
XglDpDev::~XglDpDev() {}


class XglContext2d;
class XglContext3d;
class XglDpCtx2d;
class XglDpCtx3d;


Xgl_vdc_orientation XglDpDev::getDcOrientation()
{
    return XGL_Y_DOWN_Z_AWAY;
}


const Xgl_usgn32 XGLI_DEFAULT_MAX_Z_DEPTH = ((1<<24)-1);

float XglDpDev::getMaxZ()
{
    return XGLI_DEFAULT_MAX_Z_DEPTH;
}



void XglDpDev::setColorType(Xgl_color_type)
{
}


//
// Default device-dependent functions - MUST be overidden
// TODO: this should be temporary
//

int XglDpDev::copyBuffer(XglContext2d*, Xgl_bounds_i2d*, Xgl_pt_i2d*)
{
    return 0;
}


int XglDpDev::copyBuffer(XglContext3d*, Xgl_bounds_i2d*, Xgl_pt_i2d*)
{
    return 0;
}


XglDpCtx2d* XglDpDev::createDpCtx(XglContext2d*)
{
    TRACE("XglDevice::createDpCtx(XglContext2d*)");

    // TODO: error message!
    return (XglDpCtx2d*)NULL;
}


XglDpCtx3d* XglDpDev::createDpCtx(XglContext3d*)
{
    TRACE("XglDevice::createDpCtx(XglContext3d*)");

    // TODO: error message!
    return (XglDpCtx3d*)NULL;
}

