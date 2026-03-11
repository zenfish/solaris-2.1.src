/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_VIEWGRP3DITF_H
#define _XGLI_VIEWGRP3DITF_H

#pragma ident   "@(#)ViewGrp3dItf.h 1.21     92/10/23 SMI"

#include "xgli/ViewCache3d.h"
#include "xgli/ViewConcern3d.h"
#include "xgli/ViewGrp3d.h"
#include "xgli/utils.h"

class XglContext3d;
class XglTransform;

/****
 *
 * XglViewGrp3dItf is the class that provides the interface to the 3D view
 * model derived data from device and software pipelines.  It is a leaf node
 * in the class hierarchy.
 *
 * An object of this class consists of functions that describe when derived
 * data have changed and functions for getting evaluated individual derived 
 * data items.  If an individual item has changed, a pipeline with retained
 * state should get that item and reload it.  The act of getting an item 
 * does not necessarily cause a recalculation because the item may already
 * have been evaluated: the 3D view cache automatically keeps track of what
 * needs to be recalculated and defers the calculation until necessary.
 *
 ****/
class XglViewGrp3dItf : public XglViewGrp3d {

#ifdef XGL_INTERNAL
    // XglPipeCtx3d and XglContext3d can call constructor and destructor.
    //
    friend	class XglPipeCtx3d;
    friend	class XglContext3d;
#endif

public:

#ifdef XGL_INTERNAL
    //
    // Function to determine whether any items of concern have changed.
    // Upon entry to LI1, a pipeline must call this function before 
    // calling any other changed...() function.
    //
    Xgl_boolean		changedComposite(const XglViewConcern3d*);

    //
    // Function to set the composite.  This forces the next call to 
    // changeComposite() and the individual changedXxx() functions 
    // below to return TRUE.  When a context switch occurs, device 
    // pipelines can use this function before calling changeComposite() 
    // to force reloading of derived data items into the hardware.
    //
    void		setComposite();

    //
    // Functions to determine whether an individual derived data item has
    // changed.  These can be called only after calling changedComposite().
    //
    Xgl_boolean		changedApiMcToGmc();
    Xgl_boolean		changedApiGmcToWc();
    Xgl_boolean		changedApiWcToVdc();
    Xgl_boolean		changedApiVclipActivity();
    Xgl_boolean		changedApiVdcOrientation();
    Xgl_boolean		changedApiVdcMap();

    Xgl_boolean		changedMcToDc();
    Xgl_boolean		changedMcToCc();
    Xgl_boolean		changedCcToDc();
    Xgl_boolean		changedMcToWc();
    Xgl_boolean		changedVdcToCc();
    Xgl_boolean		changedCcToVdc();
    Xgl_boolean		changedWcToCc();
    Xgl_boolean		changedVdcToDc();
    Xgl_boolean		changedDcToVdc();
    Xgl_boolean		changedWcToDc();
    Xgl_boolean		changedDcToCc();
    Xgl_boolean		changedMcToVdc();
    Xgl_boolean		changedMcToGmc();
    Xgl_boolean		changedGmcToWc();
    Xgl_boolean		changedWcToVdc();

    Xgl_boolean		changedApiVclipBounds();
    Xgl_boolean		changedApiVdcWindow();
    Xgl_boolean		changedApiDcViewport();

    Xgl_boolean		changedVclipBoundsVdc();
    Xgl_boolean		changedVclipBoundsCc();
    Xgl_boolean		changedVclipBoundsDc();
    Xgl_boolean		changedVclipActivity();
    Xgl_boolean		changedViewportDc();

    Xgl_boolean		changedApiVclipPlusW();
    Xgl_boolean		changedApiDepthCueMode();
    Xgl_boolean		changedApiHlhsrMode();
    Xgl_boolean		changedApiJitterOffset();

    Xgl_boolean		changedLctoVdc();
    Xgl_boolean		changedVdcToLc();
    Xgl_boolean		changedCcToLc();
    Xgl_boolean		changedLcToDc();
    Xgl_boolean		changedMcToLc();
    Xgl_boolean		changedLcToMc();
    Xgl_boolean		changedLcToCc();

    Xgl_boolean		changedWcToMc();
    Xgl_boolean		changedWcToLc();
    Xgl_boolean		changedLcToIc();
    Xgl_boolean		changedIcToVdc();
    Xgl_boolean		changedVdcToWc();
    Xgl_boolean		changedCcToWc();
    Xgl_boolean		changedDcToLc();
    Xgl_boolean		changedDcToWc();
    Xgl_boolean		changedDcToMc();
    Xgl_boolean		changedLcToWc();
    Xgl_boolean		changedCcToMc();

    Xgl_boolean		changedApiLights();
    Xgl_boolean		changedApiMclipPlanes();
    Xgl_boolean		changedApiFaceCull();
    Xgl_boolean		changedApiFaceDistinguish();
    Xgl_boolean		changedApiFrontIllum();
    Xgl_boolean		changedApiBackIllum();
    Xgl_boolean		changedApiSilhouetteEdge();
    Xgl_boolean		changedApiDcuePlanes();

    Xgl_boolean		changedLightsMc();
    Xgl_boolean		changedLightsLc();
    Xgl_boolean		changedEyeMc();
    Xgl_boolean		changedEyeLc();
    Xgl_boolean		changedEyeVdc();
    Xgl_boolean		changedEyeCc();
    Xgl_boolean		changedParallelProj();
    Xgl_boolean		changedMclipPlanesMc();
    Xgl_boolean		changedMclipPlanesLc();
    Xgl_boolean		changedMclipPlanesCc();
    Xgl_boolean		changedMclipPlanesDc();
    Xgl_boolean		changedDcuePlanesCc();
    Xgl_boolean		changedDcuePlanesDc();
    Xgl_boolean		changedViewCanonical();

