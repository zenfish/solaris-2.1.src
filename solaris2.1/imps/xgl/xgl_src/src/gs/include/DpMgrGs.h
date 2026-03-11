/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DPMGRGS_H
#define _XGLI_DPMGRGS_H

#pragma ident	"@(#)DpMgrGs.h	1.17	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/DpMgr.h"
// #include "xgli/PixRectMemAssigned.h"   // LI3 reference port
#include "GsInfo.h"

class XglDevice;

class XglDpMgrGs : public XglDpMgr {

public:
    XglDpMgrGs(Cg12_info* fbInfo_ptr) : fbInfo(fbInfo_ptr){};
   ~XglDpMgrGs();

private:
    //
    // Device-pipelines Dependent Functions - Redefine in Device Pipelines
    //
    virtual XglDpDev* createDpDev(XglDevice*, Xgl_obj_desc* bkstore = NULL);
    virtual void      inquire(XglDrawable*, Xgl_inquire*);


    //
    // Mmap here.
    // fbInfo is needed for the inquire() funtion.
    //
    Cg12_info*          fbInfo;
};

#endif  /* _XGLI_DPMGRGS_H */
