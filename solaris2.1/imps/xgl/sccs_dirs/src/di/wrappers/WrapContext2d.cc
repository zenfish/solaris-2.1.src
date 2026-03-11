/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)WrapContext2d.cc	1.18	92/10/23 SMI"	/* SOURCE	*/


#include <stdarg.h>
#include <stdio.h>

#include <xgl/xgl.h>
#include "xgli/Context2d.h"
#include "xgli/SysState.h"

//
// XglContext2d* ctx2d will be assumed
//    1) non-null
//    2) of type XglContext2d
//
// (responsibility of the caller)

void xgli_2d_context_set(XglContext2d* ctx2d, va_list* vlist)
{
    Xgl_attribute	att_type;
    Xgl_usgn32		attr_val_num = 1;

    //
    // Attributes are first in hierarchy order then in alphabetical order
    //
    while (att_type = va_arg(*vlist, Xgl_attribute)) {
        switch(att_type) {
	    case XGL_OBJ_APPLICATION_DATA:
		ctx2d->setApplicationData(va_arg(*vlist, void*));
		break;
            case XGL_CTX_ATEXT_CHAR_HEIGHT:
		ctx2d->setAtextCharHeight(va_arg(*vlist, double));
                break;
            case XGL_CTX_ATEXT_CHAR_SLANT_ANGLE:
		ctx2d->setAtextCharSlantAngle(va_arg(*vlist, double));
                break;
            case XGL_CTX_ATEXT_CHAR_UP_VECTOR:
            {
                Xgl_pt_f2d* pvec;

                pvec = va_arg(*vlist, Xgl_pt_f2d*);
                if (pvec != NULL) ctx2d->setAtextCharUpVector(*pvec);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx2d, XGL_2D_CTX,
			"XGL_CTX_ATEXT_CHAR_UP_VECTOR");
		break;
            }
            case XGL_CTX_ATEXT_STYLE:
		ctx2d->setAtextStyle(va_arg(*vlist, Xgl_atext_style));
                break;
            case XGL_CTX_ATEXT_ALIGN_HORIZ:
		ctx2d->setAtextAlignHoriz(va_arg(*vlist, Xgl_stext_align_horiz));
                break;
            case XGL_CTX_ATEXT_ALIGN_VERT:
		ctx2d->setAtextAlignVert(va_arg(*vlist, Xgl_stext_align_vert));
                break;
            case XGL_CTX_ATEXT_PATH:
		ctx2d->setAtextPath(va_arg(*vlist, Xgl_stext_path));
                break;
            case XGL_CTX_ARC_FILL_STYLE:
		ctx2d->setArcFillStyle(va_arg(*vlist, Xgl_arc_fill_style));
                break;
            case XGL_CTX_BACKGROUND_COLOR:
            {
                Xgl_color* pcolor;

                pcolor = va_arg(*vlist, Xgl_color*);
                if (pcolor != NULL) ctx2d->setBackgroundColor(*pcolor);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx2d, XGL_2D_CTX,
			"XGL_CTX_BACKGROUND_COLOR");
                break;
            }
            case XGL_CTX_CLIP_PLANES:
		ctx2d->setClipPlanes(va_arg(*vlist, Xgl_clip_planes));
                break;
            case XGL_CTX_DEFERRAL_MODE:
		ctx2d->setDeferralMode(va_arg(*vlist, Xgl_deferral_mode));
                break;
            case XGL_CTX_DEVICE:
		ctx2d->setDevice((XglDevice*)va_arg(*vlist, Xgl_dev));
                break;
            case XGL_CTX_EDGE_AA_BLEND_EQ:
		ctx2d->setEdgeAaBlendEq(va_arg(*vlist, Xgl_blend_eq));
                break;
            case XGL_CTX_EDGE_AA_FILTER_WIDTH:
		ctx2d->setEdgeAaFilterWidth(va_arg(*vlist, Xgl_usgn32));
                break;
            case XGL_CTX_EDGE_ALT_COLOR:
            {
                Xgl_color* pcolor;

                pcolor = va_arg(*vlist, Xgl_color*);
                if (pcolor != NULL) ctx2d->setEdgeAltColor(*pcolor);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx2d, XGL_2D_CTX,
			"XGL_CTX_EDGE_ALT_COLOR");
                break;
            }
            case XGL_CTX_EDGE_CAP:
		ctx2d->setEdgeCap(va_arg(*vlist, Xgl_line_cap));
                break;
            case XGL_CTX_EDGE_COLOR:
            {
                Xgl_color* pcolor;

                pcolor = va_arg(*vlist, Xgl_color*);
                if (pcolor != NULL) ctx2d->setEdgeColor(*pcolor);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx2d, XGL_2D_CTX,
			"XGL_CTX_EDGE_COLOR");
                break;
            }
            case XGL_CTX_EDGE_JOIN:
		ctx2d->setEdgeJoin(va_arg(*vlist, Xgl_line_join));
                break;
            case XGL_CTX_EDGE_MITER_LIMIT:
		ctx2d->setEdgeMiterLimit(va_arg(*vlist, double));
                break;
            case XGL_CTX_EDGE_PATTERN:
	    {
		Xgl_lpat	line_pat;

		line_pat = va_arg(*vlist, Xgl_lpat);
		if (line_pat != NULL)
		    ctx2d->setEdgePattern((XglLinePattern*)line_pat);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx2d, XGL_2D_CTX,
			"XGL_CTX_EDGE_PATTERN");
                break;
	    }
            case XGL_CTX_EDGE_STYLE:
		ctx2d->setEdgeStyle(va_arg(*vlist, Xgl_line_style));
                break;
            case XGL_CTX_EDGE_WIDTH_SCALE_FACTOR:
		ctx2d->setEdgeWidthScaleFactor(va_arg(*vlist, double));
                break;
            case XGL_CTX_GEOM_DATA_IS_VOLATILE:
		ctx2d->setGeomDataIsVolatile(va_arg(*vlist, Xgl_boolean));
                break;
            case XGL_CTX_GLOBAL_MODEL_TRANS:
	    {
		Xgl_trans	gmt = NULL;

		gmt = va_arg(*vlist, Xgl_trans);
		if (gmt != NULL) ctx2d->setGlobalModelTrans((XglTransform*)gmt);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx2d, XGL_2D_CTX,
			"XGL_CTX_GLOBAL_MODEL_TRANS");
                break;
	    }
            case XGL_CTX_LINE_AA_BLEND_EQ:
		ctx2d->setLineAaBlendEq(va_arg(*vlist, Xgl_blend_eq));
                break;
            case XGL_CTX_LINE_AA_FILTER_WIDTH:
		ctx2d->setLineAaFilterWidth(va_arg(*vlist, Xgl_usgn32));
                break;
            case XGL_CTX_LINE_ALT_COLOR:
            {
                Xgl_color* pcolor;

                pcolor = va_arg(*vlist, Xgl_color*);
                if (pcolor != NULL) ctx2d->setLineAltColor(*pcolor);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx2d, XGL_2D_CTX,
			"XGL_CTX_LINE_ALT_COLOR");
                break;
            }
            case XGL_CTX_LINE_CAP:
		ctx2d->setLineCap(va_arg(*vlist, Xgl_line_cap));
                break;
            case XGL_CTX_LINE_COLOR:
            {
                Xgl_color* pcolor;

                pcolor = va_arg(*vlist, Xgl_color*);
                if (pcolor != NULL) ctx2d->setLineColor(*pcolor);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx2d, XGL_2D_CTX,
			"XGL_CTX_LINE_COLOR");
                break;
            }
            case XGL_CTX_LINE_COLOR_SELECTOR:
		ctx2d->setLineColorSelector(va_arg(*vlist, Xgl_line_color_sel));
                break;
            case XGL_CTX_LINE_JOIN:
		ctx2d->setLineJoin(va_arg(*vlist, Xgl_line_join));
                break;
            case XGL_CTX_LINE_MITER_LIMIT:
		ctx2d->setLineMiterLimit(va_arg(*vlist, double));
                break;
            case XGL_CTX_LINE_PATTERN:
	    {
		Xgl_lpat	line_pat;

		line_pat = va_arg(*vlist, Xgl_lpat);
		if (line_pat != NULL)
		    ctx2d->setLinePattern((XglLinePattern*)line_pat);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx2d, XGL_2D_CTX,
			"XGL_CTX_LINE_PATTERN");
                break;
	    }
            case XGL_CTX_LINE_STYLE:
		ctx2d->setLineStyle(va_arg(*vlist, Xgl_line_style));
                break;
            case XGL_CTX_LINE_WIDTH_SCALE_FACTOR:
		ctx2d->setLineWidthScaleFactor(va_arg(*vlist, double));
                break;
            case XGL_CTX_LOCAL_MODEL_TRANS:
	    {
		Xgl_trans	lmt = NULL;

		lmt = va_arg(*vlist, Xgl_trans);
		if (lmt != NULL) ctx2d->setLocalModelTrans((XglTransform*)lmt);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx2d, XGL_2D_CTX,
			"XGL_CTX_LOCAL_MODEL_TRANS");
                break;
	    }
            case XGL_CTX_MARKER_AA_BLEND_EQ:
		ctx2d->setMarkerAaBlendEq(va_arg(*vlist, Xgl_blend_eq));
                break;
            case XGL_CTX_MARKER_AA_FILTER_WIDTH:
		ctx2d->setMarkerAaFilterWidth(va_arg(*vlist, Xgl_usgn32));
                break;
           case XGL_CTX_MARKER_COLOR:
            {
                Xgl_color* pcolor;

                pcolor = va_arg(*vlist, Xgl_color*);
                if (pcolor != NULL) ctx2d->setMarkerColor(*pcolor);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx2d, XGL_2D_CTX,
			"XGL_CTX_MARKER_COLOR");
                break;
            }
            case XGL_CTX_MARKER_COLOR_SELECTOR:
		ctx2d->setMarkerColorSelector(va_arg(*vlist, Xgl_marker_color_sel));
                break;
            case XGL_CTX_MARKER:
		ctx2d->setMarker((XglMarker*)va_arg(*vlist, Xgl_marker));
                break;
            case XGL_CTX_MARKER_SCALE_FACTOR:
		ctx2d->setMarkerScaleFactor(va_arg(*vlist, double));
                break;
            case XGL_CTX_MAX_TESSELLATION:
		ctx2d->setMaxTessellation(va_arg(*vlist, Xgl_usgn32));
                break;
            case XGL_CTX_MIN_TESSELLATION:
		ctx2d->setMinTessellation(va_arg(*vlist, Xgl_usgn32));
                break;
            case XGL_CTX_MODEL_TRANS_STACK_SIZE:
		ctx2d->setModelTransStackSize(va_arg(*vlist, Xgl_usgn32));
                break;
            case XGL_CTX_NEW_FRAME_ACTION:
		ctx2d->setNewFrameAction(va_arg(*vlist, Xgl_ctx_new_frame_action));
                break;
            case XGL_CTX_NURBS_CURVE_APPROX:
		ctx2d->setNurbsCurveApprox(va_arg(*vlist, Xgl_curve_approx));
                break;
            case XGL_CTX_NURBS_CURVE_APPROX_VAL:
		ctx2d->setNurbsCurveApproxValue(va_arg(*vlist, double));
                break;
	    case XGL_CTX_NURBS_SURF_APPROX:
		ctx2d->setNurbsSurfApprox(va_arg(*vlist, Xgl_surf_approx));
		break;
	    case XGL_CTX_NURBS_SURF_APPROX_VAL_U:
		ctx2d->setNurbsSurfApproxValueU(va_arg(*vlist, double));
		break;
	    case XGL_CTX_NURBS_SURF_APPROX_VAL_V:
		ctx2d->setNurbsSurfApproxValueV(va_arg(*vlist, double));
		break;
	    case XGL_CTX_NURBS_SURF_PARAM_STYLE:
		ctx2d->setNurbsSurfParamStyle(va_arg(*vlist, Xgl_nurbs_surf_param_style));
		break;
	    case XGL_CTX_NURBS_SURF_ISO_CURVE_PLACEMENT:
		ctx2d->setNurbsSurfIsoCurvePlacement(va_arg(*vlist, Xgl_iso_curve_placement));
		break;
	    case XGL_CTX_NURBS_SURF_ISO_CURVE_U_NUM:
		ctx2d->setNurbsSurfIsoCurveUNum(va_arg(*vlist, Xgl_usgn32));
		break;
	    case XGL_CTX_NURBS_SURF_ISO_CURVE_V_NUM:
		ctx2d->setNurbsSurfIsoCurveVNum(va_arg(*vlist, Xgl_usgn32));
		break;
	    case XGL_CTX_NURBS_SURF_LEVEL_PLANE_NUM:
		ctx2d->setNurbsSurfLevelPlaneNum(va_arg(*vlist, Xgl_usgn32));
		break;
	    case XGL_CTX_NURBS_SURF_LEVEL_PLANES:
	    {
               Xgl_level_planes*   planes = NULL;

		planes = va_arg(*vlist, Xgl_level_planes*);
		if (planes != NULL) ctx2d->setNurbsSurfLevelPlanes(*planes);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx2d, XGL_2D_CTX,
			"XGL_CTX_NURBS_SURF_LEVEL_PLANES");
                break;
	    }
            case XGL_CTX_PICK_APERTURE:
            {
                Xgl_bounds_d2d* pbounds;

                pbounds = va_arg(*vlist, Xgl_bounds_d2d*);
                if (pbounds != NULL) ctx2d->setPickAperture(*pbounds);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx2d, XGL_2D_CTX,
			"XGL_CTX_PICK_APERTURE");
                break;
            }
            case XGL_CTX_PICK_BUFFER_SIZE:
                ctx2d->setPickBufferSize(va_arg(*vlist, Xgl_usgn32));
                break;
            case XGL_CTX_PICK_ENABLE:
                ctx2d->setPickEnable(va_arg(*vlist, Xgl_boolean));
                break;
            case XGL_CTX_PICK_ID_1:
                ctx2d->setPickId1(va_arg(*vlist, Xgl_usgn32));
                break;
            case XGL_CTX_PICK_ID_2:
                ctx2d->setPickId2(va_arg(*vlist, Xgl_usgn32));
                break;
            case XGL_CTX_PICK_STYLE:
                ctx2d->setPickStyle(va_arg(*vlist, Xgl_pick_style));
                break;
            case XGL_CTX_PICK_SURF_STYLE:
                ctx2d->setPickSurfStyle(va_arg(*vlist, Xgl_pick_surf_style));
                break;
            case XGL_CTX_PLANE_MASK:
		ctx2d->setPlaneMask(va_arg(*vlist, Xgl_usgn32));
                break;
            case XGL_CTX_RASTER_FILL_STYLE:
		ctx2d->setRasterFillStyle(va_arg(*vlist, Xgl_raster_fill_style));
                break;
            case XGL_CTX_RASTER_FPAT:
	    {
		Xgl_ras		raster = NULL;

		raster = va_arg(*vlist, Xgl_ras);
		if (raster != NULL)
		    ctx2d->setRasterFpat((XglRasterMem*)raster);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx2d, XGL_2D_CTX,
			"XGL_CTX_RASTER_FPAT");
                break;
	    }
            case XGL_CTX_RASTER_FPAT_POSITION:
            {
                Xgl_pt_i2d* ppos;

                ppos = va_arg(*vlist, Xgl_pt_i2d*);
                if (ppos != NULL) ctx2d->setRasterFpatPosition(*ppos);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx2d, XGL_2D_CTX,
			"XGL_CTX_RASTER_FPAT_POSITION");
                break;
            }
            case XGL_CTX_RASTER_STIPPLE_COLOR:
            {
                Xgl_color* pcolor;

                pcolor = va_arg(*vlist, Xgl_color*);
                if (pcolor != NULL) ctx2d->setRasterStippleColor(*pcolor);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx2d, XGL_2D_CTX,
			"XGL_CTX_RASTER_STIPPLE_COLOR");
                break;
            }
            case XGL_CTX_RENDERING:
                // This is provided for backward compatibility with XGL 2.0
		{
                    Xgl_boolean val = va_arg(*vlist, Xgl_boolean);

                    if (val) {
                        ctx2d->setRenderBuffer(XGL_RENDER_DRAW_BUFFER);
                    }
                    else {
                        ctx2d->setRenderBuffer(XGL_RENDER_NONE);
                    }
		}
                break;
            case XGL_CTX_RENDER_BUFFER:
                ctx2d->setRenderBuffer(va_arg(*vlist, Xgl_render_mode));
                break;
            case XGL_CTX_ROP:
		ctx2d->setRop(va_arg(*vlist, Xgl_rop_mode));
                break;
            case XGL_CTX_STEXT_AA_BLEND_EQ:
		ctx2d->setStextAaBlendEq(va_arg(*vlist, Xgl_blend_eq));
                break;
            case XGL_CTX_STEXT_AA_FILTER_WIDTH:
		ctx2d->setStextAaFilterWidth(va_arg(*vlist, Xgl_usgn32));
                break;
            case XGL_CTX_SFONT_0:
	    {
		Xgl_sfont	font = NULL;

		font = va_arg(*vlist, Xgl_sfont);
		if (font != NULL)
		    ctx2d->setSfont0((XglSfont*)font);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx2d, XGL_2D_CTX,
			"XGL_CTX_SFONT_0");
                break;
	    }
            case XGL_CTX_SFONT_1:
	    {
		Xgl_sfont	font = NULL;

		font = va_arg(*vlist, Xgl_sfont);
		if (font != NULL)
		    ctx2d->setSfont1((XglSfont*)font);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx2d, XGL_2D_CTX,
			"XGL_CTX_SFONT_1");
                break;
	    }
            case XGL_CTX_SFONT_2:
	    {
		Xgl_sfont	font = NULL;

		font = va_arg(*vlist, Xgl_sfont);
		if (font != NULL)
		    ctx2d->setSfont2((XglSfont*)font);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx2d, XGL_2D_CTX,
			"XGL_CTX_SFONT_2");
                break;
	    }
            case XGL_CTX_SFONT_3:
	    {
		Xgl_sfont	font = NULL;

		font = va_arg(*vlist, Xgl_sfont);
		if (font != NULL)
		    ctx2d->setSfont3((XglSfont*)font);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx2d, XGL_2D_CTX,
			"XGL_CTX_SFONT_3");
                break;
	    }
            case XGL_CTX_STEXT_CHAR_ENCODING:
		ctx2d->setStextCharEncoding(va_arg(*vlist, Xgl_char_encoding));
                break;
            case XGL_CTX_STEXT_CHAR_EXPANSION_FACTOR:
		ctx2d->setStextCharExpansionFactor(va_arg(*vlist, double));
                break;
            case XGL_CTX_STEXT_CHAR_HEIGHT:
		ctx2d->setStextCharHeight(va_arg(*vlist, double));
                break;
            case XGL_CTX_STEXT_CHAR_SLANT_ANGLE:
		ctx2d->setStextCharSlantAngle(va_arg(*vlist, double));
                break;
            case XGL_CTX_STEXT_CHAR_SPACING:
		ctx2d->setStextCharSpacing(va_arg(*vlist, double));
                break;
            case XGL_CTX_STEXT_CHAR_UP_VECTOR:
            {
                Xgl_pt_f2d* pvector;

                pvector = va_arg(*vlist, Xgl_pt_f2d*);
                if (pvector != NULL) ctx2d->setStextCharUpVector(*pvector);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx2d, XGL_2D_CTX,
			"XGL_CTX_STEXT_CHAR_UP_VECTOR");
                break;
            }
            case XGL_CTX_STEXT_ALIGN_HORIZ:
		ctx2d->setStextAlignHoriz(va_arg(*vlist, Xgl_stext_align_horiz));
                break;
            case XGL_CTX_STEXT_ALIGN_VERT:
		ctx2d->setStextAlignVert(va_arg(*vlist, Xgl_stext_align_vert));
                break;
            case XGL_CTX_STEXT_COLOR:
            {
                Xgl_color* pcolor;

                pcolor = va_arg(*vlist, Xgl_color*);
                if (pcolor != NULL) ctx2d->setStextColor(*pcolor);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx2d, XGL_2D_CTX,
			"XGL_CTX_STEXT_COLOR");
                break;
            }
            case XGL_CTX_STEXT_PATH:
		ctx2d->setStextPath(va_arg(*vlist, Xgl_stext_path));
                break;
            case XGL_CTX_STEXT_PRECISION:
		ctx2d->setStextPrecision(va_arg(*vlist, Xgl_stext_precision));
                break;
            case XGL_CTX_SURF_AA_BLEND_EQ:
                ctx2d->setSurfAaBlendEq(va_arg(*vlist, Xgl_blend_eq));
                break;
            case XGL_CTX_SURF_AA_FILTER_WIDTH:
                ctx2d->setSurfAaFilterWidth(va_arg(*vlist, Xgl_usgn32));
                break;          
            case XGL_CTX_SURF_EDGE_FLAG:
		ctx2d->setSurfEdgeFlag(va_arg(*vlist, Xgl_boolean));
                break;
            case XGL_CTX_SURF_FRONT_COLOR:
            {
                Xgl_color* pcolor;

                pcolor = va_arg(*vlist, Xgl_color*);
                if (pcolor != NULL) ctx2d->setSurfFrontColor(*pcolor);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx2d, XGL_2D_CTX,
			"XGL_CTX_SURF_FRONT_COLOR");
                break;
            }
            case XGL_CTX_SURF_FRONT_COLOR_SELECTOR:
		ctx2d->setSurfFrontColorSelector(va_arg(*vlist, Xgl_surf_color_sel));
                break;
            case XGL_CTX_SURF_FRONT_FILL_STYLE:
		ctx2d->setSurfFrontFillStyle(va_arg(*vlist, Xgl_surf_fill_style));
                break;
            case XGL_CTX_SURF_FRONT_FPAT:
	    {
		Xgl_ras		raster = NULL;

		raster = va_arg(*vlist, Xgl_ras);
		if (raster != NULL)
		    ctx2d->setSurfFrontFpat((XglRasterMem*)raster);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx2d, XGL_2D_CTX,
			"XGL_CTX_SURF_FRONT_FPAT");
                break;
	    }
            case XGL_CTX_SURF_FRONT_FPAT_POSITION:
            {
                Xgl_pt_i2d* ppos;

                ppos = va_arg(*vlist, Xgl_pt_i2d*);
                if (ppos != NULL) ctx2d->setSurfFrontFpatPosition(*ppos);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx2d, XGL_2D_CTX,
			"XGL_CTX_SURF_FRONT_FPAT_POSITION");
                break;
            }
            case XGL_CTX_SURF_INTERIOR_RULE:
		ctx2d->setSurfInteriorRule(va_arg(*vlist, Xgl_interior_rule));
                break;
            case XGL_CTX_THRESHOLD:
            {
                Xgl_threshold* pthres;

                pthres = va_arg(*vlist, Xgl_threshold*);
                if (pthres != NULL) ctx2d->setThreshold(*pthres);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx2d, XGL_2D_CTX,
			"XGL_CTX_THRESHOLD");
                break;
            }
            case XGL_CTX_VDC_MAP:
		ctx2d->setVdcMap(va_arg(*vlist, Xgl_vdc_map));
                break;
            case XGL_CTX_VDC_ORIENTATION:
		ctx2d->setVdcOrientation(va_arg(*vlist, Xgl_vdc_orientation));
                break;
            case XGL_CTX_VIEW_CLIP_BOUNDS:
            {
                Xgl_bounds_d2d* pbounds;

                pbounds = va_arg(*vlist, Xgl_bounds_d2d*);
                if (pbounds != NULL) ctx2d->setViewClipBounds(*pbounds);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx2d, XGL_2D_CTX,
			"XGL_CTX_VIEW_CLIP_BOUNDS");
                break;
            }
            case XGL_CTX_VIEW_MODEL_DATA_TYPE:
		ctx2d->setViewModelDataType(va_arg(*vlist, Xgl_data_type));
                break;
            case XGL_CTX_VIEW_TRANS:
	    {
		Xgl_trans	vt = NULL;

		vt = va_arg(*vlist, Xgl_trans);
		if (vt != NULL) ctx2d->setViewTrans((XglTransform*)vt);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx2d, XGL_2D_CTX,
			"XGL_CTX_VIEW_TRANS");
                break;
	    }
            case XGL_CTX_VDC_WINDOW:
            {
                Xgl_bounds_d2d* pvdc_window;

                pvdc_window = va_arg(*vlist, Xgl_bounds_d2d*);
                if (pvdc_window != NULL) ctx2d->setVdcWindow(*pvdc_window);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx2d, XGL_2D_CTX,
			"XGL_CTX_VDC_WINDOW");
                break;
            }
            case XGL_CTX_DC_VIEWPORT:
            {
                Xgl_bounds_d2d* pdc_viewport;

                pdc_viewport = va_arg(*vlist, Xgl_bounds_d2d*);
                if (pdc_viewport != NULL) ctx2d->setDcViewport(*pdc_viewport);
		else
		    XGLI_DI_NULL_ATTR_ERROR(ctx2d, XGL_2D_CTX,
			"XGL_CTX_DC_VIEWPORT");
                break;
            }
            case XGL_CTX_MODEL_TRANS:
	    {
		XglSysState*        sysState;
 
		sysState = ctx2d->getSysState();
		XGLI_DI_ERROR(sysState, "di-126", XGL_2D_CTX,
			"XGL_CTX_MODEL_TRANS", NULL);
		break;
	    }
            default:
	    {
		XglSysState*        sysState;
 
		sysState = ctx2d->getSysState();
		if (sysState->getErrorDetection()) {
		    char buf[20];
		    XGLI_ERR_INT_TO_STR(buf, attr_val_num);
		    XGLI_DI_ERROR(sysState, "di-126", XGL_2D_CTX,
			buf, NULL);
		}
	    }
	    break;
        }
	attr_val_num += 2;
    }
}    


