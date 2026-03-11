/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_VIEWCONCERN2D_H
#define _XGLI_VIEWCONCERN2D_H

#pragma ident   "@(#)ViewConcern2d.h 1.6     92/10/23 SMI"

#include "xgli/DbgObject.h"
#include "xgli/ViewCache2d.h"

/****
 *
 * XglViewConcern2d is the class that registers the collection of concerns 
 * for each coordinate system from which geometry can enter LI1 that a 
 * pipeline has in a particular situation, say one collection for each
 * primitive.  Upon entering LI1, a primitive for a pipeline cares about
 * only a limited selection of derived data items.  Objects of this class
 * store this selection for each coordinate system.
 *
 ***/
class XglViewConcern2d : public XglDbgObject {

    // XglViewCache2d can access concernFlag directly.
    // XglViewGrp2dItf can access the constructor and destructor.
    //
    friend	class XglViewCache2d;
    friend	class XglViewGrp2dItf;

private:
    XglViewConcern2d(const XglViewCache2d*, const Xgl_usgn32);
    virtual ~XglViewConcern2d();

    // List of flags -- one for each coordinate system -- describing
    // concerns of a pipeline over what has changed.
    //
    Xgl_usgn32	concernFlag[XGLI_LI1_2D_COORD_SYS_NUM];

private:
    // XglViewConcern2d is a leaf node; do not need to reserve space for
    // possible future addition of features and preservation of forward
    // link compatibility:
    //
    // void*	viewConcern2dReserved;
};


//
// Constructor
//
inline XglViewConcern2d::XglViewConcern2d
		(const XglViewCache2d*	view_cache_2d, 
		 const Xgl_usgn32	view_flag_2d)
{
    TRACE("XglViewConcern2d::XglViewConcern2d");

    view_cache_2d->setConcern(this, view_flag_2d);
}

#endif  /* _XGLI_VIEWCONCERN2D_H */
