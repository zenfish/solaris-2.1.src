/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_ITFMGR3D_H
#define _XGLI_ITFMGR3D_H

#pragma ident	"@(#)ItfMgr3d.h 1.53 92/10/23 SMI"

#include "xgli/InterfaceMgr.h"
#include "xgli/UpdateTable3d.h"
#include "xgli/StrokeGroup.h"
#include "xgli/Li3Structs3d.h"

#ifdef XGL_CORE
#include "xgli/SwpCtx3d.h"
#else
class XglSwpCtx3d;
#endif

class XglContext3d;
class XglLinePattern;
class XglPrimData;
class XglNurbsCurveData;
class XglNurbsSurfData;
class XglViewGrp3dItf;
class XglRaster;
class XglConicData3d;
class XglRectData3d;
class XglDpCtx3d;
class XglPixRectMem;

enum Xgli_layer_prim {
    XGLI_3D_LI_NONE,
    XGLI_3D_LI1_ACCUMULATE,
    XGLI_3D_LI1_CLEAR_ACCUMULATION,
    XGLI_3D_LI1_CONTEXT_NEW_FRAME,
    XGLI_3D_LI1_COPY_BUFFER,
    XGLI_3D_LI1_GET_PIXEL,
    XGLI_3D_LI1_IMAGE,
    XGLI_3D_LI1_SET_MULTI_PIXEL,
    XGLI_3D_LI1_SET_PIXEL,
    XGLI_3D_LI1_SET_PIXEL_ROW,
    XGLI_3D_LI1_ANNOTATION_TEXT,
    XGLI_3D_LI1_MULTI_ARC,
    XGLI_3D_LI1_MULTI_CIRCLE,
    XGLI_3D_LI1_MULTI_ELLIPTICAL_ARC,
    XGLI_3D_LI1_MULTI_RECTANGLE,
    XGLI_3D_LI1_MULTIMARKER,
    XGLI_3D_LI1_MULTI_POLYLINE,
    XGLI_3D_LI1_MULTI_SIMPLE_POLYGON,
    XGLI_3D_LI1_NURBS_CURVE,
    XGLI_3D_LI1_NURBS_SURF,
    XGLI_3D_LI1_POLYGON,
    XGLI_3D_LI1_QUADRILATERAL_MESH,
    XGLI_3D_LI1_STROKE_TEXT,
    XGLI_3D_LI1_TRIANGLE_LIST,
    XGLI_3D_LI1_TRIANGLE_STRIP,
    XGLI_3D_LI1_FLUSH,
    XGLI_3D_LI1_PICK_BUFFER_FLUSH,
    XGLI_3D_LI2_GENERAL_POLYGON,
    XGLI_3D_LI2_MULTI_POLYLINE,
    XGLI_3D_LI2_MULTI_DOT,
    XGLI_3D_LI2_MULTI_SIMPLE_POLYGON,
    XGLI_3D_LI2_TRIANGLE_STRIP,
    XGLI_3D_LI2_TRIANGLE_LIST,
    XGLI_3D_LI3_COPY_FROM_DP_BUFFER,
    XGLI_3D_LI3_COPY_TO_DP_BUFFER,
    XGLI_3D_LI3_MULTI_DOT,
    XGLI_3D_LI3_VECTOR,
    XGLI_3D_LI3_MULTI_SPAN
};

class XglItfMgr3d : public XglInterfaceMgr {

//the wrapper functions below are friends to support shortcutting
friend void xgl_multipolyline(Xgl_ctx, Xgl_bbox*, Xgl_usgn32, Xgl_pt_list*);
friend void xgl_multi_simple_polygon(Xgl_ctx, Xgl_facet_flags, Xgl_facet_list*,
    Xgl_bbox*, Xgl_usgn32, Xgl_pt_list*);
friend void xgl_multimarker(Xgl_ctx, Xgl_pt_list*);
friend void xgl_triangle_strip(Xgl_ctx, Xgl_facet_list*, Xgl_pt_list*);

#ifdef XGL_CORE
    friend XglContext3d;
    friend XglDevice;
#endif

public:
#ifdef XGL_INTERNAL
  //
  // LI-1,2,3 Primitives Entry Points
  // 
  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

    // ********** LI1 ********** //

    int li1Accumulate(Xgl_bounds_i2d*,Xgl_pt_i2d*,float,float,Xgl_buffer_sel,
                      Xgl_boolean sw_override = FALSE,
                      Xgl_boolean do_retained = FALSE);
    int li1ClearAccumulation(Xgl_color*, Xgl_boolean=FALSE, Xgl_boolean=FALSE);
    
