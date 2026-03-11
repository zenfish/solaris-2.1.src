/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_VIEWCACHE3D_H
#define _XGLI_VIEWCACHE3D_H

#pragma ident	"@(#)ViewCache3d.h 1.16     92/10/23 SMI"

#include "xgli/ModelClip.h"
#include "xgli/ViewCache.h"
#include "xgli/ViewGrp3dConfig.h"


class XglContext3d;
class XglLight;
class XglTransform;
class XglViewConcern3d;
class XglViewGrp3dConfig;

/****
 *
 * XglViewCache3d is the class that maintains the 3D view model derived data.
 * It is a leaf node in the class hierarchy.
 *
 * An object of this class stores the cached data required by pipelines.
 * Evaluation of this data is deferred until a pipeline or the application
 * (via the context) requires access.  Pipelines can access this data
 * directly from objects of this class, but they should gain access via an
 * XglViewGrp3dItf object.  A 3D context can access evaluation functions
 * for derived data exposed at the API.
 *
 * XglViewCache3d consists of the cached data, functions for evaluating
 * this data at access time, and some configurational information.
 * Geometry can enter LI1 from a number of coordinate systems besides
 * MC.  For each coordinate system, a XglViewGrp3dConfig object describes 
 * how to access the cached data in the manner appropriate for the coordinate
 * system.  The XglViewGrp3dItf object belonging to a device pipeline is
 * the interface to the cached data.  The interface object applies the
 * configurational information for the current coordinate system of the
 * incoming geometry to access the appropriate cached data.
 *
 ***/
class XglViewCache3d : public XglViewCache {

    // XglContext3d can access the constructor, destructor, and evalWcToMc().
    // XglViewGrp3dItf can access all eval...() and coord sys stack operators.
    // XglViewConcern3d can access setConcern().
    //
    friend	class XglContext3d;
    friend	class XglViewGrp3dItf;
    friend	class XglViewConcern3d;

public:

#ifdef XGL_INTERNAL
    //
    // Functions for getting data items
    //
    const Xgl_bounds_d3d&	getApiVclipBounds();
    const Xgl_bounds_d3d&	getApiVdcWindow();
    const Xgl_bounds_d3d&	getApiDcViewport();

    const Xgl_bounds_d3d&	getVclipBoundsVdc();
    const Xgl_bounds_d3d&	getVclipBoundsCc();
    const Xgl_bounds_d3d&	getVclipBoundsDc();
	  Xgl_clip_planes	getVclipActivity();
    const Xgl_bounds_d3d&	getViewportDc();

	  Xgl_boolean		getApiVclipPlusW();
	  Xgl_depth_cue_mode	getApiDepthCueMode();
	  Xgl_hlhsr_mode	getApiHlhsrMode();
    const Xgl_pt_d2d&		getApiJitterOffset();

	  XglTransform*		getLctoVdc();
	  XglTransform*		getVdcToLc();
	  XglTransform*		getCcToLc();
	  XglTransform*		getLcToDc();
	  XglTransform*		getMcToLc();
	  XglTransform*		getLcToMc();
	  XglTransform*		getLcToCc();

	  XglTransform*		getWcToMc();
	  XglTransform*		getWcToLc();
	  XglTransform*		getLcToIc();
	  XglTransform*		getIcToVdc();
	  XglTransform*		getVdcToWc();
	  XglTransform*		getCcToWc();
	  XglTransform*		getDcToLc();
	  XglTransform*		getDcToWc();
	  XglTransform*		getDcToMc();
	  XglTransform*		getLcToWc();
	  XglTransform*		getCcToMc();

    const XglLight* const *	getApiLights();
    const Xgl_plane*		getApiMclipPlanes();
	  Xgl_surf_cull_mode	getApiFaceCull();
	  Xgl_boolean		getApiFaceDistinguish();
	  Xgl_surf_illumination	getApiFrontIllum();
	  Xgl_surf_illumination	getApiBackIllum();
	  Xgl_boolean		getApiSilhouetteEdge();
	  void			getApiDcuePlanes(double []);

