
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _DPCTX3DPEX_H
#define _DPCTX3DPEX_H

#pragma ident	"@(#)DpCtx3dPex.h 1.5     92/10/23 SMI"

#include "xgli/DpCtx3d.h"
#include "DpCtxPex.h"

class XglPrimData;
class XglStrokeGroup3d;

class XglDpCtx3dPex : public XglDpCtx3d, public XglDpCtxPex {
    friend XglDpDevPex;
private:
    XglDpCtx3dPex(XglContext3d*, XglRasterWin*);
    virtual ~XglDpCtx3dPex();

  //
  // Device-pipelines Dependent Functions - Redefine in Device Pipelines
  //
    virtual int li1MultiPolyline(XglPrimData*);
    //virtual int li2MultiPolyline(XglPrimData*);

    //virtual int li1TriangleStrip(XglPrimData*);

    // virtual int li1ContextNewFrame(void);

    // Function to handle Mpline related ctx changes
    void XglDpCtx3dPex::handleMplineChanges(const XglStrokeGroup3d*);
};


#endif  /* _DPCTX3DPEX_H */
