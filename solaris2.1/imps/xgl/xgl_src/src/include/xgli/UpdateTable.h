/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_UPDATETABLE_H
#define _XGLI_UPDATETABLE_H

#pragma ident	"@(#)UpdateTable.h	1.41	92/10/23 SMI"

#include <xgl/xgl.h>
#include "xgli/DbgObject.h"
#include "xgli/UpdateTableMasks.h"


class XglUpdateTable : public XglDbgObject {
#ifdef XGL_CORE
    friend  class XglContext;
    friend  class XglContext3d;
    friend  class XglItfMgr3d;
    friend  class XglViewCache3d;
    friend  class XglContext2d;
    friend  class XglItfMgr2d;
    friend  class XglViewCache2d;
    friend  class XglGcachePrimMarker;
    friend  class XglGcachePrimMpline;
    friend  class XglGcachePrimMspg;
    friend  class XglGcachePrimPgon;
    friend  class XglGcachePrimText;
    friend  class XglGcachePrimTstrip;

//the wrapper functions below are friends to support shortcutting
friend void xgl_multipolyline(Xgl_ctx, Xgl_bbox*, Xgl_usgn32, Xgl_pt_list*);
friend void xgl_multi_simple_polygon(Xgl_ctx, Xgl_facet_flags, Xgl_facet_list*,
    Xgl_bbox*, Xgl_usgn32, Xgl_pt_list*);
friend void xgl_multimarker(Xgl_ctx, Xgl_pt_list*);
friend void xgl_triangle_strip(Xgl_ctx, Xgl_facet_list*, Xgl_pt_list*);

#endif
#ifdef XGL_INTERNAL
    friend  class XglPipeCtx2d;
#endif

public:
    virtual void  setAllGroupsAsChanged();
#ifdef XGL_INTERNAL
  //
  // Internal Functions
  //
    // If anything changed in the current primitive || if primitive changed
    Xgl_boolean primOrUpdateTableChanged() const 
                                    {return tableChanged || primHasChanged;}
    Xgl_boolean updateTableChanged() const {return tableChanged;}

    // Has the primitive changed?
    Xgl_boolean primChanged() const {return primHasChanged;}


    // Mark all groups as changed

    //
    // Line Group
    //
     void              clearLineGroup(Xgl_usgn32 flag) {lineGroup &= ~flag;}
     Xgl_usgn32        getLineGroup() const { return lineGroup;}

    //
    //   Text Group
    //
    void              clearStextGroup(Xgl_usgn32 flag){stextGroup &= ~flag;}
    Xgl_usgn32        getStextGroup() const { return stextGroup;}

    // General Curve Group
    void              clearCurvesGroup(Xgl_usgn32 flag) {generalCurvesGroup  &= ~flag;}
    Xgl_usgn32        getCurvesGroup() const {return generalCurvesGroup;}

    // Nurbs Curve Group
    void              clearNurbsCurveGroup(Xgl_usgn32 flag) {nurbsCurveGroup  &= ~flag;}
    Xgl_usgn32        getNurbsCurveGroup() const { return nurbsCurveGroup;}

    // Nurbs Surf Group
    void              clearNurbsSurfGroup(Xgl_usgn32 flag) { nurbsSurfGroup  &= ~flag;}
    Xgl_usgn32        getNurbsSurfGroup() const { return nurbsSurfGroup;}

    // Marker Group
    void              clearMarkerGroup(Xgl_usgn32 flag) { markerGroup &= ~flag;}
    Xgl_usgn32        getMarkerGroup() const   {return markerGroup;}

    // Annotation Group
    void              clearAnnotTextGroup(Xgl_usgn32 flag) {atextGroup &= ~flag;}
    Xgl_usgn32        getAnnotTextGroup() const { return atextGroup;}

    // Edge Group
    void              clearEdgeGroup(Xgl_usgn32 flag) {edgeGroup &= ~flag;}
    Xgl_usgn32        getEdgeGroup() const  {return edgeGroup;}


    // Pick Group
    void              clearPickGroup(Xgl_usgn32 flag) {pickGroup &= ~flag;}
    Xgl_usgn32        getPickGroup() const {return pickGroup;}

