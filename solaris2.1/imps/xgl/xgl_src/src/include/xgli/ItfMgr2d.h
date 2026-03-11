/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_ITFMGR2D_H
#define _XGLI_ITFMGR2D_H

#pragma ident	"@(#)ItfMgr2d.h 1.28	92/10/23 SMI"

#include "xgli/InterfaceMgr.h"
#include "xgli/NurbsData.h"
#include "xgli/UpdateTable.h"
#include "xgli/StrokeGroup.h"
#include "xgli/Li3Structs2d.h"

#ifdef XGL_CORE
#include "xgli/SwpCtx2d.h"
#else
class XglSwpCtx2d;
#endif

class XglConicData2d;
class XglDotList2d;
class XglDpCtx2d;
class XglLinePattern;
class XglNurbsCurveData;
class XglPrimData;
class XglRectData2d;
class XglSpanList2d;
class XglViewGrp2dItf;
class XglContext2d;
class XglRaster;
class XglPixRectMem;

enum Xgli_layer_prim_2d {
    XGLI_2D_LI_NONE,
    XGLI_2D_LI1_CONTEXT_NEW_FRAME,
    XGLI_2D_LI1_COPY_BUFFER,
    XGLI_2D_LI1_GET_PIXEL,
    XGLI_2D_LI1_IMAGE,
    XGLI_2D_LI1_SET_MULTI_PIXEL,
    XGLI_2D_LI1_SET_PIXEL,
    XGLI_2D_LI1_SET_PIXEL_ROW,
    XGLI_2D_LI1_ANNOTATION_TEXT,
    XGLI_2D_LI1_MULTI_ARC,
    XGLI_2D_LI1_MULTI_CIRCLE,
    XGLI_2D_LI1_MULTI_ELLIPTICAL_ARC,
    XGLI_2D_LI1_MULTI_RECTANGLE,
    XGLI_2D_LI1_MULTIMARKER,
    XGLI_2D_LI1_MULTI_POLYLINE,
    XGLI_2D_LI1_MULTI_SIMPLE_POLYGON,
    XGLI_2D_LI1_NURBS_CURVE,
    XGLI_2D_LI1_POLYGON,
    XGLI_2D_LI1_STROKE_TEXT,
    XGLI_2D_LI1_FLUSH,
    XGLI_2D_LI1_PICK_BUFFER_FLUSH,
    XGLI_2D_LI2_GENERAL_POLYGON,
    XGLI_2D_LI2_MULTI_POLYLINE,
    XGLI_2D_LI2_MULTI_DOT,
    XGLI_2D_LI2_MULTI_RECT,
    XGLI_2D_LI2_MULTI_SIMPLE_POLYGON,
    XGLI_2D_LI2_MULTI_CIRCLE,
    XGLI_2D_LI2_MULTI_ARC,
    XGLI_2D_LI2_MULTI_ELLIPSE,
    XGLI_2D_LI2_MULTI_ELLIPTICAL_ARC,
    XGLI_2D_LI3_COPY_FROM_DP_BUFFER,
    XGLI_2D_LI3_COPY_TO_DP_BUFFER,
    XGLI_2D_LI3_MULTI_DOT,
    XGLI_2D_LI3_VECTOR,
    XGLI_2D_LI3_MULTI_SPAN
};

class XglItfMgr2d : public XglInterfaceMgr {

//the wrapper functions below are friends to support shortcutting
friend void xgl_multipolyline(Xgl_ctx, Xgl_bbox*, Xgl_usgn32, Xgl_pt_list*);
friend void xgl_multi_simple_polygon(Xgl_ctx, Xgl_facet_flags, Xgl_facet_list*,
    Xgl_bbox*, Xgl_usgn32, Xgl_pt_list*);
friend void xgl_multimarker(Xgl_ctx, Xgl_pt_list*);
friend void xgl_triangle_strip(Xgl_ctx, Xgl_facet_list*, Xgl_pt_list*);

  // TODO: Should the return type be void instead!! 
#ifdef XGL_CORE
    friend XglContext2d;
    friend XglDevice;
#endif

public:
  //
  // LI-1,2,3 Primitives Entry Points
  //

