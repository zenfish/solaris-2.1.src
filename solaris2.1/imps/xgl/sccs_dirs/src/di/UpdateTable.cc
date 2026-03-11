/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)UpdateTable.cc	1.21	92/10/23 SMI"

#include "xgli/UpdateTable.h"


//
// Constructor
//

XglUpdateTable::XglUpdateTable()
{
    TRACE("XglUpdateTable::XglUpdateTable");

    lineGroup = Xgl_usgn32 (-1);
    lineVerNum = 1;
    generalCurvesGroup = Xgl_usgn32 (-1);
    generalCurvesVerNum = 1;
    nurbsCurveGroup = Xgl_usgn32 (-1);
    nurbsCurveVerNum = 1;
    nurbsSurfGroup = Xgl_usgn32 (-1);
    nurbsSurfVerNum = 1;
    markerGroup = Xgl_usgn32 (-1);
    markerVerNum = 1;
    stextGroup = Xgl_usgn32 (-1);
    stextVerNum = 1;
    atextGroup = Xgl_usgn32 (-1);
    atextVerNum = 1;
    edgeGroup = Xgl_usgn32 (-1);
    edgeVerNum = 1;
    pickGroup = Xgl_usgn32 (-1);
    pickVerNum = 1;
    rasterGroup = Xgl_usgn32 (-1);
    rasterVerNum = 1;
    surfFrontGroup = Xgl_usgn32 (-1);
    surfFrontVerNum = 1;
    surfGeneralGroup = Xgl_usgn32 (-1);
    surfGeneralVerNum = 1;
    arcGroup = Xgl_usgn32 (-1);
    arcVerNum = 1;
    generalGroup = Xgl_usgn32 (-1);
    generalVerNum = 1;

    tableChanged = TRUE;
}


void XglUpdateTable::setAllGroupsAsChanged()
{
    lineGroup = Xgl_usgn32 (-1);
    nurbsCurveGroup = Xgl_usgn32 (-1);
    nurbsSurfGroup = Xgl_usgn32 (-1);
    generalCurvesGroup = Xgl_usgn32 (-1);
    markerGroup = Xgl_usgn32 (-1);
    stextGroup = Xgl_usgn32 (-1);
    atextGroup = Xgl_usgn32 (-1);
    edgeGroup = Xgl_usgn32 (-1);
    pickGroup = Xgl_usgn32 (-1);
    rasterGroup = Xgl_usgn32 (-1);
    surfFrontGroup = Xgl_usgn32 (-1);
    surfGeneralGroup = Xgl_usgn32 (-1);
    arcGroup = Xgl_usgn32 (-1);
    generalGroup = Xgl_usgn32 (-1);
}

 
