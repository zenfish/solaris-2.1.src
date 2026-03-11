/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_XSERVER_H
#define _XGLI_XSERVER_H

#pragma ident	"@(#)XServer.h	1.5	92/10/23 SMI"

// ***********************************************************************
//
// XglXServer:  
//	This class is used to encapsulate the set-up functions related
//      to XGL xserver mode support. 
//	No object will be instantiated.
//
// **********************************************************************

#include <X11/X.h>
#include "xgli/DbgObject.h"


class XglXServer : public XglDbgObject {
    friend XglSysState;
public:
    static Xgl_boolean isXServerMode() { return xServerMode; }
    static void init(int (*)(Window));
    static int (* getWinDepth()) (Window) { return fpGetWinDepth; }
private:
    static int (*fpGetWinDepth)(Window);
    static Xgl_boolean xServerMode;
};


//
//  Initialize X server mode support, can be called more than once.
//

inline void XglXServer::init(int (*fp)(Window)) 
{
    xServerMode = TRUE;
    fpGetWinDepth = fp;
}

    
   
#endif  /* _XGLI_XSERVER_H */
