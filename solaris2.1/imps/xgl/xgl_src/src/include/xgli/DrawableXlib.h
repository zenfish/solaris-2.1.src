/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DRAWABLE_XLIB_H
#define _XGLI_DRAWABLE_XLIB_H

#pragma ident	"@(#)DrawableXlib.h	1.16	92/10/23 SMI"

#include <xgl/xgl.h>
#include "xgli/Drawable.h"


	// DGA via Xlib.  No locking is ever needed, and there's never
	// a workstation cliplist to deal with.  This class still needs
	// to return the pipeline name and the user cliplist.  DevFD
	// and DeviceName are meaningless.

class XglDrawableXlib : public XglDrawable {
  public:
    XglDrawableXlib(Xgl_obj_desc *, XglDevice *);
    ~XglDrawableXlib();

    const char*	getPipeName() const ;

    static XglDrawableXlib *	grabWindow(Xgl_obj_desc*, XglDevice *);
    Xgl_boolean			matchDesc(Xgl_obj_desc *) ;
    void			getDescriptor(void *) const ;
    void			resize() ;
    Xgl_sgn32			getWindowDepth();

  private:
    Display*      dpy ;
    int           screen ;
    Window        win ;
    int           visualClass;
};


#endif  /* _XGLI_DRAWABLE_XLIB_H */
