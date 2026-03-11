/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DPMGRCG4_H
#define _XGLI_DPMGRCG4_H

#pragma ident	"@(#)DpMgrCfb.h	1.6	92/10/23 SMI"	/* SOURCE	*/


#include "xgli/DpMgr.h"
#include "xgli/PixRectMemAssigned.h"

class XglDevice;


class XglDpMgrCfb : public XglDpMgr {
  private:
    XglPixRectMemAssigned	fbPixRect;
    Xgl_usgn32			fb_depth;

  public:
    //
    // Device-pipelines Dependent Functions - Redefine in Device Pipelines
    //
    virtual XglDpDev* createDpDev(XglDevice*, Xgl_obj_desc*);
    XglPixRectMem*	getFbPixRect() {return &fbPixRect;}
    virtual void	inquire(XglDrawable*, Xgl_inquire*);
    
    XglDpMgrCfb(int fbfd);
    ~XglDpMgrCfb();
};


#endif  /* _XGLI_DPMGRCG4_H */
