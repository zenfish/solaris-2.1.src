/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DPLIBCG4_H
#define _XGLI_DPLIBCG4_H

#pragma ident	"@(#)DpLibCfb.h	1.6	92/10/23 SMI"	/* SOURCE	*/

#include "xgl/xgl.h"
#include "xgli/DpLib.h"
#include "DpMgrCfb.h"
#include "xgli/ListOfDpMgr.h"

class XglDrawable;

extern "C" XglPipeLib* xgl_create_PipeLib();


class XglDpLibCfb : public XglDpLib {
    friend XglPipeLib* xgl_create_PipeLib();
private:

    //
    // Device-pipelines Dependent Functions - Redefine in Device Pipelines
    //
     virtual XglDpMgr* getDpMgr(Xgl_obj_type, XglDrawable* drawable=NULL);

    //
    // Internal Functions
    //

    XglListOfDpMgr	dpMgrList;

  public:
    XglDpLibCfb();
    ~XglDpLibCfb();

};

#endif  /* _XGLI_DPLIBCG4_H */
