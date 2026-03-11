/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident   "@(#)ViewGrp3dItf.cc 1.14     92/10/23 SMI"

#include "xgli/Context3d.h"
#include "xgli/ViewGrp3dItf.h"

//
// Constructor
//
XglViewGrp3dItf::XglViewGrp3dItf(XglContext3d* ctx)
{
    TRACE("XglViewGrp3dItf::XglViewGrp3dItf");

    viewCache3d = ctx->getViewCache();

    ptrMcToDc = XglViewCache3d::evalMcToDc;
    ptrMcToCc = XglViewCache3d::evalMcToCc;
    ptrCcToDc = XglViewCache3d::evalCcToDc;
    ptrMcToWc = XglViewCache3d::evalMcToWc;
    ptrVdcToCc = XglViewCache3d::evalVdcToCc;
    ptrCcToVdc = XglViewCache3d::evalCcToVdc;
    ptrWcToCc = XglViewCache3d::evalWcToCc;
    ptrVdcToDc = XglViewCache3d::evalVdcToDc;
    ptrDcToVdc = XglViewCache3d::evalDcToVdc;
    ptrWcToDc = XglViewCache3d::evalWcToDc;
    ptrDcToCc = XglViewCache3d::evalDcToCc;
    ptrMcToVdc = XglViewCache3d::evalMcToVdc;
    ptrMcToGmc = XglViewCache3d::evalApiMcToGmc;
    ptrGmcToWc = XglViewCache3d::evalApiGmcToWc;
    ptrWcToVdc = XglViewCache3d::evalApiWcToVdc;

    ptrVclipBoundsVdc = XglViewCache3d::evalVclipBoundsVdc;
    ptrVclipBoundsCc = XglViewCache3d::evalVclipBoundsCc;
    ptrVclipBoundsDc = XglViewCache3d::evalVclipBoundsDc;
    ptrVclipActivity = XglViewCache3d::evalVclipActivity;
    ptrViewportDc = XglViewCache3d::evalViewportDc;

    ptrLcToVdc = XglViewCache3d::evalLcToVdc;
    ptrVdcToLc = XglViewCache3d::evalVdcToLc;
    ptrCcToLc = XglViewCache3d::evalCcToLc;
    ptrLcToDc = XglViewCache3d::evalLcToDc;
    ptrMcToLc = XglViewCache3d::evalMcToLc;
    ptrLcToMc = XglViewCache3d::evalLcToMc;
    ptrLcToCc = XglViewCache3d::evalLcToCc;

    ptrWcToMc = XglViewCache3d::evalWcToMc;
    ptrWcToLc = XglViewCache3d::evalWcToLc;
    ptrLcToIc = XglViewCache3d::evalLcToIc;
    ptrIcToVdc = XglViewCache3d::evalIcToVdc;
    ptrVdcToWc = XglViewCache3d::evalVdcToWc;
    ptrCcToWc = XglViewCache3d::evalCcToWc;
    ptrDcToLc = XglViewCache3d::evalDcToLc;
    ptrDcToWc = XglViewCache3d::evalDcToWc;
    ptrDcToMc = XglViewCache3d::evalDcToMc;
    ptrLcToWc = XglViewCache3d::evalLcToWc;
    ptrCcToMc = XglViewCache3d::evalCcToMc;

    ptrLightsMc = XglViewCache3d::evalLightsMc;
    ptrLightsLc = XglViewCache3d::evalLightsLc;
    ptrEyeMc = XglViewCache3d::evalEyeMc;
    ptrEyeLc = XglViewCache3d::evalEyeLc;
    ptrEyeVdc = XglViewCache3d::evalEyeVdc;
    ptrEyeCc = XglViewCache3d::evalEyeCc;
    ptrParallelProj = XglViewCache3d::evalParallelProj;
    ptrMclipPlanesMc = XglViewCache3d::evalMclipPlanesMc;
    ptrMclipPlanesLc = XglViewCache3d::evalMclipPlanesLc;
    ptrMclipPlanesCc = XglViewCache3d::evalMclipPlanesCc;
    ptrMclipPlanesDc = XglViewCache3d::evalMclipPlanesDc;
    ptrDcuePlanesCc = XglViewCache3d::evalDcuePlanesCc;
    ptrDcuePlanesDc = XglViewCache3d::evalDcuePlanesDc;
    ptrViewCanonical = XglViewCache3d::evalViewCanonical;

    prevCoordSys = XGLI_LI1_3D_COORD_SYS_MC;
    changeFlagA = XGLI_VIEW_A_INVALIDATE_ALL;
    changeFlagB = XGLI_VIEW_B_INVALIDATE_ALL;
    changeFlagC = XGLI_VIEW_C_INVALIDATE_ALL;
    nackFlagA = NULL;
    nackFlagB = NULL;
    nackFlagC = NULL;
}

//
// Destructor
//
XglViewGrp3dItf::~XglViewGrp3dItf()
{
    TRACE("XglViewGrp3dItf::~XglViewGrp3dItf");
}
