
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _DPMGRPEX_H
#define _DPMGRPEX_H

#pragma ident	"@(#)DpMgrPex.h 1.5     92/10/23 SMI"

#include "xgli/DpMgr.h"

class XglDevice;


class XglDpMgrPex : public XglDpMgr {
private:
  //
  // Device-pipelines Dependent Functions - Redefine in Device Pipelines
  //
     virtual XglDpDev* createDpDev(XglDevice*, 
				   Xgl_obj_desc* bkstore = NULL);
};


#endif  /* _DPMGRPEX_H */