    //
    // Functions to get a derived data item.  Stateless pipelines such
    // as the software pipeline can call these without calling 
    // changedComposite(), but pipelines that retain state must call
    // changedComposite() before calling these.
    //
	  XglTransform*		getApiMcToGmc();
	  XglTransform*		getApiGmcToWc();
	  XglTransform*		getApiWcToVdc();
	  Xgl_clip_planes	getApiVclipActivity();
	  Xgl_vdc_orientation	getApiVdcOrientation();
	  Xgl_vdc_map		getApiVdcMap();

	  XglTransform*		getMcToDc();
	  XglTransform*		getMcToCc();
	  XglTransform*		getCcToDc();
	  XglTransform*		getMcToWc();
	  XglTransform*		getVdcToCc();
	  XglTransform*		getCcToVdc();
	  XglTransform*		getWcToCc();
	  XglTransform*		getVdcToDc();
	  XglTransform*		getDcToVdc();
	  XglTransform*		getWcToDc();
	  XglTransform*		getDcToCc();
	  XglTransform*		getMcToVdc();
	  XglTransform*		getMcToGmc();
	  XglTransform*		getGmcToWc();
	  XglTransform*		getWcToVdc();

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

    //
    // Functions for NURBS view cache.  The NURBS code caches its
    // own derived data.  This data becomes invalid when the View
    // (WC-to-VDC) Transform changes.  These functions indicate
    // when the View Transform changes and clears the flag that
    // indicates this event.  The NURBS view cache is unique
    // because there is no derived data for it, and it only works
    // when the incoming data is from MC.
    //
    Xgl_boolean		changedNurbsViewCache();
    void		clearNurbsViewCache();

    //
    // Functions to manipulate the current coordinate system.
    //
    Xgli_li1_3d_coord_sys	getCurCoordSys() const;
    void			setCurCoordSys(Xgli_li1_3d_coord_sys);
    void			pushCurCoordSys();
    Xgli_li1_3d_coord_sys	popCurCoordSys();

    //
    // Functions for view concern objects
    //
    XglViewConcern3d*	createViewConcern(const Xgli_view_flag_3d&);
    void		setViewConcern(XglViewConcern3d*, 
				       const Xgli_view_flag_3d&);
    void		destroyViewConcern(XglViewConcern3d*);

#endif  // XGL_INTERNAL

#ifdef XGL_CORE
    //
    // Function for transferring change flags from cache
    //
    void		markChangeFlag();

    //
    // Function for clearing change flags in cache
    //
    void		clearSrcChangeFlag();

#endif  // XGL_CORE

private:
    XglViewGrp3dItf(XglContext3d*);
    virtual ~XglViewGrp3dItf();

    // View cache containing all derived data.
    //
    XglViewCache3d*	viewCache3d;

    // Coordinate system handled by the Device Pipeline last time.
    //
    Xgli_li1_3d_coord_sys   prevCoordSys;

    // Individual flags for recording changes in values of derived data.
    //
    Xgl_usgn32		changeFlagA;
    Xgl_usgn32		changeFlagB;
    Xgl_usgn32		changeFlagC;

    // Individual flags for recording uNACKnowledged changes in coord. sys.
    //
    Xgl_usgn32		nackFlagA;
    Xgl_usgn32		nackFlagB;
    Xgl_usgn32		nackFlagC;

private:
    // XglViewGrp3dItf is a leaf node; do not need to reserve space for
    // possible future addition of features and preservation of forward
    // link compatibility:
    //
    // void* viewGrp3dItfReserved;
};


#ifdef XGL_INTERNAL

//
// changedComposite determines whether any items of concern have changed.
// Upon entry to LI1, a pipeline must call this function before calling 
// any other member functions.
//
inline Xgl_boolean XglViewGrp3dItf::changedComposite
			(const XglViewConcern3d* view_concern)
{
    TRACE("XglViewGrp3dItf::changedComposite");

    register const Xgli_view_flag_3d*  flag;

    if (viewCache3d->curCoordSys != prevCoordSys) {
	flag = &(viewCache3d->coordSysChangeFlag
			[prevCoordSys][viewCache3d->curCoordSys]);
	nackFlagA |= flag->a;
	nackFlagB |= flag->b;
	nackFlagC |= flag->c;
	prevCoordSys = viewCache3d->curCoordSys;
    }

    flag = &(view_concern->concernFlag[viewCache3d->curCoordSys]);
    if ((flag->a & (changeFlagA | nackFlagA)) ||
	(flag->b & (changeFlagB | nackFlagB)) ||
	(flag->c & (changeFlagC | nackFlagC))) {
	return TRUE;
    }
    else {
	return FALSE;
    }
}


//
// Function to set the composite.  This forces the next call to
// changeComposite() and the individual changedXxx() functions to
// return TRUE.  When a context switch occurs, device pipelines can use
// this function before calling changeComposite() to force reloading of
// derived data items into the hardware.
//
inline void XglViewGrp3dItf::setComposite()
{
    TRACE("XglViewGrp3dItf::setComposite");

    changeFlagA = XGLI_VIEW_A_INVALIDATE_ALL;
    changeFlagB = XGLI_VIEW_B_INVALIDATE_ALL;
    changeFlagC = XGLI_VIEW_C_INVALIDATE_ALL;
}


//
// Macros that define functions for change status and get operations
//

// ITF3D_CHG_API defines functions for acquiring change status of API data.
// FUNC is the name of the function that determines when a change has occurred.
// CHG_FLAG is the name of the flag that records changes.
// FLAG_MASK is the name of the flag mask with the prefix "XGLI_VIEW_3D_API_".
//
#define	ITF3D_CHG_API(FUNC, CHG_FLAG, FLAG_MASK) \
inline Xgl_boolean XglViewGrp3dItf::FUNC() \
{ \
    TRACE("XglViewGrp3dItf::Func"); \
 \
    if (CHG_FLAG & FLAG_MASK) { \
	return TRUE; \
    } \
    else { \
	return FALSE; \
    } \
} \