    // Raster Group
    void              clearRasterGroup(Xgl_usgn32 flag) {rasterGroup &= ~flag;}
    Xgl_usgn32        getRasterGroup() const { return rasterGroup;}

    // SurfFront Group
    void              clearSurfFrontGroup(Xgl_usgn32 flag) {surfFrontGroup &= ~flag;}
    Xgl_usgn32        getSurfFrontGroup() const { return surfFrontGroup;}

    // GenSurf Group
    void              clearSurfGeneralGroup(Xgl_usgn32 flag) {surfGeneralGroup &= ~flag;}
    Xgl_usgn32        getSurfGeneralGroup() const {return surfGeneralGroup;}

    // Arc Group
    void              clearArcGroup(Xgl_usgn32 flag) {arcGroup &= ~flag;}
    Xgl_usgn32        getArcGroup() const {return arcGroup;}

    // General Group
    void              clearGeneralGroup(Xgl_usgn32 flag){generalGroup &= ~flag;}
    Xgl_usgn32        getGeneralGroup() const {return generalGroup;}

#endif

protected:
    Xgl_usgn32     lineGroup;
    Xgl_usgn32     lineVerNum;
    Xgl_usgn32     nurbsCurveGroup;
    Xgl_usgn32     nurbsCurveVerNum;
    Xgl_usgn32     nurbsSurfGroup;
    Xgl_usgn32     nurbsSurfVerNum;
    Xgl_usgn32     generalCurvesGroup;
    Xgl_usgn32     generalCurvesVerNum;
    Xgl_usgn32     markerGroup;
    Xgl_usgn32     markerVerNum;
    Xgl_usgn32     stextGroup;
    Xgl_usgn32     stextVerNum;
    Xgl_usgn32     atextGroup;
    Xgl_usgn32     atextVerNum;
    Xgl_usgn32     edgeGroup;
    Xgl_usgn32     edgeVerNum;
    Xgl_usgn32     pickGroup;
    Xgl_usgn32     pickVerNum;
    Xgl_usgn32     rasterGroup;
    Xgl_usgn32     rasterVerNum;
    Xgl_usgn32     surfFrontGroup;
    Xgl_usgn32     surfFrontVerNum;
    Xgl_usgn32     surfGeneralGroup;
    Xgl_usgn32     surfGeneralVerNum;
    Xgl_usgn32     arcGroup;
    Xgl_usgn32     arcVerNum;
    Xgl_usgn32     generalGroup;
    Xgl_usgn32     generalVerNum;

    Xgl_boolean    tableChanged;
    Xgl_boolean    primHasChanged;
    Xgl_boolean    viewGroupChanged;

    XglUpdateTable();

private:
  //
  // Internal Functions
  //
#ifdef XGL_CORE
    Xgl_usgn32        getStextVersion() const {return stextVerNum;}
    Xgl_usgn32        getCurvesVersion() const {return generalCurvesVerNum;}
    Xgl_usgn32        getNurbsCurveVersion() const {return nurbsCurveVerNum;}
    Xgl_usgn32        getNurbsSurfVersion() const {return nurbsSurfVerNum;}
    Xgl_usgn32        getMarkerVersion() const {return markerVerNum;}
    Xgl_usgn32        getAnnotTextVersion() const {return atextVerNum;}
    Xgl_usgn32        getEdgeVersion() const {return edgeVerNum;}
    Xgl_usgn32        getPickVersion() const {return pickVerNum;}
    Xgl_usgn32        getRasterVersion() const {return rasterVerNum;}
    Xgl_usgn32        getSurfFrontVersion() const {return surfFrontVerNum;}
    Xgl_usgn32        getSurfGeneralVersion() const {return surfGeneralVerNum;}
    Xgl_usgn32        getGeneralVersion() const {return generalVerNum;}
    Xgl_usgn32        getArcVersion() const {return arcVerNum;}

    void setUpdateTableChanged(Xgl_boolean var) {tableChanged = var;}
    void setPrimChanged(Xgl_boolean var)        { primHasChanged  = var;}
    void setViewGroupChanged(Xgl_boolean var)   {viewGroupChanged = var;}
    Xgl_boolean getViewGroupChanged() const { return viewGroupChanged;} 