    // Raster operations
    int li1NewFrame(Xgl_boolean sw_override = FALSE,
                    Xgl_boolean do_retained = FALSE);
    int li1CopyBuffer(Xgl_bounds_i2d*, Xgl_pt_i2d*, XglRaster*,
                      Xgl_boolean sw_override = FALSE,
                      Xgl_boolean do_retained = FALSE);
    int li1GetPixel(Xgl_pt_i2d*, Xgl_color*, Xgl_boolean*,
                    Xgl_boolean sw_override = FALSE,
                    Xgl_boolean do_retained = FALSE);
    int li1Image(Xgl_pt_f3d*, Xgl_bounds_i2d*, XglRaster*,
                 Xgl_boolean sw_override = FALSE,
                 Xgl_boolean do_retained = FALSE);
    int li1SetMultiPixel(Xgl_usgn32, Xgl_pt_i2d*, Xgl_color*,
                         Xgl_boolean sw_override = FALSE,
                         Xgl_boolean do_retained = FALSE);
    int li1SetPixel(Xgl_pt_i2d*, Xgl_color*, 
                    Xgl_boolean sw_override = FALSE,
                    Xgl_boolean do_retained = FALSE);
    int li1SetPixelRow(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32, Xgl_color*,
                       Xgl_boolean sw_override = FALSE,
                       Xgl_boolean do_retained = FALSE);

    // Rendering Primitives
    int li1AnnotationText(void*, Xgl_pt_f3d*, Xgl_pt_f3d*,
                          Xgl_boolean sw_override = FALSE,
                          Xgl_boolean do_retained = FALSE);
    int li1MultiArc(XglConicData3d*, 
                    Xgl_boolean sw_override = FALSE,
                    Xgl_boolean do_retained = FALSE);
    int li1MultiCircle(XglConicData3d*, 
                       Xgl_boolean sw_override = FALSE,
                       Xgl_boolean do_retained = FALSE);
    int li1MultiEllipticalArc(XglConicData3d*, 
                              Xgl_boolean sw_override = FALSE,
                              Xgl_boolean do_retained = FALSE);
    int li1MultiMarker(XglPrimData*, 
                       Xgl_boolean sw_override = FALSE,
                       Xgl_boolean do_retained = FALSE);
    int li1MultiPolyline(XglPrimData*, 
                         Xgl_boolean sw_override = FALSE,
                         Xgl_boolean do_retained = FALSE);
    int li1MultiRectangle(XglRectData3d*, 
                          Xgl_boolean sw_override = FALSE,
                          Xgl_boolean do_retained = FALSE);
    int li1MultiSimplePolygon(XglPrimData*, 
                              Xgl_boolean sw_override = FALSE,
                              Xgl_boolean do_retained = FALSE);
    int li1NurbsCurve(XglNurbsCurveData*, 
		      void* gcache,
                      Xgl_boolean sw_override = FALSE,
                      Xgl_boolean do_retained = FALSE);
    int li1NurbsSurf(XglNurbsSurfData*, 
		     void* gcache,
                     Xgl_boolean sw_override = FALSE,
                     Xgl_boolean do_retained = FALSE);
    int li1Polygon(XglPrimData*, 
                   Xgl_boolean sw_override = FALSE,
                   Xgl_boolean do_retained = FALSE);
    int li1QuadrilateralMesh(Xgl_usgn32, Xgl_usgn32, XglPrimData*,
                             Xgl_boolean sw_override = FALSE,
                             Xgl_boolean do_retained = FALSE);
    int li1StrokeText(void*, Xgl_pt_f3d*, Xgl_pt_f3d*,
                      Xgl_boolean sw_override = FALSE,
                      Xgl_boolean do_retained = FALSE);
    int li1TriangleList(XglPrimData*, 
                        Xgl_boolean sw_override = FALSE,
                        Xgl_boolean do_retained = FALSE);
    int li1TriangleStrip(XglPrimData*, 
                         Xgl_boolean sw_override = FALSE,
                         Xgl_boolean do_retained = FALSE);

    //    Flush/Post operation 
    int li1Flush(Xgl_usgn32, 
                 Xgl_boolean sw_override = FALSE,
                 Xgl_boolean do_retained = FALSE);
    int li1PickBufferFlush(Xgl_boolean sw_override = FALSE,
                           Xgl_boolean do_retained = FALSE);

    // ********** LI2 ********** //

    int li2GeneralPolygon(XglPrimData*, 
                          Xgl_boolean sw_override = FALSE,
                          Xgl_boolean do_retained = FALSE);
    int li2MultiPolyline(XglPrimData*, 
                         Xgl_boolean sw_override = FALSE,
                         Xgl_boolean do_retained = FALSE);
    int li2MultiDot(XglPrimData*, 
                    Xgl_boolean sw_override = FALSE,
                    Xgl_boolean do_retained = FALSE);
    int li2MultiSimplePolygon(XglPrimData*, 
                              Xgl_boolean sw_override = FALSE,
                              Xgl_boolean do_retained = FALSE);
    int li2TriangleStrip(XglPrimData*, 
                         Xgl_boolean sw_override = FALSE,
                         Xgl_boolean do_retained = FALSE);
    int li2TriangleList(XglPrimData*, 
                        Xgl_boolean sw_override = FALSE,
                        Xgl_boolean do_retained = FALSE);

