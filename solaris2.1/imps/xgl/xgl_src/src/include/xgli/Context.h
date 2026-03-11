/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_CONTEXT_H
#define _XGLI_CONTEXT_H

#pragma ident	"@(#)Context.h	1.35	92/03/31 SMI"

//
// The class XglContext holds the device independent
// elements -attributes and operators- of an XGL
// context. This includes the XGL object device
// independent elements found in the parent class 
// XglObject. XglContext has a XglUpdateTable object
// where changes in context state {due to set, pop and
// message passing} are recorded and the pipelines
// are notified of these changes during rendering time.
//

#include "xgli/Object.h"
#include "xgli/PrimData.h"

class XglDevice;
class XglLinePattern;
class XglMarker;
class XglRasterMem;
class XglSfont;
class XglStrokeGroup;
class XglSysState;
class XglTransform;
class XglUpdateTable;
class XglViewCache;

//
// General Surface Attribute structure - used to facilitate device pipeline 
// 	manipulation, see Context3d.h for 3D specific structure
// 

struct Xgli_surf_face_attr {
    Xgl_color                   color;
    Xgl_surf_color_sel          color_selector;
    Xgl_surf_fill_style         fill_style;
    XglRasterMem*               fpat;
    Xgl_pt_i2d                  fpat_position;
};

//
// Wrapper for the above structure.  3d contexts will use a similar struct
//	containing pointers to the surface, and illumination structs too.
//

struct Xgli_surf_attr_2d {
    Xgli_surf_face_attr*	surf_attrs;
};

//
//  Description of the pick buffer.
//
struct Xgli_pick_buffer {
    Xgl_pick_info*		buffer;
    Xgl_usgn32			num_events;
    Xgl_sgn32			cur_event;
};


class XglContext : public XglObject {

public:

  ////////////////////////////////////
  // External Functions: Map to API //
  ////////////////////////////////////

  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

    /////////////////////
    // Get() functions //
    /////////////////////

    float                     getAtextCharHeight() const;
    float                     getAtextCharSlantAngle() const;
    const Xgl_pt_f2d&         getAtextCharUpVector() const;
    Xgl_atext_style           getAtextStyle() const;
    Xgl_stext_align_horiz     getAtextAlignHoriz() const;
    Xgl_stext_align_vert      getAtextAlignVert() const;
    Xgl_stext_path            getAtextPath() const;

    Xgl_arc_fill_style        getArcFillStyle() const;
    const Xgl_color&          getBackgroundColor() const;
    Xgl_clip_planes           getClipPlanes() const;
    Xgl_deferral_mode         getDeferralMode() const;
    XglDevice*                getDevice() const;

    Xgl_blend_eq              getEdgeAaBlendEq() const;
    Xgl_usgn32                getEdgeAaFilterWidth() const;
    Xgl_filter_shape          getEdgeAaFilterShape() const;
    const Xgl_color&          getEdgeAltColor() const;
    Xgl_line_cap              getEdgeCap() const;
    const Xgl_color&          getEdgeColor() const;
    Xgl_line_join             getEdgeJoin() const;
    float                     getEdgeMiterLimit() const;
    XglLinePattern*           getEdgePattern() const;
    Xgl_line_style            getEdgeStyle() const;
    float                     getEdgeWidthScaleFactor() const;

    Xgl_boolean               getGeomDataIsVolatile() const;

    XglTransform*             getGlobalModelTrans() const;

    Xgl_blend_eq              getLineAaBlendEq() const;
    Xgl_usgn32                getLineAaFilterWidth() const;
    Xgl_filter_shape          getLineAaFilterShape() const;
    const Xgl_color&          getLineAltColor() const;
    Xgl_line_cap              getLineCap() const;
    const Xgl_color&          getLineColor() const;
    Xgl_line_color_sel        getLineColorSelector() const;
    Xgl_line_join             getLineJoin() const;
    float                     getLineMiterLimit() const;
    XglLinePattern*           getLinePattern() const;
    Xgl_line_style            getLineStyle() const;
    float                     getLineWidthScaleFactor() const;

    XglTransform*             getLocalModelTrans() const;

    Xgl_blend_eq              getMarkerAaBlendEq() const;
    Xgl_usgn32                getMarkerAaFilterWidth() const;
    Xgl_filter_shape          getMarkerAaFilterShape() const;
    const Xgl_color&          getMarkerColor() const;
    Xgl_marker_color_sel      getMarkerColorSelector() const;
    XglMarker*                getMarker() const;
    float                     getMarkerScaleFactor() const;

