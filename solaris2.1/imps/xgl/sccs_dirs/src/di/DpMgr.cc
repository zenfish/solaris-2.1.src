/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpMgr.cc	1.9	92/10/23 SMI"

#include <stdlib.h>
#include "xgli/DpMgr.h"


// Empty funciton: force virtual destruction and prevent static definition
XglDpMgr::~XglDpMgr() {}


//
// Device-pipelines Dependent Functions - Redefine in Device Pipelines
//

XglDpDev* XglDpMgr::createDpDev(XglDevice*, Xgl_obj_desc*) 
{
    // TODO: error message!!
    return (XglDpDev*)NULL;
}


void XglDpMgr::inquire(XglDrawable*, Xgl_inquire*)
{
    // TODO: default to error or to something???
}
