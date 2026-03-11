
// Copyright (c) 1992 by Sun Microsystems, Inc.

#pragma ident "@(#)DpCtx3dAttrGt.cc 1.4 92/10/23"

#include <xgli/PrimData.h>
#include <xgli/StrokeGroup3d.h>
#include <xgli/RasterWin.h>
#include <xgli/LinePattern.h>
#include <xgli/Context3d.h>

#include "DpMgrGt.h"
#include "DpDevGt.h"
#include "DpCtx3dGt.h"
#include "DpCtxShareGt.h"
#include "GtUtils.h"
#include "GtCode.h"

// TODO: Generally handle index colors

void
XglDpCtx3dGt::handle3dGeneralChanges(Xgl_usgn32 changeBits,
	const XglStrokeGroup3d *curStroke)
{
    if (changeBits) { // TODO:...
		if (changeBits & XGLI_3D_HLHSR_MODE_MASK) {
		}
     	if (changeBits & XGLI_3D_HLHSR_DATA_MASK) {
		}
     	if (changeBits & XGLI_3D_Z_BUFFER_COMP_METHOD_MASK) {
		}
     	if (changeBits & XGLI_3D_Z_BUFFER_WRITE_MASK) {
		}
     	if (changeBits & XGLI_3D_JITTER_OFFSET_MASK) {
		}
     	if (changeBits & XGLI_3D_BLEND_DRAW_MODE_MASK) {
		}
     	if (changeBits & XGLI_3D_BLEND_FREEZE_Z_BUFFER_MASK) {
		}
     	if (changeBits & XGLI_3D_ACCUM_OP_DEST_MASK) {
		}
	}
}

void
XglDpCtx3dGt::handle3dLineChanges(Xgl_usgn32 changeBits,
	const XglStrokeGroup3d *curStroke)
{
    if (changeBits) {

		XglContext3d *ctx3d = (XglContext3d *)(XglDpCtxShareGt::ctx);
		
		if (changeBits & XGLI_3D_LINE_COLOR_INTERP_MASK) {
			const Xgl_boolean shadMeth = curStroke->getColorInterp ();
			Hk_line_shading_method gtShad = shadMeth ? 
			HK_LINE_SHADING_INTERPOLATE : HK_LINE_SHADING_NONE;
			UpdateState (hki_line_shading_method, 
			HK_LINE_SHADING_METHOD, gtShad);
		}
		if (changeBits & XGLI_3D_LINE_DC_OFFSET_MASK) {
			// TODO:
		}
	}
}


void
XglDpCtx3dGt::handle3dDCueChanges(Xgl_usgn32 changeBits,
	const XglStrokeGroup3d *curStroke)
{
    if (changeBits) {

		XglContext3d *ctx3d = (XglContext3d *)(XglDpCtxShareGt::ctx);
		
		if (changeBits & XGLI_3D_DEPTH_CUE_INTERP_MASK) {
// TODO: Check with Dean
			const Xgl_boolean dCueInterp = ctx3d->getDepthCueInterp();
			Hk_line_shading_method gtShad = dCueInterp ? 
			HK_LINE_SHADING_INTERPOLATE : HK_LINE_SHADING_NONE;
			UpdateState (hki_line_shading_method, 
			HK_LINE_SHADING_METHOD, gtShad);
		}
		if (changeBits & XGLI_3D_DEPTH_CUE_MODE_MASK) {
// TODO: Check with Dean
			const Xgl_depth_cue_mode dC = ctx3d->getDepthCueMode();
			int dCgt = dC == XGL_DEPTH_CUE_OFF ? FALSE : TRUE;
			UpdateState (depth_cue_enable, HK_DEPTH_CUE_ENABLE, dCgt);
		}
		if (changeBits & XGLI_3D_DEPTH_CUE_COLOR_MASK) {
			const Xgl_color xglCol = ctx3d->getDepthCueColor();
			Hk_rgb colGt;
// TODO: what about indexed color?
			colGt.r = xglCol.rgb.r;
			colGt.g = xglCol.rgb.g;
			colGt.b = xglCol.rgb.b;
			UpdateState (dc_color, HK_DEPTH_CUE_COLOR, colGt);
		}
		if (changeBits & XGLI_3D_DEPTH_CUE_REF_PLANES_MASK) {
			double refPlns[2];
			ctx3d->getDepthCueRefPlanes(refPlns);
			Hk_depth_cue_parameters dcPrmsGt;
			dcPrmsGt.z_front = refPlns[0];
			dcPrmsGt.z_back =  refPlns[1];
			dcPrmsGt.scale_front = 
			hardware->gtInfo.shadCtx.s.dc_parameters.scale_front;
			dcPrmsGt.scale_back = 
			hardware->gtInfo.shadCtx.s.dc_parameters.scale_back;
			UpdateState (dc_parameters, HK_DEPTH_CUE_PARAMETERS,
			dcPrmsGt);
		}
		if (changeBits & XGLI_3D_DEPTH_CUE_SCALE_FACTORS_MASK) {
			float scaleFacts[2];
			ctx3d->getDepthCueScaleFactors(scaleFacts);
			Hk_depth_cue_parameters dcPrmsGt;
			dcPrmsGt.scale_front = scaleFacts[0];
			dcPrmsGt.scale_back =  scaleFacts[1];
			dcPrmsGt.z_front = 
			hardware->gtInfo.shadCtx.s.dc_parameters.z_front;
			dcPrmsGt.z_back = 
			hardware->gtInfo.shadCtx.s.dc_parameters.z_back;
			UpdateState (dc_parameters, HK_DEPTH_CUE_PARAMETERS,
			dcPrmsGt);
		}
    }
}

