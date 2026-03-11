/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident   "@(#)ViewCache2d.cc 1.19     92/10/23 SMI"

#include "xgli/Context2d.h"
#include "xgli/Device.h"
#include "xgli/SysState.h"
#include "xgli/Transform.h"
#include "xgli/UpdateTable.h"
#include "xgli/ViewCache2d.h"
#include "xgli/ViewGrp2dConfig.h"
#include "xgli/ViewConcern2d.h"

static	Xgl_boolean	static_data_initialized = FALSE;

XglViewGrp2dConfig	XglViewCache2d::config[XGLI_LI1_2D_COORD_SYS_NUM];
Xgl_usgn32		XglViewCache2d::coordSysChangeFlag
				[XGLI_LI1_2D_COORD_SYS_NUM]
				[XGLI_LI1_2D_COORD_SYS_NUM];

//
// Constructor
//
XglViewCache2d::XglViewCache2d(XglContext2d* init_ctx) : XglViewCache(init_ctx)
{
    TRACE("XglViewCache2d::XglViewCache2d");

    Xgli_trans_flags	flag_save;

    ident->disableReadOnly(flag_save);
    ident->setDimension(XGL_TRANS_2D);
    ident->restoreReadOnly(flag_save);

    mcToDc->disableReadOnly(flag_save);
    mcToDc->setDimension(XGL_TRANS_2D);
    mcToDc->restoreReadOnly(flag_save);

    mcToCc->disableReadOnly(flag_save);
    mcToCc->setDimension(XGL_TRANS_2D);
    mcToCc->restoreReadOnly(flag_save);

    ccToDc->disableReadOnly(flag_save);
    ccToDc->setDimension(XGL_TRANS_2D);
    ccToDc->restoreReadOnly(flag_save);

    mcToWc->disableReadOnly(flag_save);
    mcToWc->setDimension(XGL_TRANS_2D);
    mcToWc->restoreReadOnly(flag_save);

    vdcToCc->disableReadOnly(flag_save);
    vdcToCc->setDimension(XGL_TRANS_2D);
    vdcToCc->restoreReadOnly(flag_save);

    ccToVdc->disableReadOnly(flag_save);
    ccToVdc->setDimension(XGL_TRANS_2D);
    ccToVdc->restoreReadOnly(flag_save);

    wcToCc->disableReadOnly(flag_save);
    wcToCc->setDimension(XGL_TRANS_2D);
    wcToCc->restoreReadOnly(flag_save);

    vdcToDc->disableReadOnly(flag_save);
    vdcToDc->setDimension(XGL_TRANS_2D);
    vdcToDc->restoreReadOnly(flag_save);

    dcToVdc->disableReadOnly(flag_save);
    dcToVdc->setDimension(XGL_TRANS_2D);
    dcToVdc->restoreReadOnly(flag_save);

    wcToDc->disableReadOnly(flag_save);
    wcToDc->setDimension(XGL_TRANS_2D);
    wcToDc->restoreReadOnly(flag_save);

    dcToCc->disableReadOnly(flag_save);
    dcToCc->setDimension(XGL_TRANS_2D);
    dcToCc->restoreReadOnly(flag_save);

    mcToVdc->disableReadOnly(flag_save);
    mcToVdc->setDimension(XGL_TRANS_2D);
    mcToVdc->restoreReadOnly(flag_save);

    vclipBoundsVdc.xmin = -1.0;
    vclipBoundsVdc.xmax =  1.0;
    vclipBoundsVdc.ymin = -1.0;
    vclipBoundsVdc.ymax =  1.0;

    vclipBoundsCc.xmin  = -1.0;
    vclipBoundsCc.xmax  =  1.0;
    vclipBoundsCc.ymin  = -1.0;
    vclipBoundsCc.ymax  =  1.0;

    vclipBoundsDc.xmin  = -1.0;
    vclipBoundsDc.xmax  =  1.0;
    vclipBoundsDc.ymin  = -1.0;
    vclipBoundsDc.ymax  =  1.0;

    vclipActivity = XGL_CLIP_XMIN | XGL_CLIP_XMAX |
		    XGL_CLIP_YMIN | XGL_CLIP_YMAX;

    viewportDc.xmin  = -1.0;
    viewportDc.xmax  =  1.0;
    viewportDc.ymin  = -1.0;
    viewportDc.ymax  =  1.0;

    curCoordSys = XGLI_LI1_2D_COORD_SYS_MC;

    coordSysStackTop = 0;


    //
    // Initialize static data.
    //

    if (!static_data_initialized) {
	static_data_initialized = TRUE;

	//
	// Set up MC configuration
	//
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_MC, XGLI_VIEW_A_API_MC_TO_GMC)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_MC, XGLI_VIEW_A_API_GMC_TO_WC)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_MC, XGLI_VIEW_A_API_WC_TO_VDC)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_MC, XGLI_VIEW_A_API_VCLIP_BOUNDS)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_MC, XGLI_VIEW_A_API_VCLIP_ACTIVITY)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_MC, XGLI_VIEW_A_API_VDC_ORIENTATION)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_MC, XGLI_VIEW_A_API_VDC_MAP)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_MC, XGLI_VIEW_A_API_VDC_WINDOW)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_MC, XGLI_VIEW_A_API_DC_VIEWPORT)

CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_MC, XGLI_VIEW_A_MC_TO_DC, XGLI_VIEW_A_MC_TO_DC, ptrMcToDc, evalMcToDc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_MC, XGLI_VIEW_A_MC_TO_CC, XGLI_VIEW_A_MC_TO_CC, ptrMcToCc, evalMcToCc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_MC, XGLI_VIEW_A_CC_TO_DC, XGLI_VIEW_A_CC_TO_DC, ptrCcToDc, evalCcToDc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_MC, XGLI_VIEW_A_MC_TO_WC, XGLI_VIEW_A_MC_TO_WC, ptrMcToWc, evalMcToWc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_MC,XGLI_VIEW_A_VDC_TO_CC, XGLI_VIEW_A_VDC_TO_CC, ptrVdcToCc, evalVdcToCc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_MC, XGLI_VIEW_A_CC_TO_VDC, XGLI_VIEW_A_CC_TO_VDC, ptrCcToVdc, evalCcToVdc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_MC, XGLI_VIEW_A_WC_TO_CC, XGLI_VIEW_A_WC_TO_CC, ptrWcToCc, evalWcToCc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_MC, XGLI_VIEW_A_VDC_TO_DC, XGLI_VIEW_A_VDC_TO_DC, ptrVdcToDc, evalVdcToDc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_MC, XGLI_VIEW_A_DC_TO_VDC, XGLI_VIEW_A_DC_TO_VDC, ptrDcToVdc, evalDcToVdc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_MC, XGLI_VIEW_A_WC_TO_DC, XGLI_VIEW_A_WC_TO_DC, ptrWcToDc, evalWcToDc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_MC, XGLI_VIEW_A_DC_TO_CC, XGLI_VIEW_A_DC_TO_CC, ptrDcToCc, evalDcToCc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_MC, XGLI_VIEW_A_MC_TO_VDC, XGLI_VIEW_A_MC_TO_VDC, ptrMcToVdc, evalMcToVdc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_MC, XGLI_VIEW_A_MC_TO_GMC, XGLI_VIEW_A_MC_TO_GMC, ptrMcToGmc, evalApiMcToGmc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_MC, XGLI_VIEW_A_GMC_TO_WC, XGLI_VIEW_A_GMC_TO_WC,ptrGmcToWc,evalApiGmcToWc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_MC, XGLI_VIEW_A_WC_TO_VDC, XGLI_VIEW_A_WC_TO_VDC, ptrWcToVdc, evalApiWcToVdc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_MC, XGLI_VIEW_A_VCLIP_BOUNDS_VDC, XGLI_VIEW_A_VCLIP_BOUNDS_VDC, ptrVclipBoundsVdc, evalVclipBoundsVdc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_MC, XGLI_VIEW_A_VCLIP_BOUNDS_CC, XGLI_VIEW_A_VCLIP_BOUNDS_CC, ptrVclipBoundsCc, evalVclipBoundsCc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_MC, XGLI_VIEW_A_VCLIP_BOUNDS_DC, XGLI_VIEW_A_VCLIP_BOUNDS_DC, ptrVclipBoundsDc, evalVclipBoundsDc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_MC, XGLI_VIEW_A_VCLIP_ACTIVITY, XGLI_VIEW_A_VCLIP_ACTIVITY, ptrVclipActivity, evalVclipActivity)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_MC, XGLI_VIEW_A_VIEWPORT_DC, XGLI_VIEW_A_VIEWPORT_DC, ptrViewportDc, evalViewportDc)

	//
	// Set up VDC configuration
	//
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_VDC, XGLI_VIEW_A_API_MC_TO_GMC)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_VDC, XGLI_VIEW_A_API_GMC_TO_WC)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_VDC, XGLI_VIEW_A_API_WC_TO_VDC)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_VDC, XGLI_VIEW_A_API_VCLIP_BOUNDS)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_VDC, XGLI_VIEW_A_API_VCLIP_ACTIVITY)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_VDC, XGLI_VIEW_A_API_VDC_ORIENTATION)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_VDC, XGLI_VIEW_A_API_VDC_MAP)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_VDC, XGLI_VIEW_A_API_VDC_WINDOW)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_VDC, XGLI_VIEW_A_API_DC_VIEWPORT)

CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_VDC, XGLI_VIEW_A_MC_TO_DC, XGLI_VIEW_A_VDC_TO_DC, ptrMcToDc, evalVdcToDc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_VDC, XGLI_VIEW_A_MC_TO_CC, XGLI_VIEW_A_VDC_TO_CC, ptrMcToCc, evalVdcToCc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_VDC, XGLI_VIEW_A_CC_TO_DC, XGLI_VIEW_A_CC_TO_DC, ptrCcToDc, evalCcToDc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_VDC, XGLI_VIEW_A_MC_TO_WC, NULL, ptrMcToWc, evalIdent)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_VDC, XGLI_VIEW_A_VDC_TO_CC, XGLI_VIEW_A_VDC_TO_CC, ptrVdcToCc, evalVdcToCc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_VDC, XGLI_VIEW_A_CC_TO_VDC, XGLI_VIEW_A_CC_TO_VDC, ptrCcToVdc, evalCcToVdc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_VDC, XGLI_VIEW_A_WC_TO_CC, XGLI_VIEW_A_VDC_TO_CC, ptrWcToCc, evalVdcToCc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_VDC, XGLI_VIEW_A_VDC_TO_DC, XGLI_VIEW_A_VDC_TO_DC, ptrVdcToDc, evalVdcToDc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_VDC, XGLI_VIEW_A_DC_TO_VDC, XGLI_VIEW_A_DC_TO_VDC, ptrDcToVdc, evalDcToVdc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_VDC, XGLI_VIEW_A_WC_TO_DC, XGLI_VIEW_A_VDC_TO_DC, ptrWcToDc, evalVdcToDc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_VDC, XGLI_VIEW_A_DC_TO_CC, XGLI_VIEW_A_DC_TO_CC, ptrDcToCc, evalDcToCc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_VDC, XGLI_VIEW_A_MC_TO_VDC, NULL, ptrMcToVdc, evalIdent)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_VDC, XGLI_VIEW_A_MC_TO_GMC, NULL, ptrMcToGmc, evalIdent)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_VDC, XGLI_VIEW_A_GMC_TO_WC, NULL, ptrGmcToWc, evalIdent)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_VDC, XGLI_VIEW_A_WC_TO_VDC, NULL, ptrWcToVdc, evalIdent)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_VDC, XGLI_VIEW_A_VCLIP_BOUNDS_VDC, XGLI_VIEW_A_VCLIP_BOUNDS_VDC, ptrVclipBoundsVdc, evalVclipBoundsVdc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_VDC, XGLI_VIEW_A_VCLIP_BOUNDS_CC, XGLI_VIEW_A_VCLIP_BOUNDS_CC, ptrVclipBoundsCc, evalVclipBoundsCc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_VDC, XGLI_VIEW_A_VCLIP_BOUNDS_DC, XGLI_VIEW_A_VCLIP_BOUNDS_DC, ptrVclipBoundsDc, evalVclipBoundsDc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_VDC, XGLI_VIEW_A_VCLIP_ACTIVITY, XGLI_VIEW_A_VCLIP_ACTIVITY, ptrVclipActivity, evalVclipActivity)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_VDC, XGLI_VIEW_A_VIEWPORT_DC, XGLI_VIEW_A_VIEWPORT_DC, ptrViewportDc, evalViewportDc)

	//
	// Set up CC configuration
	//
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_CC, XGLI_VIEW_A_API_MC_TO_GMC)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_CC, XGLI_VIEW_A_API_GMC_TO_WC)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_CC, XGLI_VIEW_A_API_WC_TO_VDC)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_CC, XGLI_VIEW_A_API_VCLIP_BOUNDS)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_CC, XGLI_VIEW_A_API_VCLIP_ACTIVITY)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_CC, XGLI_VIEW_A_API_VDC_ORIENTATION)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_CC, XGLI_VIEW_A_API_VDC_MAP)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_CC, XGLI_VIEW_A_API_VDC_WINDOW)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_CC, XGLI_VIEW_A_API_DC_VIEWPORT)

CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_CC, XGLI_VIEW_A_MC_TO_DC, XGLI_VIEW_A_CC_TO_DC, ptrMcToDc, evalCcToDc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_CC, XGLI_VIEW_A_MC_TO_CC, NULL, ptrMcToCc, evalIdent)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_CC, XGLI_VIEW_A_CC_TO_DC, XGLI_VIEW_A_CC_TO_DC, ptrCcToDc, evalCcToDc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_CC, XGLI_VIEW_A_MC_TO_WC, NULL, ptrMcToWc, evalIdent)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_CC, XGLI_VIEW_A_VDC_TO_CC, NULL, ptrVdcToCc, evalIdent)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_CC, XGLI_VIEW_A_CC_TO_VDC, NULL, ptrCcToVdc, evalIdent)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_CC, XGLI_VIEW_A_WC_TO_CC, NULL, ptrWcToCc, evalIdent)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_CC, XGLI_VIEW_A_VDC_TO_DC, XGLI_VIEW_A_CC_TO_DC, ptrVdcToDc, evalCcToDc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_CC, XGLI_VIEW_A_DC_TO_VDC, XGLI_VIEW_A_DC_TO_CC, ptrDcToVdc, evalDcToCc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_CC, XGLI_VIEW_A_WC_TO_DC, XGLI_VIEW_A_CC_TO_DC, ptrWcToDc, evalCcToDc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_CC, XGLI_VIEW_A_DC_TO_CC, XGLI_VIEW_A_DC_TO_CC, ptrDcToCc, evalDcToCc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_CC, XGLI_VIEW_A_MC_TO_VDC, NULL, ptrMcToVdc, evalIdent)

CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_CC, XGLI_VIEW_A_MC_TO_GMC, NULL, ptrMcToGmc, evalIdent)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_CC, XGLI_VIEW_A_GMC_TO_WC, NULL, ptrGmcToWc, evalIdent)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_CC, XGLI_VIEW_A_WC_TO_VDC, NULL, ptrWcToVdc, evalIdent)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_CC, XGLI_VIEW_A_VCLIP_BOUNDS_VDC, XGLI_VIEW_A_VCLIP_BOUNDS_CC, ptrVclipBoundsVdc, evalVclipBoundsCc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_CC, XGLI_VIEW_A_VCLIP_BOUNDS_CC, XGLI_VIEW_A_VCLIP_BOUNDS_CC, ptrVclipBoundsCc, evalVclipBoundsCc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_CC, XGLI_VIEW_A_VCLIP_BOUNDS_DC, XGLI_VIEW_A_VCLIP_BOUNDS_DC, ptrVclipBoundsDc, evalVclipBoundsDc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_CC, XGLI_VIEW_A_VCLIP_ACTIVITY, XGLI_VIEW_A_VCLIP_ACTIVITY, ptrVclipActivity, evalVclipActivity)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_CC, XGLI_VIEW_A_VIEWPORT_DC, XGLI_VIEW_A_VIEWPORT_DC, ptrViewportDc, evalViewportDc)

	//
	// Set up DC configuration
	//
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_DC, XGLI_VIEW_A_API_MC_TO_GMC)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_DC, XGLI_VIEW_A_API_GMC_TO_WC)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_DC, XGLI_VIEW_A_API_WC_TO_VDC)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_DC, XGLI_VIEW_A_API_VCLIP_BOUNDS)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_DC, XGLI_VIEW_A_API_VCLIP_ACTIVITY)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_DC, XGLI_VIEW_A_API_VDC_ORIENTATION)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_DC, XGLI_VIEW_A_API_VDC_MAP)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_DC, XGLI_VIEW_A_API_VDC_WINDOW)
CACHE2D_SET_API(XGLI_LI1_2D_COORD_SYS_DC, XGLI_VIEW_A_API_DC_VIEWPORT)

CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_DC, XGLI_VIEW_A_MC_TO_DC, NULL, ptrMcToDc, evalIdent)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_DC, XGLI_VIEW_A_MC_TO_CC, XGLI_VIEW_A_DC_TO_CC, ptrMcToCc, evalDcToCc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_DC, XGLI_VIEW_A_CC_TO_DC, XGLI_VIEW_A_CC_TO_DC, ptrCcToDc, evalCcToDc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_DC, XGLI_VIEW_A_MC_TO_WC, NULL, ptrMcToWc, evalIdent)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_DC, XGLI_VIEW_A_VDC_TO_CC, XGLI_VIEW_A_DC_TO_CC, ptrVdcToCc, evalDcToCc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_DC, XGLI_VIEW_A_CC_TO_VDC, XGLI_VIEW_A_CC_TO_DC, ptrCcToVdc, evalCcToDc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_DC, XGLI_VIEW_A_WC_TO_CC, XGLI_VIEW_A_DC_TO_CC, ptrWcToCc, evalDcToCc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_DC, XGLI_VIEW_A_VDC_TO_DC, NULL, ptrVdcToDc, evalIdent)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_DC, XGLI_VIEW_A_DC_TO_VDC, NULL, ptrDcToVdc, evalIdent)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_DC, XGLI_VIEW_A_WC_TO_DC, NULL, ptrWcToDc, evalIdent)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_DC, XGLI_VIEW_A_DC_TO_CC, XGLI_VIEW_A_DC_TO_CC, ptrDcToCc, evalDcToCc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_DC, XGLI_VIEW_A_MC_TO_VDC, NULL, ptrMcToVdc, evalIdent)

CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_DC, XGLI_VIEW_A_MC_TO_GMC, NULL, ptrMcToGmc, evalIdent)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_DC, XGLI_VIEW_A_GMC_TO_WC, NULL, ptrGmcToWc, evalIdent)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_DC, XGLI_VIEW_A_WC_TO_VDC, NULL, ptrWcToVdc, evalIdent)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_DC, XGLI_VIEW_A_VCLIP_BOUNDS_VDC, XGLI_VIEW_A_VCLIP_BOUNDS_DC, ptrVclipBoundsVdc, evalVclipBoundsDc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_DC, XGLI_VIEW_A_VCLIP_BOUNDS_CC, XGLI_VIEW_A_VCLIP_BOUNDS_CC, ptrVclipBoundsCc, evalVclipBoundsCc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_DC, XGLI_VIEW_A_VCLIP_BOUNDS_DC, XGLI_VIEW_A_VCLIP_BOUNDS_DC, ptrVclipBoundsDc, evalVclipBoundsDc)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_DC, XGLI_VIEW_A_VCLIP_ACTIVITY, XGLI_VIEW_A_VCLIP_ACTIVITY, ptrVclipActivity, evalVclipActivity)
CACHE2D_SET_DD(XGLI_LI1_2D_COORD_SYS_DC, XGLI_VIEW_A_VIEWPORT_DC, XGLI_VIEW_A_VIEWPORT_DC, ptrViewportDc, evalViewportDc)


	//
	// Initialize matrix of flags indicating the derived data items that may
	// have been affected by a change in coordinate systems of the incoming
	// geometric data for LI1.
	//
	// This matrix gives only an estimate of what may have changed.  It may 
	// generate some false alarms, but it should never miss a change to a 
	// data item.
	//
	coordSysChangeFlag[XGLI_LI1_2D_COORD_SYS_MC][XGLI_LI1_2D_COORD_SYS_MC]
		= NULL;
	coordSysChangeFlag[XGLI_LI1_2D_COORD_SYS_VDC][XGLI_LI1_2D_COORD_SYS_VDC]
		= NULL;
	coordSysChangeFlag[XGLI_LI1_2D_COORD_SYS_CC][XGLI_LI1_2D_COORD_SYS_CC]  
		= NULL;
	coordSysChangeFlag[XGLI_LI1_2D_COORD_SYS_DC][XGLI_LI1_2D_COORD_SYS_DC]
		= NULL;

	setCoordSysChangeFlag 
		(XGLI_LI1_2D_COORD_SYS_MC, 
		 config[XGLI_LI1_2D_COORD_SYS_MC].flagTable,
		 XGLI_LI1_2D_COORD_SYS_VDC, 
		 config[XGLI_LI1_2D_COORD_SYS_VDC].flagTable);

	setCoordSysChangeFlag 
		(XGLI_LI1_2D_COORD_SYS_MC, 
		 config[XGLI_LI1_2D_COORD_SYS_MC].flagTable,
		 XGLI_LI1_2D_COORD_SYS_CC, 
		 config[XGLI_LI1_2D_COORD_SYS_CC].flagTable);

	setCoordSysChangeFlag 
		(XGLI_LI1_2D_COORD_SYS_MC, 
		 config[XGLI_LI1_2D_COORD_SYS_MC].flagTable,
		 XGLI_LI1_2D_COORD_SYS_DC, 
		 config[XGLI_LI1_2D_COORD_SYS_DC].flagTable);

	setCoordSysChangeFlag 
		(XGLI_LI1_2D_COORD_SYS_VDC, 
		 config[XGLI_LI1_2D_COORD_SYS_VDC].flagTable,
		 XGLI_LI1_2D_COORD_SYS_CC, 
		 config[XGLI_LI1_2D_COORD_SYS_CC].flagTable);

	setCoordSysChangeFlag 
		(XGLI_LI1_2D_COORD_SYS_VDC, 
		 config[XGLI_LI1_2D_COORD_SYS_VDC].flagTable,
		 XGLI_LI1_2D_COORD_SYS_DC, 
		 config[XGLI_LI1_2D_COORD_SYS_DC].flagTable);

	setCoordSysChangeFlag 
		(XGLI_LI1_2D_COORD_SYS_CC, 
		 config[XGLI_LI1_2D_COORD_SYS_CC].flagTable,
		 XGLI_LI1_2D_COORD_SYS_DC, 
		 config[XGLI_LI1_2D_COORD_SYS_DC].flagTable);
    }
}

//
// Destructor
//
XglViewCache2d::~XglViewCache2d()
{
    TRACE("XglViewCache2d::~XglViewCache2d");
}


//
// Evaluation functions
//

