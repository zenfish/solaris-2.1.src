/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_VIEWCONCERN3D_H
#define _XGLI_VIEWCONCERN3D_H

#pragma ident   "@(#)ViewConcern3d.h 1.6     92/10/23 SMI"

#include "xgli/DbgObject.h"
#include "xgli/ViewCache3d.h"

/****
 *
 * XglViewConcern3d is the class that registers the collection of concerns 
 * for each coordinate system from which geometry can enter LI1 that a 
 * pipeline has in a particular situation, say one collection for each
 * primitive.  Upon entering LI1, a primitive for a pipeline cares about
 * only a limited selection of derived data items.  Objects of this class
 * store this selection for each coordinate system.
 *
 ***/
class XglViewConcern3d : public XglDbgObject {

    // XglViewCache3d can access concernFlag directly.
    // XglViewGrp3dItf can access the constructor and destructor.
    //
    friend	class XglViewCache3d;
    friend	class XglViewGrp3dItf;

private:
    XglViewConcern3d(const XglViewCache3d*, const Xgli_view_flag_3d&);
    virtual ~XglViewConcern3d();

    // List of flags -- one for each coordinate system -- describing
    // concerns of a pipeline over what has changed.
    //
    Xgli_view_flag_3d	concernFlag[XGLI_LI1_3D_COORD_SYS_NUM];

private:
    // XglViewConcern3d is a leaf node; do not need to reserve space for
    // possible future addition of features and preservation of forward
    // link compatibility:
    //
    // void* viewConcern3dReserved;
};


//
// Constructor
//
inline XglViewConcern3d::XglViewConcern3d
		(const XglViewCache3d*		view_cache_3d, 
		 const Xgli_view_flag_3d&	view_flag_3d)
{
    TRACE("XglViewConcern3d::XglViewConcern3d");

    view_cache_3d->setConcern(this, view_flag_3d);
}

#endif  /* _XGLI_VIEWCONCERN3D_H */
