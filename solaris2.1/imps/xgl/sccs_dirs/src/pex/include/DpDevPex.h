
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _DPDEVPEX_H
#define _DPDEVPEX_H

#pragma ident	"@(#)DpDevPex.h 1.5     92/10/23 SMI"

#include <stdio.h>
#include <X11/PEX5/PEXlib.h>
//#include "PEXlib.h"
#include "xgli/DpDevWinRas.h"

class XglSysState;
class XglDpCtx2d;
class XglDpCtx3d;
class XglContext2d;
class XglContext3d;


class XglDpDevPex : public XglDpDevWinRas {
    friend XglDpMgrPex;
    friend XglDpCtxPex;        // for assigning drawBuf - avoid this??
private:
    XglDpDevPex(XglRasterWin*);
    ~XglDpDevPex();

  //
  // Device-pipelines Dependent Functions - Redefine in Device Pipelines
  //
    virtual XglDpCtx3d* createDpCtx(XglContext3d*);
    virtual XglDpCtx2d* createDpCtx(XglContext2d*);

    // X window descriptor information
    Display*            display;        // pointer to X display
    Drawable            displayBuf;     // display buffer - defaults to window
    Drawable            drawBuf;        // draw buffer - defaults to window
    Drawable            window;         // X window or drawable from server

    // XID		viewTable;	// have one table for all contexts?

    // PEX info
    PEXExtensionInfo	*extensionInfo; // PEX extension info
    float		viewScaleX;	// XGL -> PEX scale factors for
    float		viewScaleY;	//  view mapping

    // XGL info
    // XglRasterWin

//  void  resize(); // TODO: this is the hook to adj view mapping for resize

};


#endif  /* _DPDEVPEX_H */
