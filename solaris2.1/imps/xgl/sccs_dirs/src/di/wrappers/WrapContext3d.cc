/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)WrapContext3d.cc 1.61     92/10/23 SMI"

#include <stdarg.h>
#include <stdio.h>

#include <xgl/xgl.h>
#include "xgli/Context3d.h"
#include "xgli/SysState.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/DpCtx3d.h"
#include "xgli/PrimData.h"

//
// XglContext3d* ctx3d will be assumed
//    1) non-null
//    2) of type XglContext3d
//
// (responsibility of the caller)

void xgli_3d_context_set(XglContext3d* ctx3d, va_list* vlist)
{
    Xgl_attribute	att_type;
    Xgl_usgn32		attr_val_num = 1;

    //
    // Attributes are first in hierarchy order then in alphabetical order
    //
    while (att_type = va_arg(*vlist, Xgl_attribute)) {
        switch(att_type) {
	    case XGL_OBJ_APPLICATION_DATA:
		ctx3d->setApplicationData(va_arg(*vlist, void*));
		break;
            case XGL_CTX_ATEXT_CHAR_HEIGHT:
		ctx3d->setAtextCharHeight(va_arg(*vlist, double));
                break;
            case XGL_CTX_ATEXT_CHAR_SLANT_ANGLE:
		ctx3d->setAtextCharSlantAngle(va_arg(*vlist, double));
                break;
            case XGL_CTX_ATEXT_CHAR_UP_VECTOR:
            {
                Xgl_pt_f2d* pvec;

                pvec = va_arg(*vlist, Xgl_pt_f2d*);
                if (pvec != NULL) ctx3d->setAtextCharUpVector(*pvec);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_CTX_ATEXT_CHAR_UP_VECTOR");
		break;
            }
            case XGL_CTX_ATEXT_STYLE:
		ctx3d->setAtextStyle(va_arg(*vlist, Xgl_atext_style));
                break;
            case XGL_CTX_ATEXT_ALIGN_HORIZ:
		ctx3d->setAtextAlignHoriz(va_arg(*vlist, Xgl_stext_align_horiz));
                break;
            case XGL_CTX_ATEXT_ALIGN_VERT:
		ctx3d->setAtextAlignVert(va_arg(*vlist, Xgl_stext_align_vert));
                break;
            case XGL_CTX_ATEXT_PATH:
		ctx3d->setAtextPath(va_arg(*vlist, Xgl_stext_path));
                break;
            case XGL_CTX_ARC_FILL_STYLE:
		ctx3d->setArcFillStyle(va_arg(*vlist, Xgl_arc_fill_style));
                break;
            case XGL_CTX_BACKGROUND_COLOR:
            {
                Xgl_color* pcolor;

                pcolor = va_arg(*vlist, Xgl_color*);
                if (pcolor != NULL) ctx3d->setBackgroundColor(*pcolor);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_CTX_BACKGROUND_COLOR");
                break;
            }
            case XGL_CTX_CLIP_PLANES:
		ctx3d->setClipPlanes(va_arg(*vlist, Xgl_clip_planes));
                break;
            case XGL_CTX_DEFERRAL_MODE:
		ctx3d->setDeferralMode(va_arg(*vlist, Xgl_deferral_mode));
                break;
            case XGL_CTX_DEVICE:
		ctx3d->setDevice((XglDevice*)va_arg(*vlist, Xgl_dev));
                break;
            case XGL_CTX_EDGE_AA_BLEND_EQ:
		ctx3d->setEdgeAaBlendEq(va_arg(*vlist, Xgl_blend_eq));
                break;
            case XGL_CTX_EDGE_AA_FILTER_WIDTH:
		ctx3d->setEdgeAaFilterWidth(va_arg(*vlist, Xgl_usgn32));
                break;
            case XGL_CTX_EDGE_ALT_COLOR:
            {
                Xgl_color* pcolor;

                pcolor = va_arg(*vlist, Xgl_color*);
                if (pcolor != NULL) ctx3d->setEdgeAltColor(*pcolor);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_CTX_EDGE_ALT_COLOR");
                break;
            }
            case XGL_CTX_EDGE_CAP:
		ctx3d->setEdgeCap(va_arg(*vlist, Xgl_line_cap));
                break;
            case XGL_CTX_EDGE_COLOR:
            {
                Xgl_color* pcolor;

                pcolor = va_arg(*vlist, Xgl_color*);
                if (pcolor != NULL) ctx3d->setEdgeColor(*pcolor);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_CTX_EDGE_COLOR");
                break;
            }
            case XGL_CTX_EDGE_JOIN:
		ctx3d->setEdgeJoin(va_arg(*vlist, Xgl_line_join));
                break;
            case XGL_CTX_EDGE_MITER_LIMIT:
		ctx3d->setEdgeMiterLimit(va_arg(*vlist, double));
                break;
            case XGL_CTX_EDGE_PATTERN:
	    {
		Xgl_lpat	line_pat;

		line_pat = va_arg(*vlist, Xgl_lpat);
		if (line_pat != NULL)
		    ctx3d->setEdgePattern((XglLinePattern*)line_pat);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_CTX_EDGE_PATTERN");
                break;
	    }
            case XGL_CTX_EDGE_STYLE:
		ctx3d->setEdgeStyle(va_arg(*vlist, Xgl_line_style));
                break;
            case XGL_CTX_EDGE_WIDTH_SCALE_FACTOR:
		ctx3d->setEdgeWidthScaleFactor(va_arg(*vlist, double));
                break;
            case XGL_CTX_GEOM_DATA_IS_VOLATILE:
		ctx3d->setGeomDataIsVolatile(va_arg(*vlist, Xgl_boolean));
                break;
            case XGL_CTX_GLOBAL_MODEL_TRANS:
	    {
		Xgl_trans	gmt = NULL;

		gmt = va_arg(*vlist, Xgl_trans);
		if (gmt != NULL) ctx3d->setGlobalModelTrans((XglTransform*)gmt);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_CTX_GLOBAL_MODEL_TRANS");
                break;
	    }
            case XGL_CTX_LINE_AA_BLEND_EQ:
		ctx3d->setLineAaBlendEq(va_arg(*vlist, Xgl_blend_eq));
                break;
            case XGL_CTX_LINE_AA_FILTER_WIDTH:
		ctx3d->setLineAaFilterWidth(va_arg(*vlist, Xgl_usgn32));
                break;
            case XGL_CTX_LINE_ALT_COLOR:
            {
                Xgl_color* pcolor;

                pcolor = va_arg(*vlist, Xgl_color*);
                if (pcolor != NULL) ctx3d->setLineAltColor(*pcolor);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_CTX_LINE_ALT_COLOR");
                break;
            }
            case XGL_CTX_LINE_CAP:
		ctx3d->setLineCap(va_arg(*vlist, Xgl_line_cap));
                break;
            case XGL_CTX_LINE_COLOR:
            {
                Xgl_color* pcolor;

                pcolor = va_arg(*vlist, Xgl_color*);
                if (pcolor != NULL) ctx3d->setLineColor(*pcolor);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_CTX_LINE_COLOR");
                break;
            }
            case XGL_CTX_LINE_COLOR_SELECTOR:
		ctx3d->setLineColorSelector(va_arg(*vlist, Xgl_line_color_sel));
                break;
            case XGL_CTX_LINE_JOIN:
		ctx3d->setLineJoin(va_arg(*vlist, Xgl_line_join));
                break;
            case XGL_CTX_LINE_MITER_LIMIT:
		ctx3d->setLineMiterLimit(va_arg(*vlist, double));
                break;
            case XGL_CTX_LINE_PATTERN:
	    {
		Xgl_lpat	line_pat;

		line_pat = va_arg(*vlist, Xgl_lpat);
		if (line_pat != NULL)
		    ctx3d->setLinePattern((XglLinePattern*)line_pat);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_CTX_LINE_PATTERN");
                break;
	    }
            case XGL_CTX_LINE_STYLE:
		ctx3d->setLineStyle(va_arg(*vlist, Xgl_line_style));
                break;
            case XGL_CTX_LINE_WIDTH_SCALE_FACTOR:
		ctx3d->setLineWidthScaleFactor(va_arg(*vlist, double));
                break;
            case XGL_CTX_LOCAL_MODEL_TRANS:
	    {
		Xgl_trans	lmt = NULL;

		lmt = va_arg(*vlist, Xgl_trans);
		if (lmt != NULL) ctx3d->setLocalModelTrans((XglTransform*)lmt);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_CTX_LOCAL_MODEL_TRANS");
                break;
	    }
            case XGL_CTX_MARKER_AA_BLEND_EQ:
		ctx3d->setMarkerAaBlendEq(va_arg(*vlist, Xgl_blend_eq));
                break;
            case XGL_CTX_MARKER_AA_FILTER_WIDTH:
		ctx3d->setMarkerAaFilterWidth(va_arg(*vlist, Xgl_usgn32));
                break;
            case XGL_CTX_MARKER_COLOR:
            {
                Xgl_color* pcolor;

                pcolor = va_arg(*vlist, Xgl_color*);
                if (pcolor != NULL) ctx3d->setMarkerColor(*pcolor);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_CTX_MARKER_COLOR");
                break;
            }
            case XGL_CTX_MARKER_COLOR_SELECTOR:
		ctx3d->setMarkerColorSelector(va_arg(*vlist, Xgl_marker_color_sel));
                break;
            case XGL_CTX_MARKER:
		ctx3d->setMarker((XglMarker*)va_arg(*vlist, Xgl_marker));
                break;
            case XGL_CTX_MARKER_SCALE_FACTOR:
		ctx3d->setMarkerScaleFactor(va_arg(*vlist, double));
                break;
            case XGL_CTX_MAX_TESSELLATION:
		ctx3d->setMaxTessellation(va_arg(*vlist, Xgl_usgn32));
                break;
            case XGL_CTX_MIN_TESSELLATION:
		ctx3d->setMinTessellation(va_arg(*vlist, Xgl_usgn32));
                break;
            case XGL_CTX_MODEL_TRANS_STACK_SIZE:
		ctx3d->setModelTransStackSize(va_arg(*vlist, Xgl_usgn32));
                break;
            case XGL_CTX_NEW_FRAME_ACTION:
		ctx3d->setNewFrameAction(va_arg(*vlist, Xgl_ctx_new_frame_action));
                break;
            case XGL_CTX_NURBS_CURVE_APPROX:
		ctx3d->setNurbsCurveApprox(va_arg(*vlist, Xgl_curve_approx));
                break;
            case XGL_CTX_NURBS_CURVE_APPROX_VAL:
		ctx3d->setNurbsCurveApproxValue(va_arg(*vlist, double));
                break;
	    case XGL_CTX_NURBS_SURF_APPROX:
		ctx3d->setNurbsSurfApprox(va_arg(*vlist, Xgl_surf_approx));
		break;
	    case XGL_CTX_NURBS_SURF_APPROX_VAL_U:
		ctx3d->setNurbsSurfApproxValueU(va_arg(*vlist, double));
		break;
	    case XGL_CTX_NURBS_SURF_APPROX_VAL_V:
		ctx3d->setNurbsSurfApproxValueV(va_arg(*vlist, double));
		break;
	    case XGL_CTX_NURBS_SURF_PARAM_STYLE:
		ctx3d->setNurbsSurfParamStyle(va_arg(*vlist, Xgl_nurbs_surf_param_style));
		break;
	    case XGL_CTX_NURBS_SURF_ISO_CURVE_PLACEMENT:
		ctx3d->setNurbsSurfIsoCurvePlacement(va_arg(*vlist, Xgl_iso_curve_placement));
		break;
	    case XGL_CTX_NURBS_SURF_ISO_CURVE_U_NUM:
		ctx3d->setNurbsSurfIsoCurveUNum(va_arg(*vlist, Xgl_usgn32));
		break;
	    case XGL_CTX_NURBS_SURF_ISO_CURVE_V_NUM:
		ctx3d->setNurbsSurfIsoCurveVNum(va_arg(*vlist, Xgl_usgn32));
		break;
	    case XGL_CTX_NURBS_SURF_LEVEL_PLANE_NUM:
		ctx3d->setNurbsSurfLevelPlaneNum(va_arg(*vlist, Xgl_usgn32));
		break;
	    case XGL_CTX_NURBS_SURF_LEVEL_PLANES:
	    {
               Xgl_level_planes*   planes = NULL;

		planes = va_arg(*vlist, Xgl_level_planes*);
		if (planes != NULL) ctx3d->setNurbsSurfLevelPlanes(*planes);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_CTX_NURBS_SURF_LEVEL_PLANES");
                break;
	    }
            case XGL_CTX_PICK_APERTURE:
            {
                Xgl_bounds_d3d* pbounds;

                pbounds = va_arg(*vlist, Xgl_bounds_d3d*);
                if (pbounds != NULL) ctx3d->setPickAperture(*pbounds);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_CTX_PICK_APERTURE");
                break;
            }
            case XGL_CTX_PICK_BUFFER_SIZE:
                ctx3d->setPickBufferSize(va_arg(*vlist, Xgl_usgn32));
                break;
            case XGL_CTX_PICK_ENABLE:
                ctx3d->setPickEnable(va_arg(*vlist, Xgl_boolean));
                break;
            case XGL_CTX_PICK_ID_1:
                ctx3d->setPickId1(va_arg(*vlist, Xgl_usgn32));
                break;
            case XGL_CTX_PICK_ID_2:
                ctx3d->setPickId2(va_arg(*vlist, Xgl_usgn32));
                break;
            case XGL_CTX_PICK_STYLE:
                ctx3d->setPickStyle(va_arg(*vlist, Xgl_pick_style));
                break;
            case XGL_CTX_PICK_SURF_STYLE:
                ctx3d->setPickSurfStyle(va_arg(*vlist, Xgl_pick_surf_style));
                break;
            case XGL_CTX_PLANE_MASK:
		ctx3d->setPlaneMask(va_arg(*vlist, Xgl_usgn32));
                break;
            case XGL_CTX_RASTER_FILL_STYLE:
		ctx3d->setRasterFillStyle(va_arg(*vlist, Xgl_raster_fill_style));
                break;
            case XGL_CTX_RASTER_FPAT:
	    {
		Xgl_ras		raster = NULL;

		raster = va_arg(*vlist, Xgl_ras);
		if (raster != NULL)
		    ctx3d->setRasterFpat((XglRasterMem*)raster);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_CTX_RASTER_FPAT");
                break;
	    }
            case XGL_CTX_RASTER_FPAT_POSITION:
            {
                Xgl_pt_i2d* ppos;

                ppos = va_arg(*vlist, Xgl_pt_i2d*);
                if (ppos != NULL) ctx3d->setRasterFpatPosition(*ppos);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_CTX_RASTER_FPAT_POSITION");
                break;
            }
            case XGL_CTX_RASTER_STIPPLE_COLOR:
            {
                Xgl_color* pcolor;

                pcolor = va_arg(*vlist, Xgl_color*);
                if (pcolor != NULL) ctx3d->setRasterStippleColor(*pcolor);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_CTX_RASTER_STIPPLE_COLOR");
                break;
            }
            case XGL_CTX_RENDERING:
                // This is provided for backward compatibility with XGL 2.0
		{
                    Xgl_boolean val = va_arg(*vlist, Xgl_boolean);

                    if (val) {
                        ctx3d->setRenderBuffer(XGL_RENDER_DRAW_BUFFER);
                    }
                    else {
                        ctx3d->setRenderBuffer(XGL_RENDER_NONE);
                    }
		}
                break;
            case XGL_CTX_RENDER_BUFFER:
                ctx3d->setRenderBuffer(va_arg(*vlist, Xgl_render_mode));
                break;
            case XGL_CTX_ROP:
		ctx3d->setRop(va_arg(*vlist, Xgl_rop_mode));
                break;
            case XGL_CTX_STEXT_AA_BLEND_EQ:
		ctx3d->setStextAaBlendEq(va_arg(*vlist, Xgl_blend_eq));
                break;
            case XGL_CTX_STEXT_AA_FILTER_WIDTH:
		ctx3d->setStextAaFilterWidth(va_arg(*vlist, Xgl_usgn32));
                break;
            case XGL_CTX_SFONT_0:
	    {
		Xgl_sfont	font = NULL;

		font = va_arg(*vlist, Xgl_sfont);
		if (font != NULL)
		    ctx3d->setSfont0((XglSfont*)font);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_CTX_SFONT_0");
                break;
	    }
            case XGL_CTX_SFONT_1:
	    {
		Xgl_sfont	font = NULL;

		font = va_arg(*vlist, Xgl_sfont);
		if (font != NULL)
		    ctx3d->setSfont1((XglSfont*)font);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_CTX_SFONT_1");
                break;
	    }
            case XGL_CTX_SFONT_2:
	    {
		Xgl_sfont	font = NULL;

		font = va_arg(*vlist, Xgl_sfont);
		if (font != NULL)
		    ctx3d->setSfont2((XglSfont*)font);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_CTX_SFONT_2");
                break;
	    }
            case XGL_CTX_SFONT_3:
	    {
		Xgl_sfont	font = NULL;

		font = va_arg(*vlist, Xgl_sfont);
		if (font != NULL)
		    ctx3d->setSfont3((XglSfont*)font);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_CTX_SFONT_3");
                break;
	    }
            case XGL_CTX_STEXT_CHAR_ENCODING:
		ctx3d->setStextCharEncoding(va_arg(*vlist, Xgl_char_encoding));
                break;
            case XGL_CTX_STEXT_CHAR_EXPANSION_FACTOR:
		ctx3d->setStextCharExpansionFactor(va_arg(*vlist, double));
                break;
            case XGL_CTX_STEXT_CHAR_HEIGHT:
		ctx3d->setStextCharHeight(va_arg(*vlist, double));
                break;
            case XGL_CTX_STEXT_CHAR_SLANT_ANGLE:
		ctx3d->setStextCharSlantAngle(va_arg(*vlist, double));
                break;
            case XGL_CTX_STEXT_CHAR_SPACING:
		ctx3d->setStextCharSpacing(va_arg(*vlist, double));
                break;
            case XGL_CTX_STEXT_CHAR_UP_VECTOR:
            {
                Xgl_pt_f2d* pvector;

                pvector = va_arg(*vlist, Xgl_pt_f2d*);
                if (pvector != NULL) ctx3d->setStextCharUpVector(*pvector);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_CTX_STEXT_CHAR_UP_VECTOR");
                break;
            }
            case XGL_CTX_STEXT_ALIGN_HORIZ:
		ctx3d->setStextAlignHoriz(va_arg(*vlist, Xgl_stext_align_horiz));
                break;
            case XGL_CTX_STEXT_ALIGN_VERT:
		ctx3d->setStextAlignVert(va_arg(*vlist, Xgl_stext_align_vert));
                break;
            case XGL_CTX_STEXT_COLOR:
            {
                Xgl_color* pcolor;

                pcolor = va_arg(*vlist, Xgl_color*);
                if (pcolor != NULL) ctx3d->setStextColor(*pcolor);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_CTX_STEXT_COLOR");
                break;
            }
            case XGL_CTX_STEXT_PATH:
		ctx3d->setStextPath(va_arg(*vlist, Xgl_stext_path));
                break;
            case XGL_CTX_STEXT_PRECISION:
		ctx3d->setStextPrecision(va_arg(*vlist, Xgl_stext_precision));
                break;
            case XGL_CTX_SURF_AA_BLEND_EQ:
                ctx3d->setSurfAaBlendEq(va_arg(*vlist, Xgl_blend_eq));
                break;
            case XGL_CTX_SURF_AA_FILTER_WIDTH:
                ctx3d->setSurfAaFilterWidth(va_arg(*vlist, Xgl_usgn32));
                break;          
            case XGL_CTX_SURF_EDGE_FLAG:
		ctx3d->setSurfEdgeFlag(va_arg(*vlist, Xgl_boolean));
                break;
            case XGL_CTX_SURF_FRONT_COLOR:
            {
                Xgl_color* pcolor;

                pcolor = va_arg(*vlist, Xgl_color*);
                if (pcolor != NULL) ctx3d->setSurfFrontColor(*pcolor);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_CTX_SURF_FRONT_COLOR");
                break;
            }
            case XGL_CTX_SURF_FRONT_COLOR_SELECTOR:
		ctx3d->setSurfFrontColorSelector(va_arg(*vlist, Xgl_surf_color_sel));
                break;
            case XGL_CTX_SURF_FRONT_FILL_STYLE:
		ctx3d->setSurfFrontFillStyle(va_arg(*vlist, Xgl_surf_fill_style));
                break;
            case XGL_CTX_SURF_FRONT_FPAT:
	    {
		Xgl_ras		raster = NULL;

		raster = va_arg(*vlist, Xgl_ras);
		if (raster != NULL)
		    ctx3d->setSurfFrontFpat((XglRasterMem*)raster);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_CTX_SURF_FRONT_FPAT");
                break;
	    }
            case XGL_CTX_SURF_FRONT_FPAT_POSITION:
            {
                Xgl_pt_i2d* ppos;

                ppos = va_arg(*vlist, Xgl_pt_i2d*);
                if (ppos != NULL) ctx3d->setSurfFrontFpatPosition(*ppos);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_CTX_SURF_FRONT_FPAT_POSITION");
                break;
            }
            case XGL_CTX_SURF_INTERIOR_RULE:
		ctx3d->setSurfInteriorRule(va_arg(*vlist, Xgl_interior_rule));
                break;
            case XGL_CTX_THRESHOLD:
            {
                Xgl_threshold* pthres;

                pthres = va_arg(*vlist, Xgl_threshold*);
                if (pthres != NULL) ctx3d->setThreshold(*pthres);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_CTX_THRESHOLD");
                break;
            }
            case XGL_CTX_VDC_MAP:
		ctx3d->setVdcMap(va_arg(*vlist, Xgl_vdc_map));
                break;
            case XGL_CTX_VDC_ORIENTATION:
		ctx3d->setVdcOrientation(va_arg(*vlist, Xgl_vdc_orientation));
                break;
            case XGL_CTX_VIEW_CLIP_BOUNDS:
            {
                Xgl_bounds_d3d* pbounds;

                pbounds = va_arg(*vlist, Xgl_bounds_d3d*);
                if (pbounds != NULL) ctx3d->setViewClipBounds(*pbounds);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_CTX_VIEW_CLIP_BOUNDS");
                break;
            }
            case XGL_CTX_VIEW_MODEL_DATA_TYPE:
		ctx3d->setViewModelDataType(va_arg(*vlist, Xgl_data_type));
                break;
            case XGL_CTX_VIEW_TRANS:
	    {
		Xgl_trans	vt = NULL;

		vt = va_arg(*vlist, Xgl_trans);
		if (vt != NULL) ctx3d->setViewTrans((XglTransform*)vt);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_CTX_VIEW_TRANS");
                break;
	    }
            case XGL_CTX_VDC_WINDOW:
            {
                Xgl_bounds_d3d* pvdc_window;

                pvdc_window = va_arg(*vlist, Xgl_bounds_d3d*);
                if (pvdc_window != NULL) ctx3d->setVdcWindow(*pvdc_window);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_CTX_VDC_WINDOW");
                break;
            }
            case XGL_CTX_DC_VIEWPORT:
            {
                Xgl_bounds_d3d* pdc_viewport;

                pdc_viewport = va_arg(*vlist, Xgl_bounds_d3d*);
                if (pdc_viewport != NULL) ctx3d->setDcViewport(*pdc_viewport);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_CTX_DC_VIEWPORT");
                break;
            }
            case XGL_3D_CTX_BLEND_FREEZE_Z_BUFFER:
		ctx3d->setBlendFreezeZBuffer(va_arg(*vlist, Xgl_boolean));
		break;
            case XGL_3D_CTX_BLEND_DRAW_MODE:
		ctx3d->setBlendDrawMode(va_arg(*vlist, Xgl_blend_draw_mode));
		break;
	    case XGL_3D_CTX_DEPTH_CUE_COLOR:
            {
                Xgl_color* pcolor;

                pcolor = va_arg(*vlist, Xgl_color*);
                if (pcolor != NULL) ctx3d->setDepthCueColor(*pcolor);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_3D_CTX_DEPTH_CUE_COLOR");
                break;
            }
	    case XGL_3D_CTX_DEPTH_CUE_INTERP:
		ctx3d->setDepthCueInterp(va_arg(*vlist, Xgl_boolean));
		break;
	    case XGL_3D_CTX_DEPTH_CUE_MODE:
		ctx3d->setDepthCueMode(va_arg(*vlist, Xgl_depth_cue_mode));
		break;
	    case XGL_3D_CTX_DEPTH_CUE_REF_PLANES:
	    {
		double*	planes = NULL;

		planes = va_arg(*vlist, double*);
		if (planes != NULL) ctx3d->setDepthCueRefPlanes(planes);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_3D_CTX_DEPTH_CUE_REF_PLANES");
                break;
	    }
	    case XGL_3D_CTX_DEPTH_CUE_SCALE_FACTORS:
	    {
		float*	factors = NULL;

		factors = va_arg(*vlist, float*);
		if (factors != NULL) ctx3d->setDepthCueScaleFactors(factors);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_3D_CTX_DEPTH_CUE_SCALE_FACTORS");
                break;
	    }
	    case XGL_3D_CTX_HLHSR_MODE:
		ctx3d->setHlhsrMode(va_arg(*vlist, Xgl_hlhsr_mode));
		break;
	    case XGL_3D_CTX_HLHSR_DATA:
            {
                Xgl_hlhsr_data* pdata;

                pdata = va_arg(*vlist, Xgl_hlhsr_data*);
                if (pdata != NULL) ctx3d->setHlhsrData(*pdata);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_3D_CTX_HLHSR_DATA");
                break;
            }
            case XGL_3D_CTX_ACCUM_OP_DEST:
                ctx3d->setAccumOpDest(va_arg(*vlist, Xgl_buffer_sel));
                break;  
            case XGL_3D_CTX_JITTER_OFFSET:
            {
                 Xgl_pt_d2d*    jitter_offset = NULL;
                 jitter_offset = va_arg(*vlist, Xgl_pt_d2d*);
                 if (jitter_offset != NULL)
                     ctx3d->setJitterOffset(*jitter_offset);
                 else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_3D_CTX_JITTER_OFFSET");
                break;

            }
	    case XGL_3D_CTX_LIGHTS:
	    {
		XglLight**	lights = NULL;

		lights = va_arg(*vlist, XglLight**);
		if (lights != NULL) ctx3d->setLights(lights);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_3D_CTX_LIGHTS");
                break;
	    }
	    case XGL_3D_CTX_LIGHT_NUM:
		ctx3d->setLightNum(va_arg(*vlist, Xgl_usgn32));
		break;
	    case XGL_3D_CTX_LIGHT_SWITCHES:
	    {
		Xgl_boolean*	switches = NULL;

		switches = va_arg(*vlist, Xgl_boolean*);
		if (switches != NULL) ctx3d->setLightSwitches(switches);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_3D_CTX_LIGHT_SWITCHES");
                break;
	    }
	    case XGL_3D_CTX_LINE_COLOR_INTERP:
		ctx3d->setLineColorInterp(va_arg(*vlist, Xgl_boolean));
		break;
	    case XGL_3D_CTX_MODEL_CLIP_PLANES:
	    {
		Xgl_plane*	planes = NULL;

		planes = va_arg(*vlist, Xgl_plane*);
		if (planes != NULL) ctx3d->setModelClipPlanes(planes);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_3D_CTX_MODEL_CLIP_PLANES");
                break;
	    }
	    case XGL_3D_CTX_MODEL_CLIP_PLANE_NUM:
		ctx3d->setModelClipPlaneNum(va_arg(*vlist, Xgl_usgn32));
		break;
	    case XGL_3D_CTX_SURF_BACK_COLOR:
            {
                Xgl_color* pcolor;

                pcolor = va_arg(*vlist, Xgl_color*);
                if (pcolor != NULL) ctx3d->setSurfBackColor(*pcolor);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_3D_CTX_SURF_BACK_COLOR");
                break;
            }
	    case XGL_3D_CTX_SURF_BACK_COLOR_SELECTOR:
		ctx3d->setSurfBackColorSelector(va_arg(*vlist, Xgl_surf_color_sel));
		break;
	    case XGL_3D_CTX_SURF_BACK_FILL_STYLE:
		ctx3d->setSurfBackFillStyle(va_arg(*vlist, Xgl_surf_fill_style));
		break;
	    case XGL_3D_CTX_SURF_BACK_FPAT:
	    {
		Xgl_ras		raster = NULL;

		raster = va_arg(*vlist, Xgl_ras);
		if (raster != NULL)
		    ctx3d->setSurfBackFpat((XglRasterMem*)raster);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_3D_CTX_SURF_BACK_FPAT");
                break;
	    }
	    case XGL_3D_CTX_SURF_BACK_FPAT_POSITION:
            {
                Xgl_pt_i2d* ppos;

                ppos = va_arg(*vlist, Xgl_pt_i2d*);
                if (ppos != NULL) ctx3d->setSurfBackFpatPosition(*ppos);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_3D_CTX_SURF_BACK_FPAT_POSITION");
                break;
            }
	    case XGL_3D_CTX_SURF_DC_OFFSET:
		ctx3d->setSurfDcOffset(va_arg(*vlist, Xgl_boolean));
		break;
	    case XGL_3D_CTX_SURF_FACE_CULL:
		ctx3d->setSurfFaceCull(va_arg(*vlist, Xgl_surf_cull_mode));
		break;
	    case XGL_3D_CTX_SURF_FACE_DISTINGUISH:
		ctx3d->setSurfFaceDistinguish(va_arg(*vlist, Xgl_boolean));
		break;
	    case XGL_3D_CTX_SURF_FRONT_AMBIENT:
		ctx3d->setSurfFrontAmbient(va_arg(*vlist, double));
		break;
	    case XGL_3D_CTX_SURF_BACK_AMBIENT:
		ctx3d->setSurfBackAmbient(va_arg(*vlist, double));
		break;
	    case XGL_3D_CTX_SURF_BACK_DMAP:
            {
                XglDataMap**  dmaps = NULL;
                dmaps = va_arg(*vlist, XglDataMap**);
                if (dmaps) ctx3d->setSurfBackDataMap(dmaps);
                else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_3D_CTX_SURF_BACK_DMAP");
                break;
	    }
	    case XGL_3D_CTX_SURF_FRONT_DMAP:
            {
                XglDataMap**  dmaps = NULL;
                dmaps = va_arg(*vlist, XglDataMap**);
                if (dmaps) ctx3d->setSurfFrontDataMap(dmaps);
                else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_3D_CTX_SURF_FRONT_DMAP");
                break;
	    }
            case XGL_3D_CTX_SURF_BACK_DMAP_NUM:
                ctx3d->setSurfBackDataMapNum(va_arg(*vlist, Xgl_usgn32));
                break;
            case XGL_3D_CTX_SURF_FRONT_DMAP_NUM:
                ctx3d->setSurfFrontDataMapNum(va_arg(*vlist, Xgl_usgn32));
                break;
            case XGL_3D_CTX_SURF_BACK_DMAP_SWITCHES:
	    {
		Xgl_boolean*	var = NULL;

		var = va_arg(*vlist, Xgl_boolean*);
		if (var != NULL) ctx3d->setSurfBackDataMapSwitches(var);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_3D_CTX_SURF_BACK_DMAP_SWITCHES");
                break;
	    }
            case XGL_3D_CTX_SURF_FRONT_DMAP_SWITCHES:
	    {
		Xgl_boolean*	var = NULL;

		var = va_arg(*vlist, Xgl_boolean*);
		if (var != NULL) ctx3d->setSurfFrontDataMapSwitches(var);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_3D_CTX_SURF_FRONT_DMAP_SWITCHES");
                break;
	    }
                break;
	    case XGL_3D_CTX_SURF_FRONT_DIFFUSE:
		ctx3d->setSurfFrontDiffuse(va_arg(*vlist, double));
		break;
	    case XGL_3D_CTX_SURF_BACK_DIFFUSE:
		ctx3d->setSurfBackDiffuse(va_arg(*vlist, double));
		break;
	    case XGL_3D_CTX_SURF_FRONT_ILLUMINATION:
		ctx3d->setSurfFrontIllumination(va_arg(*vlist, Xgl_surf_illumination));
		break;
	    case XGL_3D_CTX_SURF_BACK_ILLUMINATION:
		ctx3d->setSurfBackIllumination(va_arg(*vlist, Xgl_surf_illumination));
		break;
	    case XGL_3D_CTX_SURF_FRONT_LIGHT_COMPONENT:
		ctx3d->setSurfFrontLightComponent(va_arg(*vlist, Xgl_light_enable_component));
		break;
	    case XGL_3D_CTX_SURF_BACK_LIGHT_COMPONENT:
		ctx3d->setSurfBackLightComponent(va_arg(*vlist, Xgl_light_enable_component));
		break;
	    case XGL_3D_CTX_SURF_FRONT_LIGHT_TYPE:
		ctx3d->setSurfFrontLightType(va_arg(*vlist, Xgl_light_enable_type));
		break;
	    case XGL_3D_CTX_SURF_BACK_LIGHT_TYPE:
		ctx3d->setSurfBackLightType(va_arg(*vlist, Xgl_light_enable_type));
		break;
	    case XGL_3D_CTX_SURF_FRONT_SPECULAR:
		ctx3d->setSurfFrontSpecular(va_arg(*vlist, double));
		break;
	    case XGL_3D_CTX_SURF_BACK_SPECULAR:
		ctx3d->setSurfBackSpecular(va_arg(*vlist, double));
		break;
	    case XGL_3D_CTX_SURF_FRONT_SPECULAR_COLOR:
            {
                Xgl_color* pcolor;

                pcolor = va_arg(*vlist, Xgl_color*);
                if (pcolor != NULL) ctx3d->setSurfFrontSpecularColor(*pcolor);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_3D_CTX_SURF_FRONT_SPECULAR_COLOR");
                break;
            }
	    case XGL_3D_CTX_SURF_BACK_SPECULAR_COLOR:
            {
                Xgl_color* pcolor;

                pcolor = va_arg(*vlist, Xgl_color*);
                if (pcolor != NULL) ctx3d->setSurfBackSpecularColor(*pcolor);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx3d, XGL_3D_CTX,
			"XGL_3D_CTX_SURF_BACK_SPECULAR_COLOR");
                break;
            }
	    case XGL_3D_CTX_SURF_FRONT_SPECULAR_POWER:
		ctx3d->setSurfFrontSpecularPower(va_arg(*vlist, double));
		break;
	    case XGL_3D_CTX_SURF_BACK_SPECULAR_POWER:
		ctx3d->setSurfBackSpecularPower(va_arg(*vlist, double));
		break;
	    case XGL_3D_CTX_SURF_BACK_TRANSP:
		ctx3d->setSurfBackTransp(va_arg(*vlist, double));
		break;
	    case XGL_3D_CTX_SURF_FRONT_TRANSP:
		ctx3d->setSurfFrontTransp(va_arg(*vlist, double));
		break;
	    case XGL_3D_CTX_SURF_GEOM_NORMAL:
	       ctx3d->setSurfGeomNormal(va_arg(*vlist, Xgl_geom_normal));
		break;
	    case XGL_3D_CTX_SURF_NORMAL_FLIP:
		ctx3d->setSurfNormalFlip(va_arg(*vlist, Xgl_boolean));
		break;
	    case XGL_3D_CTX_SURF_SILHOUETTE_EDGE_FLAG:
		ctx3d->setSurfSilhouetteEdgeFlag(va_arg(*vlist, Xgl_boolean));
		break;
            case XGL_3D_CTX_SURF_TRANSP_METHOD:
		ctx3d->setSurfTranspMethod(va_arg(*vlist, Xgl_transp_method));
		break;
            case XGL_3D_CTX_SURF_TRANSP_BLEND_EQ:
		ctx3d->setSurfTranspBlendEq(va_arg(*vlist, Xgl_blend_eq));
		break;
	    case XGL_3D_CTX_VIEW_CLIP_PLUS_W_ONLY:
		ctx3d->setViewClipPlusWOnly(va_arg(*vlist, Xgl_boolean));
		break;
            case XGL_CTX_MODEL_TRANS:
	      {
		XglSysState*        sysState;
 
		sysState = ctx3d->getSysState();
		XGLI_DI_ERROR(sysState, "di-126", XGL_3D_CTX,
			"XGL_CTX_MODEL_TRANS", NULL);
	      }
		break;
            case XGL_3D_CTX_NORMAL_TRANS:
	      {
		XglSysState*        sysState;
 
		sysState = ctx3d->getSysState();
		XGLI_DI_ERROR(sysState, "di-126", XGL_3D_CTX,
			"XGL_3D_CTX_NORMAL_TRANS", NULL);
	      }
                break;
            case XGL_3D_CTX_Z_BUFFER_COMP_METHOD:
                ctx3d->setZBufferCompMethod(va_arg(*vlist, Xgl_z_comp_method));
                break;
            case XGL_3D_CTX_Z_BUFFER_WRITE_MASK:
                ctx3d->setZBufferWriteMask(va_arg(*vlist, Xgl_usgn32));
                break;
            default:
	    {
		XglSysState*        sysState;
 
		sysState = ctx3d->getSysState();
		if (sysState->getErrorDetection()) {
		    char buf[20];
		    XGLI_ERR_INT_TO_STR(buf, attr_val_num);
		    XGLI_DI_ERROR(sysState, "di-126", XGL_3D_CTX,
			buf, NULL);
		}
	    }
	    break;
        }
	attr_val_num += 2;
    }
}    


