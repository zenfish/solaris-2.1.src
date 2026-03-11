/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */
 
#ifndef _XGLI_CONTEXT2D_H
#define _XGLI_CONTEXT2D_H
 
#pragma ident	"@(#)Context2d.h 1.31	92/10/23 SMI"

//
// The class XglContext2d holds the device
// independent elements -attributes and operators-
// of an XGL 2d context. This includes the XGL context
// device independent elements found in the parent class
// XglContext as well as the  dimension dependent context
// elements such as the DC viewport "dcViewport". This class
// instantiates a XglUpdateTable object where changes in its
// state are recorded and pipelines are notified of the changes
// during rendering time.
//

#include "xgli/Context.h"

#ifdef XGL_CORE
#include "xgli/ItfMgr2d.h"
#else
class XglItfMgr2d;
#endif

class XglSwpCtx2d;
class XglRaster;
class XglUpdateTable;
class XglViewCache2d;
class XglViewGrp2dItf;


class XglContext2d : public XglContext {

    // XglSysState is a friend because it should be the only
    // creator of a 2D context.
    friend XglSysState;

//the wrapper functions below are friends to support shortcutting
friend void xgl_multipolyline(Xgl_ctx, Xgl_bbox*, Xgl_usgn32, Xgl_pt_list*);
friend void xgl_multi_simple_polygon(Xgl_ctx, Xgl_facet_flags, Xgl_facet_list*,
    Xgl_bbox*, Xgl_usgn32, Xgl_pt_list*);
friend void xgl_multimarker(Xgl_ctx, Xgl_pt_list*);
friend void xgl_triangle_strip(Xgl_ctx, Xgl_facet_list*, Xgl_pt_list*);

public:

  ////////////////////////////////////
  // External Functions: Map to API //
  ////////////////////////////////////

    /////////////////////
    // Get() functions //
    /////////////////////

    // Context Attributes which are dimension dependent
    const Xgl_bounds_d2d&       getDcViewport();
    const Xgl_bounds_d2d&       getPickAperture() const;
    const Xgl_bounds_d2d&       getVdcWindow() const;
    const Xgl_bounds_d2d&       getViewClipBounds() const;

    /////////////////////
    // Set() functions //
    /////////////////////

    // Context Attributes which set() processing is dimension dependent
    void setDeferralMode(Xgl_deferral_mode);
    void setDevice(XglDevice*);
    void setModelTransStackSize(Xgl_usgn32);
    void setPickBufferSize(Xgl_usgn32);
    void setVdcMap(Xgl_vdc_map);
    void setVdcOrientation(Xgl_vdc_orientation);

    // Context Attributes which are dimension dependent
    void setPickAperture(const Xgl_bounds_d2d&);
    void setVdcWindow(const Xgl_bounds_d2d&);
    void setDcViewport(const Xgl_bounds_d2d&);
    void setViewClipBounds(const Xgl_bounds_d2d&);



    // Attributes applicable to front stroke group
    void setSurfAaBlendEq(Xgl_blend_eq);
    void setSurfAaFilterWidth(Xgl_usgn32);

    //////////////////////////////////
    // other Operators Entry Points //
    //////////////////////////////////
 
    void flush(Xgl_usgn32 flush_action);
    void newFrame();
    void pickClear();
    void pickGetIdentifier(Xgl_usgn32*, Xgl_pick_info[]);
    void pop(void);
    void push(Xgl_attribute[]);
    void updateModelTrans(Xgl_model_trans_request);
    void checkBbox(Xgl_primitive_type, Xgl_bbox*, Xgl_geom_status*);
    Xgl_cache_display displayGcache(Xgl_gcache, Xgl_boolean, Xgl_boolean);
    
