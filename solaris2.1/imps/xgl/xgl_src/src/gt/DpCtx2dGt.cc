
// Copyright (c) 1992 by Sun Microsystems, Inc.

#pragma ident "@(#)DpCtx2dGt.cc 1.10 92/10/23"

#include <malloc.h>
#include <xgli/RasterWin.h>
#include <xgli/Device.h>
#include <xgli/Cmap.h>
#include <xgli/View.h>
#include <xgli/Transform.h>
#include <xgli/ViewGrp2dItf.h>
#include "DpMgrGt.h"
#include "DpDevGt.h"
#include "DpCtxShareGt.h"
#include "DpCtx2dGt.h"
#include "GtCode.h"
#include "GtUtils.h"


XglDpCtx2dGt::XglDpCtx2dGt(XglContext2d* context, XglDpDevGt* dev)
	: XglDpCtx2d(context), XglDpCtxShareGt(dev, (XglContext*)context)
{
    INTRACE("XglDpCtx2dGt::XglDpCtx2dGt");

	// register view concerns
	Xgl_usgn32 checkXformsFlag = 
	XGLI_VIEW_A_MC_TO_GMC	|
    XGLI_VIEW_A_GMC_TO_WC	|
    XGLI_VIEW_A_WC_TO_CC;

	checkXforms = viewGrpItf->createViewConcern(checkXformsFlag);

    OUTRACE("XglDpCtx2dGt::XglDpCtx2dGt Done");
}


XglDpCtx2dGt::~XglDpCtx2dGt(void)
{
    INTRACE("XglDpCtx2dGt::~XglDpCtx2dGt");
    OUTRACE("XglDpCtx2dGt::~XglDpCtx2dGt Done");
}

static void
conv3x3to4x4 (const double *s, double *d)
{
	*d++ = *s++; *d++ = *s++; *d++ = 0.0; *d++ = *s++;
	*d++ = *s++; *d++ = *s++; *d++ = 0.0; *d++ = *s++;
	*d++ =  0.0; *d++ =  0.0; *d++ = 1.0; *d++ =  0.0;
	*d++ = *s++; *d++ = *s++; *d++ = 0.0; *d++ = *s++;
}

void
XglDpCtx2dGt::handleViewChanges ()
{
	Xgl_boolean force = id == hardware->curCtxID ? FALSE : TRUE;
	Xgl_boolean changed = viewGrpItf->changedComposite (checkXforms);
	double tmp[16];

    if(changed || force) {
	    if(force || viewGrpItf->changedMcToGmc()) {
			XglTransform *lMod = viewGrpItf->getMcToGmc();
			const double *lMat = lMod->getMatrixDouble();
			conv3x3to4x4 (lMat, tmp);
			if (!cmpXForm (tmp,
            (double*)&hardware->gtInfo.shadCtx.s.lmt.matrix)) {
                // TODO: scale?
                cpyXForm (tmp,
                    (double*)&hardware->gtInfo.shadCtx.s.lmt.matrix);
				hardware->gtInfo.shadCtx.s.lmt.scale = 
					setScale (hardware->gtInfo.shadCtx.s.lmt.matrix);
                hardware->assureContigSpace(
                    (sizeof(Hk_model_transform) >> 2) + 1);
                hardware->postOpCode (XGLI_DLX_OP_SET_ATTR(HK_LOAD_LMT),
                    OddWord);
                hardware->post (sizeof (Hk_model_transform) >> 3,
                    (double*)&hardware->gtInfo.shadCtx.s.lmt);
                hardware->concludePrim (FALSE);
            }
   	   	}
   	   	if(force || viewGrpItf->changedGmcToWc()) {
			XglTransform *gMod = viewGrpItf->getGmcToWc();
            const double *gMat = gMod->getMatrixDouble();
			conv3x3to4x4 (gMat, tmp);
			if (!cmpXForm (tmp,
            (double*)&hardware->gtInfo.shadCtx.s.gmt.matrix)) {
                // TODO: scale?
                cpyXForm (tmp,
                    (double*)&hardware->gtInfo.shadCtx.s.gmt.matrix);
				hardware->gtInfo.shadCtx.s.gmt.scale = 
					setScale (hardware->gtInfo.shadCtx.s.gmt.matrix);
                hardware->assureContigSpace(
                    (sizeof(Hk_model_transform) >> 2) + 1);
                hardware->postOpCode (XGLI_DLX_OP_SET_ATTR(HK_LOAD_GMT),
                    OddWord);
                hardware->post (sizeof (Hk_model_transform) >> 3,
                    (double*)&hardware->gtInfo.shadCtx.s.gmt);
                hardware->concludePrim (FALSE);
            }
       	}
       	if(force || viewGrpItf->changedWcToCc()) {
			XglTransform *vTran = viewGrpItf->getWcToCc();
            const double *vMat = vTran->getMatrixDouble();
			conv3x3to4x4 (vMat, tmp);
			if (!cmpXForm (tmp,
            (double*)&hardware->gtInfo.shadCtx.s.view.vt)) {
                cpyXForm (tmp,
                    (double*)&hardware->gtInfo.shadCtx.s.view.vt);
				XglTransform *ivTran = vTran->invert (vTran);
            	const double *ivMat = ivTran->getMatrixDouble();
				conv3x3to4x4 (ivMat, tmp);
                cpyXForm (tmp,
                    (double*)&hardware->gtInfo.shadCtx.s.view.ivt);
                hardware->assureContigSpace(
                    (sizeof(Hk_view) >> 2) + 1);
                hardware->postOpCode (XGLI_DLX_OP_SET_ATTR(HK_VIEW),
                    OddWord);
                hardware->post (sizeof (Hk_view) >> 3,
                    (double*)&hardware->gtInfo.shadCtx.s.view);
                hardware->concludePrim (FALSE);
            }
       	}
    }
}