void xgli_3d_context_get(XglContext3d* ctx3d, Xgl_attribute attr, void* val)
{
    // Attributes are first in hierarchy order then in alphabetical order
    switch (attr) {
    case XGL_OBJ_APPLICATION_DATA:
	*(void **) val = ctx3d->getApplicationData();
	break;
    case XGL_OBJ_SYS_STATE:
	*(XglSysState **) val = ctx3d->getSysState();
	break;
    case XGL_OBJ_TYPE:
	*(Xgl_obj_type *) val = ctx3d->getObjType();
	break;
    case XGL_CTX_ATEXT_CHAR_HEIGHT:
	*(float *) val = ctx3d->getAtextCharHeight();
	break;
    case XGL_CTX_ATEXT_CHAR_SLANT_ANGLE:
	*(float *) val = ctx3d->getAtextCharSlantAngle();
	break;
    case XGL_CTX_ATEXT_CHAR_UP_VECTOR:
	*(Xgl_pt_f2d *) val = ctx3d->getAtextCharUpVector();
	break;
    case XGL_CTX_ATEXT_STYLE:
	*(Xgl_atext_style *) val = ctx3d->getAtextStyle();
	break;
    case XGL_CTX_ATEXT_ALIGN_HORIZ:
	*(Xgl_stext_align_horiz *) val = ctx3d->getAtextAlignHoriz();
	break;
    case XGL_CTX_ATEXT_ALIGN_VERT:
	*(Xgl_stext_align_vert *) val = ctx3d->getAtextAlignVert();
	break;
    case XGL_CTX_ATEXT_PATH:
	*(Xgl_stext_path *) val = ctx3d->getAtextPath();
	break;
    case XGL_CTX_ARC_FILL_STYLE:
	*(Xgl_arc_fill_style *) val = ctx3d->getArcFillStyle();
	break;
    case XGL_CTX_BACKGROUND_COLOR:
	*(Xgl_color *) val = ctx3d->getBackgroundColor();
	break;
    case XGL_CTX_CLIP_PLANES:
	*(Xgl_clip_planes *) val = ctx3d->getClipPlanes();
	break;
    case XGL_CTX_DEFERRAL_MODE:
	*(Xgl_deferral_mode *) val = ctx3d->getDeferralMode();
	break;
    case XGL_CTX_DEVICE:
	*(XglDevice **) val = ctx3d->getDevice();
	break;
    case XGL_CTX_EDGE_AA_BLEND_EQ:
	*(Xgl_blend_eq *) val = ctx3d->getEdgeAaBlendEq();
	break;
    case XGL_CTX_EDGE_AA_FILTER_WIDTH:
	*(Xgl_usgn32 *) val = ctx3d->getEdgeAaFilterWidth();
	break;
    case XGL_CTX_EDGE_AA_FILTER_SHAPE:
	*(Xgl_filter_shape *) val = ctx3d->getEdgeAaFilterShape();
	break;
    case XGL_CTX_EDGE_ALT_COLOR:
	*(Xgl_color *) val = ctx3d->getEdgeAltColor();
	break;
    case XGL_CTX_EDGE_CAP:
	*(Xgl_line_cap *) val = ctx3d->getEdgeCap();
	break;
    case XGL_CTX_EDGE_COLOR:
	*(Xgl_color *) val = ctx3d->getEdgeColor();
	break;
    case XGL_CTX_EDGE_JOIN:
	*(Xgl_line_join *) val = ctx3d->getEdgeJoin();
	break;
    case XGL_CTX_EDGE_MITER_LIMIT:
	*(float *) val = ctx3d->getEdgeMiterLimit();
	break;
    case XGL_CTX_EDGE_PATTERN:
	*(XglLinePattern **) val = ctx3d->getEdgePattern();
	break;
    case XGL_CTX_EDGE_STYLE:
	*(Xgl_line_style *) val = ctx3d->getEdgeStyle();
	break;
    case XGL_CTX_EDGE_WIDTH_SCALE_FACTOR:
	*(float *) val = ctx3d->getEdgeWidthScaleFactor();
	break;
    case XGL_CTX_GEOM_DATA_IS_VOLATILE:
	*(Xgl_boolean *) val = ctx3d->getGeomDataIsVolatile();
	break;
    case XGL_CTX_GLOBAL_MODEL_TRANS:
	*(XglTransform **) val = ctx3d->getGlobalModelTrans();
	break;
    case XGL_CTX_LINE_AA_BLEND_EQ:
	*(Xgl_blend_eq *) val = ctx3d->getLineAaBlendEq();
	break;
    case XGL_CTX_LINE_AA_FILTER_WIDTH:
	*(Xgl_usgn32 *) val = ctx3d->getLineAaFilterWidth();
	break;
    case XGL_CTX_LINE_AA_FILTER_SHAPE:
	*(Xgl_filter_shape *) val = ctx3d->getLineAaFilterShape();
	break;
    case XGL_CTX_LINE_ALT_COLOR:
	*(Xgl_color *) val = ctx3d->getLineAltColor();
	break;
    case XGL_CTX_LINE_CAP:
	*(Xgl_line_cap *) val = ctx3d->getLineCap();
	break;
    case XGL_CTX_LINE_COLOR:
	*(Xgl_color *) val = ctx3d->getLineColor();
	break;
    case XGL_CTX_LINE_COLOR_SELECTOR:
	*(Xgl_line_color_sel *) val = ctx3d->getLineColorSelector();
	break;
    case XGL_CTX_LINE_JOIN:
	*(Xgl_line_join *) val = ctx3d->getLineJoin();
	break;
    case XGL_CTX_LINE_MITER_LIMIT:
	*(float *) val = ctx3d->getLineMiterLimit();
	break;
    case XGL_CTX_LINE_PATTERN:
	*(XglLinePattern **) val = ctx3d->getLinePattern();
	break;
    case XGL_CTX_LINE_STYLE:
	*(Xgl_line_style *) val = ctx3d->getLineStyle();
	break;
    case XGL_CTX_LINE_WIDTH_SCALE_FACTOR:
	*(float *) val = ctx3d->getLineWidthScaleFactor();
	break;
    case XGL_CTX_LOCAL_MODEL_TRANS:
	*(XglTransform**) val = ctx3d->getLocalModelTrans();
	break;
    case XGL_CTX_MARKER_AA_BLEND_EQ:
	*(Xgl_blend_eq *) val = ctx3d->getMarkerAaBlendEq();
	break;
    case XGL_CTX_MARKER_AA_FILTER_WIDTH:
	*(Xgl_usgn32 *) val = ctx3d->getMarkerAaFilterWidth();
	break;
    case XGL_CTX_MARKER_AA_FILTER_SHAPE:
	*(Xgl_filter_shape *) val = ctx3d->getMarkerAaFilterShape();
	break;
    case XGL_CTX_MARKER_COLOR:
	*(Xgl_color *) val = ctx3d->getMarkerColor();
	break;
    case XGL_CTX_MARKER_COLOR_SELECTOR:
	*(Xgl_marker_color_sel *) val = ctx3d->getMarkerColorSelector();
	break;
    case XGL_CTX_MARKER:
	*(XglMarker **) val = ctx3d->getMarker();
	break;
    case XGL_CTX_MARKER_SCALE_FACTOR:
	*(float *) val = ctx3d->getMarkerScaleFactor();
	break;
    case XGL_CTX_MAX_TESSELLATION:
	*(Xgl_usgn32 *) val = ctx3d->getMaxTessellation();
	break;
    case XGL_CTX_MIN_TESSELLATION:
	*(Xgl_usgn32 *) val = ctx3d->getMinTessellation();
	break;
    case XGL_CTX_MODEL_TRANS:
	*(XglTransform**) val = ctx3d->getModelTrans();
	break;
    case XGL_CTX_MODEL_TRANS_STACK_SIZE:
	*(Xgl_usgn32 *) val = ctx3d->getModelTransStackSize();
        break;
    case XGL_CTX_NEW_FRAME_ACTION:
	*(Xgl_ctx_new_frame_action *) val = ctx3d->getNewFrameAction();
        break;
    case XGL_CTX_NURBS_CURVE_APPROX:
	*(Xgl_curve_approx *) val = ctx3d->getNurbsCurveApprox();
        break;
    case XGL_CTX_NURBS_CURVE_APPROX_VAL:
	*(float *) val = ctx3d->getNurbsCurveApproxValue();
        break;
    case XGL_CTX_NURBS_SURF_APPROX:
        *(Xgl_surf_approx *) val = ctx3d->getNurbsSurfApprox();
        break;
    case XGL_CTX_NURBS_SURF_APPROX_VAL_U:
	*(float *) val = ctx3d->getNurbsSurfApproxValueU();
	break;
    case XGL_CTX_NURBS_SURF_APPROX_VAL_V:
        *(float *) val = ctx3d->getNurbsSurfApproxValueV();
	break;
    case XGL_CTX_NURBS_SURF_PARAM_STYLE:
	*(Xgl_nurbs_surf_param_style *) val = ctx3d->getNurbsSurfParamStyle();
	break;
    case XGL_CTX_NURBS_SURF_ISO_CURVE_PLACEMENT:
	*(Xgl_iso_curve_placement*) val = ctx3d->getNurbsSurfIsoCurvePlacement();
	break;
    case XGL_CTX_NURBS_SURF_ISO_CURVE_U_NUM:
	*(Xgl_usgn32 *) val = ctx3d->getNurbsSurfIsoCurveUNum();
	break;
    case XGL_CTX_NURBS_SURF_ISO_CURVE_V_NUM:
	*(Xgl_usgn32 *) val = ctx3d->getNurbsSurfIsoCurveVNum();
	break;
    case XGL_CTX_NURBS_SURF_LEVEL_PLANE_NUM:
	*(Xgl_usgn32 *) val = ctx3d->getNurbsSurfLevelPlaneNum();
	break;
    case XGL_CTX_NURBS_SURF_LEVEL_PLANES:
        ctx3d->getNurbsSurfLevelPlanes((Xgl_level_planes*)val);
	break;
    case XGL_CTX_PICK_APERTURE:
	*(Xgl_bounds_d3d *) val = ctx3d->getPickAperture();
	break;
    case XGL_CTX_PICK_BUFFER_SIZE:
	*(Xgl_usgn32 *) val = ctx3d->getPickBufferSize();
	break;
    case XGL_CTX_PICK_ENABLE:
	*(Xgl_boolean *) val = ctx3d->getPickEnable();
	break;
    case XGL_CTX_PICK_ID_1:
	*(Xgl_usgn32 *) val = ctx3d->getPickId1();
	break;
    case XGL_CTX_PICK_ID_2:
	*(Xgl_usgn32 *) val = ctx3d->getPickId2();
	break;
    case XGL_CTX_PICK_STYLE:
	*(Xgl_pick_style *) val = ctx3d->getPickStyle();
	break;
    case XGL_CTX_PICK_SURF_STYLE:
	*(Xgl_pick_surf_style *) val = ctx3d->getPickSurfStyle();
	break;
    case XGL_CTX_PLANE_MASK:
	*(Xgl_usgn32 *) val = ctx3d->getPlaneMask();
	break;
    case XGL_CTX_RASTER_FILL_STYLE:
	*(Xgl_raster_fill_style *) val = ctx3d->getRasterFillStyle();
	break;
    case XGL_CTX_RASTER_FPAT:
	*(XglRasterMem **) val = ctx3d->getRasterFpat();
	break;
    case XGL_CTX_RASTER_FPAT_POSITION:
	*(Xgl_pt_i2d *) val = ctx3d->getRasterFpatPosition();
	break;
    case XGL_CTX_RASTER_STIPPLE_COLOR:
	*(Xgl_color *) val = ctx3d->getRasterStippleColor();
	break;
    case XGL_CTX_RENDERING:
        // This is provided for backward compatibility with XGL 2.0
	{
            Xgl_render_mode var =  ctx3d->getRenderBuffer();

            if (var == XGL_RENDER_DRAW_BUFFER) {
                *(Xgl_boolean *) val = TRUE;
            }
            else {
                *(Xgl_boolean *) val = FALSE;
            }
	 }
         break;
    case XGL_CTX_RENDER_BUFFER:
        *(Xgl_render_mode *) val = ctx3d->getRenderBuffer();
         break;
    case XGL_CTX_ROP:
	*(Xgl_rop_mode *) val = ctx3d->getRop();
	break;
    case XGL_CTX_STEXT_AA_BLEND_EQ:
	*(Xgl_blend_eq *) val = ctx3d->getStextAaBlendEq();
	break;
    case XGL_CTX_STEXT_AA_FILTER_WIDTH:
	*(Xgl_usgn32 *) val = ctx3d->getStextAaFilterWidth();
	break;
    case XGL_CTX_STEXT_AA_FILTER_SHAPE:
	*(Xgl_filter_shape *) val = ctx3d->getStextAaFilterShape();
	break;
    case XGL_CTX_SFONT_0:
	*(XglSfont **) val = ctx3d->getSfont0();
	break;
    case XGL_CTX_SFONT_1:
	*(XglSfont **) val = ctx3d->getSfont1();
	break;
    case XGL_CTX_SFONT_2:
	*(XglSfont **) val = ctx3d->getSfont2();
	break;
    case XGL_CTX_SFONT_3:
	*(XglSfont **) val = ctx3d->getSfont3();
	break;
    case XGL_CTX_STEXT_CHAR_ENCODING:
	*(Xgl_char_encoding *) val = ctx3d->getStextCharEncoding();
	break;
    case XGL_CTX_STEXT_CHAR_EXPANSION_FACTOR:
	*(float *) val = ctx3d->getStextCharExpansionFactor();
	break;
    case XGL_CTX_STEXT_CHAR_HEIGHT:
	*(float *) val = ctx3d->getStextCharHeight();
	break;
    case XGL_CTX_STEXT_CHAR_SLANT_ANGLE:
	*(float *) val = ctx3d->getStextCharSlantAngle();
	break;
    case XGL_CTX_STEXT_CHAR_SPACING:
	*(float *) val = ctx3d->getStextCharSpacing();
	break;
    case XGL_CTX_STEXT_CHAR_UP_VECTOR:
	*(Xgl_pt_f2d *) val = ctx3d->getStextCharUpVector();
	break;
    case XGL_CTX_STEXT_ALIGN_HORIZ:
	*(Xgl_stext_align_horiz *) val = ctx3d->getStextAlignHoriz();
	break;
    case XGL_CTX_STEXT_ALIGN_VERT:
	*(Xgl_stext_align_vert *) val = ctx3d->getStextAlignVert();
	break;
    case XGL_CTX_STEXT_COLOR:
	*(Xgl_color *) val = ctx3d->getStextColor();
	break;
    case XGL_CTX_STEXT_PATH:
	*(Xgl_stext_path *) val = ctx3d->getStextPath();
	break;
    case XGL_CTX_STEXT_PRECISION:
	*(Xgl_stext_precision *) val = ctx3d->getStextPrecision();
	break;
    case XGL_CTX_SURF_AA_BLEND_EQ:
	*(Xgl_blend_eq *) val = ctx3d->getSurfAaBlendEq();
	break;
    case XGL_CTX_SURF_AA_FILTER_WIDTH:
	*(Xgl_usgn32 *) val = ctx3d->getSurfAaFilterWidth();
	break;
    case XGL_CTX_SURF_AA_FILTER_SHAPE:
	*(Xgl_filter_shape *) val = ctx3d->getSurfAaFilterShape();
	break;
    case XGL_CTX_SURF_EDGE_FLAG:
	*(Xgl_boolean *) val = ctx3d->getSurfEdgeFlag();
	break;
    case XGL_CTX_SURF_FRONT_COLOR:
	*(Xgl_color *) val = ctx3d->getSurfFrontColor();
	break;
    case XGL_CTX_SURF_FRONT_COLOR_SELECTOR:
	*(Xgl_surf_color_sel *) val = ctx3d->getSurfFrontColorSelector();
	break;
    case XGL_CTX_SURF_FRONT_FILL_STYLE:
	*(Xgl_surf_fill_style *) val = ctx3d->getSurfFrontFillStyle();
	break;
    case XGL_CTX_SURF_FRONT_FPAT:
	*(XglRasterMem **) val = ctx3d->getSurfFrontFpat();
	break;
    case XGL_CTX_SURF_FRONT_FPAT_POSITION:
	*(Xgl_pt_i2d *) val = ctx3d->getSurfFrontFpatPosition();
	break;
    case XGL_CTX_SURF_INTERIOR_RULE:
	*(Xgl_interior_rule *) val = ctx3d->getSurfInteriorRule();
	break;
    case XGL_CTX_THRESHOLD:
	*(Xgl_threshold *) val = ctx3d->getThreshold();
	break;
    case XGL_CTX_VDC_MAP:
	*(Xgl_vdc_map *) val = ctx3d->getVdcMap();
	break;
    case XGL_CTX_VDC_ORIENTATION:
	*(Xgl_vdc_orientation *) val = ctx3d->getVdcOrientation();
	break;
    case XGL_CTX_VIEW_CLIP_BOUNDS:
	*(Xgl_bounds_d3d *) val = ctx3d->getViewClipBounds();
	break;
    case XGL_CTX_VIEW_MODEL_DATA_TYPE:
	*(Xgl_data_type *) val = ctx3d->getViewModelDataType();
	break;
    case XGL_CTX_VIEW_TRANS:
	*(XglTransform **) val = ctx3d->getViewTrans();
	break;
    case XGL_CTX_VDC_WINDOW:
	*(Xgl_bounds_d3d *) val = ctx3d->getVdcWindow();
	break;
    case XGL_CTX_DC_VIEWPORT:
	*(Xgl_bounds_d3d *) val = ctx3d->getDcViewport();
	break;
    case XGL_3D_CTX_BLEND_FREEZE_Z_BUFFER:
	*(Xgl_boolean *) val = ctx3d->getBlendFreezeZBuffer();
        break;
    case XGL_3D_CTX_BLEND_DRAW_MODE:
	*(Xgl_blend_draw_mode *) val = ctx3d->getBlendDrawMode();
        break;
    case XGL_3D_CTX_DEPTH_CUE_COLOR:
	*(Xgl_color *) val = ctx3d->getDepthCueColor();
	break;
    case XGL_3D_CTX_DEPTH_CUE_INTERP:
	*(Xgl_boolean *) val = ctx3d->getDepthCueInterp();
	break;
    case XGL_3D_CTX_DEPTH_CUE_MODE:
	*(Xgl_depth_cue_mode *) val = ctx3d->getDepthCueMode();
	break;
    case XGL_3D_CTX_DEPTH_CUE_REF_PLANES:
	ctx3d->getDepthCueRefPlanes ((double *) val);
	break;
    case XGL_3D_CTX_DEPTH_CUE_SCALE_FACTORS:
	ctx3d->getDepthCueScaleFactors ((float *) val);
	break;
    case XGL_3D_CTX_HLHSR_DATA:
	*(Xgl_hlhsr_data *) val = ctx3d->getHlhsrData();
	break;
    case XGL_3D_CTX_ACCUM_OP_DEST:
        *(Xgl_buffer_sel*)val = ctx3d->getAccumOpDest();
        break;
    case XGL_3D_CTX_JITTER_OFFSET:
        *(Xgl_pt_d2d*)val = ctx3d->getJitterOffset();
        break;
    case XGL_3D_CTX_HLHSR_MODE:
	*(Xgl_hlhsr_mode *) val = ctx3d->getHlhsrMode();
	break;
    case XGL_3D_CTX_LIGHTS:
	ctx3d->getLights ((XglLight **) val);
	break;
    case XGL_3D_CTX_LIGHT_NUM:
	*(Xgl_usgn32 *) val = ctx3d->getLightNum();
	break;
    case XGL_3D_CTX_LIGHT_SWITCHES:
	ctx3d->getLightSwitches ((Xgl_boolean *) val);
	break;
    case XGL_3D_CTX_LINE_COLOR_INTERP:
	*(Xgl_boolean *) val = ctx3d->getLineColorInterp();
	break;
    case XGL_3D_CTX_MODEL_CLIP_PLANES:
	ctx3d->getModelClipPlanes ((Xgl_plane[]) val);
	break;
    case XGL_3D_CTX_MODEL_CLIP_PLANE_NUM:
	*(Xgl_usgn32 *) val = ctx3d->getModelClipPlaneNum();
	break;
    case XGL_3D_CTX_NORMAL_TRANS:
	*(XglTransform **) val = ctx3d->getNormalTrans();
	break;
    case XGL_3D_CTX_SURF_BACK_COLOR:
	*(Xgl_color *) val = ctx3d->getSurfBackColor();
	break;
    case XGL_3D_CTX_SURF_BACK_COLOR_SELECTOR:
	*(Xgl_surf_color_sel *) val = ctx3d->getSurfBackColorSelector();
	break;
    case XGL_3D_CTX_SURF_BACK_FILL_STYLE:
	*(Xgl_surf_fill_style *) val = ctx3d->getSurfBackFillStyle();
	break;
    case XGL_3D_CTX_SURF_BACK_FPAT:
	*(XglRasterMem **) val = ctx3d->getSurfBackFpat();
	break;
    case XGL_3D_CTX_SURF_BACK_FPAT_POSITION:
	*(Xgl_pt_i2d *) val = ctx3d->getSurfBackFpatPosition();
	break;
    case XGL_3D_CTX_SURF_DC_OFFSET:
	*(Xgl_boolean *) val = ctx3d->getSurfDcOffset();
	break;
    case XGL_3D_CTX_SURF_FACE_CULL:
	*(Xgl_surf_cull_mode *) val = ctx3d->getSurfFaceCull();
	break;
    case XGL_3D_CTX_SURF_FACE_DISTINGUISH:
	*(Xgl_boolean *) val = ctx3d->getSurfFaceDistinguish();
	break;
    case XGL_3D_CTX_SURF_FRONT_AMBIENT:
	*(float *) val = ctx3d->getSurfFrontAmbient();
	break;
    case XGL_3D_CTX_SURF_BACK_AMBIENT:
	*(float *) val = ctx3d->getSurfBackAmbient();
	break;
    case XGL_3D_CTX_SURF_BACK_DMAP:
        ctx3d->getSurfBackDataMap((XglDataMap**)val);
	break;
    case XGL_3D_CTX_SURF_FRONT_DMAP:
        ctx3d->getSurfFrontDataMap((XglDataMap**)val);
	break;
    case XGL_3D_CTX_SURF_BACK_DMAP_NUM:
	*(Xgl_usgn32 *) val = ctx3d->getSurfBackDataMapNum();
	break;
    case XGL_3D_CTX_SURF_FRONT_DMAP_NUM:
	*(Xgl_usgn32 *) val = ctx3d->getSurfFrontDataMapNum();
	break;
    case XGL_3D_CTX_SURF_BACK_DMAP_SWITCHES:
	ctx3d->getSurfBackDataMapSwitches((Xgl_boolean *) val);
	break;
    case XGL_3D_CTX_SURF_FRONT_DMAP_SWITCHES:
	ctx3d->getSurfFrontDataMapSwitches((Xgl_boolean *) val);
	break;
    case XGL_3D_CTX_SURF_FRONT_DIFFUSE:
	*(float *) val = ctx3d->getSurfFrontDiffuse();
	break;
    case XGL_3D_CTX_SURF_BACK_DIFFUSE:
	*(float *) val = ctx3d->getSurfBackDiffuse();
	break;
    case XGL_3D_CTX_SURF_FRONT_ILLUMINATION:
	*(Xgl_surf_illumination *) val = ctx3d->getSurfFrontIllumination();
	break;
    case XGL_3D_CTX_SURF_BACK_ILLUMINATION:
	*(Xgl_surf_illumination *) val = ctx3d->getSurfBackIllumination();
	break;
    case XGL_3D_CTX_SURF_FRONT_LIGHT_COMPONENT:
	*(Xgl_light_enable_component *) val = ctx3d->getSurfFrontLightComponent();
	break;
    case XGL_3D_CTX_SURF_BACK_LIGHT_COMPONENT:
	*(Xgl_light_enable_component *) val = ctx3d->getSurfBackLightComponent();
	break;
    case XGL_3D_CTX_SURF_FRONT_LIGHT_TYPE:
	*(Xgl_light_enable_type *) val = ctx3d->getSurfFrontLightType();
	break;
    case XGL_3D_CTX_SURF_BACK_LIGHT_TYPE:
	*(Xgl_light_enable_type *) val = ctx3d->getSurfBackLightType();
	break;
    case XGL_3D_CTX_SURF_FRONT_SPECULAR:
	*(float *) val = ctx3d->getSurfFrontSpecular();
	break;
    case XGL_3D_CTX_SURF_BACK_SPECULAR:
	*(float *) val = ctx3d->getSurfBackSpecular();
	break;
    case XGL_3D_CTX_SURF_FRONT_SPECULAR_COLOR:
	*(Xgl_color *) val = ctx3d->getSurfFrontSpecularColor();
	break;
    case XGL_3D_CTX_SURF_BACK_SPECULAR_COLOR:
	*(Xgl_color *) val = ctx3d->getSurfBackSpecularColor();
	break;
    case XGL_3D_CTX_SURF_FRONT_SPECULAR_POWER:
	*(float *) val = ctx3d->getSurfFrontSpecularPower();
	break;
    case XGL_3D_CTX_SURF_BACK_SPECULAR_POWER:
	*(float *) val = ctx3d->getSurfBackSpecularPower();
	break;
    case XGL_3D_CTX_SURF_BACK_TRANSP:
	*(float *) val = ctx3d->getSurfBackTransp();
	break;
    case XGL_3D_CTX_SURF_FRONT_TRANSP:
	*(float *) val = ctx3d->getSurfFrontTransp();
	break;
    case XGL_3D_CTX_SURF_GEOM_NORMAL:
	*(Xgl_geom_normal *) val = ctx3d->getSurfGeomNormal();
	break;
    case XGL_3D_CTX_SURF_NORMAL_FLIP:
	*(Xgl_boolean *) val = ctx3d->getSurfNormalFlip();
	break;
    case XGL_3D_CTX_SURF_SILHOUETTE_EDGE_FLAG:
	*(Xgl_boolean *) val = ctx3d->getSurfSilhouetteEdgeFlag();
	break;
    case XGL_3D_CTX_SURF_TRANSP_METHOD:
	*(Xgl_transp_method *) val = ctx3d->getSurfTranspMethod();
        break;
    case XGL_3D_CTX_SURF_TRANSP_BLEND_EQ:
	*(Xgl_blend_eq *) val = ctx3d->getSurfTranspBlendEq();
        break;
    case XGL_3D_CTX_VIEW_CLIP_PLUS_W_ONLY:
	*(Xgl_boolean *) val = ctx3d->getViewClipPlusWOnly();
	break;
    case XGL_3D_CTX_Z_BUFFER_COMP_METHOD:
        *(Xgl_z_comp_method *) val = ctx3d->getZBufferCompMethod();
        break;
    case XGL_3D_CTX_Z_BUFFER_WRITE_MASK:
        *(Xgl_usgn32 *)val = ctx3d->getZBufferWriteMask();
        break;
    default:
      {
	XglSysState*        sysState;
 
	sysState = ctx3d->getSysState();
	if (sysState->getErrorDetection()) {
	    XGLI_DI_ERROR(sysState, "di-126", XGL_3D_CTX, NULL, NULL);
	}
      }
	break;
    }

}    



