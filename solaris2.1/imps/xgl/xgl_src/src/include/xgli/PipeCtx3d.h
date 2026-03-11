/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_PIPECTX3D_H
#define _XGLI_PIPECTX3D_H

#pragma ident	"@(#)PipeCtx3d.h	1.28	92/10/23 SMI"

#include "xgli/PipeCtx.h"
#include "xgli/UpdateTable3d.h"
#include "xgli/ViewGrp3dItf.h"

class XglContext3d;
class XglPrimData;
class XglNurbsCurveData;
class XglNurbsSurfData;
class XglRaster;
class XglConicData3d;
class XglRectData3d;

class XglPipeCtx3d : public XglPipeCtx {
    friend XglItfMgr3d;
    friend XglContext3d;
protected:
    XglPipeCtx3d(XglContext3d*);
    virtual  ~XglPipeCtx3d();

  //
  // Internal Functions 
  //
    void      setItfMgr(XglItfMgr3d*);

    XglContext3d*	ctx;
    XglItfMgr3d*	itfMgr;
    XglUpdateTable3d	udTable;  
    XglViewGrp3dItf*	viewGrpItf;

private:
    //
    // Internal Functions
    // 
    XglUpdateTable3d* getUpdateTable ();
    XglViewGrp3dItf*  getViewGrpItf ();
};


inline
XglPipeCtx3d::XglPipeCtx3d(XglContext3d* var) : ctx(var)
{
    TRACE("XglPipeCtx3d::XglPipeCtx3d");
    viewGrpItf = new XglViewGrp3dItf(var);
}

inline
void XglPipeCtx3d::setItfMgr(XglItfMgr3d* itf_mgr)
{
    itfMgr = itf_mgr;
}



//
// Internal Functions
// 



inline 
XglUpdateTable3d* XglPipeCtx3d::getUpdateTable ()
{
    TRACE("XglPipeCtx3d::getUpdateTable");

    return &udTable;
}


inline 
XglViewGrp3dItf* XglPipeCtx3d::getViewGrpItf ()
{
    TRACE("XglPipeCtx3d::getViewGrpItf");

    return viewGrpItf;
}


#endif  /* _XGLI_PIPECTX3D_H */
