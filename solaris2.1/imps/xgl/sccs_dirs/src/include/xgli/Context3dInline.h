/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_CONTEXT3DINLINE_H
#define _XGLI_CONTEXT3DINLINE_H

#pragma ident	"@(#)Context3dInline.h	1.14	92/10/23 SMI"	/* SOURCE	*/

  ////////////////////////////////////
  // External Functions: Map to API //
  ////////////////////////////////////

    /////////////////////
    // Get() functions //
    /////////////////////

inline const Xgl_bounds_d3d& XglContext3d::getPickAperture() const 
{ 
    return pickAperture;
}

inline const Xgl_bounds_d3d& XglContext3d::getVdcWindow() const 
{ 
    return vdcWindow;
}

inline const Xgl_bounds_d3d& XglContext3d::getViewClipBounds() const 
{ 
    return viewClipBounds;
}

inline Xgl_blend_draw_mode XglContext3d::getBlendDrawMode() const
{
    return blendDrawMode;
}

inline Xgl_boolean XglContext3d::getBlendFreezeZBuffer() const
{
    return blendFreezeZBuffer;
}

inline const Xgl_color& XglContext3d::getDepthCueColor() const 
{ 
    return depthCueColor;
}

inline Xgl_boolean XglContext3d::getDepthCueInterp() const 
{ 
    return depthCueInterp;
}

inline Xgl_depth_cue_mode XglContext3d::getDepthCueMode() const 
{ 
    return depthCueMode;
}

inline void XglContext3d::getDepthCueRefPlanes(double var[]) const
{
    var[0] = depthCueRefPlanes[0];
    var[1] = depthCueRefPlanes[1];
}

inline void XglContext3d::getDepthCueScaleFactors(float var[]) const
{
    var[0] = depthCueScaleFactors[0];
    var[1] = depthCueScaleFactors[1];
}

inline Xgl_hlhsr_data XglContext3d::getHlhsrData() const 
{ 
    return hlhsrData;
}

inline Xgl_hlhsr_mode XglContext3d::getHlhsrMode() const 
{ 
    return hlhsrMode;
}

inline Xgl_buffer_sel XglContext3d::getAccumOpDest() const
{
    return accumOpDest;
}

inline const Xgl_pt_d2d& XglContext3d::getJitterOffset() const
{
    return jitterOffset;
}

inline const XglLight* const* XglContext3d::getLights() const 
{ 
    return lights;
}

inline const Xgl_boolean* XglContext3d::getLightSwitches() const 
{ 
    return lightSwitches;
}

inline Xgl_usgn32 XglContext3d::getLightNum() const 
{ 
    return lightNum;
}

inline Xgl_boolean XglContext3d::getLineColorInterp() const 
{ 
    return lineColorInterp;
}

inline const Xgl_plane* XglContext3d::getModelClipPlanes() const 
{ 
    return modelClipPlanes;
}

inline Xgl_usgn32 XglContext3d::getModelClipPlaneNum() const 
{ 
    return modelClipPlaneNum;
}

#ifdef XGL_INTERNAL 

// allow pipelines to get surface attrbutes as a group
inline const Xgli_surf_face_attr_3d* const XglContext3d::getSurfFrontFaceAttr3d() const
{
    return &surfFrontFaceAttr3d;
}

inline const Xgli_surf_face_attr* const XglContext3d::getSurfBackFaceAttr() const
{
    return &surfBackFaceAttr;
}

inline const Xgli_surf_face_attr_3d* const XglContext3d::getSurfBackFaceAttr3d() const
{
    return &surfBackFaceAttr3d;
}

inline const Xgli_surf_attr_3d* const XglContext3d::getSurfFrontAttr3d() const
{
    return &surfFrontAttr;
}

inline const Xgli_surf_attr_3d* const XglContext3d::getSurfBackAttr3d() const
{
    return &surfBackAttr;
}

#endif

inline const Xgl_color& XglContext3d::getSurfBackColor() const 
{ 
    return surfBackFaceAttr.color;
}

inline Xgl_surf_color_sel XglContext3d::getSurfBackColorSelector() const
{ 
    return surfBackFaceAttr.color_selector;
}

inline Xgl_surf_fill_style XglContext3d::getSurfBackFillStyle() const
{ 
    return surfBackFaceAttr.fill_style;
}

inline XglRasterMem* XglContext3d::getSurfBackFpat() const 
{ 
    return surfBackFaceAttr.fpat;
}

inline const Xgl_pt_i2d& XglContext3d::getSurfBackFpatPosition() const
{ 
    return surfBackFaceAttr.fpat_position;
} 

inline Xgl_boolean XglContext3d::getSurfDcOffset() const 
{ 
    return surfDcOffset;
}

inline Xgl_surf_cull_mode XglContext3d::getSurfFaceCull() const 
{ 
    return surfFaceCull;
}

inline Xgl_boolean XglContext3d::getSurfFaceDistinguish() const 
{ 
    return surfFaceDistinguish;
}

inline float XglContext3d::getSurfBackAmbient() const 
{ 
    return surfBackFaceAttr3d.ambient;
}

inline float XglContext3d::getSurfFrontAmbient() const 
{ 
    return surfFrontFaceAttr3d.ambient;
}

inline Xgl_usgn32 XglContext3d::getSurfBackDataMapNum() const
{
    return surfBackFaceAttr3d.data_map_num;
}