    // ********** LI1 ********** //

    // Raster operations
    int li1NewFrame(Xgl_boolean sw_override = FALSE,
                    Xgl_boolean do_retained = FALSE);
    int li1CopyBuffer(Xgl_bounds_i2d*, Xgl_pt_i2d*, XglRaster*,
                      Xgl_boolean sw_override = FALSE,
                      Xgl_boolean do_retained = FALSE);
    int li1GetPixel(Xgl_pt_i2d*, Xgl_color*, Xgl_boolean*,
                    Xgl_boolean sw_override = FALSE,
                    Xgl_boolean do_retained = FALSE);
    int li1Image(Xgl_pt_f2d*, Xgl_bounds_i2d*, XglRaster*,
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
 
    // Primitives
    int li1AnnotationText(void*, Xgl_pt_f2d*, Xgl_pt_f2d*,
                          Xgl_boolean sw_override = FALSE,
                          Xgl_boolean do_retained = FALSE);
    int li1MultiArc(XglConicData2d*, 
                    Xgl_boolean sw_override = FALSE,
                    Xgl_boolean do_retained = FALSE);
    int li1MultiCircle(XglConicData2d*, 
                       Xgl_boolean sw_override = FALSE,
                       Xgl_boolean do_retained = FALSE);
    int li1MultiMarker(XglPrimData*, 
                       Xgl_boolean sw_override = FALSE,
                       Xgl_boolean do_retained = FALSE);
    int li1MultiPolyline(XglPrimData*, 
                         Xgl_boolean sw_override = FALSE,
                         Xgl_boolean do_retained = FALSE);
    int li1MultiRectangle(XglRectData2d*, 
                          Xgl_boolean sw_override = FALSE,
                          Xgl_boolean do_retained = FALSE);
    int li1MultiSimplePolygon(XglPrimData*, 
                              Xgl_boolean sw_override = FALSE,
                              Xgl_boolean do_retained = FALSE);
    int li1NurbsCurve(XglNurbsCurveData*, 
		      void* gcache,
                      Xgl_boolean sw_override = FALSE,
                      Xgl_boolean do_retained = FALSE);
    int li1Polygon(XglPrimData*, 
                   Xgl_boolean sw_override = FALSE,
                   Xgl_boolean do_retained = FALSE);
    int li1StrokeText(void*, Xgl_pt_f2d*, Xgl_pt_f3d*,
                      Xgl_boolean sw_override = FALSE,
                      Xgl_boolean do_retained = FALSE);
 
    //    Flush/Post operation 
    int li1Flush(Xgl_usgn32, 
                 Xgl_boolean sw_override = FALSE,
                 Xgl_boolean do_retained = FALSE);
    int li1PickBufferFlush(Xgl_boolean sw_override = FALSE,
                           Xgl_boolean do_retained = FALSE); 

    // ********** LI2 ********** //

    int li2MultiSimplePolygon(XglPrimData*, 
                              Xgl_boolean sw_override = FALSE,
                              Xgl_boolean do_retained = FALSE);
    int li2GeneralPolygon(XglPrimData*, 
                          Xgl_boolean sw_override = FALSE,
                          Xgl_boolean do_retained = FALSE);
    int li2MultiPolyline(XglPrimData*, 
                         Xgl_boolean sw_override = FALSE,
                         Xgl_boolean do_retained = FALSE);
    int li2MultiDot(XglPrimData*, 
                    Xgl_boolean sw_override = FALSE,
                    Xgl_boolean do_retained = FALSE);
    int li2MultiRect(XglRectData2d*, 
                     Xgl_boolean sw_override = FALSE,
                     Xgl_boolean do_retained = FALSE);
    int li2MultiEllipse(XglConicData2d*, 
                        Xgl_boolean sw_override = FALSE,
                        Xgl_boolean do_retained = FALSE);
    int li2MultiEllipticalArc(XglConicData2d*, 
                              Xgl_boolean sw_override = FALSE,
                              Xgl_boolean do_retained = FALSE);

    // LI-3 Primitives
    // These functions go thru the interface manager before calling
    // the Device Pipeline. Since there is no software version of these
    // function, there no sw_override parameter.
    // For more info about LI-3 see the file "xgli/Li3Structs2d.h"
    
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

    void 	li3MultiDot(const XglPrimData* 	pd,
			    const Xgl_color*   	color,
                            Xgl_boolean         do_retained = FALSE);
    
    Xgl_usgn32	li3Vector(const Xgli_vector_2d*	vector,
			  const Xgl_color*	color,
                          Xgl_boolean           do_retained = FALSE);
    
    void	li3MultiSpan(const Xgli_span_list_2d* span_list,
			     const Xgl_color* 	      color,
                             Xgl_boolean              do_retained = FALSE);

    // LI3 control functions
    const Xgli_vector_control_2d& li3GetVectorControl() const;
    const Xgli_span_control_2d&   li3GetSpanControl() const;
    void	li3SetVectorControl(const Xgli_vector_control_2d&);
    void       	li3SetSpanControl(const Xgli_span_control_2d&);

    void        li3SyncControl(XglItfMgr2d* base_mgr) {
                        li3SetVectorControl(base_mgr->li3GetVectorControl());
                        li3SetSpanControl(base_mgr->li3GetSpanControl());
                    }

    
    // Cached information for managing global update flag
    Xgli_layer_prim_2d getLastPrimRendered(XglPipeCtx2d*) const;

#ifdef XGL_CORE
    XglItfMgr2d* getShadowItfMgr() { return shadowItfMgr; }
    void         setShadowItfMgr(XglItfMgr2d* itf_mgr) 
                                   { shadowItfMgr = itf_mgr; }
    void         switchDevice(XglItfMgr2d* itf_mgr)
                               	   { swp->setItfMgr(itf_mgr); }
#endif

private:

    XglItfMgr2d(XglDevice*, XglContext2d*, XglDpCtx2d*); 
    virtual    ~XglItfMgr2d();

#ifdef XGL_CORE
    //
    // Internal Functions
    //
    void        initGlobalUdTableFlag() {
                        dpUdTable->setUpdateTableChanged(FALSE);
                        swpUdTable->setUpdateTableChanged(FALSE);
                    }
    void	invalidateSwpPrevPrim() {
			swpPrevPrim = XGLI_2D_LI_NONE;
		    }
    void	invalidateDpPrevPrim() {
			dpPrevPrim = XGLI_2D_LI_NONE;
		    }
#endif
  //
  // Interface Objects and Internal Data
  //
    XglContext2d*                     ctx;
    XglDpCtx2d*                       dp;
    XglSwpCtx2d*                      swp;
    XglItfMgr2d*                      shadowItfMgr;
 
    // Since interface manager does all the marking
    // it is faster to keep a pointer to the tables
    XglUpdateTable*                   ctxUdTable;
    XglUpdateTable*                   dpUdTable;
    XglUpdateTable*                   swpUdTable;
    XglLinePattern*                   cachedLinePattern;
    XglViewGrp2dItf*                  dpViewGrpItf;
    XglViewGrp2dItf*                  swpViewGrpItf;

    // Cached data for primitives
    XglStrokeGroup::Xgli_stroke_ids   lastStrokeId;
    Xgl_usgn32                        edgeVerNum;
    Xgl_usgn32                        generalVerNum;
    Xgl_usgn32                        frontSurfVerNum;
    Xgl_usgn32                        generalSurfVerNum;
    Xgl_usgn32                        pickVerNum;
    Xgl_usgn32                        strokeVerNum;
    Xgl_usgn32                        textVerNum;
    Xgl_usgn32                        markerVerNum;
    Xgl_usgn32                        curvesVerNum;
    Xgl_usgn32                        nurbsCurveVerNum;
    Xgl_usgn32                        rasterVerNum;
    Xgl_usgn32                        atextVerNum;
    Xgl_usgn32                        arcVerNum;

    Xgli_layer_prim_2d                dpPrevPrim;
    Xgli_layer_prim_2d                swpPrevPrim;
};


#endif  /* _XGLI_ITFMGR2D_H */