void xgli_2d_context_get(XglContext2d* ctx2d, Xgl_attribute attr, void* val)
{
    // Attributes are first in hierarchy order then in alphabetical order
    switch (attr) {
    case XGL_OBJ_APPLICATION_DATA:
	*(void **) val = ctx2d->getApplicationData();
	break;
    case XGL_OBJ_SYS_STATE:
	*(XglSysState **) val = ctx2d->getSysState();
	break;
    case XGL_OBJ_TYPE:
	*(Xgl_obj_type *) val = ctx2d->getObjType();
	break;
    case XGL_CTX_ATEXT_CHAR_HEIGHT:
	*(float *) val = ctx2d->getAtextCharHeight();
	break;
    case XGL_CTX_ATEXT_CHAR_SLANT_ANGLE:
	*(float *) val = ctx2d->getAtextCharSlantAngle();
	break;
    case XGL_CTX_ATEXT_CHAR_UP_VECTOR:
	*(Xgl_pt_f2d *) val = ctx2d->getAtextCharUpVector();
	break;
    case XGL_CTX_ATEXT_STYLE:
	*(Xgl_atext_style *) val = ctx2d->getAtextStyle();
	break;
    case XGL_CTX_ATEXT_ALIGN_HORIZ:
	*(Xgl_stext_align_horiz *) val = ctx2d->getAtextAlignHoriz();
	break;
    case XGL_CTX_ATEXT_ALIGN_VERT:
	*(Xgl_stext_align_vert *) val = ctx2d->getAtextAlignVert();
	break;
    case XGL_CTX_ATEXT_PATH:
	*(Xgl_stext_path *) val = ctx2d->getAtextPath();
	break;
    case XGL_CTX_ARC_FILL_STYLE:
	*(Xgl_arc_fill_style *) val = ctx2d->getArcFillStyle();
	break;
    case XGL_CTX_BACKGROUND_COLOR:
	*(Xgl_color *) val = ctx2d->getBackgroundColor();
	break;
    case XGL_CTX_CLIP_PLANES:
	*(Xgl_clip_planes *) val = ctx2d->getClipPlanes();
	break;
    case XGL_CTX_DEFERRAL_MODE:
	*(Xgl_deferral_mode *) val = ctx2d->getDeferralMode();
	break;
    case XGL_CTX_DEVICE:
	*(XglDevice **) val = ctx2d->getDevice();
	break;
    case XGL_CTX_EDGE_AA_BLEND_EQ:
	*(Xgl_blend_eq *) val = ctx2d->getEdgeAaBlendEq();
	break;
    case XGL_CTX_EDGE_AA_FILTER_WIDTH:
	*(Xgl_usgn32 *) val = ctx2d->getEdgeAaFilterWidth();
	break;
    case XGL_CTX_EDGE_AA_FILTER_SHAPE:
	*(Xgl_filter_shape *) val = ctx2d->getEdgeAaFilterShape();
	break;
    case XGL_CTX_EDGE_ALT_COLOR:
	*(Xgl_color *) val = ctx2d->getEdgeAltColor();
	break;
    case XGL_CTX_EDGE_CAP:
	*(Xgl_line_cap *) val = ctx2d->getEdgeCap();
	break;
    case XGL_CTX_EDGE_COLOR:
	*(Xgl_color *) val = ctx2d->getEdgeColor();
	break;
    case XGL_CTX_EDGE_JOIN:
	*(Xgl_line_join *) val = ctx2d->getEdgeJoin();
	break;
    case XGL_CTX_EDGE_MITER_LIMIT:
	*(float *) val = ctx2d->getEdgeMiterLimit();
	break;
    case XGL_CTX_EDGE_PATTERN:
	*(XglLinePattern **) val = ctx2d->getEdgePattern();
	break;
    case XGL_CTX_EDGE_STYLE:
	*(Xgl_line_style *) val = ctx2d->getEdgeStyle();
	break;
    case XGL_CTX_EDGE_WIDTH_SCALE_FACTOR:
	*(float *) val = ctx2d->getEdgeWidthScaleFactor();
	break;
    case XGL_CTX_GEOM_DATA_IS_VOLATILE:
	*(Xgl_boolean *) val = ctx2d->getGeomDataIsVolatile();
	break;
    case XGL_CTX_GLOBAL_MODEL_TRANS:
	*(XglTransform **) val = ctx2d->getGlobalModelTrans();
	break;
    case XGL_CTX_LINE_AA_BLEND_EQ:
	*(Xgl_blend_eq *) val = ctx2d->getLineAaBlendEq();
	break;
    case XGL_CTX_LINE_AA_FILTER_WIDTH:
	*(Xgl_usgn32 *) val = ctx2d->getLineAaFilterWidth();
	break;
    case XGL_CTX_LINE_ALT_COLOR:
	*(Xgl_color *) val = ctx2d->getLineAltColor();
	break;
    case XGL_CTX_LINE_CAP:
	*(Xgl_line_cap *) val = ctx2d->getLineCap();
	break;
    case XGL_CTX_LINE_COLOR:
	*(Xgl_color *) val = ctx2d->getLineColor();
	break;
    case XGL_CTX_LINE_COLOR_SELECTOR:
	*(Xgl_line_color_sel *) val = ctx2d->getLineColorSelector();
	break;
    case XGL_CTX_LINE_JOIN:
	*(Xgl_line_join *) val = ctx2d->getLineJoin();
	break;
    case XGL_CTX_LINE_MITER_LIMIT:
	*(float *) val = ctx2d->getLineMiterLimit();
	break;
    case XGL_CTX_LINE_PATTERN:
	*(XglLinePattern **) val = ctx2d->getLinePattern();
	break;
    case XGL_CTX_LINE_STYLE:
	*(Xgl_line_style *) val = ctx2d->getLineStyle();
	break;
    case XGL_CTX_LINE_WIDTH_SCALE_FACTOR:
	*(float *) val = ctx2d->getLineWidthScaleFactor();
	break;
    case XGL_CTX_LOCAL_MODEL_TRANS:
	*(XglTransform**) val = ctx2d->getLocalModelTrans();
	break;
    case XGL_CTX_MARKER_AA_BLEND_EQ:
	*(Xgl_blend_eq *) val = ctx2d->getMarkerAaBlendEq();
	break;
    case XGL_CTX_MARKER_AA_FILTER_WIDTH:
	*(Xgl_usgn32 *) val = ctx2d->getMarkerAaFilterWidth();
	break;
    case XGL_CTX_MARKER_AA_FILTER_SHAPE:
	*(Xgl_filter_shape *) val = ctx2d->getMarkerAaFilterShape();
	break;
    case XGL_CTX_MARKER_COLOR:
	*(Xgl_color *) val = ctx2d->getMarkerColor();
	break;
    case XGL_CTX_MARKER_COLOR_SELECTOR:
	*(Xgl_marker_color_sel *) val = ctx2d->getMarkerColorSelector();
	break;
    case XGL_CTX_MARKER:
	*(XglMarker **) val = ctx2d->getMarker();
	break;
    case XGL_CTX_MARKER_SCALE_FACTOR:
	*(float *) val = ctx2d->getMarkerScaleFactor();
	break;
    case XGL_CTX_MAX_TESSELLATION:
	*(Xgl_usgn32 *) val = ctx2d->getMaxTessellation();
	break;
    case XGL_CTX_MIN_TESSELLATION:
	*(Xgl_usgn32 *) val = ctx2d->getMinTessellation();
	break;
    case XGL_CTX_MODEL_TRANS:
	*(XglTransform**) val = ctx2d->getModelTrans();
	break;
    case XGL_CTX_MODEL_TRANS_STACK_SIZE:
	*(Xgl_usgn32 *) val = ctx2d->getModelTransStackSize();
        break;
    case XGL_CTX_NEW_FRAME_ACTION:
	*(Xgl_ctx_new_frame_action *) val = ctx2d->getNewFrameAction();
        break;
    case XGL_CTX_NURBS_CURVE_APPROX:
	*(Xgl_curve_approx *) val = ctx2d->getNurbsCurveApprox();
        break;
    case XGL_CTX_NURBS_CURVE_APPROX_VAL:
	*(float *) val = ctx2d->getNurbsCurveApproxValue();
        break;
    case XGL_CTX_NURBS_SURF_APPROX:
        *(Xgl_surf_approx *) val = ctx2d->getNurbsSurfApprox();
        break;
    case XGL_CTX_NURBS_SURF_APPROX_VAL_U:
	*(float *) val = ctx2d->getNurbsSurfApproxValueU();
	break;
    case XGL_CTX_NURBS_SURF_APPROX_VAL_V:
        *(float *) val = ctx2d->getNurbsSurfApproxValueV();
	break;
    case XGL_CTX_NURBS_SURF_PARAM_STYLE:
	*(Xgl_nurbs_surf_param_style *) val = ctx2d->getNurbsSurfParamStyle();
	break;
    case XGL_CTX_NURBS_SURF_ISO_CURVE_PLACEMENT:
	*(Xgl_iso_curve_placement*) val = ctx2d->getNurbsSurfIsoCurvePlacement();
	break;
    case XGL_CTX_NURBS_SURF_ISO_CURVE_U_NUM:
	*(Xgl_usgn32 *) val = ctx2d->getNurbsSurfIsoCurveUNum();
	break;
    case XGL_CTX_NURBS_SURF_ISO_CURVE_V_NUM:
	*(Xgl_usgn32 *) val = ctx2d->getNurbsSurfIsoCurveVNum();
	break;
    case XGL_CTX_NURBS_SURF_LEVEL_PLANE_NUM:
	*(Xgl_usgn32 *) val = ctx2d->getNurbsSurfLevelPlaneNum();
	break;
    case XGL_CTX_NURBS_SURF_LEVEL_PLANES:
        ctx2d->getNurbsSurfLevelPlanes((Xgl_level_planes*)val);
	break;
    case XGL_CTX_PICK_APERTURE:
	*(Xgl_bounds_d2d *) val = ctx2d->getPickAperture();
	break;
    case XGL_CTX_PICK_BUFFER_SIZE:
	*(Xgl_usgn32 *) val = ctx2d->getPickBufferSize();
	break;
    case XGL_CTX_PICK_ENABLE:
	*(Xgl_boolean *) val = ctx2d->getPickEnable();
	break;
    case XGL_CTX_PICK_ID_1:
	*(Xgl_usgn32 *) val = ctx2d->getPickId1();
	break;
    case XGL_CTX_PICK_ID_2:
	*(Xgl_usgn32 *) val = ctx2d->getPickId2();
	break;
    case XGL_CTX_PICK_STYLE:
	*(Xgl_pick_style *) val = ctx2d->getPickStyle();
	break;
    case XGL_CTX_PICK_SURF_STYLE:
	*(Xgl_pick_surf_style *) val = ctx2d->getPickSurfStyle();
	break;
    case XGL_CTX_PLANE_MASK:
	*(Xgl_usgn32 *) val = ctx2d->getPlaneMask();
	break;
    case XGL_CTX_RASTER_FILL_STYLE:
	*(Xgl_raster_fill_style *) val = ctx2d->getRasterFillStyle();
	break;
    case XGL_CTX_RASTER_FPAT:
	*(XglRasterMem **) val = ctx2d->getRasterFpat();
	break;
    case XGL_CTX_RASTER_FPAT_POSITION:
	*(Xgl_pt_i2d *) val = ctx2d->getRasterFpatPosition();
	break;
    case XGL_CTX_RASTER_STIPPLE_COLOR:
	*(Xgl_color *) val = ctx2d->getRasterStippleColor();
	break;
    case XGL_CTX_RENDERING:
        // This is provided for backward compatibility with XGL 2.0
	{
            Xgl_render_mode var =  ctx2d->getRenderBuffer();

            if (var == XGL_RENDER_DRAW_BUFFER) {
                 *(Xgl_boolean *) val = TRUE;
             }
             else {
                 *(Xgl_boolean *) val = FALSE;
             }
	 }
         break;
    case XGL_CTX_RENDER_BUFFER:
        *(Xgl_render_mode *) val = ctx2d->getRenderBuffer();
         break;
    case XGL_CTX_ROP:
	*(Xgl_rop_mode *) val = ctx2d->getRop();
	break;
    case XGL_CTX_STEXT_AA_BLEND_EQ:
	*(Xgl_blend_eq *) val = ctx2d->getStextAaBlendEq();
	break;
    case XGL_CTX_STEXT_AA_FILTER_WIDTH:
	*(Xgl_usgn32 *) val = ctx2d->getStextAaFilterWidth();
	break;
    case XGL_CTX_STEXT_AA_FILTER_SHAPE:
	*(Xgl_filter_shape *) val = ctx2d->getStextAaFilterShape();
	break;
    case XGL_CTX_SFONT_0:
	*(XglSfont **) val = ctx2d->getSfont0();
	break;
    case XGL_CTX_SFONT_1:
	*(XglSfont **) val = ctx2d->getSfont1();
	break;
    case XGL_CTX_SFONT_2:
	*(XglSfont **) val = ctx2d->getSfont2();
	break;
    case XGL_CTX_SFONT_3:
	*(XglSfont **) val = ctx2d->getSfont3();
	break;
    case XGL_CTX_STEXT_CHAR_ENCODING:
	*(Xgl_char_encoding *) val = ctx2d->getStextCharEncoding();
	break;
    case XGL_CTX_STEXT_CHAR_EXPANSION_FACTOR:
	*(float *) val = ctx2d->getStextCharExpansionFactor();
	break;
    case XGL_CTX_STEXT_CHAR_HEIGHT:
	*(float *) val = ctx2d->getStextCharHeight();
	break;
    case XGL_CTX_STEXT_CHAR_SLANT_ANGLE:
	*(float *) val = ctx2d->getStextCharSlantAngle();
	break;
    case XGL_CTX_STEXT_CHAR_SPACING:
	*(float *) val = ctx2d->getStextCharSpacing();
	break;
    case XGL_CTX_STEXT_CHAR_UP_VECTOR:
	*(Xgl_pt_f2d *) val = ctx2d->getStextCharUpVector();
	break;
    case XGL_CTX_STEXT_ALIGN_HORIZ:
	*(Xgl_stext_align_horiz *) val = ctx2d->getStextAlignHoriz();
	break;
    case XGL_CTX_STEXT_ALIGN_VERT:
	*(Xgl_stext_align_vert *) val = ctx2d->getStextAlignVert();
	break;
    case XGL_CTX_STEXT_COLOR:
	*(Xgl_color *) val = ctx2d->getStextColor();
	break;
    case XGL_CTX_STEXT_PATH:
	*(Xgl_stext_path *) val = ctx2d->getStextPath();
	break;
    case XGL_CTX_STEXT_PRECISION:
	*(Xgl_stext_precision *) val = ctx2d->getStextPrecision();
	break;
    case XGL_CTX_SURF_AA_BLEND_EQ:
	*(Xgl_blend_eq *) val = ctx2d->getSurfAaBlendEq();
	break;
    case XGL_CTX_SURF_AA_FILTER_WIDTH:
	*(Xgl_usgn32 *) val = ctx2d->getSurfAaFilterWidth();
	break;
    case XGL_CTX_SURF_AA_FILTER_SHAPE:
	*(Xgl_filter_shape *) val = ctx2d->getSurfAaFilterShape();
	break;
    case XGL_CTX_SURF_EDGE_FLAG:
	*(Xgl_boolean *) val = ctx2d->getSurfEdgeFlag();
	break;
    case XGL_CTX_SURF_FRONT_COLOR:
	*(Xgl_color *) val = ctx2d->getSurfFrontColor();
	break;
    case XGL_CTX_SURF_FRONT_COLOR_SELECTOR:
	*(Xgl_surf_color_sel *) val = ctx2d->getSurfFrontColorSelector();
	break;
    case XGL_CTX_SURF_FRONT_FILL_STYLE:
	*(Xgl_surf_fill_style *) val = ctx2d->getSurfFrontFillStyle();
	break;
    case XGL_CTX_SURF_FRONT_FPAT:
	*(XglRasterMem **) val = ctx2d->getSurfFrontFpat();
	break;
    case XGL_CTX_SURF_FRONT_FPAT_POSITION:
	*(Xgl_pt_i2d *) val = ctx2d->getSurfFrontFpatPosition();
	break;
    case XGL_CTX_SURF_INTERIOR_RULE:
	*(Xgl_interior_rule *) val = ctx2d->getSurfInteriorRule();
	break;
    case XGL_CTX_THRESHOLD:
	*(Xgl_threshold *) val = ctx2d->getThreshold();
	break;
    case XGL_CTX_VDC_MAP:
	*(Xgl_vdc_map *) val = ctx2d->getVdcMap();
	break;
    case XGL_CTX_VDC_ORIENTATION:
	*(Xgl_vdc_orientation *) val = ctx2d->getVdcOrientation();
	break;
    case XGL_CTX_VIEW_CLIP_BOUNDS:
	*(Xgl_bounds_d2d *) val = ctx2d->getViewClipBounds();
	break;
    case XGL_CTX_VIEW_MODEL_DATA_TYPE:
	*(Xgl_data_type *) val = ctx2d->getViewModelDataType();
	break;
    case XGL_CTX_VIEW_TRANS:
	*(XglTransform **) val = ctx2d->getViewTrans();
	break;
    case XGL_CTX_VDC_WINDOW:
	*(Xgl_bounds_d2d *) val = ctx2d->getVdcWindow();
	break;
    case XGL_CTX_DC_VIEWPORT:
	*(Xgl_bounds_d2d *) val = ctx2d->getDcViewport();
	break;
    default:
      {
	XglSysState*        sysState;
 
	sysState = ctx2d->getSysState();
	if (sysState->getErrorDetection()) {
	    XGLI_DI_ERROR(sysState, "di-126", XGL_2D_CTX, NULL, NULL);
	}
      }
	break;
    }

}    
