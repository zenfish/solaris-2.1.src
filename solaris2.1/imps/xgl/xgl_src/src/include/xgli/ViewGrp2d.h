/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_VIEWGRP2D_H
#define _XGLI_VIEWGRP2D_H

#pragma ident   "@(#)ViewGrp2d.h 1.8     92/10/23 SMI"

#include "xgli/DbgObject.h"

class XglTransform;
class XglViewCache2d;


/****
 *
 * XglViewGrp2d is the base class that defines pointers to evaluation 
 * functions in the cache of view model derived data.  It is the abstract
 * class from which XglViewGrp2dConfig and XglViewGrp2dItf are derived.
 *
 ***/
class XglViewGrp2d : public XglDbgObject {

    // These classes can access the pointers directly.
    //
    friend	class XglViewCache2d;
    friend	class XglViewGrp2dItf;

protected:
    XglViewGrp2d();
    virtual ~XglViewGrp2d();

    //
    // Pointers to evaluation functions of derived data
    //
    XglTransform*	(XglViewCache2d::*ptrMcToDc)();
    XglTransform*	(XglViewCache2d::*ptrMcToCc)();
    XglTransform*	(XglViewCache2d::*ptrCcToDc)();
    XglTransform*	(XglViewCache2d::*ptrMcToWc)();
    XglTransform*	(XglViewCache2d::*ptrVdcToCc)();
    XglTransform*	(XglViewCache2d::*ptrCcToVdc)();
    XglTransform*	(XglViewCache2d::*ptrWcToCc)();
    XglTransform*	(XglViewCache2d::*ptrVdcToDc)();
    XglTransform*	(XglViewCache2d::*ptrDcToVdc)();
    XglTransform*	(XglViewCache2d::*ptrWcToDc)();
    XglTransform*	(XglViewCache2d::*ptrDcToCc)();
    XglTransform*	(XglViewCache2d::*ptrMcToVdc)();
    XglTransform*	(XglViewCache2d::*ptrMcToGmc)();
    XglTransform*	(XglViewCache2d::*ptrGmcToWc)();
    XglTransform*	(XglViewCache2d::*ptrWcToVdc)();

    Xgl_bounds_d2d&	(XglViewCache2d::*ptrVclipBoundsVdc)();
    Xgl_bounds_d2d&	(XglViewCache2d::*ptrVclipBoundsCc)();
    Xgl_bounds_d2d&	(XglViewCache2d::*ptrVclipBoundsDc)();
    Xgl_clip_planes	(XglViewCache2d::*ptrVclipActivity)();
    Xgl_bounds_d2d&	(XglViewCache2d::*ptrViewportDc)();

private:
    //
    // Reserved for possible future addition of features and preservation
    // of forward link compatibility.
    //
    void*	viewGrp2dReserved;
};


//
// Constructor
//
inline XglViewGrp2d::XglViewGrp2d()
{
    TRACE("XglViewGrp2d::XglViewGrp2d");

    viewGrp2dReserved = (void*) NULL;
}

#endif  /* _XGLI_VIEWGRP2D_H */
