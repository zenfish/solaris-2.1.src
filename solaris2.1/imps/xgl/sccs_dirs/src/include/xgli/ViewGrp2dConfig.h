/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_VIEWGRP2DCONFIG_H
#define _XGLI_VIEWGRP2DCONFIG_H

#pragma ident	"@(#)ViewGrp2dConfig.h	1.7	92/10/23 SMI"

#include "xgli/View.h"
#include "xgli/ViewGrp2d.h"

/****
 *
 * XglViewGrp2dConfig is the class that describes the configuration of
 * the 2D view model derived data for geometry entering LI1 from a 
 * particular coordinate system.  It is a leaf node in the class hierarchy.
 *
 * An object of this class consists of flags in a table for individual 
 * derived data items adjusted for a coordinate system that can be other 
 * than MC.  It also has access to the pointers to evaluation functions 
 * inherited from XglViewGrp2d.
 *
 ***/
class XglViewGrp2dConfig : public XglViewGrp2d {

    // These classes can access the flags directly.
    //
    friend	class XglViewCache2d;
    friend	class XglViewGrp2dItf;

public:
    // TODO: the constructor and destructor should be private, but they
    // are public for now as a workaround for bug 1091810.
    //
    XglViewGrp2dConfig();
    virtual ~XglViewGrp2dConfig();

private:
    // XglViewGrp2dConfig();
    // virtual ~XglViewGrp2dConfig();

    Xgl_usgn32		flagTable [XGLI_VIEW_FLAG_TABLE_2D_SIZE];
};

#endif  /* _XGLI_VIEWGRP2DCONFIG_H */
