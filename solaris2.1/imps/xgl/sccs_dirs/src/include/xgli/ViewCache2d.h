/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_VIEWCACHE2D_H
#define _XGLI_VIEWCACHE2D_H

#pragma ident	"@(#)ViewCache2d.h 1.12     92/10/23 SMI"

#include "xgli/ViewCache.h"
#include "xgli/ViewGrp2dConfig.h"

class XglContext2d;
class XglViewConcern2d;
class XglViewGrp2dConfig;

/****
 *
 * XglViewCache2d is the class that maintains the 2D view model derived data.
 * It is a leaf node in the class hierarchy.
 *
 * An object of this class stores the cached data required by pipelines.
 * Evaluation of this data is deferred until a pipeline or the application
 * (via the context) requires access.  Pipelines can access this data
 * directly from objects of this class, but they should gain access via an
 * XglViewGrp2dItf object.  A 2D context can access evaluation functions
 * for derived data exposed at the API.
 *
 * XglViewCache2d consists of the cached data, functions for evaluating
 * this data at access time, and some configurational information.
 * Geometry can enter LI1 from a number of coordinate systems besides
 * MC.  For each coordinate system, a XglViewGrp2dConfig object describes 
 * how to access the cached data in the manner appropriate for the coordinate
 * system.  The XglViewGrp2dItf object belonging to a device pipeline is
 * the interface to the cached data.  The interface object applies the
 * configurational information for the current coordinate system of the
 * incoming geometry to access the appropriate cached data.
 *
 ***/
class XglViewCache2d : public XglViewCache {

    // XglContext2d can access the constructor and destructor.
    // XglViewGrp2dItf can access all eval...() and coord sys stack operators.
    // XglViewConcern2d can access setConcern().
    //
    friend	class XglContext2d;
    friend	class XglViewGrp2dItf;
    friend	class XglViewConcern2d;

public:

#ifdef XGL_INTERNAL
    //
    // Functions for getting data items
    //
    const Xgl_bounds_d2d&	getApiVclipBounds();
    const Xgl_bounds_d2d&	getApiVdcWindow();
    const Xgl_bounds_d2d&	getApiDcViewport();

    const Xgl_bounds_d2d&	getVclipBoundsVdc();
    const Xgl_bounds_d2d&	getVclipBoundsCc();
    const Xgl_bounds_d2d&	getVclipBoundsDc();
	  Xgl_clip_planes	getVclipActivity();
    const Xgl_bounds_d2d&	getViewportDc();

#endif  // XGL_INTERNAL

private:
    XglViewCache2d(XglContext2d*);
    virtual ~XglViewCache2d();

    //
    // Derived data specific to 2D
    //
    Xgl_bounds_d2d	vclipBoundsVdc;
    Xgl_bounds_d2d	vclipBoundsCc;
    Xgl_bounds_d2d	vclipBoundsDc;
    Xgl_clip_planes	vclipActivity;
    Xgl_bounds_d2d	viewportDc;

    //
    // Internal data
    //

    // Current coordinate system of incoming geometry.  The interface object
    // sets this when the device pipeline checks to see if any cached data
    // of concern has changed.
    //
    Xgli_li1_2d_coord_sys	curCoordSys;

    // Coordinate system stack and index to the top.
    //
    Xgli_li1_2d_coord_sys	coordSysStack[XGLI_COORD_SYS_STACK_MAX_SIZE];
    Xgl_usgn32			coordSysStackTop;

    // List of configurations, one for each coordinated system from which
    // incoming geometry can enter LI1.
    //
    static XglViewGrp2dConfig	config[XGLI_LI1_2D_COORD_SYS_NUM];

    // Matrix of flags: the row (left) index is the previous coordinate
    // system of incoming geometry; the column (right) index is the 
    // current coordinate system.  Each flag in the matrix describes
    // which derived data items are different between a pair of coordinate
    // systems.  These items are the ones that may have changed because
    // of a change in coordinate systems.
    //
    static Xgl_usgn32		coordSysChangeFlag[XGLI_LI1_2D_COORD_SYS_NUM]
						  [XGLI_LI1_2D_COORD_SYS_NUM];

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
    const   Xgl_bounds_d2d&	evalApiVclipBounds();
    const   Xgl_bounds_d2d&	evalApiVdcWindow();
    const   Xgl_bounds_d2d&	evalApiDcViewport();

	    Xgl_bounds_d2d&	evalVclipBoundsVdc();
	    Xgl_bounds_d2d&	evalVclipBoundsCc();
	    Xgl_bounds_d2d&	evalVclipBoundsDc();
	    Xgl_clip_planes	evalVclipActivity();
	    Xgl_bounds_d2d&	evalViewportDc();

