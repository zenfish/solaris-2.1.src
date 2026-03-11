/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident   "@(#)ViewCache.cc 1.12     92/10/23 SMI"

#include "xgli/Context.h"
#include "xgli/SysState.h"
#include "xgli/Transform.h"
#include "xgli/ViewCache.h"

//
// Constructor
//
XglViewCache::XglViewCache(XglContext* init_ctx)
{
    TRACE("XglViewCache::XglViewCache");

    ctx = init_ctx;

    invalidFlagA = XGLI_VIEW_A_INVALIDATE_ALL;
    changeFlagA = NULL;

    XglSysState* sys_state;

    sys_state = ctx->getSysState();

    ident   = sys_state->createTransform();
    mcToDc  = sys_state->createTransform();
    mcToCc  = sys_state->createTransform();
    ccToDc  = sys_state->createTransform();
    mcToWc  = sys_state->createTransform();
    vdcToCc = sys_state->createTransform();
    ccToVdc = sys_state->createTransform();
    wcToCc  = sys_state->createTransform();
    vdcToDc = sys_state->createTransform();
    dcToVdc = sys_state->createTransform();
    wcToDc  = sys_state->createTransform();
    dcToCc  = sys_state->createTransform();
    mcToVdc = sys_state->createTransform();

    ident->setDataType(XGL_DATA_DBL);
    mcToDc->setDataType(XGL_DATA_DBL);
    mcToCc->setDataType(XGL_DATA_DBL);
    ccToDc->setDataType(XGL_DATA_DBL);
    mcToWc->setDataType(XGL_DATA_DBL);
    vdcToCc->setDataType(XGL_DATA_DBL);
    ccToVdc->setDataType(XGL_DATA_DBL);
    wcToCc->setDataType(XGL_DATA_DBL);
    vdcToDc->setDataType(XGL_DATA_DBL);
    dcToVdc->setDataType(XGL_DATA_DBL);
    wcToDc->setDataType(XGL_DATA_DBL);
    dcToCc->setDataType(XGL_DATA_DBL);
    mcToVdc->setDataType(XGL_DATA_DBL);

    ident->clearNotifyUsers();
    mcToDc->clearNotifyUsers();
    mcToCc->clearNotifyUsers();
    ccToDc->clearNotifyUsers();
    mcToWc->clearNotifyUsers();
    vdcToCc->clearNotifyUsers();
    ccToVdc->clearNotifyUsers();
    wcToCc->clearNotifyUsers();
    vdcToDc->clearNotifyUsers();
    dcToVdc->clearNotifyUsers();
    wcToDc->clearNotifyUsers();
    dcToCc->clearNotifyUsers();
    mcToVdc->clearNotifyUsers();

    ident->setReadOnly();
    mcToDc->setReadOnly();
    mcToCc->setReadOnly();
    ccToDc->setReadOnly();
    mcToWc->setReadOnly();
    vdcToCc->setReadOnly();
    ccToVdc->setReadOnly();
    wcToCc->setReadOnly();
    vdcToDc->setReadOnly();
    dcToVdc->setReadOnly();
    wcToDc->setReadOnly();
    dcToCc->setReadOnly();
    mcToVdc->setReadOnly();

    viewCacheReserved = (void*) NULL;
}

//
// Destructor
//
XglViewCache::~XglViewCache()
{
    TRACE("XglViewCache::~XglViewCache");

    XglSysState* sys_state;

    sys_state = ident->getSysState();

    sys_state->objectDestroy(ident);
    sys_state->objectDestroy(mcToDc);
    sys_state->objectDestroy(mcToCc);
    sys_state->objectDestroy(ccToDc);
    sys_state->objectDestroy(mcToWc);
    sys_state->objectDestroy(vdcToCc);
    sys_state->objectDestroy(ccToVdc);
    sys_state->objectDestroy(wcToCc);
    sys_state->objectDestroy(vdcToDc);
    sys_state->objectDestroy(dcToVdc);
    sys_state->objectDestroy(wcToDc);
    sys_state->objectDestroy(dcToCc);
    sys_state->objectDestroy(mcToVdc);
}


//
// Evaluation functions
//
XglTransform* XglViewCache::evalApiMcToGmc()
{
    TRACE("XglViewCache::evalApiMcToGmc");

    invalidFlagA &= ~(XGLI_VIEW_A_API_MC_TO_GMC | XGLI_VIEW_A_MC_TO_GMC);
    return ctx->getLocalModelTrans();
}

XglTransform* XglViewCache::evalApiGmcToWc()
{
    TRACE("XglViewCache::evalApiGmcToWc");

    invalidFlagA &= ~(XGLI_VIEW_A_API_GMC_TO_WC | XGLI_VIEW_A_GMC_TO_WC);
    return ctx->getGlobalModelTrans();
}

XglTransform* XglViewCache::evalApiWcToVdc()
{
    TRACE("XglViewCache::evalApiWcToVdc");

    invalidFlagA &= ~(XGLI_VIEW_A_API_WC_TO_VDC | XGLI_VIEW_A_WC_TO_VDC);
    return ctx->getViewTrans();
}

