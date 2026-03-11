/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)UpdateTable3d.cc	1.11	92/10/23 SMI"

#include "xgli/UpdateTable3d.h"


//
// Constructors
//

XglUpdateTable3d::XglUpdateTable3d()
{
    TRACE("XglUpdateTable3d::XglUpdateTable3d()");
    dcueGroup = Xgl_usgn32 (-1);
    dcueVerNum = 1;
    surfBackGroup = Xgl_usgn32 (-1);
    surfBackVerNum = 1;
}

 
void XglUpdateTable3d::setAllGroupsAsChanged()
{
    dcueGroup = Xgl_usgn32 (-1);
    surfBackGroup = Xgl_usgn32 (-1);
    XglUpdateTable::setAllGroupsAsChanged();
}
