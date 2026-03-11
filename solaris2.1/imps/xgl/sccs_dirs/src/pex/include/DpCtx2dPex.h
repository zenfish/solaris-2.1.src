/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _DPCTX2DPEX_H
#define _DPCTX2DPEX_H

#pragma ident	"@(#)DpCtx2dPex.h 1.5     92/10/23 SMI"

#include "xgli/DpCtx2d.h"
#include "DpCtxPex.h"

class XglPrimData;
class XglStrokeGroup;

class XglDpCtx2dPex : public XglDpCtx2d, public XglDpCtxPex {
    friend XglDpDevPex;
private:
    XglDpCtx2dPex(XglContext2d*, XglRasterWin*);
    virtual ~XglDpCtx2dPex();
  //
  // Device-pipelines Dependent Functions - Redefine in Device Pipelines
  //
  //  virtual int li1MultiPolyline(XglPrimData*);
  //  virtual int li2MultiPolyline(XglPrimData*);

};



#endif  /* _DPCTX2DPEX_H */
