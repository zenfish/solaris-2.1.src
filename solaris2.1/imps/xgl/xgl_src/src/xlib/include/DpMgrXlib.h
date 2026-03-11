
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _DPMGRXLIB_H
#define _DPMGRXLIB_H

#pragma ident	"@(#)DpMgrXlib.h	1.9	92/10/23 SMI"

#include "xgli/DpMgr.h"

class XglDevice;


class XglDpMgrXlib : public XglDpMgr {
public:
    ~XglDpMgrXlib();
private:
  //
  // Device-pipelines Dependent Functions - Redefine in Device Pipelines
  //
     virtual XglDpDev* createDpDev(XglDevice*,
                                   Xgl_obj_desc* bkstore = NULL);
     virtual void      inquire(XglDrawable*, Xgl_inquire*);
};


#endif  /* _DPMGRXLIB_H */
