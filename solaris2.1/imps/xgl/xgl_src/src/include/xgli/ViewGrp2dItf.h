/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_VIEWGRP2DITF_H
#define _XGLI_VIEWGRP2DITF_H

#pragma ident   "@(#)ViewGrp2dItf.h 1.16     92/10/23 SMI"

#include "xgli/ViewCache2d.h"
#include "xgli/ViewConcern2d.h"
#include "xgli/ViewGrp2d.h"
#include "xgli/utils.h"

class XglContext2d;
class XglTransform;

/****
 *
 * XglViewGrp2dItf is the class that provides the interface to the 2D view
 * model derived data from device and software pipelines.  It is a leaf node
 * in the class hierarchy.
 *
 * An object of this class consists of functions that describe when derived
 * data have changed and functions for getting evaluated individual derived 
 * data items.  If an individual item has changed, a pipeline with retained
 * state should get that item and reload it.  The act of getting an item 
 * does not necessarily cause a recalculation because the item may already
 * have been evaluated: the 2D view cache automatically keeps track of what
 * needs to be recalculated and defers the calculation until necessary.
 *
 ****/
class XglViewGrp2dItf : public XglViewGrp2d {

#ifdef XGL_INTERNAL
    // XglPipeCtx2d and XglContext2d can call constructor and destructor.
    //
    friend	class XglPipeCtx2d;
    friend	class XglContext2d;
#endif

public:

#ifdef XGL_INTERNAL
    //
    // Function to determine whether any items of concern have changed.
    // Upon entry to LI1, a pipeline must call this function before 
    // calling any other changed...() function.
    //
    Xgl_boolean		changedComposite(const XglViewConcern2d*);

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

    const Xgl_bounds_d2d&	getApiVclipBounds();
    const Xgl_bounds_d2d&	getApiVdcWindow();
    const Xgl_bounds_d2d&	getApiDcViewport();

    const Xgl_bounds_d2d&	getVclipBoundsVdc();
    const Xgl_bounds_d2d&	getVclipBoundsCc();
    const Xgl_bounds_d2d&	getVclipBoundsDc();
	  Xgl_clip_planes	getVclipActivity();
    const Xgl_bounds_d2d&	getViewportDc();

    //
    // Functions to manipulate the current coordinate system.
    //
    Xgli_li1_2d_coord_sys	getCurCoordSys() const;
    void			setCurCoordSys(Xgli_li1_2d_coord_sys);
    void			pushCurCoordSys();
    Xgli_li1_2d_coord_sys	popCurCoordSys();

    //
    // Functions for view concern objects
    //
    XglViewConcern2d*	createViewConcern (const Xgl_usgn32);
    void		setViewConcern (XglViewConcern2d*, const Xgl_usgn32);
    void		destroyViewConcern (XglViewConcern2d*);
    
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
    XglViewGrp2dItf(XglContext2d*);
    virtual ~XglViewGrp2dItf();

    // View cache containing all derived data.
    //
    XglViewCache2d*	viewCache2d;

    // Coordinate system handled by the Device Pipeline last time.
    //
    Xgli_li1_2d_coord_sys   prevCoordSys;

    // Flag for recording changes in values of derived data.
    //
    Xgl_usgn32		changeFlagA;

    // Flag for recording uNACKnowledged changes in coordinate systems
    //
    Xgl_usgn32		nackFlagA;

private:
    // XglViewGrp2dItf is a leaf node; do not need to reserve space for
    // possible future addition of features and preservation of forward
    // link compatibility:
    //
    // void* viewGrp2dItfReserved;
};


#ifdef XGL_INTERNAL