    void markLineAltColorMask() {lineGroup |= XGLI_LINE_ALT_COLOR_MASK;
                                 lineVerNum++; }
    void markLineCapMask(){lineGroup |= XGLI_LINE_CAP_MASK;
                           lineVerNum++;}
    void markLineColorMask(){lineGroup |= XGLI_LINE_COLOR_MASK;
                             lineVerNum++;}
    void markLineColorSelectorMask()
                           {lineGroup |= XGLI_LINE_COLOR_SELECTOR_MASK;
                            lineVerNum++;}
    void markLineJoinMask(){lineGroup |= XGLI_LINE_JOIN_MASK;
                             lineVerNum++;}
    void markLineMiterLimitMask(){lineGroup |= XGLI_LINE_MITER_LIMIT_MASK;
                                  lineVerNum++;}
    void markLinePatternMask(){lineGroup |= XGLI_LINE_PATTERN_MASK;
                               lineVerNum++;}
    void markLineStyleMask(){lineGroup |= XGLI_LINE_STYLE_MASK; lineVerNum++;}
    void markLineWidthMask(){lineGroup |= XGLI_LINE_WIDTH_SCALE_FACTOR_MASK; lineVerNum++;}

    void markLineAaBlendEqMask() {lineGroup |= XGLI_LINE_AA_BLEND_EQ_MASK; 
                                  lineVerNum++;}
    void markLineAaFilterWidthMask(){lineGroup |=XGLI_LINE_AA_FILTER_WIDTH_MASK;
                                     lineVerNum++;}
    
    void markMinTesselationMask()
                         {generalCurvesGroup |= XGLI_MIN_TESSELLATION_MASK;
                                  generalCurvesVerNum++;}
    void markMaxTesselationMask()
                         {generalCurvesGroup |= XGLI_MAX_TESSELLATION_MASK;
                                  generalCurvesVerNum++;}


    void markNurbsCurveApproxMask()
                            {nurbsCurveGroup |= XGLI_NURBS_CURVE_APPROX_MASK;
                                  nurbsCurveVerNum++;}
    void markNurbsCurveApproxValueMask()
                      {nurbsCurveGroup |=XGLI_NURBS_CURVE_APPROX_VALUE_MASK;
                                  nurbsCurveVerNum++;}


    void markNurbsSurfApproxMask()
                 { nurbsSurfGroup |= XGLI_NURBS_SURF_APPROX_MASK;
                   nurbsSurfVerNum++; }                
    void markNurbsSurfApproxValueUMask()
                 { nurbsSurfGroup |= XGLI_NURBS_SURF_APPROX_VALUE_U_MASK;
                   nurbsSurfVerNum++; }
    void markNurbsSurfApproxValueVMask()
                 { nurbsSurfGroup |= XGLI_NURBS_SURF_APPROX_VALUE_V_MASK;
                   nurbsSurfVerNum++; }
    void markNurbsSurfParamStyleMask()
                 { nurbsSurfGroup |= XGLI_NURBS_SURF_PARAM_STYLE_MASK;
                   nurbsSurfVerNum++; }
    void markNurbsSurfIsoCurvePlacementMask()
                 { nurbsSurfGroup |= XGLI_NURBS_SURF_ISO_CURVE_PLACEMENT_MASK;
                   nurbsSurfVerNum++; }
    void markNurbsSurfIsoCurveUNumMask()
                 { nurbsSurfGroup |= XGLI_NURBS_SURF_ISO_CURVE_U_NUM_MASK;
                   nurbsSurfVerNum++; }
    void markNurbsSurfIsoCurveVNumMask()
                 { nurbsSurfGroup |= XGLI_NURBS_SURF_ISO_CURVE_V_NUM_MASK;
                   nurbsSurfVerNum++; }
    void markNurbsSurfLevelPlaneNumMask()
                 { nurbsSurfGroup |= XGLI_NURBS_SURF_LEVEL_PLANE_NUM_MASK;
                   nurbsSurfVerNum++; }
    void markNurbsSurfLevelCurvePlanesMask() 
                 { nurbsSurfGroup |= XGLI_NURBS_SURF_LEVEL_PLANES_MASK;
                   nurbsSurfVerNum++; }