inline Xgl_usgn32 XglContext3d::getSurfFrontDataMapNum() const
{
    return surfFrontFaceAttr3d.data_map_num;
}


inline float XglContext3d::getSurfBackDiffuse() const 
{ 
    return surfBackFaceAttr3d.diffuse;
}

inline float XglContext3d::getSurfFrontDiffuse() const 
{ 
    return surfFrontFaceAttr3d.diffuse;
}

inline Xgl_surf_illumination XglContext3d::getSurfBackIllumination() const
{ 
    return surfBackFaceAttr3d.illumination;
}

inline Xgl_surf_illumination XglContext3d::getSurfFrontIllumination() const
{ 
    return surfFrontFaceAttr3d.illumination;
}

inline Xgl_light_enable_component XglContext3d::getSurfBackLightComponent() const
{ 
    return surfBackFaceAttr3d.light_component;
}

inline Xgl_light_enable_component XglContext3d::getSurfFrontLightComponent() const
{ 
    return surfFrontFaceAttr3d.light_component;
}

inline Xgl_light_enable_type XglContext3d::getSurfBackLightType() const
{ 
    return surfBackFaceAttr3d.light_type;
}

inline Xgl_light_enable_type XglContext3d::getSurfFrontLightType() const
{ 
    return surfFrontFaceAttr3d.light_type;
}

inline float XglContext3d::getSurfBackSpecular() const 
{ 
    return surfBackFaceAttr3d.specular;
}

inline float XglContext3d::getSurfFrontSpecular() const 
{ 
    return surfFrontFaceAttr3d.specular;
}

inline const Xgl_color& XglContext3d::getSurfBackSpecularColor() const
{ 
    return surfBackFaceAttr3d.specular_color;
}

inline const Xgl_color& XglContext3d::getSurfFrontSpecularColor() const
{ 
    return surfFrontFaceAttr3d.specular_color;
}

inline float XglContext3d::getSurfBackSpecularPower() const 
{ 
    return surfBackFaceAttr3d.specular_power;
}

inline float XglContext3d::getSurfFrontSpecularPower() const 
{ 
    return surfFrontFaceAttr3d.specular_power;
}

inline float XglContext3d::getSurfBackTransp() const 
{ 
    return surfBackFaceAttr3d.transp;
}

inline float XglContext3d::getSurfFrontTransp() const 
{ 
    return surfFrontFaceAttr3d.transp;
}

inline Xgl_geom_normal XglContext3d::getSurfGeomNormal() const 
{ 
    return surfGeomNormal;
}

inline Xgl_boolean XglContext3d::getSurfNormalFlip() const 
{ 
    return surfNormalFlip;
}

inline Xgl_boolean XglContext3d::getSurfSilhouetteEdgeFlag() const
{ 
    return surfSilhouetteEdgeFlag;
}


inline Xgl_blend_eq XglContext3d::getSurfTranspBlendEq() const
{
    return surfTranspBlendEq;
}

inline Xgl_transp_method XglContext3d::getSurfTranspMethod() const
{
    return surfTranspMethod;
}


inline Xgl_boolean XglContext3d::getViewClipPlusWOnly() const 
{ 
    return viewClipPlusWOnly;
}

inline Xgl_z_comp_method XglContext3d::getZBufferCompMethod() const
{
    return zBufferCompMethod;
}

inline Xgl_usgn32 XglContext3d::getZBufferWriteMask() const
{
    return zBufferWriteMask;
}

#ifdef XGL_INTERNAL

  ////////////////////////
  // Internal Functions //
  ////////////////////////

inline const XglStrokeGroup3d* XglContext3d::getCurrentStroke() const 
{ 
    return (XglStrokeGroup3d*)currentStroke; 
}    

inline XglItfMgr3d* XglContext3d::getItfMgr() const        
{ 
    return itfMgr; 
}

inline XglSwpCtx3d* XglContext3d::getSwp() const           
{ 
    return swp; 
}

// TODO: get rid of this comment and change multiPolyline
//       once we are sure we can make this function inline
//
// To avoid function call, the ctx's multiPolyline does not
// call assignCurStrokeAsLine, any changes done here should
// also be done in XglContext3d::multiPolyline
//
inline void XglContext3d::assignCurStrokeAsEdge() 
{
    currentStroke = (XglStrokeGroup3d*) edgeStrokeGroup;
}

inline void XglContext3d::assignCurStrokeAsLine() 
{
    currentStroke = (XglStrokeGroup3d*) lineStrokeGroup;
}

inline void XglContext3d::assignCurStrokeAsMarker() 
{
    currentStroke = (XglStrokeGroup3d*) markerStrokeGroup;
}

inline void XglContext3d::assignCurStrokeAsText() 
{
    currentStroke = (XglStrokeGroup3d*) textStrokeGroup;
}

inline XglViewCache3d* XglContext3d::getViewCache() const
{
    return (XglViewCache3d*) viewCache;
}

inline XglViewGrp3dItf* XglContext3d::getViewGrp() const
{
    return viewGrp;
}

#endif XGL_INTERNAL

#ifdef XGL_CORE

inline XglUpdateTable3d* XglContext3d::getUpdateTable() const
{
    return (XglUpdateTable3d*) updateTable;
}

inline XglStrokeGroup3d* XglContext3d::getContextStroke() const
{
    return (XglStrokeGroup3d*) currentStroke;
}


#endif XGL_CORE

#endif  /* _XGLI_CONTEXT3DINLINE_H */
