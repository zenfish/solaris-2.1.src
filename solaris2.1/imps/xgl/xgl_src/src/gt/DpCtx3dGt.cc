
// Copyright (c) 1992 by Sun Microsystems, Inc.

#pragma ident "@(#)DpCtx3dGt.cc 1.10 92/10/23"

#include <xgl/xgl.h>
#include <xgli/RasterWin.h>
#include <xgli/Device.h>
#include <xgli/Cmap.h>
#include <xgli/Transform.h>
#include <xgli/ViewGrp3dItf.h>
#include "GtCode.h"
#include "GtUtils.h"
#include "DpMgrGt.h"
#include "DpDevGt.h"
#include "DpCtx3dGt.h"

int
XglDpCtx3dGt::li1ClearAccumulation(Xgl_color*)
{
	// TODO:
	return 1;
}

XglDpCtx3dGt::XglDpCtx3dGt(XglContext3d* context, XglDpDevGt* dev)
 : XglDpCtx3d(context), XglDpCtxShareGt(dev, (XglContext*)context)
{
    INTRACE("XglDpCtx3dGt::XglDpCtx3dGt");

	// register view concerns
    Xgli_view_flag_3d checkXformsFlag;
	checkXformsFlag.a =
    XGLI_VIEW_A_MC_TO_GMC	|
    XGLI_VIEW_A_GMC_TO_WC	|
    XGLI_VIEW_A_WC_TO_CC;

	checkXformsFlag.b =
	XGLI_VIEW_B_CC_TO_WC 			|
	XGLI_VIEW_B_API_VCLIP_PLUS_W	|
	XGLI_VIEW_B_API_DEPTH_CUE_MODE	|
	XGLI_VIEW_B_API_HLHSR_MODE		|
	XGLI_VIEW_B_API_JITTER_OFFSET;

	checkXformsFlag.c = 
	XGLI_VIEW_C_API_LIGHTS			|
	XGLI_VIEW_C_API_MCLIP_PLANES	|
	XGLI_VIEW_C_API_FACE_CULL		|
	XGLI_VIEW_C_API_FACE_DISTINGUISH|
	XGLI_VIEW_C_API_FRONT_ILLUM		|
	XGLI_VIEW_C_API_BACK_ILLUM		|
	XGLI_VIEW_C_API_SILHOUETTE_EDGE	|
	XGLI_VIEW_C_API_DCUE_PLANES;
	

	checkXforms = viewGrpItf->createViewConcern(checkXformsFlag);

    OUTRACE("XglDpCtx3dGt::XglDpCtx3dGt Done");
}

XglDpCtx3dGt::~XglDpCtx3dGt(void)
{
    INTRACE("XglDpCtx3dGt::~XglDpCtx3dGt");
    OUTRACE("XglDpCtx3dGt::~XglDpCtx3dGt Done");
}

void
XglDpCtx3dGt::handle3dChanges(
     Xgl_usgn32 grp,
     Xgl_usgn32 changeBits,
	 const XglStrokeGroup3d *curStroke,
     void (XglDpCtx3dGt::*hdlFunc)(Xgl_usgn32, const XglStrokeGroup3d*))
{
    if (id == hardware->curCtxID) {
        if (updateStatus & grp)
                (this->*(hdlFunc))(changeBits, curStroke);
        else {
            (this->*(hdlFunc))(~0, curStroke);
            updateStatus |= grp;
        }
    }    
    else {
        (this->*(hdlFunc))(~0, curStroke);
        updateStatus = grp;
    }
}

void
XglDpCtx3dGt::handleViewChanges ()
{
	Xgl_boolean force = id == hardware->curCtxID ? FALSE : TRUE; 
    Xgl_boolean changed = viewGrpItf->changedComposite (checkXforms);

	if(changed || force) {
        if(viewGrpItf->changedMcToGmc() || force) {
			XglTransform *lMod = viewGrpItf->getMcToGmc();
    		const double *lMat = lMod->getMatrixDouble();
			if (!cmpXForm (lMat,
			(double*)&hardware->gtInfo.shadCtx.s.lmt.matrix)) {
				// TODO: scale?
				cpyXForm (lMat,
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
        if(viewGrpItf->changedGmcToWc() || force) {
    		XglTransform *gMod = viewGrpItf->getGmcToWc();
    		const double *gMat = gMod->getMatrixDouble();
			if (!cmpXForm (gMat,
			(double*)&hardware->gtInfo.shadCtx.s.gmt.matrix)) {
				// TODO: scale?
				cpyXForm (gMat,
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
        if(viewGrpItf->changedWcToCc() || force){
			XglTransform *vTran = viewGrpItf->getWcToCc();
    		const double *vMat = vTran->getMatrixDouble();
			XglTransform *ivTran = viewGrpItf->getCcToWc();
    		const double *ivMat = ivTran->getMatrixDouble();
			if (!cmpXForm (vMat,
			(double*)&hardware->gtInfo.shadCtx.s.view.vt)) {
				cpyXForm (vMat,
					(double*)&hardware->gtInfo.shadCtx.s.view.vt);
				cpyXForm (ivMat,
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
        if(viewGrpItf->changedApiVclipPlusW() || force){
			Xgl_boolean flag = viewGrpItf->getApiVclipPlusW();
			// TODO: now what?
		}
        if(viewGrpItf->changedApiDepthCueMode() || force){
			Xgl_depth_cue_mode dcm = viewGrpItf->getApiDepthCueMode();
			// TODO: now what?
		}
        if(viewGrpItf->changedApiHlhsrMode() || force){
			Xgl_hlhsr_mode hlhsr = viewGrpItf->getApiHlhsrMode();
			// TODO: now what?
		}
        if(viewGrpItf->changedApiJitterOffset() || force){
			const Xgl_pt_d2d offset = viewGrpItf->getApiJitterOffset();
			// TODO: now what?
		}
        if(viewGrpItf->changedApiLights() || force){
			// TODO: check syntax
			// const XglLight *lights = viewGrpItf->getApiLights();
			// TODO: now what?
		}
        if(viewGrpItf->changedApiMclipPlanes() || force){
			const Xgl_plane *cPlanes = viewGrpItf->getApiMclipPlanes();
			// TODO: now what?
		}
        if(viewGrpItf->changedApiFaceCull() || force){
			Xgl_surf_cull_mode cMode = viewGrpItf->getApiFaceCull();
			// TODO: now what?
		}
        if(viewGrpItf->changedApiFaceDistinguish() || force){
			Xgl_boolean fDist = viewGrpItf->getApiFaceDistinguish();
			// TODO: now what?
		}
        if(viewGrpItf->changedApiFrontIllum() || force){
			Xgl_surf_illumination sIllum = viewGrpItf->getApiFrontIllum();
			// TODO: now what?
		}
        if(viewGrpItf->changedApiBackIllum() || force){
			Xgl_surf_illumination sIllum = viewGrpItf->getApiBackIllum();
			// TODO: now what?
		}
        if(viewGrpItf->changedApiSilhouetteEdge() || force){
			Xgl_boolean silEdge = viewGrpItf->getApiSilhouetteEdge();
			// TODO: now what?
		}
        if(viewGrpItf->changedApiDcuePlanes() || force){
			double dCPlanes[8/*HowMany?*/];
			viewGrpItf->getApiDcuePlanes(dCPlanes);
			// TODO: now what?
		}
	}
}

