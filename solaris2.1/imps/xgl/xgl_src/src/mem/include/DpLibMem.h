/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DPLIBCG4_H
#define _XGLI_DPLIBCG4_H

#pragma ident	"@(#)DpLibMem.h	1.6	92/10/23 SMI"	/* SOURCE	*/

#include "xgl/xgl.h"
#include "xgli/DpLib.h"
#include "DpMgrMem.h"

class XglDrawable;

#ifdef XGL_NODL
extern "C" XglPipeLib* xgl_create_MemLib();
#else
extern "C" XglPipeLib* xgl_create_PipeLib();
#endif


class XglDpLibMem : public XglDpLib {
#ifdef XGL_NODL
    friend XglPipeLib* xgl_create_MemLib();
#else
    friend XglPipeLib* xgl_create_PipeLib();
#endif
private:

    //
    // Device-pipelines Dependent Functions - Redefine in Device Pipelines
    //
     virtual XglDpMgr* getDpMgr(Xgl_obj_type, XglDrawable* drawable=NULL);

    //
    // Internal Functions
    //

  public:
    XglDpLibMem();
    ~XglDpLibMem();

};

#endif  /* _XGLI_DPLIBCG4_H */