    const XglLight* const *	getLightsMc();
    const XglLight* const *	getLightsLc();
    const Xgl_pt_d3d&		getEyeMc();
    const Xgl_pt_d3d&		getEyeLc();
    const Xgl_pt_d3d&		getEyeVdc();
    const Xgl_pt_d3d&		getEyeCc();
	  Xgl_boolean		getParallelProj();
    const Xgli_plane*		getMclipPlanesMc();
    const Xgli_plane*		getMclipPlanesLc();
    const Xgli_plane*		getMclipPlanesCc();
    const Xgli_plane*		getMclipPlanesDc();
	  void			getDcuePlanesCc(double []);
	  void			getDcuePlanesDc(double []);
	  Xgl_boolean		getViewCanonical();

#endif  // XGL_INTERNAL

private:
    XglViewCache3d(XglContext3d*);
    virtual ~XglViewCache3d();

    //
    // Invalidity state of the individual transforms and structures
    //
    Xgl_usgn32		invalidFlagB;
    Xgl_usgn32		invalidFlagC;

    //
    // Flags for recording which items have changed to inform pipelines later
    //
    Xgl_usgn32		changeFlagB;
    Xgl_usgn32		changeFlagC;

    //
    // Derived data specific to 3D
    //

    //
    // Transforms for points and normals
    //
    XglTransform*	lcToVdc;	// QG
    XglTransform*	vdcToLc;	// (QG)^-1
    XglTransform*	ccToLc;		// (C^-1)((QG)^-1)
    XglTransform*	lcToDc;		// (QG)D
    XglTransform*	mcToLc;		// ME
    XglTransform*	lcToMc;		// (E^-1)N
    XglTransform*	lcToCc;		// (QG)C

    //
    // Transforms for clip planes, lights, and eye
    //
    XglTransform*	wcToMc;		// N = M^-1
    XglTransform*	wcToLc;		// E
    XglTransform*	lcToIc;		// Q
    XglTransform*	icToVdc;	// G
    XglTransform*	vdcToWc;	// ((QG)^-1)(E^-1)
    XglTransform*	ccToWc;		// (C^-1)((QG)^-1)(E^-1)
    XglTransform*	dcToLc;		// (D^-1)((QG)^-1))
    XglTransform*	dcToWc;		// (D^-1)((QG)^-1)(E^-1)
    XglTransform*	dcToMc;		// (D^-1)((QG)^-1)(E^-1)N
    XglTransform*	lcToWc;		// E^-1
    XglTransform*	ccToMc;		// (C^-1)((QG)^-1)(E^-1)N

    //
    // Lights, eyes, clip planes, and such
    //
    Xgl_bounds_d3d	vclipBoundsVdc;
    Xgl_bounds_d3d	vclipBoundsCc;
    Xgl_bounds_d3d	vclipBoundsDc;
    Xgl_clip_planes	vclipActivity;
    Xgl_bounds_d3d	viewportDc;
    Xgl_usgn32		lightNumMc;
    XglLight**		lightsMc;
    Xgl_usgn32		lightNumLc;
    XglLight**		lightsLc;
    Xgl_pt_d3d		eyeMc;
    Xgl_pt_d3d		eyeLc;
    Xgl_pt_d3d		eyeVdc;
    Xgl_pt_d3d		eyeCc;
    Xgl_boolean		parallelProj;
    Xgl_usgn32		mclipPlaneNumMc;
    Xgli_plane*		mclipPlanesMc;
    Xgl_usgn32		mclipPlaneNumLc;
    Xgli_plane*		mclipPlanesLc;
    Xgl_usgn32		mclipPlaneNumCc;
    Xgli_plane*		mclipPlanesCc;
    Xgl_usgn32		mclipPlaneNumDc;
    Xgli_plane*		mclipPlanesDc;
    double		dcuePlanesCc[2];
    double		dcuePlanesDc[2];
    Xgl_boolean		viewCanonical;