void
XglDpCtx3dGt::handle3dSurfBackChanges(Xgl_usgn32 changeBits,
        const XglStrokeGroup3d *curStroke)
{
    if (changeBits) {

		XglContext3d *ctx3d = (XglContext3d *)(XglDpCtxShareGt::ctx);
		
		if (changeBits & XGLI_3D_SURF_ILLUMINATION_MASK) {
		}
		if (changeBits & XGLI_3D_SURF_AMBIENT_MASK) {
		}
		if (changeBits & XGLI_3D_SURF_DIFFUSE_MASK) {
		}
		if (changeBits & XGLI_3D_SURF_SPECULAR_MASK) {
		}
		if (changeBits & XGLI_3D_SURF_SPECULAR_COLOR_MASK) {
		}
		if (changeBits & XGLI_3D_SURF_SPECULAR_POWER_MASK) {
		}
		if (changeBits & XGLI_3D_SURF_LIGHT_COMPONENT_MASK) {
		}
		if (changeBits & XGLI_3D_SURF_LIGHT_TYPE_MASK) {
		}
		if (changeBits & XGLI_3D_SURF_TRANSP_MASK) {
		}
		if (changeBits & XGLI_3D_SURF_DMAP_NUM_MASK) {
		}
		if (changeBits & XGLI_3D_SURF_DMAP_MASK) {
		}
		if (changeBits & XGLI_3D_SURF_DMAP_SWITCHES_MASK) {
		}
	}
}


void
XglDpCtx3dGt::handle3dSurfFrontChanges(Xgl_usgn32 changeBits,
        const XglStrokeGroup3d *curStroke)
{
    if (changeBits) {

		XglContext3d *ctx3d = (XglContext3d *)(XglDpCtxShareGt::ctx);
		
		if (changeBits & XGLI_3D_SURF_ILLUMINATION_MASK) {
		}
		if (changeBits & XGLI_3D_SURF_AMBIENT_MASK) {
		}
		if (changeBits & XGLI_3D_SURF_DIFFUSE_MASK) {
		}
		if (changeBits & XGLI_3D_SURF_SPECULAR_MASK) {
		}
		if (changeBits & XGLI_3D_SURF_SPECULAR_COLOR_MASK) {
		}
		if (changeBits & XGLI_3D_SURF_SPECULAR_POWER_MASK) {
		}
		if (changeBits & XGLI_3D_SURF_LIGHT_COMPONENT_MASK) {
		}
		if (changeBits & XGLI_3D_SURF_LIGHT_TYPE_MASK) {
		}
		if (changeBits & XGLI_3D_SURF_TRANSP_MASK) {
		}
		if (changeBits & XGLI_3D_SURF_DMAP_NUM_MASK) {
		}
		if (changeBits & XGLI_3D_SURF_DMAP_MASK) {
		}
		if (changeBits & XGLI_3D_SURF_DMAP_SWITCHES_MASK) {
		}
	}
}


void
XglDpCtx3dGt::handle3dSurfGeneralChanges(Xgl_usgn32 changeBits,
        const XglStrokeGroup3d *curStroke)
{
    if (changeBits) {

		XglContext3d *ctx3d = (XglContext3d *)(XglDpCtxShareGt::ctx);
		
		if (changeBits & XGLI_3D_LIGHT_NUM_MASK) {
		}
		if (changeBits & XGLI_3D_LIGHTS_MASK) {
		}
		if (changeBits & XGLI_3D_SURF_DC_OFFSET_MASK) {
		}
		if (changeBits & XGLI_3D_SURF_FACE_CULL_MASK) {
		}
		if (changeBits & XGLI_3D_SURF_FACE_DISTINGUISH_MASK) {
		}
		if (changeBits & XGLI_3D_SURF_NORMAL_FLIP_MASK) {
		}
		if (changeBits & XGLI_3D_SURF_SILHOUETTE_EDGE_FLAG_MASK) {
		}
		if (changeBits & XGLI_3D_SURF_GEOM_NORMAL_MASK) {
		}
		if (changeBits & XGLI_3D_LIGHT_SWITCHES_MASK) {
		}
		if (changeBits & XGLI_SURF_TRANSP_METHOD_MASK) {
		}
		if (changeBits & XGLI_SURF_TRANSP_BLEND_EQ_MASK) {
		}
	}
}


void
XglDpCtx3dGt::handle3dCurveGeneralChanges(Xgl_usgn32 changeBits,
        const XglStrokeGroup3d *curStroke)
{
    if (changeBits) {

		XglContext3d *ctx3d = (XglContext3d *)(XglDpCtxShareGt::ctx);
		
		if (changeBits & XGLI_MIN_TESSELLATION_MASK) {
		}
		if (changeBits & XGLI_MAX_TESSELLATION_MASK) {
		}
	}
}