// ITF3D_CHG_DD defines functions for acquiring change status of derived data.
// FUNC is the name of the function that determines when a change has occurred.
// CHG_FLAG is the name of the flag that records changes caused by the
//     application setting attributes.
// NACK_FLAG is the name of the flag that records changes caused by a
//     switch in coordinate systems.
// PART is the field selector of Xgli_view_flag_3d suitable for DD_IDX.
// DD_IDX_3D is the name of the derived data 3D index of DD_IDX.
// DD_IDX is the name of the derived data index of the individual item.
// DD_PTR is the name of the pointer to the derived data evaluation function
//     of the individual item.
//
#define ITF3D_CHG_DD(FUNC, CHG_FLAG, NACK_FLAG, PART, DD_IDX_3D, DD_IDX, DD_PTR) \
inline Xgl_boolean XglViewGrp3dItf::FUNC() \
{ \
    TRACE("XglViewGrp3dItf::Func"); \
 \
    Xgl_usgn32	flag_mask; \
    flag_mask = viewCache3d->config[viewCache3d->curCoordSys]. \
	flagTable[DD_IDX_3D * XGLI_VIEW_FLAG_MAX_MASK_BITS + DD_IDX].PART; \
    NACK_FLAG &= ~flag_mask; \
 \
    if ((CHG_FLAG & flag_mask) || \
	(DD_PTR != \
	    viewCache3d->config[viewCache3d->curCoordSys].DD_PTR)) { \
	return TRUE; \
    } \
    else { \
	return FALSE; \
    } \
} \

// ITF3D_GET_API defines functions for getting API data.
// FUNC is the name of the function that gets an API data item.
// FORMAL_ARGS is the list of formal arguments of FUNC.
// RET_TYPE is the return type of FUNC.
// CHG_FLAG is the name of the flag that records changes.
// FLAG_MASK is the name of the flag mask with the prefix "XGLI_VIEW_A_API_".
// EVAL_FUNC is the name of the evaluation function.
// ACTUAL_ARGS is the list of actual arguments of EVAL_FUNC.
//
#define ITF3D_GET_API(FUNC, FORMAL_ARGS, RET_TYPE, CHG_FLAG, FLAG_MASK, EVAL_FUNC, ACTUAL_ARGS) \
inline RET_TYPE XglViewGrp3dItf::FUNC(FORMAL_ARGS) \
{ \
    TRACE("XglViewGrp3dItf::Func"); \
 \
    CHG_FLAG &= ~FLAG_MASK; \
    return (RET_TYPE)(viewCache3d->EVAL_FUNC(ACTUAL_ARGS)); \
} \

// ITF3D_GET_VOID_API defines functions returning void for getting API data.
// FUNC is the name of the function that gets an API data item.
// FORMAL_ARGS is the list of formal arguments of FUNC.
// RET_TYPE is the return type of FUNC.
// CHG_FLAG is the name of the flag that records changes.
// FLAG_MASK is the name of the flag mask with the prefix "XGLI_VIEW_A_API_".
// EVAL_FUNC is the name of the evaluation function.
// ACTUAL_ARGS is the list of actual arguments of EVAL_FUNC.
//
#define ITF3D_GET_VOID_API(FUNC, FORMAL_ARGS, RET_TYPE, CHG_FLAG, FLAG_MASK, EVAL_FUNC, ACTUAL_ARGS) \
inline RET_TYPE XglViewGrp3dItf::FUNC(FORMAL_ARGS) \
{ \
    TRACE("XglViewGrp3dItf::Func"); \
 \
    CHG_FLAG &= ~FLAG_MASK; \
    viewCache3d->EVAL_FUNC(ACTUAL_ARGS); \
} \

// ITF3D_GET_DD defines functions for getting derived data.
// FUNC is the name of the function that gets derived data item.
// FORMAL_ARGS is the list of formal arguments of FUNC.
// RET_TYPE is the return type of FUNC.
// CHG_FLAG is the name of the flag that records changes caused by the
//     application setting attributes.
// NACK_FLAG is the name of the flag that records changes caused by a
//     switch in coordinate systems.
// PART is the field selector of Xgli_view_flag_3d suitable for DD_FLAG.
// DD_IDX_3D is the name of the derived data 3D index of DD_IDX.
// DD_IDX is the name of the derived data index of the individual item.
// DD_PTR is the name of the pointer to the derived data evaluation function
//     of the individual item.
// ACTUAL_ARGS is the list of actual arguments of the evaluation function
//     pointed to by DD_PTR.
//
#define ITF3D_GET_DD(FUNC, FORMAL_ARGS, RET_TYPE, CHG_FLAG, NACK_FLAG, PART, DD_IDX_3D, DD_IDX, DD_PTR, ACTUAL_ARGS) \
inline RET_TYPE XglViewGrp3dItf::FUNC(FORMAL_ARGS) \
{ \
    TRACE("XglViewGrp3dItf::Func"); \
 \
    Xgl_usgn32	flag_mask; \
    flag_mask = viewCache3d->config[viewCache3d->curCoordSys]. \
	flagTable[DD_IDX_3D * XGLI_VIEW_FLAG_MAX_MASK_BITS + DD_IDX].PART; \
    CHG_FLAG &= ~flag_mask; \
 \
    DD_PTR = viewCache3d->config[viewCache3d->curCoordSys].DD_PTR; \
    return (RET_TYPE)((viewCache3d->*DD_PTR)(ACTUAL_ARGS)); \
} \