XglTransform* XglViewCache2d::evalVdcToCc()
{
    TRACE("XglViewCache2d::evalVdcToCc");

    if (invalidFlagA & XGLI_VIEW_A_VDC_TO_CC) {

	double			scale_x, scale_y;
	Xgl_matrix_d2d		matrix;
	Xgl_bounds_d2d		vclip_bounds_vdc;
	Xgl_bounds_d2d		vclip_bounds_cc;

	vdcToCc->read((void *)matrix);
	vclip_bounds_vdc = evalVclipBoundsVdc();
	vclip_bounds_cc = evalVclipBoundsCc();

	// Map the VDC view clip bounds to the CC view clip bounds.
	// Calculate the magnitude of the scale factors.
	//
	scale_x = (vclip_bounds_cc.xmax - vclip_bounds_cc.xmin) /
		  (vclip_bounds_vdc.xmax - vclip_bounds_vdc.xmin);
	scale_y = (vclip_bounds_cc.ymax - vclip_bounds_cc.ymin) /
		  (vclip_bounds_vdc.ymax - vclip_bounds_vdc.ymin);

	matrix[0][0] = scale_x;

	// CC always has the orientation of y up and z toward by definition.
	// VDC can have either the y-axis pointing in the same
	// direction as CC or pointing in opposite direction.
	// Reflection is necessary in the latter case.
	//
	if (evalApiVdcOrientation() == XGL_Y_UP_Z_TOWARD) {
	    matrix[1][1] = scale_y;
	}
	else {
	    matrix[1][1] = -scale_y;
	}

	// The midpoints of the view clip bounds in the two coordinate
	// systems map one-to-one independent of the orientations.
	//
	matrix[2][0] = ((vclip_bounds_cc.xmax + vclip_bounds_cc.xmin) -
			(vclip_bounds_vdc.xmax + vclip_bounds_vdc.xmin) *
			scale_x) / 2.;
	matrix[2][1] = ((vclip_bounds_cc.ymax + vclip_bounds_cc.ymin) -
			(vclip_bounds_vdc.ymax + vclip_bounds_vdc.ymin) *
			matrix[1][1]) / 2.;

	Xgli_trans_flags	flag_save;

	vdcToCc->disableReadOnly(flag_save);
	vdcToCc->writeSpecific(matrix, XGL_TRANS_MEMBER_WINDOW);
	vdcToCc->restoreReadOnly(flag_save);

	invalidFlagA &= ~XGLI_VIEW_A_VDC_TO_CC;
    }
    return vdcToCc;
}

XglTransform* XglViewCache2d::evalVdcToDc()
{
    TRACE("XglViewCache2d::evalVdcToDc");

    if (invalidFlagA & XGLI_VIEW_A_VDC_TO_DC) {

	double			scale_x, scale_y;
	double			delta_x, delta_y;
	Xgl_matrix_d2d		matrix;
	Xgl_bounds_d2d		api_vdc_window;
	Xgl_vdc_orientation	api_vdc_orientation;
	Xgl_vdc_orientation	dev_dc_orientation;
	Xgl_bounds_d2d		viewport_dc;
	Xgli_trans_flags	flag_save;


	vdcToDc->read((void *)matrix);
	api_vdc_window = evalApiVdcWindow();
	api_vdc_orientation = evalApiVdcOrientation();
	dev_dc_orientation = ((XglContext2d*) ctx)->
					getDevice()->getDcOrientation();
	viewport_dc = evalViewportDc();

	switch (evalApiVdcMap()) {

	case XGL_VDC_MAP_OFF:
	case XGL_VDC_MAP_ALL:
	case XGL_VDC_MAP_ASPECT:
	    //
	    // For these cases, XGL maps the application's VDC window onto
	    // the internally computed DC viewport.
	    //

	    delta_x = api_vdc_window.xmax - api_vdc_window.xmin;
	    delta_y = api_vdc_window.ymax - api_vdc_window.ymin;

	    viewport_dc = evalViewportDc();

	    // In the x- and y-directions, the VDC window maps to the
	    // DC viewport.
	    //
	    scale_x = (viewport_dc.xmax - viewport_dc.xmin) / delta_x;
	    scale_y = (viewport_dc.ymax - viewport_dc.ymin) / delta_y;

	    matrix[0][0] = scale_x;

	    // VDC can have either the y-axis both pointing in the same
	    // direction as DC or pointing in the opposite direction.
	    // Reflection is necessary in the latter case.
	    //
	    if (dev_dc_orientation == api_vdc_orientation) {
		matrix[1][1] = scale_y;
	    }
	    else {
		matrix[1][1] = -scale_y;
	    }

	    // The midpoints of the VDC window and DC viewport 
	    // map one-to-one independent of the orientations.
	    //
	    matrix[2][0] = ((viewport_dc.xmax + viewport_dc.xmin) -
			    (api_vdc_window.xmax + api_vdc_window.xmin) *
			    scale_x) / 2.;
	    matrix[2][1] = ((viewport_dc.ymax + viewport_dc.ymin) -
			    (api_vdc_window.ymax + api_vdc_window.ymin) *
			    matrix[1][1]) / 2.;

	    vdcToDc->disableReadOnly(flag_save);
	    vdcToDc->writeSpecific(matrix, XGL_TRANS_MEMBER_WINDOW);
	    vdcToDc->restoreReadOnly(flag_save);
	    break;

	case XGL_VDC_MAP_DEVICE:
	    //
	    // For this case, XGL ignores the application's VDC window 
	    // as well as the application's DC viewport and maps the VDC 
	    // space onto the DC space, on a pixel-by-pixel basis.  This 
	    // is suppose to be an Identity transformation if the application
	    // wants to access "directly" the bitmap.
	    //

	    if (dev_dc_orientation == api_vdc_orientation) {
		vdcToDc->disableReadOnly(flag_save);
		vdcToDc->identity();
		vdcToDc->restoreReadOnly(flag_save);
	    }
	    else {
		viewport_dc = evalViewportDc();

		matrix[0][0] =  1.0;
		matrix[1][1] = -1.0;
		matrix[2][0] = viewport_dc.xmin;
		matrix[2][1] = viewport_dc.ymax;

		vdcToDc->disableReadOnly(flag_save);
		vdcToDc->writeSpecific(matrix, 
				       (XGL_TRANS_MEMBER_WINDOW |
			   		XGL_TRANS_MEMBER_LENGTH_PRESERV));
		vdcToDc->restoreReadOnly(flag_save);
	    }
	    break;
	}

	invalidFlagA &= ~XGLI_VIEW_A_VDC_TO_DC;
    }
    return vdcToDc;
}

const Xgl_bounds_d2d& XglViewCache2d::evalApiVclipBounds()
{
    TRACE("XglViewCache2d::evalApiVclipBounds");

    invalidFlagA &= ~XGLI_VIEW_A_API_VCLIP_BOUNDS;
    return ((XglContext2d*) ctx)->getViewClipBounds();
}

