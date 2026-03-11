/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DRAWABLE_SVR_H
#define _XGLI_DRAWABLE_SVR_H

#pragma ident	"@(#)DrawableSvr.h	1.8	92/10/23 SMI"	/* SOURCE	*/


// Server-level DGA.  Currently, this works like client-dga.  This is
// inefficient but it was easy to implement.
//
// TODO: get cliplist from server internal structures rather than
// window-grabber shared memory.  Do other changes that will allow
// server dga to be streamlined.  Eventually this will no longer be
// a subclass to DrawableClient.

#include "xgli/DrawableClient.h"

class XglDrawableSvr : public XglDrawableClient {
  public:
    XglDrawableSvr(Xgl_obj_desc*, XglDevice*);
    ~XglDrawableSvr();

    static XglDrawableSvr * grabWindow(Xgl_obj_desc*, XglDevice*);

    Xgl_sgn32		getWindowDepth();	

  protected:
    void		winLock_f() ;
    void		winUnLock_f() ;
};

#endif  /* _XGLI_DRAWABLE_SVR_H */