    void markMarkerAaBlendEqMask() 
                                 {markerGroup |= XGLI_MARKER_AA_BLEND_EQ_MASK; 
                                  markerVerNum++;}
    void markMarkerAaFilterWidthMask()
                             {markerGroup |=XGLI_MARKER_AA_FILTER_WIDTH_MASK;
                              markerVerNum++;}
    void markMarkerColorMask(){markerGroup |= XGLI_MARKER_COLOR_MASK;
                            markerVerNum++;}
    void markMarkerScaleFactorMask()
                           {markerGroup |= XGLI_MARKER_SCALE_FACTOR_MASK;
                            markerVerNum++;}
    void markMarkerMask()
                           {markerGroup |= XGLI_MARKER_MASK;
                            markerVerNum++;}
    void markMarkerColorSelectorMask()
                           {markerGroup |= XGLI_MARKER_COLOR_SELECTOR_MASK;
                            markerVerNum++;}


    void markStextAaBlendEqMask() 
                                 {stextGroup |= XGLI_STEXT_AA_BLEND_EQ_MASK; 
                                  stextVerNum++;}
    void markStextAaFilterWidthMask()
                             {stextGroup |=XGLI_STEXT_AA_FILTER_WIDTH_MASK;
                              stextVerNum++;}
    void markSfont0Mask(){stextGroup |= XGLI_SFONT_0_MASK;
                            stextVerNum++;}
    void markSfont1Mask(){stextGroup |= XGLI_SFONT_1_MASK;
                            stextVerNum++;}
    void markSfont2Mask(){stextGroup |= XGLI_SFONT_2_MASK;
                            stextVerNum++;}
    void markSfont3Mask(){stextGroup |= XGLI_SFONT_3_MASK;
                            stextVerNum++;}
    void markStextCharEncodingMask()
                           {stextGroup |= XGLI_STEXT_CHAR_ENCODING_MASK;
                            stextVerNum++;}
    void markStextCharHeightMask()
                           {stextGroup |= XGLI_STEXT_CHAR_HEIGHT_MASK;
                            stextVerNum++;}
    void markStextCharSpacingMask()
                           {stextGroup |= XGLI_STEXT_CHAR_SPACING_MASK;
                            stextVerNum++;}
    void markStextCharExpansionFactorMask()
                         {stextGroup |= XGLI_STEXT_CHAR_EXPANSION_FACTOR_MASK;
                            stextVerNum++;}
    void markStextCharUpVectorMask()
                           {stextGroup |= XGLI_STEXT_CHAR_UP_VECTOR_MASK;
                            stextVerNum++;}
    void markStextCharSlantAngleMask()
                           {stextGroup |= XGLI_STEXT_CHAR_SLANT_ANGLE_MASK;
                            stextVerNum++;}
    void markStextPathMask()
                           {stextGroup |= XGLI_STEXT_PATH_MASK;
                            stextVerNum++;}
    void markStextAlignHorizMask()
                           {stextGroup |= XGLI_STEXT_ALIGN_HORIZ_MASK;
                            stextVerNum++;}
    void markStextAlignVertMask()
                           {stextGroup |= XGLI_STEXT_ALIGN_VERT_MASK;
                            stextVerNum++;}
    void markStextPrecisionMask(){stextGroup |= XGLI_STEXT_PRECISION_MASK;
                            stextVerNum++;}
    void markStextColorMask(){stextGroup |= XGLI_STEXT_COLOR_MASK;
                            stextVerNum++;}


    void markAtextCharHeightMask()
                           {atextGroup |= XGLI_ATEXT_CHAR_HEIGHT_MASK;
                            atextVerNum++;}
    void markAtextCharUpVectorMask()
                           {atextGroup |= XGLI_ATEXT_CHAR_UP_VECTOR_MASK;
                            atextVerNum++;}
    void markAtextCharSlantAngleMask()
                           {atextGroup |= XGLI_ATEXT_CHAR_SLANT_ANGLE_MASK;
                            atextVerNum++;}
    void markAtextStyleMask(){atextGroup |= XGLI_ATEXT_STYLE_MASK;
                            atextVerNum++;}
    void markAtextPathMask(){atextGroup |= XGLI_ATEXT_PATH_MASK;
                             atextVerNum++;}
    void markAtextAlignHorizMask()
                          {atextGroup |= XGLI_ATEXT_ALIGN_HORIZ_MASK;
                           atextVerNum++;}
    void markAtextAlignVertMask()
                          {atextGroup |= XGLI_ATEXT_ALIGN_VERT_MASK;
                           atextVerNum++;}


