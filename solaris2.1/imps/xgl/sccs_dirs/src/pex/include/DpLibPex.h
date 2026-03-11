/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DPLIBPEX_H
#define _XGLI_DPLIBPEX_H

#pragma ident	"@(#)DpLibPex.h 1.5     92/10/23 SMI"

#include "xgl/xgl.h"
#include "xgli/DpLib.h"
#include "DpMgrPex.h"

class XglDrawable;

extern "C" XglPipeLib* xgl_create_PipeLib();


class XglDpLibPex : public XglDpLib {
    friend XglPipeLib* xgl_create_PipeLib();
private:
    XglDpLibPex()  { dpMgr = NULL; }
  //
  // Device-pipelines Dependent Functions - Redefine in Device Pipelines
  //
     virtual XglDpMgr* getDpMgr(Xgl_obj_type, XglDrawable* drawable=NULL);
     
     XglDpMgrPex* dpMgr;	// I only have one dpMgr
};


#endif  /* _XGLI_DPLIBPEX_H */