    Xgl_usgn32                getMaxTessellation() const;
    Xgl_usgn32                getMinTessellation() const;

    XglTransform*             getModelTrans() const;
    Xgl_usgn32                getModelTransStackSize() const;

    Xgl_ctx_new_frame_action  getNewFrameAction() const;

    Xgl_curve_approx          getNurbsCurveApprox() const;
    float                     getNurbsCurveApproxValue() const;

    Xgl_surf_approx	      getNurbsSurfApprox() const;
    float		      getNurbsSurfApproxValueU() const;
    float		      getNurbsSurfApproxValueV() const;
    Xgl_nurbs_surf_param_style 
			      getNurbsSurfParamStyle() const;
    Xgl_iso_curve_placement   getNurbsSurfIsoCurvePlacement() const;
    Xgl_usgn32                getNurbsSurfIsoCurveUNum() const;
    Xgl_usgn32                getNurbsSurfIsoCurveVNum() const;
    Xgl_usgn32		      getNurbsSurfLevelPlaneNum() const;
    void		      getNurbsSurfLevelPlanes(Xgl_level_planes*) const;

    Xgl_usgn32                getPickBufferSize() const;
    Xgl_boolean               getPickEnable() const;
    Xgl_usgn32                getPickId1() const;
    Xgl_usgn32                getPickId2() const;
    Xgl_pick_style            getPickStyle() const;
    Xgl_pick_surf_style       getPickSurfStyle() const;

    Xgl_usgn32                getPlaneMask() const;

    Xgl_raster_fill_style     getRasterFillStyle() const;
    XglRasterMem*             getRasterFpat() const;
    const Xgl_pt_i2d&         getRasterFpatPosition() const;
    const Xgl_color&          getRasterStippleColor() const;

    Xgl_render_mode           getRenderBuffer() const;
    Xgl_rop_mode              getRop() const;

    Xgl_blend_eq              getStextAaBlendEq() const;
    Xgl_usgn32                getStextAaFilterWidth() const;
    Xgl_filter_shape          getStextAaFilterShape() const;
    XglSfont*                 getSfont0() const;
    XglSfont*                 getSfont1() const;
    XglSfont*                 getSfont2() const;
    XglSfont*                 getSfont3() const;
    Xgl_char_encoding         getStextCharEncoding() const;
    float                     getStextCharExpansionFactor() const;
    float                     getStextCharHeight() const;
    float                     getStextCharSlantAngle() const;
    float                     getStextCharSpacing() const;
    const Xgl_pt_f2d&         getStextCharUpVector() const;
    Xgl_stext_align_horiz     getStextAlignHoriz() const;
    Xgl_stext_align_vert      getStextAlignVert() const;
    const Xgl_color&          getStextColor() const;
    Xgl_stext_path            getStextPath() const;
    Xgl_stext_precision       getStextPrecision() const;

    Xgl_blend_eq              getSurfAaBlendEq() const;
    Xgl_usgn32                getSurfAaFilterWidth() const;
    Xgl_filter_shape          getSurfAaFilterShape() const;
    Xgl_boolean               getSurfEdgeFlag() const;
    const Xgl_color&          getSurfFrontColor() const;
    Xgl_surf_color_sel        getSurfFrontColorSelector() const;
    Xgl_surf_fill_style       getSurfFrontFillStyle() const;
    XglRasterMem*             getSurfFrontFpat() const;
    const Xgl_pt_i2d&         getSurfFrontFpatPosition() const;
    Xgl_interior_rule         getSurfInteriorRule() const;

    const Xgl_threshold&      getThreshold() const;
    Xgl_vdc_map               getVdcMap() const;
    Xgl_vdc_orientation       getVdcOrientation() const;
    Xgl_data_type             getViewModelDataType() const;
    XglTransform*             getViewTrans() const;

    /////////////////////
    // Set() functions //
    /////////////////////

    void setAtextCharHeight(float);
    void setAtextCharSlantAngle(float);
    void setAtextCharUpVector(const Xgl_pt_f2d&);
    void setAtextStyle(Xgl_atext_style);
    void setAtextAlignHoriz(Xgl_stext_align_horiz);
    void setAtextAlignVert(Xgl_stext_align_vert);
    void setAtextPath(Xgl_stext_path);