const Xgl_bounds_d2d& XglViewCache2d::evalApiVdcWindow()
{
    TRACE("XglViewCache2d::evalApiVdcWindow");

    invalidFlagA &= ~XGLI_VIEW_A_API_VDC_WINDOW;
    return ((XglContext2d*) ctx)->getVdcWindow();
}

const Xgl_bounds_d2d& XglViewCache2d::evalApiDcViewport()
{
    TRACE("XglViewCache2d::evalApiDcViewport");

    invalidFlagA &= ~XGLI_VIEW_A_API_DC_VIEWPORT;
    return ((XglContext2d*) ctx)->getDcViewport();
}

Xgl_bounds_d2d& XglViewCache2d::evalVclipBoundsVdc()
{
    TRACE("XglViewCache2d::evalVclipBoundsVdc");

    if (invalidFlagA & XGLI_VIEW_A_VCLIP_BOUNDS_VDC) {

	Xgl_matrix_d2d		matrix;
	Xgl_bounds_d2d		vclip_bounds_dc;

	evalDcToVdc()->read((void *)matrix);
	vclip_bounds_dc = evalVclipBoundsDc();

	// Map the view clip bounds from DC to VDC.
	// The x-axis points to the right in both coordinates systems.
	//
	vclipBoundsVdc.xmin = vclip_bounds_dc.xmin * matrix[0][0] 
				+ matrix[2][0];
	vclipBoundsVdc.xmax = vclip_bounds_dc.xmax * matrix[0][0] 
				+ matrix[2][0];

	if (((XglContext2d*) ctx)->getDevice()->getDcOrientation()
		 != evalApiVdcOrientation()) {

	    // The y-axis of VDC and DC points in opposite directions.
	    // Reverse min and max for y.
	    //
	    vclipBoundsVdc.ymin = vclip_bounds_dc.ymax * matrix[1][1] 
				      + matrix[2][1];
	    vclipBoundsVdc.ymax = vclip_bounds_dc.ymin * matrix[1][1] 
				      + matrix[2][1];
	}
	else {

	    // The y-axis of VDC and DC points in the same direction.
	    // Maintain min and max for y.
	    //
	    vclipBoundsVdc.ymin = vclip_bounds_dc.ymin * matrix[1][1] 
				      + matrix[2][1];
	    vclipBoundsVdc.ymax = vclip_bounds_dc.ymax * matrix[1][1] 
				      + matrix[2][1];
	}

	invalidFlagA &= ~XGLI_VIEW_A_VCLIP_BOUNDS_VDC;
    }
    return vclipBoundsVdc;
}

Xgl_bounds_d2d& XglViewCache2d::evalVclipBoundsCc()
{
    TRACE("XglViewCache2d::evalVclipBoundsCc");

    // View clip bounds in CC is always [-1,1]x[-1,1]; 
    // no calculation needed.
    //
    return vclipBoundsCc;
}

Xgl_bounds_d2d& XglViewCache2d::evalVclipBoundsDc()
{
    TRACE("XglViewCache2d::evalVclipBoundsDc");

    if (invalidFlagA & XGLI_VIEW_A_VCLIP_BOUNDS_DC) {

	double			bound_x, bound_y;
	Xgl_matrix_d2d		matrix;
	Xgl_clip_planes		api_vclip_activity;
	Xgl_bounds_d2d		api_vclip_bounds;

	evalVdcToDc()->read((void *)matrix);
	api_vclip_activity = evalApiVclipActivity();
	api_vclip_bounds = evalApiVclipBounds();

	// The view clip bounds in DC can be as large as the DC viewport.
	// Start from this assumption and restrict each plane as required.
	//
	vclipBoundsDc = evalViewportDc();

	// For each of the application's specified clipping boundaries, 
	// if the plane is enabled for clipping, transform the corresponding 
	// coordinate by the vdcToDc matrix, and to check if the resulting 
	// clip boundary is more restrictive (it is kept) or not (it is 
	// rejected) than the default clip boundary.
	//
	if (api_vclip_activity & XGL_CLIP_XMIN) {
	    bound_x = api_vclip_bounds.xmin * matrix[0][0] + matrix[2][0];
	    if (bound_x > vclipBoundsDc.xmin)
		vclipBoundsDc.xmin = bound_x;
	}
	
	if (api_vclip_activity & XGL_CLIP_XMAX) {
	    bound_x = api_vclip_bounds.xmax * matrix[0][0] + matrix[2][0];
	    if (bound_x < vclipBoundsDc.xmax)
		vclipBoundsDc.xmax = bound_x;
	}
	
	// If the y-orientations of the VDC and DC don't match, swap 
	// the min and max clipping boundaries for y (otherwise 
	// min > max and everything will be clipped).  This is a little 
	// tricky, since you've got to handle the case when only the min 
	// or the max of the coordinates in question set (so you don't the 
	// other clipping range to swap with).
	//
	// The result: If the orientations don't match, we calculate the 
	// boundary, and put it in the opposite bound.  Then we have to 
	// switch the clip flags so the clippers will clip against the 
	// opposite bound too.  This is done by evalVclipActivity().
	//

	if (((XglContext2d*) ctx)->getDevice()->getDcOrientation()
		 != evalApiVdcOrientation()) {

	    // The y-axes of VDC and DC point in opposite directions.

	    // Reverse y-min and y-max computations.
	    //
	    if (api_vclip_activity & XGL_CLIP_YMIN) {
		bound_y = api_vclip_bounds.ymin * matrix[1][1] + matrix[2][1];
		if (bound_y < vclipBoundsDc.ymax)
		    vclipBoundsDc.ymax = bound_y;
	    }
	    if (api_vclip_activity & XGL_CLIP_YMAX) {
		bound_y = api_vclip_bounds.ymax * matrix[1][1] + matrix[2][1];
		if (bound_y > vclipBoundsDc.ymin)
		    vclipBoundsDc.ymin = bound_y;
	    }
	}
	else {

	    // The y-axes of VDC and DC point the same directions.

	    if (api_vclip_activity & XGL_CLIP_YMIN) {
		bound_y = api_vclip_bounds.ymin * matrix[1][1] + matrix[2][1];
		if (bound_y > vclipBoundsDc.ymin)
		    vclipBoundsDc.ymin = bound_y;
	    }
	    if (api_vclip_activity & XGL_CLIP_YMAX) {
		bound_y = api_vclip_bounds.ymax * matrix[1][1] + matrix[2][1];
		if (bound_y < vclipBoundsDc.ymax)
		    vclipBoundsDc.ymax = bound_y;
	    }
	}
	
	// This is a floating-point adjustment for clipping operations.
	// The parametric equation of the line segment is used for clipping
	// lines and polygons.  Therefore, x and y are calculated from the
	// intersection parameter and this can produce some truncation errors 
	// when converting coordinates from float to int.  Instead of doing 
	// the rounding by adding/subtracting 0.5 to/from the float-point
	// representation of the vertex and then truncating to int (this 
	// represents at least 3 x num_points additions, we modify the 
	// clipping boundaries.
	//
	// TODO: Re-evaluate this policy when subpixel accurate renderers
	// are available.
	//
	// vclipBoundsDc.xmin = (Xgl_usgn32) vclipBoundsDc.xmin - 0.5;
	// vclipBoundsDc.xmax = (Xgl_usgn32) vclipBoundsDc.xmax + 0.5;
	// vclipBoundsDc.ymin = (Xgl_usgn32) vclipBoundsDc.ymin - 0.5;
	// vclipBoundsDc.ymax = (Xgl_usgn32) vclipBoundsDc.ymax + 0.5;

	invalidFlagA &= ~XGLI_VIEW_A_VCLIP_BOUNDS_DC;
    }
    return vclipBoundsDc;
}

