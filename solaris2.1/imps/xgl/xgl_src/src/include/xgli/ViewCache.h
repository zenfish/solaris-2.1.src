/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_VIEWCACHE_H
#define _XGLI_VIEWCACHE_H

#pragma ident	"@(#)ViewCache.h	1.12	92/10/23 SMI"

#include "xgli/DbgObject.h"
#include "xgli/View.h"

class XglTransform;


/****
 *
 * XglViewCache is the base class of the view model derived data.  It is
 * the abstract class from which XglViewCache2d and XglViewCache3d are
 * derived.  XglViewCache defines the data and functions common to the
 * 2D and 3D classes.
 *
 ***/
class XglViewCache : public XglDbgObject {

    // XglContext can access evalMcToWc() and evalMcToDc().
    //
    friend	class XglContext;

    // These classes can access the constructor and destructor.
    //
    friend	class XglContext2d;
    friend	class XglContext3d;

    // These classes can access eval...().
    //
    friend	class XglViewGrp2dItf;
    friend	class XglViewGrp3dItf;

public:

#ifdef XGL_INTERNAL
    //
    // Functions for getting data items
    //
    XglTransform*	getApiMcToGmc();
    XglTransform*	getApiGmcToWc();
    XglTransform*	getApiWcToVdc();
    Xgl_clip_planes	getApiVclipActivity();
    Xgl_vdc_orientation	getApiVdcOrientation();
    Xgl_vdc_map		getApiVdcMap();

    XglTransform*	getMcToDc();
    XglTransform*	getMcToCc();
    XglTransform*	getCcToDc();
    XglTransform*	getMcToWc();
    XglTransform*	getVdcToCc();
    XglTransform*	getCcToVdc();
    XglTransform*	getWcToCc();
    XglTransform*	getVdcToDc();
    XglTransform*	getDcToVdc();
    XglTransform*	getWcToDc();
    XglTransform*	getDcToCc();
    XglTransform*	getMcToVdc();

#endif  // XGL_INTERNAL

protected:
    XglViewCache(XglContext*);
    virtual ~XglViewCache();

    //
    // Invalidity state of the individual transforms and structures
    //
    Xgl_usgn32		invalidFlagA;

    //
    // Flag for recording which items have changed to inform pipelines later
    //
    Xgl_usgn32		changeFlagA;

    //
    // Transforms for points
    //
    XglTransform*	ident;		// I
    XglTransform*	mcToDc;		// M(VD)
    XglTransform*	mcToCc;		// M(VC)
    XglTransform*	ccToDc;		// (C^-1)D

    //
    // Transforms for clip planes (and lights and eye for 3D)
    //
    XglTransform*	mcToWc;		// M = LK
    XglTransform*	vdcToCc;	// C
    XglTransform*	ccToVdc;	// C^-1
    XglTransform*	wcToCc;		// VC
    XglTransform*	vdcToDc;	// D
    XglTransform*	dcToVdc;	// D^-1
    XglTransform*	wcToDc;		// VD
    XglTransform*	dcToCc;		// (D^-1)C
    XglTransform*	mcToVdc;	// MV
    //  XglTransform*   mcToGmc;        // L: maintained by context
    //  XglTransform*   gmcToWc;        // K: maintained by context
    //  XglTransform*   wcToVdc;        // V: maintained by context

    //
    // Pointer to context
    //
    XglContext*		ctx;

    //
    // Virtual evaluation functions
    //
    virtual XglTransform*	evalVdcToCc() = 0;
    virtual XglTransform*	evalVdcToDc() = 0;

    //
    // Function to invalidate cached data
    //
    virtual void		invalidateData(const Xgli_view_flag_3d&) = 0;

    //
    // Function to set view model data type
    //
    virtual void		setViewModelDataType(const Xgl_data_type) = 0;

#ifdef XGL_INTERNAL
    //
    // Evaluation functions
    //
    XglTransform*		evalApiMcToGmc();
    XglTransform*		evalApiGmcToWc();
    XglTransform*		evalApiWcToVdc();
    Xgl_clip_planes		evalApiVclipActivity();
    Xgl_vdc_orientation		evalApiVdcOrientation();
    Xgl_vdc_map			evalApiVdcMap();

    XglTransform*		evalIdent();
    XglTransform*		evalMcToDc();
    XglTransform*		evalMcToCc();
    XglTransform*		evalCcToDc();

    XglTransform*		evalMcToWc();
    XglTransform*		evalCcToVdc();
    XglTransform*		evalWcToCc();
    XglTransform*		evalDcToVdc();
    XglTransform*		evalWcToDc();
    XglTransform*		evalDcToCc();
    XglTransform*		evalMcToVdc();

#ifdef XGL_CORE
    //
    // Internal functions
    //
    static Xgl_usgn32	leastSigOnBitPosition (const Xgl_usgn32 flag);

#endif  // XGL_CORE
#endif  // XGL_INTERNAL

private:
    //
    // Reserved for possible future addition of features and preservation
    // of forward link compatibility.
    //
    void*	viewCacheReserved;
};


#ifdef XGL_INTERNAL

//
// Macro that defines functions for getting items
//

// CACHE_GET defines functions for getting data.
// FUNC is the name of the function that gets an API data item.
// FORMAL_ARGS is the list of formal arguments of FUNC.
// RET_TYPE is the return type of FUNC.
// EVAL_FUNC is the name of the evaluation function.
// ACTUAL_ARGS is the list of actual arguments of EVAL_FUNC.
//
#define CACHE_GET(FUNC, FORMAL_ARGS, RET_TYPE, EVAL_FUNC, ACTUAL_ARGS) \
inline RET_TYPE XglViewCache::FUNC(FORMAL_ARGS) \
{ \
    TRACE("XglViewCache::Func"); \
 \
    return (RET_TYPE)(EVAL_FUNC(ACTUAL_ARGS)); \
} \

//
// Functions for getting data items
//
CACHE_GET(getApiMcToGmc, , XglTransform*, evalApiMcToGmc, )
CACHE_GET(getApiGmcToWc, , XglTransform*, evalApiGmcToWc, )
CACHE_GET(getApiWcToVdc, , XglTransform*, evalApiWcToVdc, )
CACHE_GET(getApiVclipActivity, , Xgl_clip_planes, evalApiVclipActivity, )
CACHE_GET(getApiVdcOrientation, , Xgl_vdc_orientation, evalApiVdcOrientation, )
CACHE_GET(getApiVdcMap, , Xgl_vdc_map, evalApiVdcMap, )

CACHE_GET(getMcToDc, , XglTransform*, evalMcToDc, )
CACHE_GET(getMcToCc, , XglTransform*, evalMcToCc, )
CACHE_GET(getCcToDc, , XglTransform*, evalCcToDc, )
CACHE_GET(getMcToWc, , XglTransform*, evalMcToWc, )
CACHE_GET(getVdcToCc, , XglTransform*, evalVdcToCc, )
CACHE_GET(getCcToVdc, , XglTransform*, evalCcToVdc, )
CACHE_GET(getWcToCc, , XglTransform*, evalWcToCc, )
CACHE_GET(getVdcToDc, , XglTransform*, evalVdcToDc, )
CACHE_GET(getDcToVdc, , XglTransform*, evalDcToVdc, )
CACHE_GET(getWcToDc, , XglTransform*, evalWcToDc, )
CACHE_GET(getDcToCc, , XglTransform*, evalDcToCc, )
CACHE_GET(getMcToVdc, , XglTransform*, evalMcToVdc, )

#endif  // XGL_INTERNAL

#endif  /* _XGLI_VIEWCACHE_H */
