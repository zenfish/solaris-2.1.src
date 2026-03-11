/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident   "@(#)ViewGrp2dItf.cc 1.10     92/10/23 SMI"

#include "xgli/Context2d.h"
#include "xgli/ViewGrp2dItf.h"

//
// Constructor
//
XglViewGrp2dItf::XglViewGrp2dItf(XglContext2d* ctx)
{
    TRACE("XglViewGrp2dItf::XglViewGrp2dItf");

    viewCache2d = ctx->getViewCache();

    ptrMcToDc = XglViewCache2d::evalMcToDc;
    ptrMcToCc = XglViewCache2d::evalMcToCc;
    ptrCcToDc = XglViewCache2d::evalCcToDc;
    ptrMcToWc = XglViewCache2d::evalMcToWc;
    ptrVdcToCc = XglViewCache2d::evalVdcToCc;
    ptrCcToVdc = XglViewCache2d::evalCcToVdc;
    ptrWcToCc = XglViewCache2d::evalWcToCc;
    ptrVdcToDc = XglViewCache2d::evalVdcToDc;
    ptrDcToVdc = XglViewCache2d::evalDcToVdc;
    ptrWcToDc = XglViewCache2d::evalWcToDc;
    ptrDcToCc = XglViewCache2d::evalDcToCc;
    ptrMcToVdc = XglViewCache2d::evalMcToVdc;
    ptrMcToGmc = XglViewCache2d::evalApiMcToGmc;
    ptrGmcToWc = XglViewCache2d::evalApiGmcToWc;
    ptrWcToVdc = XglViewCache2d::evalApiWcToVdc;

    ptrVclipBoundsVdc = XglViewCache2d::evalVclipBoundsVdc;
    ptrVclipBoundsCc = XglViewCache2d::evalVclipBoundsCc;
    ptrVclipBoundsDc = XglViewCache2d::evalVclipBoundsDc;
    ptrVclipActivity = XglViewCache2d::evalVclipActivity;
    ptrViewportDc = XglViewCache2d::evalViewportDc;
    
    prevCoordSys = XGLI_LI1_2D_COORD_SYS_MC;
    changeFlagA = XGLI_VIEW_A_INVALIDATE_ALL;
    nackFlagA = NULL;
}

//
// Destructor
//
XglViewGrp2dItf::~XglViewGrp2dItf()
{
    TRACE("XglViewGrp2dItf::~XglViewGrp2dItf");
}