    //
    // Internal data
    //

    // Current coordinate system of incoming geometry.  The interface object
    // sets this when the device pipeline checks to see if any cached data
    // of concern has changed.
    //
    Xgli_li1_3d_coord_sys	curCoordSys;

    // Coordinate system stack and index to the top.
    //
    Xgli_li1_3d_coord_sys	coordSysStack[XGLI_COORD_SYS_STACK_MAX_SIZE];
    Xgl_usgn32			coordSysStackTop;

    // List of configurations, one for each coordinated system from which
    // incoming geometry can enter LI1.
    //
    static XglViewGrp3dConfig	config[XGLI_LI1_3D_COORD_SYS_NUM];

    // Matrix of flags: the row (left) index is the previous coordinate
    // system of incoming geometry; the column (right) index is the 
    // current coordinate system.  Each flag in the matrix describes
    // which derived data items are different between a pair of coordinate
    // systems.  These items are the ones that may have changed because
    // of a change in coordinate systems.
    //
    static Xgli_view_flag_3d	coordSysChangeFlag[XGLI_LI1_3D_COORD_SYS_NUM]
						  [XGLI_LI1_3D_COORD_SYS_NUM];

    //
    // Virtual evaluation functions.
    //
    virtual XglTransform*	evalVdcToCc();
    virtual XglTransform*	evalVdcToDc();

    //
    // Function to invalidate cached data
    //
    virtual void		invalidateData(const Xgli_view_flag_3d&);

    //
    // Function to set view model data type
    //
    virtual void		setViewModelDataType(const Xgl_data_type);

#ifdef XGL_INTERNAL
    //
    // Evaluation functions
    //
    const Xgl_bounds_d3d&	evalApiVclipBounds();
    const Xgl_bounds_d3d&	evalApiVdcWindow();
    const Xgl_bounds_d3d&	evalApiDcViewport();

    Xgl_bounds_d3d&		evalVclipBoundsVdc();
    Xgl_bounds_d3d&		evalVclipBoundsCc();
    Xgl_bounds_d3d&		evalVclipBoundsDc();
    Xgl_clip_planes		evalVclipActivity();
    Xgl_bounds_d3d&		evalViewportDc();

    Xgl_boolean			evalApiVclipPlusW();
    Xgl_depth_cue_mode		evalApiDepthCueMode();
    Xgl_hlhsr_mode		evalApiHlhsrMode();
    const Xgl_pt_d2d&		evalApiJitterOffset();

    XglTransform*		evalLcToVdc();
    XglTransform*		evalVdcToLc();
    XglTransform*		evalCcToLc();
    XglTransform*		evalLcToDc();
    XglTransform*		evalMcToLc();
    XglTransform*		evalLcToMc();
    XglTransform*		evalLcToCc();

    XglTransform*		evalWcToMc();
    XglTransform*		evalWcToLc();
    XglTransform*		evalLcToIc();
    XglTransform*		evalIcToVdc();
    XglTransform*		evalVdcToWc();
    XglTransform*		evalCcToWc();
    XglTransform*		evalDcToLc();
    XglTransform*		evalDcToWc();
    XglTransform*		evalDcToMc();
    XglTransform*		evalLcToWc();
    XglTransform*		evalCcToMc();

    const XglLight* const *	evalApiLights();
    const Xgl_plane*		evalApiMclipPlanes();
    Xgl_surf_cull_mode		evalApiFaceCull();
    Xgl_boolean			evalApiFaceDistinguish();
    Xgl_surf_illumination	evalApiFrontIllum();
    Xgl_surf_illumination	evalApiBackIllum();
    Xgl_boolean			evalApiSilhouetteEdge();
    void			evalApiDcuePlanes(double []);

