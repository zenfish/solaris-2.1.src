/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_VIEWGRP3DCONFIG_H
#define _XGLI_VIEWGRP3DCONFIG_H

#pragma ident	"@(#)ViewGrp3dConfig.h	1.7	92/10/23 SMI"

#include "xgli/View.h"
#include "xgli/ViewGrp3d.h"

/****
 *
 * XglViewGrp3dConfig is the class that describes the configuration of
 * the 3D view model derived data for geometry entering LI1 from a 
 * particular coordinate system.  It is a leaf node in the class hierarchy.
 *
 * An object of this class consists of flags in a table for individual 
 * derived data items adjusted for a coordinate system that can be other 
 * than MC.  It also has access to the pointers to evaluation functions 
 * inherited from XglViewGrp3d.
 *
 ***/
class XglViewGrp3dConfig : public XglViewGrp3d {

    // These classes can access the flags directly.
    //
    friend	class XglViewCache3d;
    friend	class XglViewGrp3dItf;

public:
    // TODO: the constructor and destructor should be private, but they
    // are public for now as a workaround for bug 1091810.
    //
    XglViewGrp3dConfig();
    virtual ~XglViewGrp3dConfig();

private:
    // XglViewGrp3dConfig();
    // virtual ~XglViewGrp3dConfig();

    Xgli_view_flag_3d		flagTable [XGLI_VIEW_FLAG_TABLE_3D_SIZE];
};

#endif  /* _XGLI_VIEWGRP3DCONFIG_H */
