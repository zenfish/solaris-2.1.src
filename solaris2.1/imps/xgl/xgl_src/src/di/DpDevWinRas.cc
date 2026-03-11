
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpDevWinRas.cc	1.24	92/10/23 SMI"

#include "xgli/DpDevWinRas.h"
#include "xgli/Drawable.h"
#include "xgli/RasterWin.h"

// Empty funciton: force virtual destruction and prevent static definition
XglDpDevWinRas::~XglDpDevWinRas() {}


//
// Default device-dependent functions - Overridable by device pipelines
//

Xgl_usgn32 XglDpDevWinRas::getDepth()
{
    return device->getDrawable()->getWindowDepth();
}

Xgl_color_type XglDpDevWinRas::getRealColorType()
{
    return device->getDrawable()->getRealColorType();
}


// FALSE if a device can handle backing store internally
Xgl_boolean XglDpDevWinRas::needRtnDevice()
{
    return TRUE;
}

void XglDpDevWinRas::resize() 
{
}


void XglDpDevWinRas::setBackingStore(Xgl_boolean)
{
}

void XglDpDevWinRas::setBufDisplay(Xgl_usgn32)
{
}

void XglDpDevWinRas::setBufDraw(Xgl_usgn32) 
{
}

void XglDpDevWinRas::setBufMinDelay(Xgl_usgn32) 
{
}

Xgl_usgn32 XglDpDevWinRas::setBuffersRequested(Xgl_usgn32) 
{
    return 1;
}

void XglDpDevWinRas::setCmap(XglCmap*)
{
}

void XglDpDevWinRas::setPixelMapping(const Xgl_usgn32[])
{
}

void XglDpDevWinRas::setStereoMode(Xgl_stereo_mode)
{
}

XglPixRectMem* XglDpDevWinRas::getSwZBuffer()
{
    return NULL;
}

XglPixRectMem* XglDpDevWinRas::getSwAccumBuffer()
{
    return NULL;
}

Xgl_accum_depth XglDpDevWinRas::getAccumBufferDepth()
{
    return XGL_ACCUM_DEPTH_2X;
}