    Xgl_boolean			evalTrue();
    XglLight**			evalLightsMc();
    XglLight**			evalLightsLc();
    Xgl_pt_d3d&			evalEyeMc();
    Xgl_pt_d3d&			evalEyeLc();
    Xgl_pt_d3d&			evalEyeVdc();
    Xgl_pt_d3d&			evalEyeCc();
    Xgl_boolean			evalParallelProj();
    Xgli_plane*			evalMclipPlanesMc();
    Xgli_plane*			evalMclipPlanesLc();
    Xgli_plane*			evalMclipPlanesCc();
    Xgli_plane*			evalMclipPlanesDc();
    void			evalDcuePlanesCc(double []);
    void			evalDcuePlanesDc(double []);
    Xgl_boolean			evalViewCanonical();

    //
    // Functions to manipulate the current coordinate system.
    //
    Xgli_li1_3d_coord_sys	getCurCoordSys() const;
    void			setCurCoordSys(Xgli_li1_3d_coord_sys);
    void			pushCurCoordSys();
    Xgli_li1_3d_coord_sys	popCurCoordSys();

    //
    // Function to set up interface flags.
    //
    void	setConcern (XglViewConcern3d*, const Xgli_view_flag_3d&) const;

#ifdef XGL_CORE
    //
    // Internal functions
    //
    static Xgl_usgn32	
		convertFlagToIndex 
			(const Xgli_view_flag_3d&	flag);
    static void	setFlagTable 
			(      Xgli_view_flag_3d	flag_table[],
			 const Xgli_view_flag_3d&	domain,
			 const Xgli_view_flag_3d&	range);
    void	setConcernFlag 
			(Xgli_view_flag_3d&		concern_flag,
			 const Xgli_view_flag_3d&	view_flag_3d,
			 const Xgli_view_flag_3d	flag_table[]) const;
    static void	setCoordSysChangeFlag
			(const Xgli_li1_3d_coord_sys	coord_sys_0,
			 const Xgli_view_flag_3d	flag_table_0[],
			 const Xgli_li1_3d_coord_sys	coord_sys_1,
			 const Xgli_view_flag_3d	flag_table_1[]);
    Xgl_sgn32	changeLights
			(XglLight**&			lights,
			 Xgl_usgn32&			old_num, 
			 Xgl_usgn32			new_num);
    void	evalLights
			(      XglLight* const *	lights, 
			       XglTransform*		point_trans,
			       XglTransform*		normal_trans);
    Xgl_sgn32	changeMclipPlanes 
			(      Xgli_plane*&		planes,
			       Xgl_usgn32&		old_num,
			       Xgl_usgn32		new_num);
    void	evalMclipPlanesParallel 
			(      Xgli_plane*		planes, 
			       XglTransform*		point_trans,
			       XglTransform*		normal_trans);
    void	evalMclipPlanesPerspective
			(      Xgli_plane*		planes, 
			       XglTransform*		point_trans);
    Xgl_boolean	factorView();

#endif  // XGL_CORE
#endif  // XGL_INTERNAL

private:
    // XglViewCache3d is a leaf node; do not need to reserve space for
    // possible future addition of features and preservation of forward
    // link compatibility:
    //
    // void* viewCache3dReserved;
};


#ifdef XGL_CORE

//
// Macros that set up flag tables, evaluation function pointers, and flags.
//

// CACHE3D_SET_API sets up the flag table for API data.
// COORD_SYS is the coordinate system of the incoming geometry.
// FLAG_MASK is the flag mask with the prefix "XGLI_VIEW_3D_API_:
//
#define CACHE3D_SET_API(COORD_SYS, FLAG_MASK) \
setFlagTable  (config[COORD_SYS].flagTable, FLAG_MASK, FLAG_MASK); \