Xgl_clip_planes XglViewCache2d::evalVclipActivity()
{
    TRACE("XglViewCache2d::evalVclipActivity");

    if (invalidFlagA & XGLI_VIEW_A_VCLIP_ACTIVITY) {

	// Geometric clipping at the xmin, xmax, ymin, and ymax boundaries is
	// always required to avoid sending geometry to a device outside of its
	// maximum coordinates.
	//
	vclipActivity = XGL_CLIP_XMIN | XGL_CLIP_XMAX |
			XGL_CLIP_YMIN | XGL_CLIP_YMAX;

	invalidFlagA &= ~XGLI_VIEW_A_VCLIP_ACTIVITY;
    }
    return vclipActivity;
}

Xgl_bounds_d2d& XglViewCache2d::evalViewportDc()
{
    TRACE("XglViewCache2d::evalViewportDc");

    if (invalidFlagA & XGLI_VIEW_A_VIEWPORT_DC) {

	Xgl_bounds_d2d		api_vdc_window;
	Xgl_pt_d3d		dev_max_coord;

	api_vdc_window = evalApiVdcWindow();
	dev_max_coord = ((XglContext2d*) ctx)->
				getDevice()->getMaximumCoordinates();

	// TODO: Adjust the DC viewport for jitter when subpixel
	// accurate renderers are available.
	// 
	switch (evalApiVdcMap()) {

	case XGL_VDC_MAP_OFF:
	    //
	    // Use the application's DC viewport.  If it extends outside of
	    // the maximum coordinates of the device, then use the maximum
	    // coordinates.  This is probably not what the application wanted,
	    // but it is the application's responsibility to ensure that the
	    // DC viewport is entirely inside the maximum coordinates of the
	    // the device.  The application should reduce the DC viewport so
	    // that remains inside the limits and reduce the VDC window by a 
	    // corresponding amount.
	    //

	    viewportDc = evalApiDcViewport();

	    if (viewportDc.xmin < 0.0 ||
		viewportDc.ymin < 0.0 ||
		viewportDc.xmax > dev_max_coord.x ||
		viewportDc.ymax > dev_max_coord.y) {
		//
		// This may happen after a resize event.
		//
		viewportDc.xmin = 0.0;
		viewportDc.ymin = 0.0;
		viewportDc.xmax = dev_max_coord.x;
		viewportDc.ymax = dev_max_coord.y;
	    }
	    break;

	case XGL_VDC_MAP_ALL:
	case XGL_VDC_MAP_DEVICE:
	    //
	    // For these cases, use the maximum boundaries of the device.
	    //
	    viewportDc.xmin = 0.0;
	    viewportDc.ymin = 0.0;
	    viewportDc.xmax = dev_max_coord.x;
	    viewportDc.ymax = dev_max_coord.y;
	    break;

	case XGL_VDC_MAP_ASPECT:
	    //
	    // For this case, use the maximum boundaries of the device
	    // to the limit allowed by the constraint of retaining the
	    // aspect ratio of the VDC window.
	    //

	    double	scale_x, scale_y;
	    double	delta_x, delta_y;

	    viewportDc.xmin = 0.0;
	    viewportDc.ymin = 0.0;
	
	    delta_x = api_vdc_window.xmax - api_vdc_window.xmin;
	    delta_y = api_vdc_window.ymax - api_vdc_window.ymin;
	    scale_x = dev_max_coord.x / delta_x;
	    scale_y = dev_max_coord.y / delta_y;
	    if (scale_x < scale_y) {
		viewportDc.xmax = dev_max_coord.x;
		viewportDc.ymax = scale_x * delta_y;
	    }
	    else {
		viewportDc.xmax = scale_y * delta_x;
		viewportDc.ymax = dev_max_coord.y;
	    }
	    break;
	}

	// TODO: unlike XGL 2.0, XGL 3.0 does not set the DC viewport
	// in the context to the internally computed value.  If this
	// changes later so that 3.0 matches 2.0, do not call the API 
	// function to set the DC viewport in the context because that 
	// action would invalidate the VDC to DC data when it should not.

	invalidFlagA &= ~XGLI_VIEW_A_VIEWPORT_DC;
    }
    return viewportDc;
}


//
// Function to invalidate cached data
//
void XglViewCache2d::invalidateData(const Xgli_view_flag_3d& invalidation_flag)
{
    TRACE("XglViewCache2d::invalidateData");

    invalidFlagA |= invalidation_flag.a;
    changeFlagA |= invalidation_flag.a;
}


