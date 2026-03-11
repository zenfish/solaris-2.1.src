/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DPMGRCG4_H
#define _XGLI_DPMGRCG4_H

#pragma ident	"@(#)DpMgrMem.h	1.5	92/10/23 SMI"	/* SOURCE	*/


#include "xgli/DpMgr.h"

class XglDevice;


class XglDpMgrMem : public XglDpMgr {
  private:

  public:
    //
    // Device-pipelines Dependent Functions - Redefine in Device Pipelines
    //
    virtual XglDpDev* createDpDev(XglDevice*, Xgl_obj_desc*);
    
    XglDpMgrMem();
    ~XglDpMgrMem();
};


#endif  /* _XGLI_DPMGRCG4_H */