// CACHE3D_SET_DD sets up the flag table and the configuration for derived data.
// COORD_SYS is the coordinate system of the incoming geometry.
// DOMAIN is the flag mask of the virtual derived data item.
// RANGE is the flag mask of the actual derived data item adjusted for the 
//    coordinate system.
// DD_PTR is the name of the pointer to the evaluation function for the 
//    derived data item adjusted for the coordinate system.
// EVAL_FUNC is the name of the evaluation function for the derived data item
//    adjusted for the coordinate system.
//
#define CACHE3D_SET_DD(COORD_SYS, DOMAIN, RANGE, DD_PTR, EVAL_FUNC) \
setFlagTable (config[COORD_SYS].flagTable, DOMAIN, RANGE); \
config[COORD_SYS].DD_PTR = XglViewCache3d::EVAL_FUNC; \

#endif  // XGL_CORE

#ifdef XGL_INTERNAL

//
// Macro that defines functions for getting items
//

// CACHE3D_GET defines functions for getting data.
// FUNC is the name of the function that gets an API data item.
// FORMAL_ARGS is the list of formal arguments of FUNC.
// RET_TYPE is the return type of FUNC.
// EVAL_FUNC is the name of the evaluation function.
// ACTUAL_ARGS is the list of actual arguments of EVAL_FUNC.
//
#define CACHE3D_GET(FUNC, FORMAL_ARGS, RET_TYPE, EVAL_FUNC, ACTUAL_ARGS) \
inline RET_TYPE XglViewCache3d::FUNC(FORMAL_ARGS) \
{ \
    TRACE("XglViewCache3d::Func"); \
 \
    return (RET_TYPE)(EVAL_FUNC(ACTUAL_ARGS)); \
} \

// CACHE3D_GET_VOID defines functions returning void for getting data.
// FUNC is the name of the function that gets an API data item.
// FORMAL_ARGS is the list of formal arguments of FUNC.
// RET_TYPE is the return type of FUNC.
// EVAL_FUNC is the name of the evaluation function.
// ACTUAL_ARGS is the list of actual arguments of EVAL_FUNC.
//
#define CACHE3D_GET_VOID(FUNC, FORMAL_ARGS, RET_TYPE, EVAL_FUNC, ACTUAL_ARGS) \
inline RET_TYPE XglViewCache3d::FUNC(FORMAL_ARGS) \
{ \
    TRACE("XglViewCache3d::Func"); \
 \
    (EVAL_FUNC(ACTUAL_ARGS)); \
} \

//
// Functions for getting data items
//
CACHE3D_GET(getApiVclipBounds, , const Xgl_bounds_d3d&, evalApiVclipBounds, )
CACHE3D_GET(getApiVdcWindow, , const Xgl_bounds_d3d&, evalApiVdcWindow, )
CACHE3D_GET(getApiDcViewport, , const Xgl_bounds_d3d&, evalApiDcViewport, )

CACHE3D_GET(getVclipBoundsVdc, , const Xgl_bounds_d3d&, evalVclipBoundsVdc, )
CACHE3D_GET(getVclipBoundsCc, , const Xgl_bounds_d3d&, evalVclipBoundsCc, )
CACHE3D_GET(getVclipBoundsDc, , const Xgl_bounds_d3d&, evalVclipBoundsDc, )
CACHE3D_GET(getVclipActivity, , Xgl_clip_planes, evalVclipActivity, )
CACHE3D_GET(getViewportDc, , const Xgl_bounds_d3d&, evalViewportDc, )

CACHE3D_GET(getApiVclipPlusW, , Xgl_boolean, evalApiVclipPlusW, )
CACHE3D_GET(getApiDepthCueMode, , Xgl_depth_cue_mode, evalApiDepthCueMode, )
CACHE3D_GET(getApiHlhsrMode, , Xgl_hlhsr_mode, evalApiHlhsrMode, )
CACHE3D_GET(getApiJitterOffset, , const Xgl_pt_d2d&, evalApiJitterOffset, )

