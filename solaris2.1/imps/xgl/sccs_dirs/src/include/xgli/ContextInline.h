/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_CONTEXTINLINE_H
#define _XGLI_CONTEXTINLINE_H

#pragma ident	"@(#)ContextInline.h	1.8	92/10/23 SMI"	/* SOURCE	*/

  ////////////////////////////////////
  // External Functions: Map to API //
  ////////////////////////////////////

    /////////////////////
    // Get() functions //
    /////////////////////

inline float XglContext::getAtextCharHeight() const
{
    return atextCharHeight;
}

inline float XglContext::getAtextCharSlantAngle() const
{
    return atextCharSlantAngle;
}

inline const Xgl_pt_f2d& XglContext::getAtextCharUpVector() const
{
    return atextCharUpVector;
}

inline Xgl_atext_style XglContext::getAtextStyle() const
{
    return atextStyle;
}

inline Xgl_stext_align_horiz XglContext::getAtextAlignHoriz() const
{
    return atextAlignHoriz;
}

inline Xgl_stext_align_vert XglContext::getAtextAlignVert() const
{
    return atextAlignVert;
}

inline Xgl_stext_path XglContext::getAtextPath() const
{
    return atextPath;
}

inline Xgl_arc_fill_style XglContext::getArcFillStyle() const
{
    return arcFillStyle;
}

inline const Xgl_color& XglContext::getBackgroundColor() const
{
    return backgroundColor;
}

inline Xgl_clip_planes XglContext::getClipPlanes() const
{
    return clipPlanes;
}

inline Xgl_curve_approx XglContext::getNurbsCurveApprox() const
{
    return nurbsCurveApprox;
}

inline float XglContext::getNurbsCurveApproxValue() const
{
    return nurbsCurveApproxValue;
}

inline Xgl_surf_approx XglContext::getNurbsSurfApprox() const
{
    return nurbsSurfApprox;
}

inline float XglContext::getNurbsSurfApproxValueU() const
{
    return nurbsSurfApproxValueU;
}

inline float XglContext::getNurbsSurfApproxValueV() const
{
    return nurbsSurfApproxValueV;
}

inline Xgl_nurbs_surf_param_style XglContext::getNurbsSurfParamStyle() const
{
    return nurbsSurfParamStyle;
}

inline Xgl_iso_curve_placement XglContext::getNurbsSurfIsoCurvePlacement() const
{
    return nurbsIsoCurvePlacement;
}

inline Xgl_usgn32 XglContext::getNurbsSurfIsoCurveUNum() const
{
    return nurbsSurfIsoCurveUNum;
}

inline Xgl_usgn32 XglContext::getNurbsSurfIsoCurveVNum() const
{
    return nurbsSurfIsoCurveVNum;
}

inline Xgl_usgn32 XglContext::getNurbsSurfLevelPlaneNum() const
{
    return nurbsSurfLevelPlaneNum;
}

inline Xgl_deferral_mode XglContext::getDeferralMode() const
{
    return deferralMode;
}

inline XglDevice* XglContext::getDevice() const
{
    return device;
}

inline Xgl_blend_eq XglContext::getEdgeAaBlendEq() const
{
    return edgeAaBlendEq;
}

inline Xgl_usgn32 XglContext::getEdgeAaFilterWidth() const
{
    return edgeAaFilterWidth;
}

inline Xgl_filter_shape XglContext::getEdgeAaFilterShape() const
{
    return edgeAaFilterShape;
}

inline const Xgl_color& XglContext::getEdgeAltColor() const
{
    return edgeAltColor;
}

inline Xgl_line_cap XglContext::getEdgeCap() const
{
    return edgeCap;
}

inline const Xgl_color& XglContext::getEdgeColor() const
{
    return edgeColor;
}

inline Xgl_line_join XglContext::getEdgeJoin() const
{
    return edgeJoin;
}

inline float XglContext::getEdgeMiterLimit() const
{
    return edgeMiterLimit;
}

inline XglLinePattern* XglContext::getEdgePattern() const
{
    return edgePattern;
}

inline Xgl_line_style XglContext::getEdgeStyle() const
{
    return edgeStyle;
}

inline float XglContext::getEdgeWidthScaleFactor() const
{
    return edgeWidthScaleFactor;
}