    void setArcFillStyle(Xgl_arc_fill_style);

    void setBackgroundColor(const Xgl_color&);
    void setClipPlanes(Xgl_clip_planes);

    void setEdgeAaBlendEq(Xgl_blend_eq);
    void setEdgeAaFilterWidth(Xgl_usgn32);
    void setEdgeAltColor(const Xgl_color&);
    void setEdgeCap(Xgl_line_cap);
    void setEdgeColor(Xgl_color&);
    void setEdgeJoin(Xgl_line_join);
    void setEdgeMiterLimit(float);
    void setEdgePattern(XglLinePattern*);
    void setEdgeStyle(Xgl_line_style);
    void setEdgeWidthScaleFactor(float);

    void setGeomDataIsVolatile(Xgl_boolean);

    void setGlobalModelTrans(XglTransform*);

    void setLineAaBlendEq(Xgl_blend_eq);
    void setLineAaFilterWidth(Xgl_usgn32);
    void setLineAltColor(const Xgl_color&);
    void setLineCap(Xgl_line_cap);
    void setLineColor(const Xgl_color&);
    void setLineColorSelector(Xgl_line_color_sel);
    void setLineJoin(Xgl_line_join);
    void setLineMiterLimit(float);
    void setLinePattern(XglLinePattern*);
    void setLineStyle(Xgl_line_style);
    void setLineWidthScaleFactor(float);

    void setLocalModelTrans(XglTransform*);

    void setMarkerAaBlendEq(Xgl_blend_eq);
    void setMarkerAaFilterWidth(Xgl_usgn32);
    void setMarkerColor(const Xgl_color&);
    void setMarkerColorSelector(Xgl_marker_color_sel);
    void setMarker(XglMarker*);
    void setMarkerScaleFactor(float);

    void setMaxTessellation(Xgl_usgn32);
    void setMinTessellation(Xgl_usgn32);

    void setNewFrameAction(Xgl_ctx_new_frame_action);

    void setNurbsCurveApprox(Xgl_curve_approx);
    void setNurbsCurveApproxValue(float);

    void setNurbsSurfApprox(Xgl_surf_approx);
    void setNurbsSurfApproxValueU(float);
    void setNurbsSurfApproxValueV(float);
    void setNurbsSurfParamStyle(Xgl_nurbs_surf_param_style);
    void setNurbsSurfIsoCurvePlacement(Xgl_iso_curve_placement);
    void setNurbsSurfIsoCurveUNum(Xgl_usgn32);
    void setNurbsSurfIsoCurveVNum(Xgl_usgn32);
    void setNurbsSurfLevelPlaneNum(Xgl_usgn32);
    void setNurbsSurfLevelPlanes(Xgl_level_planes&);

    void setPickEnable(Xgl_boolean);
    void setPickId1(Xgl_usgn32);
    void setPickId2(Xgl_usgn32);
    void setPickStyle(Xgl_pick_style);
    void setPickSurfStyle(Xgl_pick_surf_style);

    void setPlaneMask(Xgl_usgn32);

    void setRasterFillStyle(Xgl_raster_fill_style);
    void setRasterFpat(XglRasterMem*);
    void setRasterFpatPosition(const Xgl_pt_i2d&);
    void setRasterStippleColor(const Xgl_color&);

    void setRenderBuffer(Xgl_render_mode);
    void setRop(Xgl_rop_mode);

    void setStextAaBlendEq(Xgl_blend_eq);
    void setStextAaFilterWidth(Xgl_usgn32);
    void setSfont0(XglSfont*);
    void setSfont1(XglSfont*);
    void setSfont2(XglSfont*);
    void setSfont3(XglSfont*);
    void setStextCharEncoding(Xgl_char_encoding);
    void setStextCharExpansionFactor(float);
    void setStextCharHeight(float);
    void setStextCharSlantAngle(float);
    void setStextCharSpacing(float);
    void setStextCharUpVector(const Xgl_pt_f2d&);
    void setStextAlignHoriz(Xgl_stext_align_horiz);
    void setStextAlignVert(Xgl_stext_align_vert);
    void setStextColor(const Xgl_color&);
    void setStextPath(Xgl_stext_path);
    void setStextPrecision(Xgl_stext_precision);