    void markEdgeAaBlendEqMask() {edgeGroup |= XGLI_EDGE_AA_BLEND_EQ_MASK; 
                                  edgeVerNum++;}
    void markEdgeCapMask()  {edgeGroup |= XGLI_EDGE_CAP_MASK; 
                             edgeVerNum++;}
    void markEdgeAaFilterWidthMask()
                             {edgeGroup |=XGLI_EDGE_AA_FILTER_WIDTH_MASK;
                              edgeVerNum++;}
    void markEdgeColorMask(){edgeGroup |= XGLI_EDGE_COLOR_MASK;
                            edgeVerNum++;}
    void markEdgeJoinMask()  {edgeGroup |= XGLI_EDGE_JOIN_MASK; 
                              edgeVerNum++;}
    void markEdgeMiterLimitMask()  {edgeGroup |= XGLI_EDGE_MITER_LIMIT_MASK; 
                              edgeVerNum++;}
    void markEdgeStyleMask(){edgeGroup |= XGLI_EDGE_STYLE_MASK;
                            edgeVerNum++;}
    void markEdgePatternMask(){edgeGroup |= XGLI_EDGE_PATTERN_MASK;
                            edgeVerNum++;}
    void markEdgeAltColorMask(){edgeGroup |= XGLI_EDGE_ALT_COLOR_MASK;
                            edgeVerNum++;}
    void markEdgeWidthScaleFactorMask()
                            {edgeGroup |= XGLI_EDGE_WIDTH_SCALE_FACTOR_MASK;
                            edgeVerNum++;}


  
    void markPickId1Mask(){pickGroup |= XGLI_PICK_ID_1_MASK;
                            pickVerNum++;}
    void markPickId2Mask(){pickGroup |= XGLI_PICK_ID_2_MASK;
                            pickVerNum++;}
    void markPickBufferSizeMask(){pickGroup |= XGLI_PICK_BUFFER_SIZE_MASK;
                            pickVerNum++;}
    void markPickEnableMask(){pickGroup |= XGLI_PICK_ENABLE_MASK;
                            pickVerNum++;}
    void markPickStyleMask(){pickGroup |= XGLI_PICK_STYLE_MASK;
                            pickVerNum++;}
    void markPickApertureMask(){pickGroup |= XGLI_PICK_APERTURE_MASK;
                            pickVerNum++;}
    void markPickSurfStyleMask(){pickGroup |= XGLI_PICK_SURF_STYLE_MASK;
                            pickVerNum++;}

    void markRasterFillStyleMask(){rasterGroup |= XGLI_RASTER_FILL_STYLE_MASK;
                            rasterVerNum++;}
    void markRasterStippleColorMask()
                           {rasterGroup |= XGLI_RASTER_STIPPLE_COLOR_MASK;
                            rasterVerNum++;}
    void markRasterFpatPositionMask()
                           {rasterGroup |= XGLI_RASTER_FPAT_POSITION_MASK;
                            rasterVerNum++;}
    void markRasterFpatMask(){rasterGroup |= XGLI_RASTER_FPAT_MASK;
                            rasterVerNum++;}




    void markThresholdMask(){generalGroup |= XGLI_THRESHOLD_MASK;
                            generalVerNum++;}
    void markPlaneMaskMask(){generalGroup |= XGLI_PLANE_MASK_MASK;
                            generalVerNum++;}
    void markRopMask(){generalGroup |= XGLI_ROP_MASK;
                            generalVerNum++;}
    void markBackgroundColorMask(){generalGroup |= XGLI_BACKGROUND_COLOR_MASK;
                            generalVerNum++;}
    void markNewFrameActionMask(){generalGroup |= XGLI_NEW_FRAME_ACTION_MASK;
                            generalVerNum++;}
    void markDeviceMask(){generalGroup |= XGLI_DEVICE_MASK;
                            generalVerNum++;}
    void markDeferralModeMask(){generalGroup |= XGLI_DEFERRAL_MODE_MASK;
                            generalVerNum++;}
    void markRenderBufferMask(){generalGroup |= XGLI_RENDER_BUFFER_MASK;
                            generalVerNum++;}
    void markGeomDataIsVolatileMask() {
                            generalGroup |= XGLI_GEOM_DATA_IS_VOLATILE_MASK;
                            generalVerNum++;}
    
/*
    void markWinRasPixelMappingMask(){
                            generalGroup |= XGLI_WIN_RAS_PIXEL_MAPPING_MASK;
                            generalVerNum++;}
*/


