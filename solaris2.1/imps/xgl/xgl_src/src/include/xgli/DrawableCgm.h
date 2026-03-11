/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DRAWABLE_CGM_H
#define _XGLI_DRAWABLE_CGM_H

#pragma ident	"@(#)DrawableCgm.h	1.8	92/10/23 SMI"

#include <xgl/xgl.h>
#include "xgli/Drawable.h"


	// DGA via Cgm.  No locking is ever needed, and there's never
	// a workstation cliplist to deal with.  This class still needs
	// to return the pipeline name and the user cliplist.  Still
	// need to decide what to do about DeviceName and DevFD.

class XglDrawableCgm : public XglDrawable {
  public:
    XglDrawableCgm(Xgl_obj_desc*, XglDevice *);
    ~XglDrawableCgm();

    const char*	getPipeName() const ;

    static XglDrawableCgm *	grabWindow(Xgl_obj_desc*, XglDevice *);
    Xgl_boolean			matchDesc(Xgl_obj_desc *) ;
};


#endif  /* _XGLI_DRAWABLE_CGM_H */
