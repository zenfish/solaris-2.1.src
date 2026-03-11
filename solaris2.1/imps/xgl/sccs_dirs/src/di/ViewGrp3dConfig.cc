/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)ViewGrp3dConfig.cc	1.4	92/10/23 SMI"

#include "xgli/ViewGrp3dConfig.h"

//
// Constructor
//
XglViewGrp3dConfig::XglViewGrp3dConfig()
{
    TRACE("XglViewGrp3dConfig::XglViewGrp3dConfig");

    for (Xgl_sgn32 i = 0; i < XGLI_VIEW_FLAG_TABLE_3D_SIZE; i++) {
	flagTable[i] = XGLI_VIEW_3D_NULL;
    }
}

//
// Destructor
//
XglViewGrp3dConfig::~XglViewGrp3dConfig()
{
    TRACE("XglViewGrp3dConfig::~XglViewGrp3dConfig");
}