    void markArcFillStyleMask(){arcGroup |= XGLI_ARC_FILL_STYLE_MASK;
                            arcVerNum++;}


    void markSurfFrontColorMask(){surfFrontGroup |= XGLI_SURF_COLOR_MASK;
                            surfFrontVerNum++;}
    void markSurfFrontFillStyleMask()
                          {surfFrontGroup |= XGLI_SURF_FILL_STYLE_MASK;
                            surfFrontVerNum++;}
    void markSurfFrontFpatPositionMask()
                         {surfFrontGroup |= XGLI_SURF_FPAT_POSITION_MASK;
                            surfFrontVerNum++;}
    void markSurfFrontFpatMask(){surfFrontGroup |= XGLI_SURF_FPAT_MASK;
                            surfFrontVerNum++;}
    void markSurfFrontColorSelectorMask()
                        {surfFrontGroup |= XGLI_SURF_COLOR_SELECTOR_MASK;
                            surfFrontVerNum++;}


    void markSurfInteriorRuleMask()
                       {surfGeneralGroup |= XGLI_SURF_INTERIOR_RULE_MASK;
                         surfGeneralVerNum++;}
    void markSurfEdgeFlagMask(){surfGeneralGroup |= XGLI_SURF_EDGE_FLAG_MASK;
                                surfGeneralVerNum++;}

    void markSurfAaBlendEqMask()
                            {surfGeneralGroup |= XGLI_SURF_AA_BLEND_EQ_MASK;
                                surfGeneralVerNum++;}
    void markSurfAaFilterWidthMask()
                            {surfGeneralGroup |= XGLI_SURF_AA_FILTER_WIDTH_MASK;
                                surfGeneralVerNum++;}
    void markSurfAaFilterShapeMask()
                            {surfGeneralGroup |= XGLI_SURF_AA_FILTER_SHAPE_MASK;
                                surfGeneralVerNum++;}



    void              markLineGroup(const Xgl_usgn32 line_flags) {
                           lineGroup |= line_flags;
                       }
    void              markStextGroup(const Xgl_usgn32 stext_flags) {
                                 stextGroup |= stext_flags; 
                             }
    void              markCurvesGroup(const Xgl_usgn32 nurb_flags) {
                                 generalCurvesGroup |= nurb_flags; 
                             }
    void              markNurbsCurveGroup(const Xgl_usgn32 nurb_flags) {
                                 nurbsCurveGroup |= nurb_flags; 
                             }
    void              markNurbsSurfGroup(const Xgl_usgn32 nurb_flags) {
                                 nurbsSurfGroup |= nurb_flags; 
                             }
    void              markMarkerGroup(const Xgl_usgn32 marker_flags) {
                                 markerGroup |= marker_flags; 
                             }
    void              markAnnotTextGroup(const Xgl_usgn32 atext_flags) {
                                 atextGroup |= atext_flags; 
                             }
    void              markEdgeGroup(const Xgl_usgn32 edge_flags) {
                                 edgeGroup |= edge_flags; 
                             }
    void              markPickGroup(const Xgl_usgn32 pick_flags) {
                                 pickGroup |= pick_flags; 
                             }
    void              markRasterGroup(const Xgl_usgn32 raster_flags) {
                                 rasterGroup |= raster_flags; 
                             }
    void              markSurfFrontGroup(const Xgl_usgn32 surf_flags) {
                                 surfFrontGroup |= surf_flags; 
                             }
    void              markSurfGeneralGroup(const Xgl_usgn32 surf_flags) {
                                 surfGeneralGroup |= surf_flags; 
                             }
    void              markGeneralGroup(const Xgl_usgn32 general_flags) {
                                 generalGroup |= general_flags;
                             } 
    void              markArcGroup(const Xgl_usgn32 arc_flags) {
                                 arcGroup |= arc_flags; 
                             }
#endif

};

#endif  /* _XGLI_UPDATETABLE_H */
