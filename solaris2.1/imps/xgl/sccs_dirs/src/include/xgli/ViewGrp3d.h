/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_VIEWGRP3D_H
#define _XGLI_VIEWGRP3D_H

#pragma ident   "@(#)ViewGrp3d.h 1.12     92/10/23 SMI"

#include "xgli/DbgObject.h"
#include "xgli/ModelClip.h"

class XglLight;
class XglTransform;
class XglViewCache3d;

/****
 *
 * XglViewGrp3d is the base class that defines pointers to evaluation 
 * functions in the cache of view model derived data.  It is the abstract
 * class from which XglViewGrp3dConfig and XglViewGrp3dItf are derived.
 *
 ***/
class XglViewGrp3d : public XglDbgObject {

    // These classes can access the pointers directly.
    //
    friend	class XglViewCache3d;
    friend	class XglViewGrp3dItf;

protected:
    XglViewGrp3d();
    virtual ~XglViewGrp3d();

    //
    // Pointers to evaluation functions of derived data
    //
    XglTransform*	(XglViewCache3d::*ptrMcToDc)();
    XglTransform*	(XglViewCache3d::*ptrMcToCc)();
    XglTransform*	(XglViewCache3d::*ptrCcToDc)();
    XglTransform*	(XglViewCache3d::*ptrMcToWc)();
    XglTransform*	(XglViewCache3d::*ptrVdcToCc)();
    XglTransform*	(XglViewCache3d::*ptrCcToVdc)();
    XglTransform*	(XglViewCache3d::*ptrWcToCc)();
    XglTransform*	(XglViewCache3d::*ptrVdcToDc)();
    XglTransform*	(XglViewCache3d::*ptrDcToVdc)();
    XglTransform*	(XglViewCache3d::*ptrWcToDc)();
    XglTransform*	(XglViewCache3d::*ptrDcToCc)();
    XglTransform*	(XglViewCache3d::*ptrMcToVdc)();
    XglTransform*	(XglViewCache3d::*ptrMcToGmc)();
    XglTransform*	(XglViewCache3d::*ptrGmcToWc)();
    XglTransform*	(XglViewCache3d::*ptrWcToVdc)();

    Xgl_bounds_d3d&	(XglViewCache3d::*ptrVclipBoundsVdc)();
    Xgl_bounds_d3d&	(XglViewCache3d::*ptrVclipBoundsCc)();
    Xgl_bounds_d3d&	(XglViewCache3d::*ptrVclipBoundsDc)();
    Xgl_clip_planes	(XglViewCache3d::*ptrVclipActivity)();
    Xgl_bounds_d3d&	(XglViewCache3d::*ptrViewportDc)();

    XglTransform*	(XglViewCache3d::*ptrLcToVdc)();
    XglTransform*	(XglViewCache3d::*ptrVdcToLc)();
    XglTransform*	(XglViewCache3d::*ptrCcToLc)();
    XglTransform*	(XglViewCache3d::*ptrLcToDc)();
    XglTransform*	(XglViewCache3d::*ptrMcToLc)();
    XglTransform*	(XglViewCache3d::*ptrLcToMc)();
    XglTransform*	(XglViewCache3d::*ptrLcToCc)();

    XglTransform*	(XglViewCache3d::*ptrWcToMc)();
    XglTransform*	(XglViewCache3d::*ptrWcToLc)();
    XglTransform*	(XglViewCache3d::*ptrLcToIc)();
    XglTransform*	(XglViewCache3d::*ptrIcToVdc)();
    XglTransform*	(XglViewCache3d::*ptrVdcToWc)();
    XglTransform*	(XglViewCache3d::*ptrCcToWc)();
    XglTransform*	(XglViewCache3d::*ptrDcToLc)();
    XglTransform*	(XglViewCache3d::*ptrDcToWc)();
    XglTransform*	(XglViewCache3d::*ptrDcToMc)();
    XglTransform*	(XglViewCache3d::*ptrLcToWc)();
    XglTransform*	(XglViewCache3d::*ptrCcToMc)();

    XglLight**		(XglViewCache3d::*ptrLightsMc)();
    XglLight**		(XglViewCache3d::*ptrLightsLc)();
    Xgl_pt_d3d&		(XglViewCache3d::*ptrEyeMc)();
    Xgl_pt_d3d&		(XglViewCache3d::*ptrEyeLc)();
    Xgl_pt_d3d&		(XglViewCache3d::*ptrEyeVdc)();
    Xgl_pt_d3d&		(XglViewCache3d::*ptrEyeCc)();
    Xgl_boolean		(XglViewCache3d::*ptrParallelProj)();
    Xgli_plane*		(XglViewCache3d::*ptrMclipPlanesMc)();
    Xgli_plane*		(XglViewCache3d::*ptrMclipPlanesLc)();
    Xgli_plane*		(XglViewCache3d::*ptrMclipPlanesCc)();
    Xgli_plane*		(XglViewCache3d::*ptrMclipPlanesDc)();
    void		(XglViewCache3d::*ptrDcuePlanesCc)(double []);
    void		(XglViewCache3d::*ptrDcuePlanesDc)(double []);
    Xgl_boolean		(XglViewCache3d::*ptrViewCanonical)();

private:
    //
    // Reserved for possible future addition of features and preservation
    // of forward link compatibility.
    //
    void*	viewGrp3dReserved;
};


//
// Constructor
//
inline XglViewGrp3d::XglViewGrp3d()
{
    TRACE("XglViewGrp3d::XglViewGrp3d");

    viewGrp3dReserved = (void*) NULL;
}

#endif  /* _XGLI_VIEWGRP3D_H */
