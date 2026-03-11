/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DPMGR_H
#define _XGLI_DPMGR_H

#pragma ident	"@(#)DpMgr.h	1.9	92/10/23 SMI"

// 
// DpMgr class:
//	Base class of DpMgr subclasses defined in individual pipeline
//	implementation.  The criteria for creating a new DpMgr is somewhat
//      up to device pipeline; however the intent was to facilitate the
//      support of many physical devices, one per DpMgr.
//	The creation of such objects is done by DpLib::getDpMgr().
//
// Purpose:
// 	1. used to allow multiple DpDev objects to share the resources 
//	   consumed by the physical device, and to manage DpDev objects.
//
//	2. responsible for creating and/or managing DpDev derived class 
//	   objects via createDpDev().
//
//      3. responsible for providing the inquire() functionality
//

#include "xgli/DbgObject.h"

class XglDevice;
class XglDpDev;
class XglDrawable;

class XglDpMgr : public XglDbgObject {
    friend XglGlobalState;
public:
    // Empty funciton: force virtual destruction and prevent static definition 
    virtual ~XglDpMgr();
private:
  //
  // Device-pipelines Dependent Functions - Redefine in Device Pipelines
  // 	 Default to errors
  //
    virtual XglDpDev* createDpDev(XglDevice*, Xgl_obj_desc* bkstore_desc = NULL);

    virtual void      inquire(XglDrawable*, Xgl_inquire*);
};


#endif  /* _XGLI_DPMGR_H */