Xgl_clip_planes XglViewCache::evalApiVclipActivity()
{
    TRACE("XglViewCache::evalApiVclipActivity");

    invalidFlagA &= ~XGLI_VIEW_A_API_VCLIP_ACTIVITY;
    return ctx->getClipPlanes();
}

Xgl_vdc_orientation XglViewCache::evalApiVdcOrientation()
{
    TRACE("XglViewCache::evalApiVdcOrientation");

    invalidFlagA &= ~XGLI_VIEW_A_API_VDC_ORIENTATION;
    return ctx->getVdcOrientation();
}

Xgl_vdc_map XglViewCache::evalApiVdcMap()
{
    TRACE("XglViewCache::evalApiVdcMap");

    invalidFlagA &= ~XGLI_VIEW_A_API_VDC_MAP;
    return ctx->getVdcMap();
}

XglTransform* XglViewCache::evalIdent()
{
    TRACE("XglViewCache::evalIdent");

    return ident;
}

XglTransform* XglViewCache::evalMcToDc()
{
    TRACE("XglViewCache::evalMcToDc");

    if (invalidFlagA & XGLI_VIEW_A_MC_TO_DC) {
	Xgli_trans_flags	flag_save;

	mcToDc->disableReadOnly(flag_save);
	mcToDc->multiply(evalMcToWc(), evalWcToDc());
	mcToDc->restoreReadOnly(flag_save);
	invalidFlagA &= ~XGLI_VIEW_A_MC_TO_DC;
    }
    return mcToDc;
}

XglTransform* XglViewCache::evalMcToCc()
{
    TRACE("XglViewCache::evalMcToCc");

    if (invalidFlagA & XGLI_VIEW_A_MC_TO_CC) {
	Xgli_trans_flags	flag_save;

	mcToCc->disableReadOnly(flag_save);
	mcToCc->multiply(evalMcToWc(), evalWcToCc());
	mcToCc->restoreReadOnly(flag_save);
	invalidFlagA &= ~XGLI_VIEW_A_MC_TO_CC;
    }
    return mcToCc;
}

XglTransform* XglViewCache::evalCcToDc()
{
    TRACE("XglViewCache::evalCcToDc");

    if (invalidFlagA & XGLI_VIEW_A_CC_TO_DC) {
	Xgli_trans_flags	flag_save;

	ccToDc->disableReadOnly(flag_save);
	ccToDc->multiply(evalCcToVdc(), evalVdcToDc());
	ccToDc->restoreReadOnly(flag_save);
	invalidFlagA &= ~XGLI_VIEW_A_CC_TO_DC;
    }
    return ccToDc;
}

XglTransform* XglViewCache::evalMcToWc()
{
    TRACE("XglViewCache::evalMcToWc");

    if (invalidFlagA & XGLI_VIEW_A_MC_TO_WC) {
	Xgli_trans_flags	flag_save;

	mcToWc->disableReadOnly(flag_save);
	mcToWc->multiply(evalApiMcToGmc(), evalApiGmcToWc());
	mcToWc->restoreReadOnly(flag_save);
	invalidFlagA &= ~XGLI_VIEW_A_MC_TO_WC;
    }
    return mcToWc;
}

XglTransform* XglViewCache::evalCcToVdc()
{
    TRACE("XglViewCache::evalCcToVdc");

    if (invalidFlagA & XGLI_VIEW_A_CC_TO_VDC) {
	Xgli_trans_flags	flag_save;

	ccToVdc->disableReadOnly(flag_save);
	ccToVdc->invert(evalVdcToCc());
	ccToVdc->restoreReadOnly(flag_save);
	invalidFlagA &= ~XGLI_VIEW_A_CC_TO_VDC;
    }
    return ccToVdc;
}

XglTransform* XglViewCache::evalDcToVdc()
{
    TRACE("XglViewCache::evalDcToVdc");

    if (invalidFlagA & XGLI_VIEW_A_DC_TO_VDC) {
	Xgli_trans_flags	flag_save;

	dcToVdc->disableReadOnly(flag_save);
	dcToVdc->invert(evalVdcToDc());
	dcToVdc->restoreReadOnly(flag_save);
	invalidFlagA &= ~XGLI_VIEW_A_DC_TO_VDC;
    }
    return dcToVdc;
}

XglTransform* XglViewCache::evalWcToCc()
{
    TRACE("XglViewCache::evalWcToCc");

    if (invalidFlagA & XGLI_VIEW_A_WC_TO_CC) {
	Xgli_trans_flags	flag_save;

	wcToCc->disableReadOnly(flag_save);
	wcToCc->multiply(ctx->getViewTrans(), evalVdcToCc());
	wcToCc->restoreReadOnly(flag_save);
	invalidFlagA &= ~(XGLI_VIEW_A_WC_TO_CC | 
			  XGLI_VIEW_A_WC_TO_VDC | 
			  XGLI_VIEW_A_API_WC_TO_VDC);
    }
    return wcToCc;
}

