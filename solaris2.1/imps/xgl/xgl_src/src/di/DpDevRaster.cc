/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpDevRaster.cc	1.15	92/10/23 SMI"

#include "xgli/DpDevRaster.h"


// Empty funciton: force virtual destruction and prevent static definition
XglDpDevRaster::~XglDpDevRaster() {}


//
// Default Device-dependent Operations - overridable by device-pipelines
//

void XglDpDevRaster::setRectList(const Xgl_irect[])
{
}

void XglDpDevRaster::setRectNum(Xgl_usgn32) 
{
}     


void XglDpDevRaster::setSourceBuffer(Xgl_buffer_sel)
{
}


void XglDpDevRaster::setSwZBuffer(XglPixRectMem*)
{
}


void XglDpDevRaster::setSwAccumBuffer(XglPixRectMem*)
{
}
 

void XglDpDevRaster::syncRtnDevice(XglRasterWin*)
{
}