//
// changedComposite determines whether any items of concern have changed.
// Upon entry to LI1, a pipeline must call this function before calling 
// any other member functions.
//
inline Xgl_boolean XglViewGrp2dItf::changedComposite
			(const XglViewConcern2d* view_concern)
{
    TRACE("XglViewGrp2dItf::changedComposite");

    register Xgl_usgn32  flag;

    if (viewCache2d->curCoordSys != prevCoordSys) {
	flag = viewCache2d->coordSysChangeFlag
			[prevCoordSys][viewCache2d->curCoordSys];
	nackFlagA |= flag;
	prevCoordSys = viewCache2d->curCoordSys;
    }

    flag = view_concern->concernFlag[viewCache2d->curCoordSys];
    if (flag & (changeFlagA | nackFlagA)) {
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
inline void XglViewGrp2dItf::setComposite()
{
    TRACE("XglViewGrp2dItf::setComposite");

    changeFlagA = XGLI_VIEW_A_INVALIDATE_ALL;
}


//
// Macros that define functions for change status and get operations
//

// ITF2D_CHG_API defines functions for acquiring change status of API data.
// FUNC is the name of the function that determines when a change has occurred.
// CHG_FLAG is the name of the flag that records changes.
// FLAG_MASK is the name of the flag mask with the prefix "XGLI_VIEW_A_API_".
//
#define	ITF2D_CHG_API(FUNC, CHG_FLAG, FLAG_MASK) \
inline Xgl_boolean XglViewGrp2dItf::FUNC() \
{ \
    TRACE("XglViewGrp2dItf::Func"); \
 \
    if (CHG_FLAG & FLAG_MASK) { \
	return TRUE; \
    } \
    else { \
	return FALSE; \
    } \
} \

// ITF2D_CHG_DD defines functions for acquiring change status of derived data.
// FUNC is the name of the function that determines when a change has occurred.
// CHG_FLAG is the name of the flag that records changes caused by the
//     application setting attributes.
// NACK_FLAG is the name of the flag that records changes caused by a
//     switch in coordinate systems.
// DD_IDX is the name of the derived data index of the individual item.
// DD_PTR is the name of the pointer to the derived data evaluation function
//     of the individual item.
//
#define ITF2D_CHG_DD(FUNC, CHG_FLAG, NACK_FLAG, DD_IDX, DD_PTR) \
inline Xgl_boolean XglViewGrp2dItf::FUNC() \
{ \
    TRACE("XglViewGrp2dItf::Func"); \
 \
    Xgl_usgn32	flag_mask; \
    flag_mask = viewCache2d-> \
		    config[viewCache2d->curCoordSys].flagTable[DD_IDX]; \
    NACK_FLAG &= ~flag_mask; \
 \
    if ((CHG_FLAG & flag_mask) || \
	(DD_PTR != \
	    viewCache2d->config[viewCache2d->curCoordSys].DD_PTR)) { \
	return TRUE; \
    } \
    else { \
	return FALSE; \
    } \
} \

// ITF2D_GET_API defines functions for getting API data.
// FUNC is the name of the function that gets an API data item.
// FORMAL_ARGS is the list of formal arguments of FUNC.
// RET_TYPE is the return type of FUNC.
// CHG_FLAG is the name of the flag that records changes.
// FLAG_MASK is the name of the flag mask with the prefix "XGLI_VIEW_A_API_".
// EVAL_FUNC is the name of the evaluation function.
// ACTUAL_ARGS is the list of actual arguments of EVAL_FUNC.
//
#define ITF2D_GET_API(FUNC, FORMAL_ARGS, RET_TYPE, CHG_FLAG, FLAG_MASK, EVAL_FUNC, ACTUAL_ARGS) \
inline RET_TYPE XglViewGrp2dItf::FUNC(FORMAL_ARGS) \
{ \
    TRACE("XglViewGrp2dItf::Func"); \
 \
    CHG_FLAG &= ~FLAG_MASK; \
    return (RET_TYPE)(viewCache2d->EVAL_FUNC(ACTUAL_ARGS)); \
} \

// ITF2D_GET_DD defines functions for getting derived data.
// FUNC is the name of the function that gets derived data item.
// FORMAL_ARGS is the list of formal arguments of FUNC.
// RET_TYPE is the return type of FUNC.
// CHG_FLAG is the name of the flag that records changes caused by the
//     application setting attributes.
// NACK_FLAG is the name of the flag that records changes caused by a
//     switch in coordinate systems.
// DD_IDX is the name of the derived data index of the individual item.
// DD_PTR is the name of the pointer to the derived data evaluation function
//     of the individual item.
// ACTUAL_ARGS is the list of actual arguments of the evaluation function
//     pointed to by DD_PTR.
//
#define ITF2D_GET_DD(FUNC, FORMAL_ARGS, RET_TYPE, CHG_FLAG, NACK_FLAG, DD_IDX, DD_PTR, ACTUAL_ARGS) \
inline RET_TYPE XglViewGrp2dItf::FUNC(FORMAL_ARGS) \
{ \
    TRACE("XglViewGrp2dItf::Func"); \
 \
    Xgl_usgn32	flag_mask; \
    flag_mask = viewCache2d-> \
		    config[viewCache2d->curCoordSys].flagTable[DD_IDX]; \
    CHG_FLAG &= ~flag_mask; \
 \
    DD_PTR = viewCache2d->config[viewCache2d->curCoordSys].DD_PTR; \
    return (RET_TYPE)((viewCache2d->*DD_PTR)(ACTUAL_ARGS)); \
} \


//
// Functions to determine whether an individual derived data item has
// changed.  These can be called after calling changedComposite.
//

ITF2D_CHG_API(changedApiMcToGmc, changeFlagA, XGLI_VIEW_A_API_MC_TO_GMC)
ITF2D_CHG_API(changedApiGmcToWc, changeFlagA, XGLI_VIEW_A_API_GMC_TO_WC)
ITF2D_CHG_API(changedApiWcToVdc, changeFlagA, XGLI_VIEW_A_API_WC_TO_VDC)
ITF2D_CHG_API(changedApiVclipActivity, changeFlagA, XGLI_VIEW_A_API_VCLIP_ACTIVITY)
ITF2D_CHG_API(changedApiVdcOrientation, changeFlagA, XGLI_VIEW_A_API_VDC_ORIENTATION)
ITF2D_CHG_API(changedApiVdcMap, changeFlagA, XGLI_VIEW_A_API_VDC_MAP)

ITF2D_CHG_DD(changedMcToDc, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_MC_TO_DC, ptrMcToDc)
ITF2D_CHG_DD(changedMcToCc, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_MC_TO_CC, ptrMcToCc)
ITF2D_CHG_DD(changedCcToDc, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_CC_TO_DC, ptrCcToDc)
ITF2D_CHG_DD(changedMcToWc, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_MC_TO_WC, ptrMcToWc)
ITF2D_CHG_DD(changedVdcToCc, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_VDC_TO_CC, ptrVdcToCc)
ITF2D_CHG_DD(changedCcToVdc, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_CC_TO_VDC, ptrCcToVdc)
ITF2D_CHG_DD(changedWcToCc, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_WC_TO_CC, ptrWcToCc)
ITF2D_CHG_DD(changedVdcToDc, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_VDC_TO_DC, ptrVdcToDc)
ITF2D_CHG_DD(changedDcToVdc, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_DC_TO_VDC, ptrDcToVdc)
ITF2D_CHG_DD(changedWcToDc, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_WC_TO_DC, ptrWcToDc)
ITF2D_CHG_DD(changedDcToCc, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_DC_TO_CC, ptrDcToCc)
ITF2D_CHG_DD(changedMcToVdc, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_MC_TO_VDC, ptrMcToVdc)
ITF2D_CHG_DD(changedMcToGmc, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_MC_TO_GMC, ptrMcToGmc)
ITF2D_CHG_DD(changedGmcToWc, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_GMC_TO_WC, ptrGmcToWc)
ITF2D_CHG_DD(changedWcToVdc, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_WC_TO_VDC, ptrWcToVdc)

ITF2D_CHG_API(changedApiVclipBounds, changeFlagA, XGLI_VIEW_A_API_VCLIP_BOUNDS)
ITF2D_CHG_API(changedApiVdcWindow, changeFlagA, XGLI_VIEW_A_API_VDC_WINDOW)
ITF2D_CHG_API(changedApiDcViewport, changeFlagA, XGLI_VIEW_A_API_DC_VIEWPORT)

ITF2D_CHG_DD(changedVclipBoundsVdc, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_VCLIP_BOUNDS_VDC, ptrVclipBoundsVdc)
ITF2D_CHG_DD(changedVclipBoundsCc, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_VCLIP_BOUNDS_CC, ptrVclipBoundsCc)
ITF2D_CHG_DD(changedVclipBoundsDc, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_VCLIP_BOUNDS_DC, ptrVclipBoundsDc)
ITF2D_CHG_DD(changedVclipActivity, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_VCLIP_ACTIVITY, ptrVclipActivity)
ITF2D_CHG_DD(changedViewportDc, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_VIEWPORT_DC, ptrViewportDc)


//
// Functions to get a derived data item.  These can be called after 
// calling changedComposite.
//

ITF2D_GET_API(getApiMcToGmc, , XglTransform*, changeFlagA, XGLI_VIEW_A_API_MC_TO_GMC, evalApiMcToGmc, )
ITF2D_GET_API(getApiGmcToWc, , XglTransform*, changeFlagA, XGLI_VIEW_A_API_GMC_TO_WC, evalApiGmcToWc, )
ITF2D_GET_API(getApiWcToVdc, , XglTransform*, changeFlagA, XGLI_VIEW_A_API_WC_TO_VDC, evalApiWcToVdc, )
ITF2D_GET_API(getApiVclipActivity, , Xgl_clip_planes, changeFlagA, XGLI_VIEW_A_API_VCLIP_ACTIVITY, evalApiVclipActivity, )
ITF2D_GET_API(getApiVdcOrientation, , Xgl_vdc_orientation, changeFlagA, XGLI_VIEW_A_API_VDC_ORIENTATION, evalApiVdcOrientation, )
ITF2D_GET_API(getApiVdcMap, , Xgl_vdc_map, changeFlagA, XGLI_VIEW_A_API_VDC_MAP, evalApiVdcMap, )

ITF2D_GET_DD(getMcToDc, , XglTransform*, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_MC_TO_DC,ptrMcToDc, )
ITF2D_GET_DD(getMcToCc, , XglTransform*, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_MC_TO_CC,ptrMcToCc, )
ITF2D_GET_DD(getCcToDc, , XglTransform*, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_CC_TO_DC,ptrCcToDc, )
ITF2D_GET_DD(getMcToWc, , XglTransform*, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_MC_TO_WC,ptrMcToWc, )
ITF2D_GET_DD(getVdcToCc, , XglTransform*, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_VDC_TO_CC,ptrVdcToCc, )
ITF2D_GET_DD(getCcToVdc, , XglTransform*, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_CC_TO_VDC,ptrCcToVdc, )
ITF2D_GET_DD(getWcToCc, , XglTransform*, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_WC_TO_CC,ptrWcToCc, )
ITF2D_GET_DD(getVdcToDc, , XglTransform*, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_VDC_TO_DC,ptrVdcToDc, )
ITF2D_GET_DD(getDcToVdc, , XglTransform*, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_DC_TO_VDC,ptrDcToVdc, )
ITF2D_GET_DD(getWcToDc, , XglTransform*, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_WC_TO_DC,ptrWcToDc, )
ITF2D_GET_DD(getDcToCc, , XglTransform*, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_DC_TO_CC,ptrDcToCc, )
ITF2D_GET_DD(getMcToVdc, , XglTransform*, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_MC_TO_VDC,ptrMcToVdc, )
ITF2D_GET_DD(getMcToGmc, , XglTransform*, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_MC_TO_GMC,ptrMcToGmc, )
ITF2D_GET_DD(getGmcToWc, , XglTransform*, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_GMC_TO_WC,ptrGmcToWc, )
ITF2D_GET_DD(getWcToVdc, , XglTransform*, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_WC_TO_VDC,ptrWcToVdc, )

ITF2D_GET_API(getApiVclipBounds, , const Xgl_bounds_d2d&, changeFlagA, XGLI_VIEW_A_API_VCLIP_BOUNDS, evalApiVclipBounds, )
ITF2D_GET_API(getApiVdcWindow, , const Xgl_bounds_d2d&, changeFlagA, XGLI_VIEW_A_API_VDC_WINDOW, evalApiVdcWindow, )
ITF2D_GET_API(getApiDcViewport, , const Xgl_bounds_d2d&, changeFlagA, XGLI_VIEW_A_API_DC_VIEWPORT, evalApiDcViewport, )

ITF2D_GET_DD(getVclipBoundsVdc, , const Xgl_bounds_d2d&, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_VCLIP_BOUNDS_VDC,ptrVclipBoundsVdc, )
ITF2D_GET_DD(getVclipBoundsCc, , const Xgl_bounds_d2d&, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_VCLIP_BOUNDS_CC,ptrVclipBoundsCc, )
ITF2D_GET_DD(getVclipBoundsDc, , const Xgl_bounds_d2d&, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_VCLIP_BOUNDS_DC,ptrVclipBoundsDc, )
ITF2D_GET_DD(getVclipActivity, , Xgl_clip_planes, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_VCLIP_ACTIVITY,ptrVclipActivity, )
ITF2D_GET_DD(getViewportDc, , const Xgl_bounds_d2d&, changeFlagA, nackFlagA, XGLI_VIEW_IDX_A_VIEWPORT_DC,ptrViewportDc, )


//
// Functions to manipulate the current coordinate system.
//
inline Xgli_li1_2d_coord_sys XglViewGrp2dItf::getCurCoordSys() const
{
    TRACE("XglViewGrp2dItf::getCurCoordSys");

    return viewCache2d->getCurCoordSys();
}

inline void XglViewGrp2dItf::setCurCoordSys(Xgli_li1_2d_coord_sys coord_sys)
{
    TRACE("XglViewGrp2dItf::setCurCoordSys");

    viewCache2d->setCurCoordSys(coord_sys);
}

inline void XglViewGrp2dItf::pushCurCoordSys()
{
    TRACE("XglViewGrp2dItf::pushCurCoordSys");

    viewCache2d->pushCurCoordSys();
}

inline Xgli_li1_2d_coord_sys XglViewGrp2dItf::popCurCoordSys()
{
    TRACE("XglViewGrp2dItf::popCurCoordSys");

    return viewCache2d->popCurCoordSys();
}


//
// Functions for view concern objects
//
inline XglViewConcern2d* XglViewGrp2dItf::createViewConcern 
			(const Xgl_usgn32 view_flag_2d)
{
    TRACE("XglViewGrp2dItf::createViewConcern");

    return new XglViewConcern2d(viewCache2d, view_flag_2d);
}

inline void XglViewGrp2dItf::setViewConcern (XglViewConcern2d*	concern,
				      const Xgl_usgn32	view_flag_2d)
{
    TRACE("XglViewGrp2dItf::setViewConcern");

    viewCache2d->setConcern (concern, view_flag_2d);
}

inline void XglViewGrp2dItf::destroyViewConcern (XglViewConcern2d* concern)
{
    TRACE("XglViewGrp2dItf::destroyViewConcern");

    XGLI_DELETE(concern);
}

#endif	// XGL_INTERNAL

#ifdef XGL_CORE

//
// Function for transferring change flags from cache
//
inline void XglViewGrp2dItf::markChangeFlag()
{
    TRACE("XglViewGrp2dItf::markChangeFlag");

    changeFlagA |= viewCache2d->changeFlagA;
}

//
// Function for clearing change flags in cache
//
inline void XglViewGrp2dItf::clearSrcChangeFlag()
{
    TRACE("XglViewGrp2dItf::clearSrcChangeFlag");

    viewCache2d->changeFlagA = NULL;
}

#endif  // XGL_CORE

#endif  /* _XGLI_VIEWGRP2DITF_H */