    // LI-3 Primitives
    // These functions go thru the interface manager before calling
    // the Device Pipeline. Since there is no software version of these
    // function, there no sw_override parameter.
    // For more info about LI-3 see the file "xgli/Li3Structs3d.h"

    void        li3CopyFromDpBuffer(const Xgl_bounds_i2d*,
                                    const Xgl_pt_i2d*,
                                    Xgl_buffer_sel,
                                    XglPixRectMem*,
                                    Xgl_boolean  = FALSE);

    void        li3CopyToDpBuffer(const Xgl_bounds_i2d*,
                                  const Xgl_pt_i2d*,
                                  Xgl_buffer_sel,
                                  const XglPixRectMem*,
                                  Xgl_boolean  = FALSE);

    void	li3MultiDot(const XglPrimData* 	pd,
			    const Xgl_color*   	color,
			    Xgl_boolean*	picked,
                            Xgl_boolean         do_retained = FALSE);
    
    Xgl_usgn32	li3Vector(const Xgli_vector_3d*	vector,
			  const Xgl_color*	color,
			  Xgl_boolean*		picked,
                          Xgl_boolean           do_retained = FALSE);

    void	li3MultiSpan(const Xgli_span_list_3d* span_list,
			     const Xgl_color*	      color,
			     Xgl_boolean*	      picked,
                             Xgl_boolean              do_retained = FALSE);
    
    const Xgli_dot_control_3d&		li3GetDotControl() const;
    const Xgli_vector_control_3d&	li3GetVectorControl() const;
    const Xgli_span_control_3d&		li3GetSpanControl() const;
    void        li3SetDotControl(const Xgli_dot_control_3d&);
    void        li3SetVectorControl(const Xgli_vector_control_3d&);
    void        li3SetSpanControl(const Xgli_span_control_3d&); 
    void        li3SyncControl(XglItfMgr3d* base_mgr) {
                    li3SetDotControl(base_mgr->li3GetDotControl());
                    li3SetVectorControl(base_mgr->li3GetVectorControl());
                    li3SetSpanControl(base_mgr->li3GetSpanControl());
                }

    
  //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

    // Cached information for managing global update flag
    Xgli_layer_prim getLastPrimRendered(XglPipeCtx3d*) const;
#endif

#ifdef XGL_CORE
    XglItfMgr3d* getShadowItfMgr() { return shadowItfMgr; }
    void         setShadowItfMgr(XglItfMgr3d* itf_mgr) 
                                   { shadowItfMgr = itf_mgr; }
    void         switchDevice(XglItfMgr3d* itf_mgr) 
                                   { swp->setItfMgr(itf_mgr); } 
#endif

private:

    XglItfMgr3d(XglDevice*, XglContext3d*, XglDpCtx3d*);
    virtual    ~XglItfMgr3d();

#ifdef XGL_CORE
  //
  // Internal Functions
  //
    void initGlobalUdTableFlag() {
                 dpUdTable->setUpdateTableChanged(FALSE);
                 swpUdTable->setUpdateTableChanged(FALSE);
             }
    void	invalidateSwpPrevPrim() {
			swpPrevPrim = XGLI_3D_LI_NONE;
		    }
    void	invalidateDpPrevPrim() {
			dpPrevPrim = XGLI_3D_LI_NONE;
		    }


#endif   
  //
  // Interface Objects and Internal Data
  //
    XglContext3d*                     ctx;
    XglDpCtx3d*                       dp;
    XglSwpCtx3d*                      swp;
    XglItfMgr3d*                      shadowItfMgr;

    // Since interface manager does all the marking
    // it is faster to keep a pointer to the tables
    XglUpdateTable3d*                 ctxUdTable;
    XglUpdateTable3d*                 dpUdTable;
    XglUpdateTable3d*                 swpUdTable;
    XglLinePattern*                   cachedLinePattern;
    XglViewGrp3dItf*                  dpViewGrpItf;
    XglViewGrp3dItf*                  swpViewGrpItf;

    // Cached data for primitives
    XglStrokeGroup::Xgli_stroke_ids   lastStrokeId;
    Xgl_usgn32                        backSurfVerNum;
    Xgl_usgn32                        dcueVerNum;
    Xgl_usgn32                        edgeVerNum;
    Xgl_usgn32                        frontSurfVerNum;
    Xgl_usgn32                        generalSurfVerNum;
    Xgl_usgn32                        generalVerNum;
    Xgl_usgn32                        pickVerNum;
    Xgl_usgn32                        strokeVerNum;
    Xgl_usgn32                        textVerNum;
    Xgl_usgn32                        markerVerNum;
    Xgl_usgn32                        curvesVerNum;
    Xgl_usgn32                        nurbsCurveVerNum;
    Xgl_usgn32                        nurbsSurfVerNum;
    Xgl_usgn32                        rasterVerNum;
    Xgl_usgn32                        atextVerNum;
    Xgl_usgn32                        arcVerNum;

    Xgli_layer_prim                   dpPrevPrim;
    Xgli_layer_prim                   swpPrevPrim;
        // ...
};


#endif  /* _XGLI_ITFMGR3D_H */
