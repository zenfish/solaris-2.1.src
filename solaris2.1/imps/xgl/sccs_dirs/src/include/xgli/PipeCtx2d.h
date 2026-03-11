/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_PIPECTX2D_H
#define _XGLI_PIPECTX2D_H

#pragma ident	"@(#)PipeCtx2d.h	1.16	92/10/23 SMI"

#include "xgli/PipeCtx.h"
#include "xgli/UpdateTable.h"
#include "xgli/ViewGrp2dItf.h"

class XglContext2d;


class XglPipeCtx2d : public XglPipeCtx {
    friend XglItfMgr2d;
    friend XglContext2d;

protected:
    XglPipeCtx2d(XglContext2d*);
    virtual ~XglPipeCtx2d();

  //
  // Internal Functions
  //
    void     setItfMgr(XglItfMgr2d*);

    XglContext2d*       ctx;
    XglItfMgr2d*        itfMgr;
    XglUpdateTable      udTable;
    XglViewGrp2dItf*    viewGrpItf;

private:
    //  
    // Internal Functions
    //
    XglUpdateTable*   getUpdateTable ();
    XglViewGrp2dItf*  getViewGrpItf ();

};


inline
XglPipeCtx2d::XglPipeCtx2d(XglContext2d* var) : ctx(var)
{
    TRACE("XglPipeCtx2d::XglPipeCtx2d");
    viewGrpItf = new XglViewGrp2dItf(var);
}

inline
void XglPipeCtx2d::setItfMgr(XglItfMgr2d* itf_mgr)
{
    itfMgr = itf_mgr;
}


//
// Internal Functions
//

inline 
XglUpdateTable* XglPipeCtx2d::getUpdateTable ()
{
    TRACE("XglPipeCtx2d::getUpdateTable");

    return &udTable;
}


inline 
XglViewGrp2dItf* XglPipeCtx2d::getViewGrpItf ()
{
    TRACE("XglPipeCtx2d::getViewGrpItf");

    return viewGrpItf;
}

#endif  /* _XGLI_PIPECTX2D_H */