inline Xgl_boolean XglContext::getGeomDataIsVolatile() const
{
    return geomDataIsVolatile;
}

inline XglTransform* XglContext::getGlobalModelTrans() const
{
    return globalModelTrans;
}

inline Xgl_blend_eq XglContext::getLineAaBlendEq() const
{
    return lineAaBlendEq;
}

inline Xgl_usgn32 XglContext::getLineAaFilterWidth() const
{
    return lineAaFilterWidth;
}

inline Xgl_filter_shape XglContext::getLineAaFilterShape() const
{
    return lineAaFilterShape;
}

inline const Xgl_color& XglContext::getLineAltColor() const
{
    return lineAltColor;
}


inline Xgl_line_cap XglContext::getLineCap() const
{
    return lineCap;
}

inline const Xgl_color& XglContext::getLineColor() const
{
    return lineColor;
}

inline Xgl_line_color_sel XglContext::getLineColorSelector() const
{
    return lineColorSelector;
}

inline Xgl_line_join XglContext::getLineJoin() const
{
    return lineJoin;
}

inline float XglContext::getLineMiterLimit() const
{
    return lineMiterLimit;
}

inline XglLinePattern* XglContext::getLinePattern() const
{
    return linePattern;
}

inline Xgl_line_style XglContext::getLineStyle() const
{
    return lineStyle;
}

inline float XglContext::getLineWidthScaleFactor() const
{
    return lineWidthScaleFactor;
}

inline XglTransform* XglContext::getLocalModelTrans() const
{
    return localModelTrans;
}

inline Xgl_blend_eq XglContext::getMarkerAaBlendEq() const
{
    return markerAaBlendEq;
}

inline Xgl_usgn32 XglContext::getMarkerAaFilterWidth() const
{
    return markerAaFilterWidth;
}

inline Xgl_filter_shape XglContext::getMarkerAaFilterShape() const
{
    return markerAaFilterShape;
}

inline const Xgl_color& XglContext::getMarkerColor() const
{
    return markerColor;
}

inline Xgl_marker_color_sel XglContext::getMarkerColorSelector() const
{
    return markerColorSelector;
}

inline XglMarker* XglContext::getMarker() const
{
    return marker;
}

inline float XglContext::getMarkerScaleFactor() const
{
    return markerWidthScaleFactor;
}

inline Xgl_usgn32 XglContext::getMaxTessellation() const
{
    return maxTessellation;
}

inline Xgl_usgn32 XglContext::getMinTessellation() const
{
    return minTessellation;
}

inline Xgl_usgn32 XglContext::getModelTransStackSize() const
{
    return modelTransStackSize;
}

inline Xgl_ctx_new_frame_action XglContext::getNewFrameAction() const
{
    return newFrameAction;
}

inline Xgl_usgn32 XglContext::getPickBufferSize() const
{
    return pickBufferSize;
}

inline Xgl_boolean XglContext::getPickEnable() const
{
    return pickEnable;
}

inline Xgl_usgn32 XglContext::getPickId1() const
{
    return pickId1;
}

inline Xgl_usgn32 XglContext::getPickId2() const
{
    return pickId2;
}

inline Xgl_pick_style XglContext::getPickStyle() const
{
    return pickStyle;
}

inline Xgl_pick_surf_style XglContext::getPickSurfStyle() const
{
    return pickSurfStyle;
}

inline Xgl_usgn32 XglContext::getPlaneMask() const
{
    return planeMask;
}

inline Xgl_raster_fill_style XglContext::getRasterFillStyle() const
{
    return rasterFillStyle;
}

inline XglRasterMem* XglContext::getRasterFpat() const
{
    return rasterFpat;
}

inline const Xgl_pt_i2d& XglContext::getRasterFpatPosition() const
{
    return rasterFpatPosition;
}

inline const Xgl_color& XglContext::getRasterStippleColor() const
{
    return rasterStippleColor;
}


inline Xgl_render_mode XglContext::getRenderBuffer() const
{
    return renderBuffer;
}

inline Xgl_rop_mode XglContext::getRop() const
{
    return rop;
}

inline Xgl_blend_eq XglContext::getStextAaBlendEq() const
{
    return stextAaBlendEq;
}

