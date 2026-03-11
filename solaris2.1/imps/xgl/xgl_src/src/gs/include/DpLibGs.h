/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DPLIBGS_H
#define _XGLI_DPLIBGS_H

#pragma ident	"@(#)DpLibGs.h	1.7	92/10/23 SMI"	/* SOURCE	*/

#include "xgl/xgl.h"
#include "xgli/DpLib.h"
#include "DpMgrGs.h"
#include "GsInfo.h"

class XglDrawable;

extern "C" XglPipeLib* xgl_create_PipeLib();


class XglDpLibGs : public XglDpLib {
    friend XglPipeLib* xgl_create_PipeLib();
private:
    XglDpLibGs(void) { dpMgr = NULL; }
   ~XglDpLibGs(void);
  //
  // Device-pipelines Dependent Functions - Redefine in Device Pipelines
  //
     virtual XglDpMgr* getDpMgr(Xgl_obj_type, XglDrawable* drawable=NULL);
     
     XglDpMgrGs* dpMgr;	 // I only have one dpMgr
     Cg12_info  *fbInfo; // This is initialized only once.
};

#endif  /* _XGLI_DPLIBGS_H */
