/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_INTERFACEMGR_H
#define _XGLI_INTERFACEMGR_H

#pragma ident	"@(#)InterfaceMgr.h	1.10	92/10/23 SMI"

#include "xgli/DbgObject.h"

class XglDevice;


class XglInterfaceMgr : public XglDbgObject {
public:
    // dp and swp should always call this function to get device,
    // the one from context may not be correct when backing store is on
    // should be cached inside the pipeline-context if used often
    XglDevice*        getDevice() const {return device;}

protected:
    XglInterfaceMgr(XglDevice* dev) { device = dev; }
    XglDevice*        device;
};


#endif  /* _XGLI_INTERFACEMGR_H */