    void setSurfEdgeFlag(Xgl_boolean);
    void setSurfFrontColor(const Xgl_color&);
    void setSurfFrontColorSelector(Xgl_surf_color_sel);
    void setSurfFrontFillStyle(Xgl_surf_fill_style);
    void setSurfFrontFpat(XglRasterMem*);
    void setSurfFrontFpatPosition(const Xgl_pt_i2d&);
    void setSurfInteriorRule(Xgl_interior_rule);

    void setThreshold(const Xgl_threshold&);
    void setViewModelDataType(Xgl_data_type);
    void setViewTrans(XglTransform*);

  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

  ////////////////////////
  // Internal Functions //
  ////////////////////////

#ifdef XGL_INTERNAL

    // Facilitate manipulation of surface attributes
    const Xgli_surf_face_attr* const getSurfFrontFaceAttr() const;
    const Xgli_surf_attr_2d*   const getSurfAttr() const;

    // The realPlaneMask is the planeMask diminished by the
    // bits which should not be touched, in relation to the colormap
    Xgl_usgn32                getRealPlaneMask() const;

    // realRenderBuffer takes into account the number of buffer allocated
    // (in the case of window raster) and if z buffer is on to determine
    // what buffers should we render into
    Xgl_render_mode           getRealRenderBuffer() const;

    //shortcuts
    inline
    Xgl_usgn32		      getShortcutProhibited(){
				return shortcutProhibited;
			      }
    inline
    void		      setShortcutProhibited(Xgl_usgn32 n){
				shortcutProhibited = n;
			      }


    // Function to add a pick event to the di pick buffer
    void		      addPickToBuffer(Xgl_usgn32 pick_id1,
                                              Xgl_usgn32 pick_id2);

#endif /* XGL_INTERNAL */

    // This function handles any incoming message from the Context
    // attributes which are objects:
    //    the device, the edge and line patterns, the marker,
    //    the raster and surface fill pattern memory rasters, the
    //    stroke fonts and the LMC/GMC/View transforms.
    // It then forwards it to the XglObject
    virtual void 	     receive(XglObject* obj, const XglMsg& msg);

protected:
    // The creation of a Context can be done only by the
    // friend XglSysState
    XglContext(XglSysState*);

    // The destruction can be done only by the object itself
    //     see XglObject::destroy()
    virtual ~XglContext();