// ITF3D_GET_VOID_DD defines functions returning void for getting derived data.
// FUNC is the name of the function that gets derived data item.
// FORMAL_ARGS is the list of formal arguments of FUNC.
// RET_TYPE is the return type of FUNC.
// CHG_FLAG is the name of the flag that records changes caused by the
//     application setting attributes.
// NACK_FLAG is the name of the flag that records changes caused by a
//     switch in coordinate systems.
// PART is the field selector of Xgli_view_flag_3d suitable for DD_FLAG.
// DD_IDX_3D is the name of the derived data 3D index of DD_IDX.
// DD_IDX is the name of the derived data index of the individual item.
// DD_PTR is the name of the pointer to the derived data evaluation function
//     of the individual item.
// ACTUAL_ARGS is the list of actual arguments of the evaluation function
//     pointed to by DD_PTR.
//
#define ITF3D_GET_VOID_DD(FUNC, FORMAL_ARGS, RET_TYPE, CHG_FLAG, NACK_FLAG, PART, DD_IDX_3D, DD_IDX, DD_PTR, ACTUAL_ARGS) \
inline RET_TYPE XglViewGrp3dItf::FUNC(FORMAL_ARGS) \
{ \
    TRACE("XglViewGrp3dItf::Func"); \
 \
    Xgl_usgn32	flag_mask; \
    flag_mask = viewCache3d->config[viewCache3d->curCoordSys]. \
	flagTable[DD_IDX_3D * XGLI_VIEW_FLAG_MAX_MASK_BITS + DD_IDX].PART; \
    CHG_FLAG &= ~flag_mask; \
 \
    DD_PTR = viewCache3d->config[viewCache3d->curCoordSys].DD_PTR; \
    (viewCache3d->*DD_PTR)(ACTUAL_ARGS); \
} \


//
// Functions to determine whether an individual derived data item has
// changed.  These can be called after calling changedComposite.
//

ITF3D_CHG_API(changedApiMcToGmc, changeFlagA, XGLI_VIEW_A_API_MC_TO_GMC)
ITF3D_CHG_API(changedApiGmcToWc, changeFlagA, XGLI_VIEW_A_API_GMC_TO_WC)
ITF3D_CHG_API(changedApiWcToVdc, changeFlagA, XGLI_VIEW_A_API_WC_TO_VDC)
ITF3D_CHG_API(changedApiVclipActivity, changeFlagA, XGLI_VIEW_A_API_VCLIP_ACTIVITY)
ITF3D_CHG_API(changedApiVdcOrientation, changeFlagA, XGLI_VIEW_A_API_VDC_ORIENTATION)
ITF3D_CHG_API(changedApiVdcMap, changeFlagA, XGLI_VIEW_A_API_VDC_MAP)

ITF3D_CHG_DD(changedMcToDc, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_MC_TO_DC, ptrMcToDc)
ITF3D_CHG_DD(changedMcToCc, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_MC_TO_CC, ptrMcToCc)
ITF3D_CHG_DD(changedCcToDc, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_CC_TO_DC, ptrCcToDc)
ITF3D_CHG_DD(changedMcToWc, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_MC_TO_WC, ptrMcToWc)
ITF3D_CHG_DD(changedVdcToCc, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_VDC_TO_CC, ptrVdcToCc)
ITF3D_CHG_DD(changedCcToVdc, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_CC_TO_VDC, ptrCcToVdc)
ITF3D_CHG_DD(changedWcToCc, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_WC_TO_CC, ptrWcToCc)
ITF3D_CHG_DD(changedVdcToDc, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_VDC_TO_DC, ptrVdcToDc)
ITF3D_CHG_DD(changedDcToVdc, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_DC_TO_VDC, ptrDcToVdc)
ITF3D_CHG_DD(changedWcToDc, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_WC_TO_DC, ptrWcToDc)
ITF3D_CHG_DD(changedDcToCc, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_DC_TO_CC, ptrDcToCc)
ITF3D_CHG_DD(changedMcToVdc, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_MC_TO_VDC, ptrMcToVdc)
ITF3D_CHG_DD(changedMcToGmc, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_MC_TO_GMC, ptrMcToGmc)
ITF3D_CHG_DD(changedGmcToWc, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_GMC_TO_WC, ptrGmcToWc)
ITF3D_CHG_DD(changedWcToVdc, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_WC_TO_VDC, ptrWcToVdc)

ITF3D_CHG_API(changedApiVclipBounds, changeFlagA, XGLI_VIEW_A_API_VCLIP_BOUNDS)
ITF3D_CHG_API(changedApiVdcWindow, changeFlagA, XGLI_VIEW_A_API_VDC_WINDOW)
ITF3D_CHG_API(changedApiDcViewport, changeFlagA, XGLI_VIEW_A_API_DC_VIEWPORT)

ITF3D_CHG_DD(changedVclipBoundsVdc, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_VCLIP_BOUNDS_VDC, ptrVclipBoundsVdc)
ITF3D_CHG_DD(changedVclipBoundsCc, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_VCLIP_BOUNDS_CC, ptrVclipBoundsCc)
ITF3D_CHG_DD(changedVclipBoundsDc, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_VCLIP_BOUNDS_DC, ptrVclipBoundsDc)
ITF3D_CHG_DD(changedVclipActivity, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_VCLIP_ACTIVITY, ptrVclipActivity)
ITF3D_CHG_DD(changedViewportDc, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_VIEWPORT_DC, ptrViewportDc)

ITF3D_CHG_API(changedApiVclipPlusW, changeFlagB, XGLI_VIEW_B_API_VCLIP_PLUS_W)
ITF3D_CHG_API(changedApiDepthCueMode, changeFlagB, XGLI_VIEW_B_API_DEPTH_CUE_MODE)
ITF3D_CHG_API(changedApiHlhsrMode, changeFlagB, XGLI_VIEW_B_API_HLHSR_MODE)
ITF3D_CHG_API(changedApiJitterOffset, changeFlagB, XGLI_VIEW_B_API_JITTER_OFFSET)

