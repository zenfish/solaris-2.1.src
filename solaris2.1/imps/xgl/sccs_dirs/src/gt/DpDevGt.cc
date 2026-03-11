
// Copyright (c) 1992 by Sun Microsystems, Inc.

#pragma ident "@(#)DpDevGt.cc 1.10 92/10/23"

#include <xgli/Context2d.h>
#include <xgli/Context3d.h>
#include <xgli/Device.h>
#include <xgli/Drawable.h>
#include <xgli/Raster.h>
#include <xgli/RasterWin.h>
#include <xgli/PixRectMem.h>
#include "DpMgrGt.h"
#include "DpDevGt.h"
#include "DpCtx2dGt.h"
#include "DpCtx3dGt.h"
#include "GtUtils.h"

XglPixRectMem*
XglDpDevGt::getSwZBuffer() {return NULL;}
XglPixRectMem*
XglDpDevGt::getSwAccumBuffer() {return NULL;}

void
XglDpDevGt::setCmap(XglCmap *cm)
{
      cMap = cm;
}

void
XglDpDevGt::setSwZBuffer(XglPixRectMem*)
{
}

void
XglDpDevGt::setSwAccumBuffer(XglPixRectMem*)
{
}

void
XglDpDevGt::syncRtnDevice(XglRasterWin*)
{
}

Xgl_accum_depth
XglDpDevGt::getAccumBufferDepth(void)
{
    INTRACE("XglDpDevGt::getAccumBufferDepth");
	Xgl_accum_depth accDepth = XGL_ACCUM_DEPTH_1X;
// TODO:
    OUTRACE("XglDpDevGt::getAccumBufferDepth Done");
	return accDepth;
}

XglDpDevGt::copyBuffer(XglContext3d*,Xgl_bounds_i2d*,Xgl_pt_i2d*)
{
    INTRACE("XglDpDevGt::copyBuffer");
// TODO:
    OUTRACE("XglDpDevGt::copyBuffer Done");
    return 1;
}

XglDpDevGt::copyBuffer(XglContext2d*,Xgl_bounds_i2d*,Xgl_pt_i2d*)
{
    INTRACE("XglDpDevGt::copyBuffer");
// TODO:
    OUTRACE("XglDpDevGt::copyBuffer Done");
    return 1;
}

XglDpCtx3d* XglDpDevGt::createDpCtx(XglContext3d* ctx)
{
    INTRACE("XglDpDevGt::createDpCtx(XglContext3d*)");

    XglDpCtx3dGt *dpCtx = new XglDpCtx3dGt(ctx, this);

    //save system state for error handling
    this->sysSt = dpCtx->sysSt = ctx->getSysState();

    OUTRACE("XglDpDevGt::createDpCtx(XglContext3d*) Done");
    return dpCtx;
}

XglDpCtx2d* XglDpDevGt::createDpCtx(XglContext2d* ctx)
{
    INTRACE("XglDpDevGt::createDpCtx(XglContext2d*)");

    XglDpCtx2dGt *dpCtx = new XglDpCtx2dGt(ctx, this);

    //save system state for error handling
    this->sysSt = dpCtx->sysSt = ctx->getSysState();

    OUTRACE("XglDpDevGt::createDpCtx(XglContext2d*) Done");
    return dpCtx;
}

XglDpDevGt::XglDpDevGt(XglDevice* device, XglDpMgrGt* mgr) : XglDpDevWinRas(device)
{ 
    INTRACE("XglDpDevGt::XglDpDevGt"); 
    // initialize 
    hardware = mgr; 
	ras = (XglRasterWin *) device;
    OUTRACE("XglDpDevGt::XglDpDevGt Done"); 
}

XglDpDevGt::~XglDpDevGt(void)
{
    INTRACE("XglDpDevGt::~XglDpDevGt"); 
    OUTRACE("XglDpDevGt::~XglDpDevGt Done"); 
}

void
XglDpDevGt::reactToChanges (void)
{
    INTRACE("XglDpDevGt::resetBounds"); 
    // set winbounds
    hardware->gtInfo.winBounds->width =
        (int)(ras->getDrawable()->getWindowWidth());
    hardware->gtInfo.winBounds->height =
        (int)(ras->getDrawable()->getWindowHeight());
    hardware->gtInfo.winBounds->xleft =
        (int)(ras->getPosition().x);
    hardware->gtInfo.winBounds->ytop =
        (int)(ras->getPosition().y);
    OUTRACE("XglDpDevGt::resetBounds Done"); 
}