//
// Primitives that are only available in a 3D Context:
//
//   xgl_quadrilateral_mesh
//   xgl_triangle_strip
//   xgl_triangle_list
//   xgl_context_accumulate
//

void xgl_quadrilateral_mesh(Xgl_ctx         ctx,
                            Xgl_usgn32      row_dim,
                            Xgl_usgn32      col_dim,
                            Xgl_facet_list* facets,
                            Xgl_pt_list*    pl)
{
    XglSysState*	sysState;

    if (!ctx) {
	XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_3D_CTX,
			NULL, NULL);
        return;
    }

      // set current operator in System State
    sysState = ((XglObject*) ctx)->getSysState();
    sysState->setCurOp(XGL_OP_XGL_QUADRILATERAL_MESH);

    if (((XglObject*) ctx)->getObjType() != XGL_3D_CTX) {
	XGLI_DI_ERROR(sysState, "di-106", ((XglObject*) ctx)->getObjType(),
			NULL, NULL);
	return;
    }

    ((XglContext3d*)ctx)->quadrilateralMesh(row_dim, col_dim, facets, pl);
}


//
//  Define a null facet list to use if the facet pointer is NULL
//
static  Xgl_facet_list null_facet = { XGL_FACET_NONE };

void xgl_triangle_strip(Xgl_ctx ctx, Xgl_facet_list* fl, Xgl_pt_list* pl)
{
    XglSysState*	sysState;

    if (!ctx) {
	XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_3D_CTX,
			NULL, NULL);
        return;
    }

      // set current operator in System State
    sysState = ((XglObject*) ctx)->getSysState();

    if (((XglObject*) ctx)->getObjType() != XGL_3D_CTX) {
	XGLI_DI_ERROR(sysState, "di-106", ((XglObject*) ctx)->getObjType(),
			NULL, NULL);
	return;
    }

    {
	XglContext3d* ctx3 = (XglContext3d*)ctx;
	XglItfMgr3d* itfm = ctx3->itfMgr;

	if(!fl) fl = &null_facet;

	if(!ctx3->getShortcutProhibited()){

	    if(sysState->getCurOp() == XGL_OP_XGL_TRIANGLE_STRIP &&
	    pl->pt_type == sysState->getCurPtType() &&
	    fl->facet_type == sysState->getCurFacetType() &&
	    sysState->getCurCtx() == ctx3){
		//can shortcut

		XglPrimData* pd = &(ctx3->primData);
		XglItfMgr3d* itfm = ctx3->itfMgr;
		XglDpCtx3d* dp = itfm->dp;

		(pd)->setBbox((Xgl_bbox*)NULL);
		(pd)->setFlags(NULL);
		(pd)->setNumPl(1);
		(pd)->setPtLists(pl);
		(pd)->setFacetList(fl);
		(pd)->initL0();

		(itfm)->initGlobalUdTableFlag();
		if(!(dp->li1TriangleStrip(pd))){
		    //failed, go to SW override
		    (itfm)->li1TriangleStrip(&(ctx3->primData), TRUE, FALSE);
		    (itfm)->invalidateDpPrevPrim();
		    ctx3->setShortcutProhibited(1);	//force no shortcut next time;
		} else {
		    (itfm)->invalidateSwpPrevPrim();
				// Needs to be done only at LI level
		}
		return;
	    }
	}

	sysState->setCurPtType(pl->pt_type);
	sysState->setCurFacetType(fl->facet_type);
	sysState->setCurCtx(ctx3);
	sysState->setCurOp(XGL_OP_XGL_TRIANGLE_STRIP);

	(ctx3)->triangleStrip(fl, pl);
    }
}


