/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DPLIBGX_H
#define _XGLI_DPLIBGX_H

#pragma ident	"@(#)DpLibGx.h	1.8	92/10/23 SMI"	/* SOURCE	*/

// XglDpLibGx object.  There is exactly one of these if the GX library is
// loaded.  This object is reponsible for creating DpMgr objects.

#include "xgl/xgl.h"
#include "xgli/DpLib.h"
#include "DpMgrGx.h"

class XglDrawable;

extern "C" XglPipeLib* xgl_create_PipeLib();


class XglDpLibGx : public XglDpLib {
    friend XglPipeLib* xgl_create_PipeLib();
private:
    XglDpLibGx()  { dpMgr = NULL; }
    ~XglDpLibGx() ;
  //
  // Device-pipelines Dependent Functions - Redefine in Device Pipelines
  //
     virtual XglDpMgr* getDpMgr(Xgl_obj_type, XglDrawable* drawable=NULL);
     
     XglDpMgrGx* dpMgr;	// I only have one dpMgr
};


#endif  /* _XGLI_DPLIBGX_H */