inline Xgl_usgn32 XglContext::getStextAaFilterWidth() const
{
    return stextAaFilterWidth;
}

inline Xgl_filter_shape XglContext::getStextAaFilterShape() const
{
    return stextAaFilterShape;
}

inline XglSfont* XglContext::getSfont0() const
{
    return sfont0;
}

inline XglSfont* XglContext::getSfont1() const
{
    return sfont1;
}

inline XglSfont* XglContext::getSfont2() const
{
    return sfont2;
}

inline XglSfont* XglContext::getSfont3() const
{
    return sfont3;
}

inline Xgl_char_encoding XglContext::getStextCharEncoding() const
{
    return stextCharEncoding;
}

inline float XglContext::getStextCharExpansionFactor() const
{
    return stextCharExpansionFactor;
}

inline float XglContext::getStextCharHeight() const
{
    return stextCharHeight;
}

inline float XglContext::getStextCharSlantAngle() const
{
    return stextCharSlantAngle;
}

inline float XglContext::getStextCharSpacing() const
{
    return stextCharSpacing;
}

inline const Xgl_pt_f2d& XglContext::getStextCharUpVector() const
{
    return stextCharUpVector;
}

inline Xgl_stext_align_horiz XglContext::getStextAlignHoriz() const
{
    return stextAlignHoriz;
}

inline Xgl_stext_align_vert XglContext::getStextAlignVert() const
{
    return stextAlignVert;
}

inline const Xgl_color& XglContext::getStextColor() const
{
    return stextColor;
}

inline Xgl_stext_path XglContext::getStextPath() const
{
    return stextPath;
}

inline Xgl_stext_precision XglContext::getStextPrecision() const
{
    return stextPrecision;
}

inline Xgl_blend_eq XglContext::getSurfAaBlendEq() const
{
    return surfAaBlendEq;
}

inline Xgl_usgn32 XglContext::getSurfAaFilterWidth() const
{
    return surfAaFilterWidth;
}

inline Xgl_filter_shape XglContext::getSurfAaFilterShape() const
{
    return surfAaFilterShape;
}

inline Xgl_boolean XglContext::getSurfEdgeFlag() const
{
    return surfEdgeFlag;
}

inline const Xgl_color& XglContext::getSurfFrontColor() const
{
    return surfFrontFaceAttr.color;
}

inline Xgl_surf_color_sel XglContext::getSurfFrontColorSelector() const
{
    return surfFrontFaceAttr.color_selector;
}

inline Xgl_surf_fill_style XglContext::getSurfFrontFillStyle() const
{
    return surfFrontFaceAttr.fill_style;
}

inline XglRasterMem* XglContext::getSurfFrontFpat() const
{
    return surfFrontFaceAttr.fpat;
}

inline const Xgl_pt_i2d& XglContext::getSurfFrontFpatPosition() const
{
    return surfFrontFaceAttr.fpat_position;
}

inline Xgl_interior_rule XglContext::getSurfInteriorRule() const
{
    return surfInteriorRule;
}

inline const Xgl_threshold& XglContext::getThreshold() const
{
    return threshold;
}

inline Xgl_vdc_map XglContext::getVdcMap() const
{
    return vdcMap;
}

inline Xgl_vdc_orientation XglContext::getVdcOrientation() const
{
    return vdcOrientation;
}

inline Xgl_data_type XglContext::getViewModelDataType() const
{
    return viewModelDataType;
}

inline XglTransform* XglContext::getViewTrans() const
{
    return viewTrans;
}


  ////////////////////////
  // Internal Functions //
  ////////////////////////

#ifdef XGL_INTERNAL

inline const Xgli_surf_face_attr* const XglContext::getSurfFrontFaceAttr() const 
{
    return &surfFrontFaceAttr;
}

inline const Xgli_surf_attr_2d* const XglContext::getSurfAttr() const 
{
    return &surfAttr;
}

inline Xgl_usgn32 XglContext::getRealPlaneMask() const
{
    return realPlaneMask;
}

inline Xgl_render_mode XglContext::getRealRenderBuffer() const
{
    return realRenderBuffer;
}


#endif /* XGL_INTERNAL */

#endif  /* _XGLI_CONTEXTINLINE_H */
