
//      Copyright (c) 1992 by Sun Microsystems, Inc.

#pragma ident "@(#)DpLibGt.h 1.2 92/08/24"

#ifndef _XGLI_DPLIBGT_H
#define _XGLI_DPLIBGT_H

#include <xgli/DpLib.h>

class XglDrawable;
class XglDpMgrGt;

extern "C" XglPipeLib* xgl_create_PipeLib();

class XglDpLibGt : public XglDpLib {

    friend XglPipeLib* xgl_create_PipeLib();

private:

    XglDpMgrGt *dpMgr;
    XglDpLibGt();
    ~XglDpLibGt();
   //
   // Device-pipelines Dependent Functions - Redefine in Device Pipelines
   //
    virtual XglDpMgr* getDpMgr(Xgl_obj_type, XglDrawable* drawable=NULL);
};


#endif  // _XGLI_DPLIBGT_H