    //
    // Functions to manipulate the current coordinate system.
    //
    Xgli_li1_2d_coord_sys	getCurCoordSys() const;
    void			setCurCoordSys(Xgli_li1_2d_coord_sys);
    void			pushCurCoordSys();
    Xgli_li1_2d_coord_sys	popCurCoordSys();

    //
    // Function to set up interface flags.
    //
    void	setConcern (XglViewConcern2d*, const Xgl_usgn32) const;

#ifdef XGL_CORE
    //
    // Internal functions
    //
    static void	setFlagTable 
			(Xgl_usgn32		flag_table[],
			 const Xgl_usgn32	domain,
			 const Xgl_usgn32	range);
    void	setConcernFlag 
			(Xgl_usgn32&		concern_flag,
			 const Xgl_usgn32	view_flag_2d,
			 const Xgl_usgn32	flag_table[]) const;
    static void	setCoordSysChangeFlag 
			(const Xgli_li1_2d_coord_sys	coord_sys_0,
			 const Xgl_usgn32		flag_table_0[],
			 const Xgli_li1_2d_coord_sys	coord_sys_1,
			 const Xgl_usgn32		flag_table_1[]);
#endif  // XGL_CORE
#endif  // XGL_INTERNAL

private:
    // XglViewCache2d is a leaf node; do not need to reserve space for
    // possible future addition of features and preservation of forward
    // link compatibility:
    //
    // void* viewCache2dReserved;
};


#ifdef XGL_CORE

//
// Macros that set up flag tables, evaluation function pointers, and flags.
//

// CACHE2D_SET_API sets up the flag table for API data.
// COORD_SYS is the coordinate system of the incoming geometry.
// FLAG_MASK is the flag mask with the prefix "XGLI_VIEW_A_API_:
//
#define CACHE2D_SET_API(COORD_SYS, FLAG_MASK) \
setFlagTable (config[COORD_SYS].flagTable, FLAG_MASK, FLAG_MASK); \

// CACHE2D_SET_DD sets up the flag table and the configuration for derived data.
// COORD_SYS is the coordinate system of the incoming geometry.
// DOMAIN is the flag mask of the virtual derived data item.
// RANGE is the flag mask of the actual derived data item adjusted for the 
//    coordinate system.
// DD_PTR is the name of the pointer to the evaluation function for the 
//    derived data item adjusted for the coordinate system.
// EVAL_FUNC is the name of the evaluation function for the derived data item
//    adjusted for the coordinate system.
//
#define CACHE2D_SET_DD(COORD_SYS, DOMAIN, RANGE, DD_PTR, EVAL_FUNC) \
setFlagTable (config[COORD_SYS].flagTable, DOMAIN, RANGE); \
config[COORD_SYS].DD_PTR = XglViewCache2d::EVAL_FUNC; \

#endif  // XGL_CORE

#ifdef XGL_INTERNAL

//
// Macro that defines functions for getting items
//

// CACHE2D_GET defines functions for getting data.
// FUNC is the name of the function that gets an API data item.
// FORMAL_ARGS is the list of formal arguments of FUNC.
// RET_TYPE is the return type of FUNC.
// EVAL_FUNC is the name of the evaluation function.
// ACTUAL_ARGS is the list of actual arguments of EVAL_FUNC.
//
#define CACHE2D_GET(FUNC, FORMAL_ARGS, RET_TYPE, EVAL_FUNC, ACTUAL_ARGS) \
inline RET_TYPE XglViewCache2d::FUNC(FORMAL_ARGS) \
{ \
    TRACE("XglViewCache2d::Func"); \
 \
    return (RET_TYPE)(EVAL_FUNC(ACTUAL_ARGS)); \
} \

//
// Functions for getting data items
//
CACHE2D_GET(getApiVclipBounds, , const Xgl_bounds_d2d&, evalApiVclipBounds, )
CACHE2D_GET(getApiVdcWindow, , const Xgl_bounds_d2d&, evalApiVdcWindow, )
CACHE2D_GET(getApiDcViewport, , const Xgl_bounds_d2d&, evalApiDcViewport, )

CACHE2D_GET(getVclipBoundsVdc, , const Xgl_bounds_d2d&, evalVclipBoundsVdc, )
CACHE2D_GET(getVclipBoundsCc, , const Xgl_bounds_d2d&, evalVclipBoundsCc, )
CACHE2D_GET(getVclipBoundsDc, , const Xgl_bounds_d2d&, evalVclipBoundsDc, )
CACHE2D_GET(getVclipActivity, , Xgl_clip_planes, evalVclipActivity, )
CACHE2D_GET(getViewportDc, , const Xgl_bounds_d2d&, evalViewportDc, )

#endif  // XGL_INTERNAL

#endif  /* _XGLI_VIEWCACHE2D_H */
