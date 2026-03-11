/*
 * Copyright(c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_CONTEXT3D_H
#define _XGLI_CONTEXT3D_H

#pragma ident	"@(#)Context3d.h	1.71	92/10/23 SMI"

//
// The class XglContext3d holds the device
// independent elements -attributes and operators-
// of an XGL 3d context. This includes the XGL context
// device independent elements found in the parent class
// XglContext as well as the 3d specific additions such
// as the depth-cue color "depthCueColor"; included also
// are the dimension dependent context elements such as 
// the DC viewport "dcViewport". This class instantiates
// a XglUpdateTable3d object where changes in its state
// are recorded and pipelines are notified of the changes
// during rendering time. This class records only 3D
// specifics attributes, while its parent XglContext
// records the attributes common to 2D and 3D
//

#include "xgli/Context.h"
#ifdef XGL_CORE
#include "xgli/ItfMgr3d.h"
#else
class XglItfMgr3d;
#endif

class XglDevice;
class XglLight;
class XglSwpCtx3d;
class XglRaster;
class XglSysState;
class XglUpdateTable3d;
class XglStrokeGroup3d;
class XglViewCache3d;
class XglDataMap;
class XglViewGrp3dItf;


//
// 3D Surface Attributes - used to facilitate manipulation of 3D attributes
//	by loadable pipelines.  See Context.h for generic surface attributes
//

struct Xgli_surf_face_attr_3d {
    Xgl_surf_illumination         illumination;
    Xgl_light_enable_component    light_component;
    Xgl_light_enable_type         light_type;
    float                         ambient;
    float                         diffuse;
    float                         specular;
    Xgl_color                     specular_color;
    float                         specular_power;
    float                         transp;
    Xgl_usgn32                    data_map_num;
    XglDataMap**                  data_map_obj;
    Xgl_boolean*                  data_map_switches;
};

//
// Wrapper for the above structure.  This permits one pointer to be passed
//	to the renderers describing all of the surface attributes.
//

struct Xgli_surf_attr_3d {
    Xgli_surf_face_attr*	  surf_attrs;
    Xgli_surf_face_attr_3d*	  illum_attrs;
    Xgl_boolean			  front;
};


class XglContext3d : public XglContext {

    // XglSysState is a friend because it should be the only
    // creator of a 3D context.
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
    const Xgl_bounds_d3d&       getDcViewport();
    const Xgl_bounds_d3d&       getPickAperture() const;
    const Xgl_bounds_d3d&       getVdcWindow() const;
    const Xgl_bounds_d3d&       getViewClipBounds() const;

    // 3D Context specific attributes
    Xgl_blend_draw_mode         getBlendDrawMode() const;
    Xgl_boolean                 getBlendFreezeZBuffer() const;
    const Xgl_color&     	getDepthCueColor() const;
    Xgl_boolean          	getDepthCueInterp() const;
    Xgl_depth_cue_mode   	getDepthCueMode() const;
    void  		 	getDepthCueRefPlanes(double[]) const;
    void 		 	getDepthCueScaleFactors(float[]) const;
    Xgl_hlhsr_data 	 	getHlhsrData() const;
    Xgl_hlhsr_mode 	 	getHlhsrMode() const;
    Xgl_buffer_sel              getAccumOpDest() const;
    const Xgl_pt_d2d&           getJitterOffset() const;

    // Note: double definition of getLights(). 1st is for API
    //       2nd for dp. We might want to get rid of 1st later.
    void 		 	getLights(XglLight*[]) const;
    const XglLight* const*      getLights() const;
    Xgl_usgn32 		 	getLightNum() const;
    // Note: double definition of getLightSwitches(). 1st is for API
    //       2nd for dp. We might want to get rid of 1st later.
    void 		 	getLightSwitches(Xgl_boolean[]) const;
    const Xgl_boolean*          getLightSwitches() const;
    Xgl_boolean 	 	getLineColorInterp() const;

    // Note: double definition of getModelClipPlanes(). 1st is for API
    //       2nd for dp. We might want to get rid of 1st later.
    void 		 	getModelClipPlanes(Xgl_plane[]) const;
    const Xgl_plane*            getModelClipPlanes() const;
    Xgl_usgn32 		 	getModelClipPlaneNum() const;

    XglTransform* 	 	getNormalTrans() const;
 
#ifdef XGL_INTERNAL
    // allow pipelines to get surface attrbutes as a group
    const Xgli_surf_face_attr_3d* const getSurfFrontFaceAttr3d() const;
    const Xgli_surf_face_attr* const getSurfBackFaceAttr() const;
    const Xgli_surf_face_attr_3d* const getSurfBackFaceAttr3d() const;
    const Xgli_surf_attr_3d* const      getSurfFrontAttr3d() const;
    const Xgli_surf_attr_3d* const      getSurfBackAttr3d() const;
#endif
    const Xgl_color& 	 	getSurfBackColor() const;
    Xgl_surf_color_sel 	 	getSurfBackColorSelector() const;
    Xgl_surf_fill_style  	getSurfBackFillStyle() const;
    XglRasterMem* 	 	getSurfBackFpat() const; 
    const Xgl_pt_i2d& 		getSurfBackFpatPosition() const;
    Xgl_boolean 	 	getSurfDcOffset() const; 
    Xgl_surf_cull_mode 	 	getSurfFaceCull() const; 
    Xgl_boolean 	 	getSurfFaceDistinguish() const; 
    float 		 	getSurfBackAmbient() const; 
    float 		 	getSurfFrontAmbient() const; 
    void                        getSurfBackDataMap(XglDataMap*[]) const;
    void                        getSurfFrontDataMap(XglDataMap*[]) const;
    Xgl_usgn32                  getSurfBackDataMapNum() const;
    Xgl_usgn32                  getSurfFrontDataMapNum() const;
    void                        getSurfFrontDataMapSwitches(Xgl_boolean[])const;
    void                        getSurfBackDataMapSwitches(Xgl_boolean[])const;
    float 		 	getSurfBackDiffuse() const;
    float 		 	getSurfFrontDiffuse() const;
    Xgl_surf_illumination 	getSurfBackIllumination() const;
    Xgl_surf_illumination 	getSurfFrontIllumination() const;
    Xgl_light_enable_component 	getSurfBackLightComponent() const;
    Xgl_light_enable_component 	getSurfFrontLightComponent() const;
    Xgl_light_enable_type 	getSurfBackLightType() const;
    Xgl_light_enable_type 	getSurfFrontLightType() const;
    float 			getSurfBackSpecular() const; 
    float 			getSurfFrontSpecular() const; 
    const Xgl_color& 		getSurfBackSpecularColor() const;
    const Xgl_color& 		getSurfFrontSpecularColor() const;
    float 			getSurfBackSpecularPower() const; 
    float 			getSurfFrontSpecularPower() const; 
    float                       getSurfBackTransp() const;
    float                       getSurfFrontTransp() const;
    Xgl_geom_normal 		getSurfGeomNormal() const;
    Xgl_boolean 		getSurfNormalFlip() const;
    Xgl_boolean 		getSurfSilhouetteEdgeFlag() const;
    Xgl_blend_eq                getSurfTranspBlendEq() const;
    Xgl_transp_method           getSurfTranspMethod() const;

    Xgl_boolean 		getViewClipPlusWOnly() const; 

    Xgl_z_comp_method           getZBufferCompMethod() const;
    Xgl_usgn32                  getZBufferWriteMask()  const;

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
    void setDcViewport(const Xgl_bounds_d3d&);
    void setPickAperture(const Xgl_bounds_d3d&);
    void setVdcWindow(const Xgl_bounds_d3d&);
    void setViewClipBounds(const Xgl_bounds_d3d&);

    // Attributes applicable to both front and back stroke groups
    void setSurfAaBlendEq(Xgl_blend_eq);
    void setSurfAaFilterWidth(Xgl_usgn32);

    // 3D Context specific attributes
    void setBlendDrawMode(Xgl_blend_draw_mode);
    void setBlendFreezeZBuffer(Xgl_boolean);
    void setDepthCueColor(const Xgl_color&);
    void setDepthCueInterp(Xgl_boolean);
    void setDepthCueMode(Xgl_depth_cue_mode);
    void setDepthCueRefPlanes(const double[]);
    void setDepthCueScaleFactors(const float[]);

    void setHlhsrData(const Xgl_hlhsr_data&);
    void setHlhsrMode(Xgl_hlhsr_mode);

    void setAccumOpDest(Xgl_buffer_sel);

    void setJitterOffset(const Xgl_pt_d2d&);

    void setLights(XglLight* const []);
    void setLightNum(Xgl_usgn32);
    void setLightSwitches(const Xgl_boolean[]);

    void setLineColorInterp(Xgl_boolean);

    void setModelClipPlanes(const Xgl_plane[]);
    void setModelClipPlaneNum(Xgl_usgn32);

    void setSurfBackColor(const Xgl_color&);
    void setSurfBackColorSelector(Xgl_surf_color_sel);
    void setSurfBackFillStyle(Xgl_surf_fill_style);
    void setSurfBackFpat(XglRasterMem*);
    void setSurfBackFpatPosition(const Xgl_pt_i2d&);
    void setSurfDcOffset(Xgl_boolean);
    void setSurfFaceCull(Xgl_surf_cull_mode);
    void setSurfFaceDistinguish(Xgl_boolean);
    void setSurfBackAmbient(float);
    void setSurfFrontAmbient(float);
    void setSurfBackDataMap(XglDataMap* const[]);
    void setSurfFrontDataMap(XglDataMap* const[]);
    void setSurfBackDataMapNum(Xgl_usgn32);
    void setSurfFrontDataMapNum(Xgl_usgn32);
    void setSurfBackDataMapSwitches(const Xgl_boolean[]);
    void setSurfFrontDataMapSwitches(const Xgl_boolean[]);
    void setSurfBackDiffuse(float);
    void setSurfFrontDiffuse(float);
    void setSurfBackIllumination(Xgl_surf_illumination);
    void setSurfFrontIllumination(Xgl_surf_illumination);
    void setSurfBackLightComponent(Xgl_light_enable_component);
    void setSurfFrontLightComponent(Xgl_light_enable_component);
    void setSurfBackLightType(Xgl_light_enable_type);
    void setSurfFrontLightType(Xgl_light_enable_type);
    void setSurfBackSpecular(float);
    void setSurfFrontSpecular(float);
    void setSurfBackSpecularColor(const Xgl_color&);
    void setSurfFrontSpecularColor(const Xgl_color&);
    void setSurfBackSpecularPower(float);
    void setSurfFrontSpecularPower(float);
    void setSurfBackTransp(float);
    void setSurfFrontTransp(float);
    void setSurfGeomNormal(Xgl_geom_normal);
    void setSurfNormalFlip(Xgl_boolean);
    void setSurfSilhouetteEdgeFlag(Xgl_boolean);
    void setSurfTranspBlendEq(Xgl_blend_eq);
    void setSurfTranspMethod(Xgl_transp_method);

    void setViewClipPlusWOnly(Xgl_boolean);

    void setZBufferCompMethod(Xgl_z_comp_method);
    void setZBufferWriteMask(Xgl_usgn32);

    //////////////////////////////////
    // other Operators Entry Points //
    //////////////////////////////////

    void flush(Xgl_usgn32 flush_action);
    void newFrame();
    void pickClear(void);
    void pickGetIdentifier(Xgl_usgn32*, Xgl_pick_info[]);
    void pop(void);
    void push(Xgl_attribute[]);
    void updateModelTrans(Xgl_model_trans_request);
    void checkBbox(Xgl_primitive_type, Xgl_bbox*, Xgl_geom_status*);
    Xgl_cache_display displayGcache(Xgl_gcache, Xgl_boolean, Xgl_boolean);
    
    //
    // Accumulation Operations
    //
    void accumulate(Xgl_bounds_i2d*, Xgl_pt_i2d*, float, float,
                    Xgl_buffer_sel);
    void clearAccumulation(Xgl_color*);


    //
    // Raster Operations
    //
    void copyBuffer(Xgl_bounds_i2d*, Xgl_pt_i2d*,XglRaster*);
    Xgl_boolean getPixel(Xgl_pt_i2d*, Xgl_color*);
    void image(Xgl_pt_f3d*, Xgl_bounds_i2d*, XglRaster*);
    void setMultiPixel(Xgl_usgn32, Xgl_pt_i2d*, Xgl_color*);
    void setPixel(Xgl_pt_i2d*, Xgl_color*);
    void setPixelRow(Xgl_usgn32 stcol, Xgl_usgn32 row,
                     Xgl_usgn32 count, Xgl_color*);

    //
    // Rendering primitives
    //
    void annotationText(void*, Xgl_pt_f3d*, Xgl_pt_f3d*);
    void multiArc(Xgl_arc_list*);
    void multiCircle(Xgl_circle_list*);
    void multiEllipticalArc(Xgl_ell_list*);
    void multiMarker(Xgl_pt_list*);
    void multiPolyline(Xgl_bbox*, Xgl_usgn32, Xgl_pt_list[]);
    void multiRectangle(Xgl_rect_list*);
    void multiSimplePolygon(Xgl_facet_flags, Xgl_facet_list*, Xgl_bbox*, 
                            Xgl_usgn32, Xgl_pt_list[]);
    void nurbsCurve(Xgl_nurbs_curve*, Xgl_bounds_f1d*, 
                    Xgl_curve_color_spline*);
    void nurbsSurf(Xgl_nurbs_surf*, Xgl_trim_loop_list*, 
                   Xgl_nurbs_surf_simple_geom*, Xgl_surf_color_spline*,
                   Xgl_surf_data_spline_list*);
    void polygon(Xgl_facet_type, Xgl_facet*, Xgl_bbox*, Xgl_usgn32, 
                 Xgl_pt_list[]);
    void quadrilateralMesh(Xgl_usgn32, Xgl_usgn32, Xgl_facet_list*, 
                           Xgl_pt_list*);
    void strokeText(void* str, Xgl_pt_f3d*, Xgl_pt_f3d*);
    void strokeTextExtent(void*, Xgl_bounds_f2d*, Xgl_pt_f2d*);
    void triangleStrip(Xgl_facet_list*, Xgl_pt_list*);
    void triangleList(Xgl_facet_list*, Xgl_pt_list*, Xgl_tlist_flags);

#ifdef XGL_INTERNAL

  ////////////////////////
  // Internal Functions //
  ////////////////////////

    const XglStrokeGroup3d*  getCurrentStroke() const;
    XglItfMgr3d*             getItfMgr() const;
    XglSwpCtx3d*             getSwp() const;
    void                     assignCurStrokeAsLine();
    void                     assignCurStrokeAsText();
    void                     assignCurStrokeAsEdge();
    void                     assignCurStrokeAsMarker();
    void                     assignCurStrokeAsSurfFront();
    void                     assignCurStrokeAsSurfBack();
    XglViewCache3d*          getViewCache() const;
    XglViewGrp3dItf*	     getViewGrp() const;
#endif XGL_INTERNAL

#ifdef XGL_CORE

    XglUpdateTable3d*        getUpdateTable() const;
    XglStrokeGroup3d*        getContextStroke() const;

    // Not using do_retained to pass the action
    // because recurrsive functions cannot be inlined
    void                    initItfMgrUdTableFlag() {
                                    itfMgr->initGlobalUdTableFlag();
                                    if (itfMgr->getShadowItfMgr())
                                        itfMgr->getShadowItfMgr()->initGlobalUdTableFlag();
                                }


#endif XGL_CORE

    // This function handles any incoming message from the 3d Context
    // specific attributes which are objects:
    //    lights, normal transform and surface back pattern.
    // It then forwards it to the Context.
    virtual void 	     receive(XglObject* obj, const XglMsg& msg);

private:
    // The creation of a 3d Context can be done only by the
    // friend XglSysState
    XglContext3d(XglSysState*);

    // The destruction can be done only by the object itself
    //     see XglObject::destroy()
    virtual ~XglContext3d();

  //
  // Attributes
  //
    // Context Attributes which are dimension dependent
    Xgl_bounds_d3d                dcViewport;
    Xgl_bounds_d3d                pickAperture;
    Xgl_bounds_d3d                vdcWindow;
    Xgl_bounds_d3d                viewClipBounds;

    // 3D Context specific attributes
    Xgl_blend_draw_mode           blendDrawMode;
    Xgl_boolean                   blendFreezeZBuffer;
    Xgl_color                     depthCueColor;
    Xgl_boolean                   depthCueInterp;
    Xgl_depth_cue_mode            depthCueMode;
    float                         depthCueRefPlanes[2];
    float                         depthCueScaleFactors[2];
    Xgl_hlhsr_data                hlhsrData;
    Xgl_hlhsr_mode                hlhsrMode;
    Xgl_buffer_sel                accumOpDest;
    Xgl_pt_d2d                    jitterOffset;
    XglLight**                    lights;
    Xgl_usgn32                    lightNum;
    Xgl_boolean*                  lightSwitches;
    Xgl_boolean                   lineColorInterp;
    Xgl_plane*                    modelClipPlanes;
    Xgl_usgn32                    modelClipPlaneNum;
    Xgli_surf_face_attr           surfBackFaceAttr;
    Xgl_boolean                   surfDcOffset;
    Xgl_surf_cull_mode            surfFaceCull;
    Xgl_boolean                   surfFaceDistinguish;
    Xgli_surf_face_attr_3d        surfFrontFaceAttr3d;
    Xgli_surf_face_attr_3d        surfBackFaceAttr3d;
    Xgl_geom_normal               surfGeomNormal;
    Xgl_boolean                   surfNormalFlip;
    Xgl_boolean                   surfSilhouetteEdgeFlag;
    Xgl_blend_eq                  surfTranspBlendEq;
    Xgl_transp_method             surfTranspMethod;
    Xgl_boolean                   viewClipPlusWOnly;
    Xgl_z_comp_method             zBufferCompMethod;
    Xgl_usgn32                    zBufferWriteMask;

  //
  // Cached data
  //
    XglStrokeGroup3d*   	  currentStroke;
    Xgli_surf_attr_3d		  surfFrontAttr;
    Xgli_surf_attr_3d		  surfBackAttr;
    XglStrokeGroup3d*             surfBackStrokeGroup;

    // List of Default objects created by this 3D context
    // that will get destroyed during context destruction
    // (includes lights and front and back data maps)

    // Note: this is stolen from SysState.h (simplified) and could be
    //       unified ... if we had time and energy!
    class XglObjectList {
        friend XglContext3d;
    private:
        XglObject* object;
        XglObjectList* next;
    };

    XglObjectList*    defaultObjects;


  //
  // Interface Objects
  // 
    XglItfMgr3d*   		  itfMgr;
    XglSwpCtx3d*  		  swp;
    // This viewGrp is for use by the Gcache code and other non-pipeline code
    // that needs derived data.
    XglViewGrp3dItf*		  viewGrp;
};


#include "xgli/Context3dInline.h"

#endif  /* _XGLI_CONTEXT3D_H */