  //
  // Attributes
  //
    float                       atextCharHeight;
    float                       atextCharSlantAngle;
    Xgl_pt_f2d                  atextCharUpVector;
    Xgl_atext_style             atextStyle;
    Xgl_stext_align_horiz       atextAlignHoriz;
    Xgl_stext_align_vert        atextAlignVert;
    Xgl_stext_path              atextPath;
    Xgl_arc_fill_style          arcFillStyle;
    Xgl_color                   backgroundColor;
    Xgl_clip_planes             clipPlanes;
    Xgl_deferral_mode           deferralMode;
    XglDevice*                  device;
    Xgl_blend_eq                edgeAaBlendEq;
    Xgl_usgn32                  edgeAaFilterWidth;
    Xgl_filter_shape            edgeAaFilterShape;
    Xgl_color                   edgeAltColor;
    Xgl_line_cap                edgeCap;
    Xgl_color                   edgeColor;
    XglLinePattern*             edgePattern;
    Xgl_line_join               edgeJoin;
    float                       edgeMiterLimit;
    Xgl_line_style              edgeStyle;
    float                       edgeWidthScaleFactor;
    Xgl_boolean                 geomDataIsVolatile;
    XglTransform*               globalModelTrans;
    Xgl_blend_eq                lineAaBlendEq;
    Xgl_usgn32                  lineAaFilterWidth;
    Xgl_filter_shape            lineAaFilterShape;
    Xgl_color                   lineAltColor;
    Xgl_line_cap                lineCap;
    Xgl_color                   lineColor;
    Xgl_line_color_sel          lineColorSelector;
    Xgl_line_join               lineJoin;
    float                       lineMiterLimit;
    XglLinePattern*             linePattern;
    Xgl_line_style              lineStyle;
    float                       lineWidthScaleFactor;
    XglTransform*               localModelTrans;
    Xgl_blend_eq                markerAaBlendEq;
    Xgl_usgn32                  markerAaFilterWidth;
    Xgl_filter_shape            markerAaFilterShape;
    Xgl_color                   markerColor;
    Xgl_marker_color_sel        markerColorSelector;
    XglMarker*                  marker;
    float                       markerWidthScaleFactor;
    Xgl_usgn32                  maxTessellation;
    Xgl_usgn32                  minTessellation;
    Xgl_usgn32                  modelTransStackSize;
    Xgl_ctx_new_frame_action    newFrameAction;
    Xgl_curve_approx            nurbsCurveApprox;
    float                       nurbsCurveApproxValue;
    Xgl_surf_approx		nurbsSurfApprox;
    float                       nurbsSurfApproxValueU;
    float                       nurbsSurfApproxValueV;
    Xgl_nurbs_surf_param_style  nurbsSurfParamStyle;
    Xgl_iso_curve_placement     nurbsIsoCurvePlacement;
    Xgl_usgn32                  nurbsSurfIsoCurveUNum;
    Xgl_usgn32                  nurbsSurfIsoCurveVNum;
    Xgl_usgn32			nurbsSurfLevelPlaneNum;
    Xgl_level_planes	        nurbsSurfLevelPlanes;
    Xgl_usgn32                  pickBufferSize;
    Xgl_boolean                 pickEnable;
    Xgl_usgn32                  pickId1;
    Xgl_usgn32                  pickId2;
    Xgl_pick_style              pickStyle;
    Xgl_pick_surf_style         pickSurfStyle;
    Xgl_usgn32                  planeMask;
    Xgl_raster_fill_style       rasterFillStyle;
    XglRasterMem*               rasterFpat;
    Xgl_pt_i2d                  rasterFpatPosition;
    Xgl_color                   rasterStippleColor;
    Xgl_render_mode             renderBuffer;
    Xgl_rop_mode                rop;
    Xgl_blend_eq                stextAaBlendEq;
    Xgl_usgn32                  stextAaFilterWidth;
    Xgl_filter_shape            stextAaFilterShape;
    XglSfont*                   sfont0;
    XglSfont*                   sfont1;
    XglSfont*                   sfont2;
    XglSfont*                   sfont3;
    Xgl_char_encoding           stextCharEncoding;
    float                       stextCharExpansionFactor;
    float                       stextCharHeight;
    float                       stextCharSlantAngle;
    float                       stextCharSpacing;
    Xgl_pt_f2d                  stextCharUpVector;
    Xgl_stext_align_horiz       stextAlignHoriz;
    Xgl_stext_align_vert        stextAlignVert;
    Xgl_color                   stextColor;
    Xgl_stext_path              stextPath;
    Xgl_stext_precision         stextPrecision;
    Xgl_blend_eq                surfAaBlendEq;
    Xgl_usgn32                  surfAaFilterWidth;
    Xgl_filter_shape            surfAaFilterShape;
    Xgl_boolean                 surfEdgeFlag;
    Xgli_surf_face_attr		surfFrontFaceAttr;
    Xgli_surf_attr_2d		surfAttr;
    Xgl_interior_rule           surfInteriorRule;
    Xgl_threshold               threshold;
    Xgl_vdc_map                 vdcMap;
    Xgl_vdc_orientation         vdcOrientation;
    Xgl_data_type               viewModelDataType;
    XglTransform*               viewTrans;

  //
  // Prim Data cache
  //
    XglPrimData      primData;

  //
  // Update Tables
  //
    XglUpdateTable*   updateTable;       // Table where all changes are batched
    XglStrokeGroup*   lineStrokeGroup;
    XglStrokeGroup*   textStrokeGroup;
    XglStrokeGroup*   edgeStrokeGroup;
    XglStrokeGroup*   markerStrokeGroup;
    XglStrokeGroup*   surfFrontStrokeGroup;

  //
  // View model derived data
  //
    XglViewCache*    viewCache;

  //
  // Cached data
  //
    Xgl_color_type   colorType;
    Xgli_pick_buffer pickBuffer;
    Xgl_usgn32       realPlaneMask;
    char*            modelTransStack;
    Xgl_usgn32       modelTransStackIndex;
    char*            stackPointer;          // Stack pointer for push/pop
    Xgl_render_mode  realRenderBuffer;      // What buffer to render into?
  
    // Default objects handles that will get destroyed during
    // context destruction
    
    XglTransform*               defaultGlobalModelTrans;
    XglTransform*               defaultLocalModelTrans;
    XglSfont*                   defaultSfont0;
    XglTransform*               defaultViewTrans;

    //shortcut stuff
    Xgl_usgn32		   shortcutProhibited;	//no shortcut if non-zero
};


#include "xgli/ContextInline.h"

#endif  /* _XGLI_CONTEXT_H */