XglTransform* XglViewCache::evalWcToDc()
{
    TRACE("XglViewCache::evalWcToDc");

    if (invalidFlagA & XGLI_VIEW_A_WC_TO_DC) {
	Xgli_trans_flags	flag_save;

	wcToDc->disableReadOnly(flag_save);
	wcToDc->multiply(ctx->getViewTrans(), evalVdcToDc());
	wcToDc->restoreReadOnly(flag_save);
	invalidFlagA &= ~(XGLI_VIEW_A_WC_TO_DC | 
			  XGLI_VIEW_A_WC_TO_VDC | 
			  XGLI_VIEW_A_API_WC_TO_VDC);
    }
    return wcToDc;
}

XglTransform* XglViewCache::evalDcToCc()
{
    TRACE("XglViewCache::evalDcToCc");

    if (invalidFlagA & XGLI_VIEW_A_DC_TO_CC) {
	Xgli_trans_flags	flag_save;

	dcToCc->disableReadOnly(flag_save);
	dcToCc->invert(evalCcToDc());
	dcToCc->restoreReadOnly(flag_save);
	invalidFlagA &= ~XGLI_VIEW_A_DC_TO_CC;
    }
    return dcToCc;
}

XglTransform* XglViewCache::evalMcToVdc()
{
    TRACE("XglViewCache::evalMcToVdc");

    if (invalidFlagA & XGLI_VIEW_A_MC_TO_VDC) {
	Xgli_trans_flags	flag_save;

	mcToVdc->disableReadOnly(flag_save);
	mcToVdc->multiply(evalMcToWc(), evalApiWcToVdc());
	mcToVdc->restoreReadOnly(flag_save);
	invalidFlagA &= ~XGLI_VIEW_A_MC_TO_VDC;
    }
    return mcToVdc;
}


//
// Internal functions
//

//
// This function returns the bit position of the least significant bit
// that is on (1) in "flag".  The least significant bit position is 0; the
// most significant bit position is 31.  Normally, only one bit in "flag"
// should be set.  If no bit is set, it returns 31.
//
Xgl_usgn32 XglViewCache::leastSigOnBitPosition (const Xgl_usgn32 flag)
{
//  TRACE("XglViewCache::leastSigOnBitPosition");

    if (flag & 0x0000ffff) {
	if (flag & 0x000000ff) {
	    if (flag & 0x0000000f) {
		if (flag & 0x00000003) {
		    if (flag & 0x00000001) {
			return 0;
		    }
		    else {
			return 1;
		    }
		}
		else {
		    if (flag & 0x00000004) {
			return 2;
		    }
		    else {
			return 3;
		    }
		}
	    }
	    else {
		if (flag & 0x00000030) {
		    if (flag & 0x00000010) {
			return 4;
		    }
		    else {
			return 5;
		    }
		}
		else {
		    if (flag & 0x00000040) {
			return 6;
		    }
		    else {
			return 7;
		    }
		}
	    }
	}
	else {
	    if (flag & 0x00000f00) {
		if (flag & 0x00000300) {
		    if (flag & 0x00000100) {
			return 8;
		    }
		    else {
			return 9;
		    }
		}
		else {
		    if (flag & 0x00000400) {
			return 10;
		    }
		    else {
			return 11;
		    }
		}
	    }
	    else {
		if (flag & 0x00003000) {
		    if (flag & 0x00001000) {
			return 12;
		    }
		    else {
			return 13;
		    }
		}
		else {
		    if (flag & 0x00004000) {
			return 14;
		    }
		    else {
			return 15;
		    }
		}
	    }
	}
    }
    else {
	if (flag & 0x00ff0000) {
	    if (flag & 0x000f0000) {
		if (flag & 0x00030000) {
		    if (flag & 0x00010000) {
			return 16;
		    }
		    else {
			return 17;
		    }
		}
		else {
		    if (flag & 0x00040000) {
			return 18;
		    }
		    else {
			return 19;
		    }
		}
	    }
	    else {
		if (flag & 0x00300000) {
		    if (flag & 0x00100000) {
			return 20;
		    }
		    else {
			return 21;
		    }
		}
		else {
		    if (flag & 0x00400000) {
			return 22;
		    }
		    else {
			return 23;
		    }
		}
	    }
	}
	else {
	    if (flag & 0x0f000000) {
		if (flag & 0x03000000) {
		    if (flag & 0x01000000) {
			return 24;
		    }
		    else {
			return 25;
		    }
		}
		else {
		    if (flag & 0x04000000) {
			return 26;
		    }
		    else {
			return 27;
		    }
		}
	    }
	    else {
		if (flag & 0x30000000) {
		    if (flag & 0x10000000) {
			return 28;
		    }
		    else {
			return 29;
		    }
		}
		else {
		    if (flag & 0x40000000) {
			return 30;
		    }
		    else {
			return 31;
		    }
		}
	    }
	}
    }
}