ITF3D_CHG_DD(changedLctoVdc, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_LC_TO_VDC, ptrLcToVdc)
ITF3D_CHG_DD(changedVdcToLc, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_VDC_TO_LC, ptrVdcToLc)
ITF3D_CHG_DD(changedCcToLc, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_CC_TO_LC, ptrCcToLc)
ITF3D_CHG_DD(changedLcToDc, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_LC_TO_DC, ptrLcToDc)
ITF3D_CHG_DD(changedMcToLc, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_MC_TO_LC, ptrMcToLc)
ITF3D_CHG_DD(changedLcToMc, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_LC_TO_MC, ptrLcToMc)
ITF3D_CHG_DD(changedLcToCc, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_LC_TO_CC, ptrLcToCc)

ITF3D_CHG_DD(changedWcToMc, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_WC_TO_MC, ptrWcToMc)
ITF3D_CHG_DD(changedWcToLc, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_WC_TO_LC, ptrWcToLc)
ITF3D_CHG_DD(changedLcToIc, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_LC_TO_IC, ptrLcToIc)
ITF3D_CHG_DD(changedIcToVdc, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_IC_TO_VDC, ptrIcToVdc)
ITF3D_CHG_DD(changedVdcToWc, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_VDC_TO_WC, ptrVdcToWc)
ITF3D_CHG_DD(changedCcToWc, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_CC_TO_WC, ptrCcToWc)
ITF3D_CHG_DD(changedDcToLc, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_DC_TO_LC, ptrDcToLc)
ITF3D_CHG_DD(changedDcToWc, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_DC_TO_WC, ptrDcToWc)
ITF3D_CHG_DD(changedDcToMc, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_DC_TO_MC, ptrDcToMc)
ITF3D_CHG_DD(changedLcToWc, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_LC_TO_WC, ptrLcToWc)
ITF3D_CHG_DD(changedCcToMc, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_CC_TO_MC, ptrCcToMc)

ITF3D_CHG_API(changedApiLights, changeFlagC, XGLI_VIEW_C_API_LIGHTS)
ITF3D_CHG_API(changedApiMclipPlanes, changeFlagC, XGLI_VIEW_C_API_MCLIP_PLANES)
ITF3D_CHG_API(changedApiFaceCull, changeFlagC, XGLI_VIEW_C_API_FACE_CULL)
ITF3D_CHG_API(changedApiFaceDistinguish, changeFlagC, XGLI_VIEW_C_API_FACE_DISTINGUISH)
ITF3D_CHG_API(changedApiFrontIllum, changeFlagC, XGLI_VIEW_C_API_FRONT_ILLUM)
ITF3D_CHG_API(changedApiBackIllum, changeFlagC, XGLI_VIEW_C_API_BACK_ILLUM)
ITF3D_CHG_API(changedApiSilhouetteEdge, changeFlagC, XGLI_VIEW_C_API_SILHOUETTE_EDGE)
ITF3D_CHG_API(changedApiDcuePlanes, changeFlagC, XGLI_VIEW_C_API_DCUE_PLANES)

ITF3D_CHG_DD(changedLightsMc, changeFlagC, nackFlagC, c, XGLI_VIEW_IDX_3D_C, XGLI_VIEW_IDX_C_LIGHTS_MC, ptrLightsMc)
ITF3D_CHG_DD(changedLightsLc, changeFlagC, nackFlagC, c, XGLI_VIEW_IDX_3D_C, XGLI_VIEW_IDX_C_LIGHTS_LC, ptrLightsLc)
ITF3D_CHG_DD(changedEyeMc, changeFlagC, nackFlagC, c, XGLI_VIEW_IDX_3D_C, XGLI_VIEW_IDX_C_EYE_MC, ptrEyeMc)
ITF3D_CHG_DD(changedEyeLc, changeFlagC, nackFlagC, c, XGLI_VIEW_IDX_3D_C, XGLI_VIEW_IDX_C_EYE_LC, ptrEyeLc)
ITF3D_CHG_DD(changedEyeVdc, changeFlagC, nackFlagC, c, XGLI_VIEW_IDX_3D_C, XGLI_VIEW_IDX_C_EYE_VDC, ptrEyeVdc)
ITF3D_CHG_DD(changedEyeCc, changeFlagC, nackFlagC, c, XGLI_VIEW_IDX_3D_C, XGLI_VIEW_IDX_C_EYE_CC, ptrEyeCc)
ITF3D_CHG_DD(changedParallelProj, changeFlagC, nackFlagC, c, XGLI_VIEW_IDX_3D_C, XGLI_VIEW_IDX_C_PARALLEL_PROJ, ptrParallelProj)
ITF3D_CHG_DD(changedMclipPlanesMc, changeFlagC, nackFlagC, c, XGLI_VIEW_IDX_3D_C, XGLI_VIEW_IDX_C_MCLIP_PLANES_MC, ptrMclipPlanesMc)
ITF3D_CHG_DD(changedMclipPlanesLc, changeFlagC, nackFlagC, c, XGLI_VIEW_IDX_3D_C, XGLI_VIEW_IDX_C_MCLIP_PLANES_LC, ptrMclipPlanesLc)
ITF3D_CHG_DD(changedMclipPlanesCc, changeFlagC, nackFlagC, c, XGLI_VIEW_IDX_3D_C, XGLI_VIEW_IDX_C_MCLIP_PLANES_CC, ptrMclipPlanesCc)
ITF3D_CHG_DD(changedMclipPlanesDc, changeFlagC, nackFlagC, c, XGLI_VIEW_IDX_3D_C, XGLI_VIEW_IDX_C_MCLIP_PLANES_DC, ptrMclipPlanesDc)
ITF3D_CHG_DD(changedDcuePlanesCc, changeFlagC, nackFlagC, c, XGLI_VIEW_IDX_3D_C, XGLI_VIEW_IDX_C_DCUE_PLANES_CC, ptrDcuePlanesCc)
ITF3D_CHG_DD(changedDcuePlanesDc, changeFlagC, nackFlagC, c, XGLI_VIEW_IDX_3D_C, XGLI_VIEW_IDX_C_DCUE_PLANES_DC, ptrDcuePlanesDc)
ITF3D_CHG_DD(changedViewCanonical, changeFlagC, nackFlagC, c, XGLI_VIEW_IDX_3D_C, XGLI_VIEW_IDX_C_VIEW_CANONICAL, ptrViewCanonical)