CACHE3D_GET(getLctoVdc, , XglTransform*, evalLcToVdc, )
CACHE3D_GET(getVdcToLc, , XglTransform*, evalVdcToLc, )
CACHE3D_GET(getCcToLc, , XglTransform*, evalCcToLc, )
CACHE3D_GET(getLcToDc, , XglTransform*, evalLcToDc, )
CACHE3D_GET(getMcToLc, , XglTransform*, evalMcToLc, )
CACHE3D_GET(getLcToMc, , XglTransform*, evalLcToMc, )
CACHE3D_GET(getLcToCc, , XglTransform*, evalLcToCc, )

CACHE3D_GET(getWcToMc, , XglTransform*, evalWcToMc, )
CACHE3D_GET(getWcToLc, , XglTransform*, evalWcToLc, )
CACHE3D_GET(getLcToIc, , XglTransform*, evalLcToIc, )
CACHE3D_GET(getIcToVdc, , XglTransform*, evalIcToVdc, )
CACHE3D_GET(getVdcToWc, , XglTransform*, evalVdcToWc, )
CACHE3D_GET(getCcToWc, , XglTransform*, evalCcToWc, )
CACHE3D_GET(getDcToLc, , XglTransform*, evalDcToLc, )
CACHE3D_GET(getDcToWc, , XglTransform*, evalDcToWc, )
CACHE3D_GET(getDcToMc, , XglTransform*, evalDcToMc, )
CACHE3D_GET(getLcToWc, , XglTransform*, evalLcToWc, )
CACHE3D_GET(getCcToMc, , XglTransform*, evalCcToMc, )

CACHE3D_GET(getApiLights, , const XglLight* const *, evalApiLights, )
CACHE3D_GET(getApiMclipPlanes, , const Xgl_plane*, evalApiMclipPlanes, )
CACHE3D_GET(getApiFaceCull, , Xgl_surf_cull_mode, evalApiFaceCull, )
CACHE3D_GET(getApiFaceDistinguish, , Xgl_boolean, evalApiFaceDistinguish, )
CACHE3D_GET(getApiFrontIllum, , Xgl_surf_illumination, evalApiFrontIllum, )
CACHE3D_GET(getApiBackIllum, , Xgl_surf_illumination, evalApiBackIllum, )
CACHE3D_GET(getApiSilhouetteEdge, , Xgl_boolean, evalApiSilhouetteEdge, )
CACHE3D_GET_VOID(getApiDcuePlanes, double plane[], void, evalApiDcuePlanes, plane)

CACHE3D_GET(getLightsMc, , const XglLight* const *, evalLightsMc, )
CACHE3D_GET(getLightsLc, , const XglLight* const *, evalLightsLc, )
CACHE3D_GET(getEyeMc, , const Xgl_pt_d3d&, evalEyeMc, )
CACHE3D_GET(getEyeLc, , const Xgl_pt_d3d&, evalEyeLc, )
CACHE3D_GET(getEyeVdc, , const Xgl_pt_d3d&, evalEyeVdc, )
CACHE3D_GET(getEyeCc, , const Xgl_pt_d3d&, evalEyeCc, )
CACHE3D_GET(getParallelProj, , Xgl_boolean, evalParallelProj, )
CACHE3D_GET(getMclipPlanesMc, , const Xgli_plane*, evalMclipPlanesMc, )
CACHE3D_GET(getMclipPlanesLc, , const Xgli_plane*, evalMclipPlanesLc, )
CACHE3D_GET(getMclipPlanesCc, , const Xgli_plane*, evalMclipPlanesCc, )
CACHE3D_GET(getMclipPlanesDc, , const Xgli_plane*, evalMclipPlanesDc, )
CACHE3D_GET_VOID(getDcuePlanesCc, double plane[], void, evalDcuePlanesCc, plane)
CACHE3D_GET_VOID(getDcuePlanesDc, double plane[], void, evalDcuePlanesDc, plane)
CACHE3D_GET(getViewCanonical, , Xgl_boolean, evalViewCanonical, )

#endif  // XGL_INTERNAL

#endif  /* _XGLI_VIEWCACHE3D_H */