    //
    // Raster Operations
    //
    Xgl_boolean getPixel(Xgl_pt_i2d*, Xgl_color*);
    void copyBuffer(Xgl_bounds_i2d*, Xgl_pt_i2d*,XglRaster*);
    void image(Xgl_pt_f2d*, Xgl_bounds_i2d*, XglRaster*);
    void setMultiPixel(Xgl_usgn32, Xgl_pt_i2d*, Xgl_color*);
    void setPixel(Xgl_pt_i2d*, Xgl_color*);
    void setPixelRow(Xgl_usgn32 stcol, Xgl_usgn32 row,
                     Xgl_usgn32 count, Xgl_color*);

    //
    // Rendering primitives
    //
    void annotationText(void*, Xgl_pt_f2d*, Xgl_pt_f2d*);
    void multiArc(Xgl_arc_list*);
    void multiCircle(Xgl_circle_list*);
    // Note: no 2D multiEllipticalArc
    void multiMarker(Xgl_pt_list*);
    void multiPolyline(Xgl_bbox*, Xgl_usgn32, Xgl_pt_list[]);
    void multiRectangle(Xgl_rect_list*);
    void multiSimplePolygon(Xgl_facet_flags, Xgl_facet_list*, Xgl_bbox*, 
                            Xgl_usgn32, Xgl_pt_list[]);
    void nurbsCurve(Xgl_nurbs_curve*, Xgl_bounds_f1d*,
                    Xgl_curve_color_spline*);
    // Note: no 2D nurbsSurf
    void polygon(Xgl_facet_type, Xgl_facet*, Xgl_bbox*, Xgl_usgn32, 
                 Xgl_pt_list[]);
    // TODO : the last (third) arg for strokeText is ignored for 2D!
    void strokeText(void*, Xgl_pt_f2d*, Xgl_pt_f3d*);
    void strokeTextExtent(void*, Xgl_bounds_f2d*, Xgl_pt_f2d*);
    // Note: no 2D triangleStrip

#ifdef XGL_INTERNAL

  ////////////////////////
  // Internal Functions //
  ////////////////////////

    const XglStrokeGroup*   getCurrentStroke() const;
    XglItfMgr2d*            getItfMgr() const;
    XglSwpCtx2d*            getSwp() const;
    void		    assignCurStrokeAsEdge();
    void		    assignCurStrokeAsLine();
    void		    assignCurStrokeAsMarker();
    void		    assignCurStrokeAsSurfFront();
    void		    assignCurStrokeAsText();
    XglViewCache2d*         getViewCache() const;
    XglViewGrp2dItf*        getViewGrp() const;

#endif XGL_INTERNAL

#ifdef XGL_CORE

    XglUpdateTable*         getUpdateTable() const;
    XglStrokeGroup*         getContextStroke() const;

    // Not using do_retained to pass the action 
    // because recurrsive functions cannot be inlined
    void                    initItfMgrUdTableFlag() {
                                    itfMgr->initGlobalUdTableFlag();
                                    if (itfMgr->getShadowItfMgr()) 
                                        itfMgr->getShadowItfMgr()->initGlobalUdTableFlag();
                                } 

#endif XGL_CORE

private:
    // The creation of a 3d Context can be done only by the
    // friend XglSysState
    XglContext2d(XglSysState*);

    // The destruction can be done only by the object itself
    //     see XglObject::destroy()
    virtual ~XglContext2d();

  //
  // Attributes
  //
    // Context Attributes which are dimension dependent
    Xgl_bounds_d2d                dcViewport;
    Xgl_bounds_d2d                pickAperture;
    Xgl_bounds_d2d                vdcWindow;
    Xgl_bounds_d2d                viewClipBounds;

  //
  // Cached data
  //
    XglStrokeGroup*	    currentStroke;

  //
  // Interface Objects
  //
    XglItfMgr2d*   	    itfMgr;
    XglSwpCtx2d*            swp;

    // This viewGrp is for use by the Gcache code and other non-pipeline code
    // that needs derived data.
    XglViewGrp2dItf*        viewGrp;
};


#include "xgli/Context2dInline.h"

#endif  /* _XGLI_CONTEXT2D_H */
