/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpLib.cc	1.6	92/10/23 SMI"

#include "xgli/DpLib.h"
#include <stdlib.h>


// Empty funciton: force virtual destruction and prevent static definition
XglDpLib::~XglDpLib() {}


//
// Device-pipelines Dependent Functions - Define in Device Pipelines
//
XglDpMgr* XglDpLib::getDpMgr(Xgl_obj_type, XglDrawable*)
{
#ifdef XGL_DBG
    fprintf(xgli_err,"Error: please implement getDpMgr(....) in your own pipeine\n");    
#endif XGL_DBG
    exit(1);
    return (XglDpMgr*)NULL;	// Just to please the compiler
}