//
// Functions to get a derived data item.  These can be called after 
// calling changedComposite.
//

ITF3D_GET_API(getApiMcToGmc, , XglTransform*, changeFlagA, XGLI_VIEW_A_API_MC_TO_GMC, evalApiMcToGmc, )
ITF3D_GET_API(getApiGmcToWc, , XglTransform*, changeFlagA, XGLI_VIEW_A_API_GMC_TO_WC, evalApiGmcToWc, )
ITF3D_GET_API(getApiWcToVdc, , XglTransform*, changeFlagA, XGLI_VIEW_A_API_WC_TO_VDC, evalApiWcToVdc, )
ITF3D_GET_API(getApiVclipActivity, , Xgl_clip_planes, changeFlagA, XGLI_VIEW_A_API_VCLIP_ACTIVITY, evalApiVclipActivity, )
ITF3D_GET_API(getApiVdcOrientation, , Xgl_vdc_orientation, changeFlagA, XGLI_VIEW_A_API_VDC_ORIENTATION, evalApiVdcOrientation, )
ITF3D_GET_API(getApiVdcMap, , Xgl_vdc_map, changeFlagA, XGLI_VIEW_A_API_VDC_MAP, evalApiVdcMap, )

ITF3D_GET_DD(getMcToDc, , XglTransform*, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_MC_TO_DC,ptrMcToDc, )
ITF3D_GET_DD(getMcToCc, , XglTransform*, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_MC_TO_CC,ptrMcToCc, )
ITF3D_GET_DD(getCcToDc, , XglTransform*, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_CC_TO_DC,ptrCcToDc, )
ITF3D_GET_DD(getMcToWc, , XglTransform*, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_MC_TO_WC,ptrMcToWc, )
ITF3D_GET_DD(getVdcToCc, , XglTransform*, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_VDC_TO_CC,ptrVdcToCc, )
ITF3D_GET_DD(getCcToVdc, , XglTransform*, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_CC_TO_VDC,ptrCcToVdc, )
ITF3D_GET_DD(getWcToCc, , XglTransform*, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_WC_TO_CC,ptrWcToCc, )
ITF3D_GET_DD(getVdcToDc, , XglTransform*, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_VDC_TO_DC,ptrVdcToDc, )
ITF3D_GET_DD(getDcToVdc, , XglTransform*, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_DC_TO_VDC,ptrDcToVdc, )
ITF3D_GET_DD(getWcToDc, , XglTransform*, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_WC_TO_DC,ptrWcToDc, )
ITF3D_GET_DD(getDcToCc, , XglTransform*, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_DC_TO_CC,ptrDcToCc, )
ITF3D_GET_DD(getMcToVdc, , XglTransform*, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_MC_TO_VDC,ptrMcToVdc, )
ITF3D_GET_DD(getMcToGmc, , XglTransform*, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_MC_TO_GMC,ptrMcToGmc, )
ITF3D_GET_DD(getGmcToWc, , XglTransform*, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_GMC_TO_WC,ptrGmcToWc, )
ITF3D_GET_DD(getWcToVdc, , XglTransform*, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_WC_TO_VDC,ptrWcToVdc, )

ITF3D_GET_API(getApiVclipBounds, , const Xgl_bounds_d3d&, changeFlagA, XGLI_VIEW_A_API_VCLIP_BOUNDS, evalApiVclipBounds, )
ITF3D_GET_API(getApiVdcWindow, , const Xgl_bounds_d3d&, changeFlagA, XGLI_VIEW_A_API_VDC_WINDOW, evalApiVdcWindow, )
ITF3D_GET_API(getApiDcViewport, , const Xgl_bounds_d3d&, changeFlagA, XGLI_VIEW_A_API_DC_VIEWPORT, evalApiDcViewport, )

ITF3D_GET_DD(getVclipBoundsVdc, , const Xgl_bounds_d3d&, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_VCLIP_BOUNDS_VDC,ptrVclipBoundsVdc, )
ITF3D_GET_DD(getVclipBoundsCc, , const Xgl_bounds_d3d&, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_VCLIP_BOUNDS_CC,ptrVclipBoundsCc, )
ITF3D_GET_DD(getVclipBoundsDc, , const Xgl_bounds_d3d&, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_VCLIP_BOUNDS_DC,ptrVclipBoundsDc, )
ITF3D_GET_DD(getVclipActivity, , Xgl_clip_planes, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_VCLIP_ACTIVITY,ptrVclipActivity, )
ITF3D_GET_DD(getViewportDc, , const Xgl_bounds_d3d&, changeFlagA, nackFlagA, a, XGLI_VIEW_IDX_3D_A, XGLI_VIEW_IDX_A_VIEWPORT_DC,ptrViewportDc, )

ITF3D_GET_API(getApiVclipPlusW, , Xgl_boolean, changeFlagB, XGLI_VIEW_B_API_VCLIP_PLUS_W, evalApiVclipPlusW, )
ITF3D_GET_API(getApiDepthCueMode, , Xgl_depth_cue_mode, changeFlagB, XGLI_VIEW_B_API_DEPTH_CUE_MODE, evalApiDepthCueMode, )
ITF3D_GET_API(getApiHlhsrMode, , Xgl_hlhsr_mode, changeFlagB, XGLI_VIEW_B_API_HLHSR_MODE, evalApiHlhsrMode, )
ITF3D_GET_API(getApiJitterOffset, , const Xgl_pt_d2d&, changeFlagB, XGLI_VIEW_B_API_JITTER_OFFSET, evalApiJitterOffset, )