void xgl_triangle_list(Xgl_ctx		ctx,
                       Xgl_facet_list*	fl,
                       Xgl_pt_list*	pl,
                       Xgl_tlist_flags	flags)
{
    XglSysState*        sysState;
 
    if (!ctx) {
	XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_3D_CTX,
			NULL, NULL);
        return;
    }
 
      // set current operator in System State
    sysState = ((XglObject*) ctx)->getSysState();
    sysState->setCurOp(XGL_OP_XGL_TRIANGLE_LIST);
 
    if (((XglObject*) ctx)->getObjType() != XGL_3D_CTX) {
	XGLI_DI_ERROR(sysState, "di-106", ((XglObject*) ctx)->getObjType(),
			NULL, NULL);
	return;
    }
 
    ((XglContext3d*)ctx)->triangleList(fl, pl, flags);
}


void xgl_context_accumulate(Xgl_ctx ctx, Xgl_bounds_i2d* rect, Xgl_pt_i2d* pos,
		            float src_wt, float dst_wt, Xgl_buffer_sel sel)
{
    XglSysState*    sysState;

    if (!ctx) {
	XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_3D_CTX,
			NULL, NULL);
	return;
    }
      // set current operator in System State
    sysState = ((XglObject*) ctx)->getSysState();
    sysState->setCurOp(XGL_OP_XGL_CONTEXT_ACCUMULATE);
    if (((XglObject*) ctx)->getObjType() != XGL_3D_CTX) {
	XGLI_DI_ERROR(sysState, "di-106", ((XglObject*) ctx)->getObjType(),
			NULL, NULL);
	return;
    }

    ((XglContext3d*)ctx)->accumulate(rect, pos, src_wt, dst_wt, sel);
}


void xgl_context_clear_accumulation(Xgl_ctx ctx, Xgl_color* color)
{
    XglSysState*    sysState;

    if (!ctx) {
	XGLI_DI_ERROR((XglSysState *)NULL, "di-106", XGL_3D_CTX,
			NULL, NULL);
	return;
    }
      // set current operator in System State
    sysState = ((XglObject*) ctx)->getSysState();
    sysState->setCurOp(XGL_OP_XGL_CONTEXT_CLEAR_ACCUMULATION);
    if (((XglObject*) ctx)->getObjType() != XGL_3D_CTX) {
	XGLI_DI_ERROR(sysState, "di-106", ((XglObject*) ctx)->getObjType(),
			NULL, NULL);
	return;
    }

    ((XglContext3d*)ctx)->clearAccumulation(color);
}
