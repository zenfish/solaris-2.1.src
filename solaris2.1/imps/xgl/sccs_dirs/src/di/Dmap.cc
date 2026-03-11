/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)sccs_it	1.4	92/07/08 SMI"	/* SOURCE	*/

#include "xgli/Dmap.h"
#include "xgli/utils.h"


XglDataMap::XglDataMap(XglSysState* sys_state) : XglObject(sys_state)
{
    TRACE("XglDataMap::XglDataMap");
}


//
// Destructor
//

XglDataMap::~XglDataMap()
{
    TRACE("XglDataMap::~XglDataMap");
}



void XglDataMap::receive(XglObject*, const XglMsg&)
{
}