ITF3D_GET_DD(getLctoVdc, , XglTransform*, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_LC_TO_VDC,ptrLcToVdc, )
ITF3D_GET_DD(getVdcToLc, , XglTransform*, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_VDC_TO_LC,ptrVdcToLc, )
ITF3D_GET_DD(getCcToLc, , XglTransform*, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_CC_TO_LC,ptrCcToLc, )
ITF3D_GET_DD(getLcToDc, , XglTransform*, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_LC_TO_DC,ptrLcToDc, )
ITF3D_GET_DD(getMcToLc, , XglTransform*, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_MC_TO_LC,ptrMcToLc, )
ITF3D_GET_DD(getLcToMc, , XglTransform*, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_LC_TO_MC,ptrLcToMc, )
ITF3D_GET_DD(getLcToCc, , XglTransform*, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_LC_TO_CC,ptrLcToCc, )

ITF3D_GET_DD(getWcToMc, , XglTransform*, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_WC_TO_MC,ptrWcToMc, )
ITF3D_GET_DD(getWcToLc, , XglTransform*, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_WC_TO_LC,ptrWcToLc, )
ITF3D_GET_DD(getLcToIc, , XglTransform*, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_LC_TO_IC,ptrLcToIc, )
ITF3D_GET_DD(getIcToVdc, , XglTransform*, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_IC_TO_VDC,ptrIcToVdc, )
ITF3D_GET_DD(getVdcToWc, , XglTransform*, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_VDC_TO_WC,ptrVdcToWc, )
ITF3D_GET_DD(getCcToWc, , XglTransform*, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_CC_TO_WC,ptrCcToWc, )
ITF3D_GET_DD(getDcToLc, , XglTransform*, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_DC_TO_LC,ptrDcToLc, )
ITF3D_GET_DD(getDcToWc, , XglTransform*, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_DC_TO_WC,ptrDcToWc, )
ITF3D_GET_DD(getDcToMc, , XglTransform*, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_DC_TO_MC,ptrDcToMc, )
ITF3D_GET_DD(getLcToWc, , XglTransform*, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_LC_TO_WC,ptrLcToWc, )
ITF3D_GET_DD(getCcToMc, , XglTransform*, changeFlagB, nackFlagB, b, XGLI_VIEW_IDX_3D_B, XGLI_VIEW_IDX_B_CC_TO_MC,ptrCcToMc, )

ITF3D_GET_API(getApiLights, , const XglLight* const *, changeFlagC, XGLI_VIEW_C_API_LIGHTS, evalApiLights, )
ITF3D_GET_API(getApiMclipPlanes, , const Xgl_plane*, changeFlagC, XGLI_VIEW_C_API_MCLIP_PLANES, evalApiMclipPlanes, )
ITF3D_GET_API(getApiFaceCull, , Xgl_surf_cull_mode, changeFlagC, XGLI_VIEW_C_API_FACE_CULL, evalApiFaceCull, )
ITF3D_GET_API(getApiFaceDistinguish, , Xgl_boolean, changeFlagC, XGLI_VIEW_C_API_FACE_DISTINGUISH, evalApiFaceDistinguish, )
ITF3D_GET_API(getApiFrontIllum, , Xgl_surf_illumination, changeFlagC, XGLI_VIEW_C_API_FRONT_ILLUM, evalApiFrontIllum, )
ITF3D_GET_API(getApiBackIllum, , Xgl_surf_illumination, changeFlagC, XGLI_VIEW_C_API_BACK_ILLUM, evalApiBackIllum, )
ITF3D_GET_API(getApiSilhouetteEdge, , Xgl_boolean, changeFlagC, XGLI_VIEW_C_API_SILHOUETTE_EDGE, evalApiSilhouetteEdge, )
ITF3D_GET_VOID_API(getApiDcuePlanes, double plane[], void, changeFlagC, XGLI_VIEW_C_API_DCUE_PLANES, evalApiDcuePlanes, plane)