//
// Function to set view model data type
//
void XglViewCache2d::setViewModelDataType(const Xgl_data_type data_type)
{
    TRACE("XglViewCache2d::setViewModelDataType");

    // Do nothing because for writing/reading matrices, the
    // view cache code assumes that all derived transforms
    // have double data type.
}


//
// Functions to manipulate the current coordinate system.
//

Xgli_li1_2d_coord_sys XglViewCache2d::getCurCoordSys() const
{
    TRACE("XglViewCache2d::getCurCoordSys");

    return curCoordSys;
}

void XglViewCache2d::setCurCoordSys(Xgli_li1_2d_coord_sys coord_sys)
{
    TRACE("XglViewCache2d::setCurCoordSys");

    curCoordSys = coord_sys;

    ((XglContext2d*) ctx)->getUpdateTable()->setViewGroupChanged(TRUE);
}

void XglViewCache2d::pushCurCoordSys()
{
    TRACE("XglViewCache2d::pushCurCoordSys");

    if (coordSysStackTop < XGLI_COORD_SYS_STACK_MAX_SIZE) {
	coordSysStack[coordSysStackTop++] = curCoordSys;
    }
    else {
	// TODO: report error -- stack overflow
    }
}

Xgli_li1_2d_coord_sys XglViewCache2d::popCurCoordSys()
{
    TRACE("XglViewCache2d::popCurCoordSys");

    if (coordSysStackTop > 0 ) {
	curCoordSys = coordSysStack[--coordSysStackTop];
	((XglContext2d*) ctx)->getUpdateTable()->setViewGroupChanged(TRUE);
    }
    else {
	// TODO: report error -- stack underflow
    }
    return curCoordSys;
}


// setConcern takes a flag with the bits -- corresponding to the derived
// data items of concern to a pipeline -- set to 1.  For each coordinate
// system from which geometry can enter LI1, it adjusts the flag for that
// particular coordinate system.
//
void	XglViewCache2d::setConcern (XglViewConcern2d* 	concern, 
				    const Xgl_usgn32	view_flag_2d) const
{
    TRACE("XglViewCache2d::setConcern");

    setConcernFlag (concern->concernFlag[XGLI_LI1_2D_COORD_SYS_MC],  
		    view_flag_2d, config[XGLI_LI1_2D_COORD_SYS_MC].flagTable);
    setConcernFlag (concern->concernFlag[XGLI_LI1_2D_COORD_SYS_VDC], 
		    view_flag_2d, config[XGLI_LI1_2D_COORD_SYS_VDC].flagTable);
    setConcernFlag (concern->concernFlag[XGLI_LI1_2D_COORD_SYS_CC],  
		    view_flag_2d, config[XGLI_LI1_2D_COORD_SYS_CC].flagTable);
    setConcernFlag (concern->concernFlag[XGLI_LI1_2D_COORD_SYS_DC],  
		    view_flag_2d, config[XGLI_LI1_2D_COORD_SYS_DC].flagTable);
}


//
// Internal functions
//

// setFlagTable sets one entry of a flag table in a configuration.
// domain is a flag mask unadjusted for coordinate system.
// range is a flag mask adjusted for coordinate system.
//
void XglViewCache2d::setFlagTable (Xgl_usgn32		flag_table[], 
				   const Xgl_usgn32	domain,
				   const Xgl_usgn32	range)
{
//  TRACE("XglViewCache2d::setFlagTable");

    flag_table [leastSigOnBitPosition (domain)] = range;
}

// setConcernFlag takes a flag with the bits -- corresponding to the derived
// data items of concern to a pipeline -- set to 1.  Using a flag table of
// a configuration for a particular coordinate system, this function 
// adjusts the flag of concerns for the coordinate system.
//
void XglViewCache2d::setConcernFlag (Xgl_usgn32&	concern_flag,
				     const Xgl_usgn32	view_flag_2d,
				     const Xgl_usgn32	flag_table[]) const
{
    TRACE("XglViewCache2d::setConcernFlag");

	  Xgl_sgn32	j;
	  Xgl_usgn32	mc_flag;
    const Xgl_usgn32	*flag_ptr;

    concern_flag = 0;
    flag_ptr = flag_table;

    if (view_flag_2d) {
	j = XGLI_VIEW_FLAG_MAX_MASK_BITS;
	mc_flag = view_flag_2d;
	while (j--) {
	    if (mc_flag & 0x1) {
		concern_flag |= *flag_ptr;
	    }
	    mc_flag >>= 1;
	    flag_ptr++;
	}
    }
}

// setCoordSysChangeFlag sets two entries matrix of coordinate system 
// change flags given a pair of coordinate systems.  Each entry describes
// the derived data items that map to different derived data items.  These
// are the ones that may need to be reloaded when a change in coordinate
// systems occurs.
// 
void XglViewCache2d::setCoordSysChangeFlag 
		(const Xgli_li1_2d_coord_sys	coord_sys_0,
		 const Xgl_usgn32		flag_table_0[],
		 const Xgli_li1_2d_coord_sys	coord_sys_1,
		 const Xgl_usgn32		flag_table_1[])
{
    TRACE("XglViewCache2d::setCoordSysChangeFlag");

    const Xgl_usgn32*	flag_ptr_0;
    const Xgl_usgn32*	flag_ptr_1;
	  Xgl_sgn32	j;

    coordSysChangeFlag[coord_sys_0][coord_sys_1] =
    coordSysChangeFlag[coord_sys_1][coord_sys_0] = NULL;

    flag_ptr_0 = flag_table_0;
    flag_ptr_1 = flag_table_1;

    j = XGLI_VIEW_FLAG_TABLE_2D_SIZE;
    while (j--) {
	if (*flag_ptr_0 != *flag_ptr_1) {
	    coordSysChangeFlag[coord_sys_0][coord_sys_1] 
		|= *flag_ptr_1;
	    coordSysChangeFlag[coord_sys_1][coord_sys_0] 
		|= *flag_ptr_0;
	}
	flag_ptr_0++;
	flag_ptr_1++;
    }
}
