/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)ViewGrp2dConfig.cc	1.4	92/10/23 SMI"

#include "xgli/ViewGrp2dConfig.h"

//
// Constructor
//
XglViewGrp2dConfig::XglViewGrp2dConfig()
{
    TRACE("XglViewGrp2dConfig::XglViewGrp2dConfig");

    for (Xgl_sgn32 i = 0; i < XGLI_VIEW_FLAG_TABLE_2D_SIZE; i++) {
	flagTable[i] = NULL;
    }
}

//
// Destructor
//
XglViewGrp2dConfig::~XglViewGrp2dConfig()
{
    TRACE("XglViewGrp2dConfig::~XglViewGrp2dConfig");
}