ITF3D_GET_DD(getLightsMc, , const XglLight* const *, changeFlagC, nackFlagC, c, XGLI_VIEW_IDX_3D_C, XGLI_VIEW_IDX_C_LIGHTS_MC,ptrLightsMc, )
ITF3D_GET_DD(getLightsLc, , const XglLight* const *, changeFlagC, nackFlagC, c, XGLI_VIEW_IDX_3D_C, XGLI_VIEW_IDX_C_LIGHTS_LC,ptrLightsLc, )
ITF3D_GET_DD(getEyeMc, , const Xgl_pt_d3d&, changeFlagC, nackFlagC, c, XGLI_VIEW_IDX_3D_C, XGLI_VIEW_IDX_C_EYE_MC,ptrEyeMc, )
ITF3D_GET_DD(getEyeLc, , const Xgl_pt_d3d&, changeFlagC, nackFlagC, c, XGLI_VIEW_IDX_3D_C, XGLI_VIEW_IDX_C_EYE_LC,ptrEyeLc, )
ITF3D_GET_DD(getEyeVdc, , const Xgl_pt_d3d&, changeFlagC, nackFlagC, c, XGLI_VIEW_IDX_3D_C, XGLI_VIEW_IDX_C_EYE_VDC,ptrEyeVdc, )
ITF3D_GET_DD(getEyeCc, , const Xgl_pt_d3d&, changeFlagC, nackFlagC, c, XGLI_VIEW_IDX_3D_C, XGLI_VIEW_IDX_C_EYE_CC,ptrEyeCc, )
ITF3D_GET_DD(getParallelProj, , Xgl_boolean, changeFlagC, nackFlagC, c, XGLI_VIEW_IDX_3D_C, XGLI_VIEW_IDX_C_PARALLEL_PROJ,ptrParallelProj, )
ITF3D_GET_DD(getMclipPlanesMc, , const Xgli_plane*, changeFlagC, nackFlagC, c, XGLI_VIEW_IDX_3D_C, XGLI_VIEW_IDX_C_MCLIP_PLANES_MC,ptrMclipPlanesMc, )
ITF3D_GET_DD(getMclipPlanesLc, , const Xgli_plane*, changeFlagC, nackFlagC, c, XGLI_VIEW_IDX_3D_C, XGLI_VIEW_IDX_C_MCLIP_PLANES_LC,ptrMclipPlanesLc, )
ITF3D_GET_DD(getMclipPlanesCc, , const Xgli_plane*, changeFlagC, nackFlagC, c, XGLI_VIEW_IDX_3D_C, XGLI_VIEW_IDX_C_MCLIP_PLANES_CC,ptrMclipPlanesCc, )
ITF3D_GET_DD(getMclipPlanesDc, , const Xgli_plane*, changeFlagC, nackFlagC, c, XGLI_VIEW_IDX_3D_C, XGLI_VIEW_IDX_C_MCLIP_PLANES_DC,ptrMclipPlanesDc, )
ITF3D_GET_VOID_DD(getDcuePlanesCc, double plane[], void, changeFlagC, nackFlagC, c, XGLI_VIEW_IDX_3D_C, XGLI_VIEW_IDX_C_DCUE_PLANES_CC,ptrDcuePlanesCc, plane)
ITF3D_GET_VOID_DD(getDcuePlanesDc, double plane[], void, changeFlagC, nackFlagC, c, XGLI_VIEW_IDX_3D_C, XGLI_VIEW_IDX_C_DCUE_PLANES_DC,ptrDcuePlanesDc, plane)
ITF3D_GET_DD(getViewCanonical, , Xgl_boolean, changeFlagC, nackFlagC, c, XGLI_VIEW_IDX_3D_C, XGLI_VIEW_IDX_C_VIEW_CANONICAL,ptrViewCanonical, )


//
// Functions for NURBS view cache.  The NURBS code caches its
// own derived data.  This data becomes invalid when the View
// (WC-to-VDC) Transform changes.  These functions indicate
// when the View Transform changes and clears the flag that
// indicates this event.  The NURBS view cache is unique
// because there is no derived data for it, and it only works
// when the incoming data is from MC.
//
inline Xgl_boolean XglViewGrp3dItf::changedNurbsViewCache()
{
    TRACE("XglViewGrp3dItf::changedNurbsViewCache");

    if (changeFlagC & XGLI_VIEW_C_NURBS_VIEW_CACHE) {
	return TRUE;
    }
    else {
	return FALSE;
    }
}

inline void XglViewGrp3dItf::clearNurbsViewCache()
{
    TRACE("XglViewGrp3dItf::clearNurbsViewCache");

    changeFlagC &= ~XGLI_VIEW_C_NURBS_VIEW_CACHE;
}


//
// Functions to manipulate the current coordinate system.
//
inline Xgli_li1_3d_coord_sys XglViewGrp3dItf::getCurCoordSys() const
{
    TRACE("XglViewGrp3dItf::getCurCoordSys");

    return viewCache3d->getCurCoordSys();
}

inline void XglViewGrp3dItf::setCurCoordSys(Xgli_li1_3d_coord_sys coord_sys)
{
    TRACE("XglViewGrp3dItf::setCurCoordSys");

    viewCache3d->setCurCoordSys(coord_sys);
}

inline void XglViewGrp3dItf::pushCurCoordSys()
{
    TRACE("XglViewGrp3dItf::pushCurCoordSys");

    viewCache3d->pushCurCoordSys();
}

inline Xgli_li1_3d_coord_sys XglViewGrp3dItf::popCurCoordSys()
{
    TRACE("XglViewGrp3dItf::popCurCoordSys");

    return viewCache3d->popCurCoordSys();
}


//
// Functions for view concern objects
//
inline XglViewConcern3d* XglViewGrp3dItf::createViewConcern
			(const Xgli_view_flag_3d& view_flag_3d)
{
    TRACE("XglViewGrp3dItf::createViewConcern");

    return new XglViewConcern3d(viewCache3d, view_flag_3d);
}

inline void XglViewGrp3dItf::setViewConcern
			(XglViewConcern3d*		concern,
			 const Xgli_view_flag_3d&	view_flag_3d)
{
    TRACE("XglViewGrp3dItf::setViewConcern");

    viewCache3d->setConcern (concern, view_flag_3d);
}

inline void XglViewGrp3dItf::destroyViewConcern (XglViewConcern3d* concern)
{
    TRACE("XglViewGrp3dItf::destroyViewConcern");

    XGLI_DELETE(concern);
}

#endif	// XGL_INTERNAL

#ifdef XGL_CORE

//
// Function for transferring change flags from cache
//
inline void XglViewGrp3dItf::markChangeFlag()
{
    TRACE("XglViewGrp3dItf::markChangeFlag");

    changeFlagA |= viewCache3d->changeFlagA;
    changeFlagB |= viewCache3d->changeFlagB;
    changeFlagC |= viewCache3d->changeFlagC;
}

//
// Function for clearing change flags in cache
//
inline void XglViewGrp3dItf::clearSrcChangeFlag()
{
    TRACE("XglViewGrp3dItf::clearSrcChangeFlag");

    viewCache3d->changeFlagA = NULL;
    viewCache3d->changeFlagB = NULL;
    viewCache3d->changeFlagC = NULL;
}

#endif  // XGL_CORE

#endif  /* _XGLI_VIEWGRP3DITF_H */
