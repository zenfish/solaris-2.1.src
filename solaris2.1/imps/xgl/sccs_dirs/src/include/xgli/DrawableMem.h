/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DRAWABLEMEM_H
#define _XGLI_DRAWABLEMEM_H

#pragma ident	"@(#)DrawableMem.h	1.8	92/10/23 SMI"	/* SOURCE	*/


#include <xgl/xgl.h>
#include "xgli/Drawable.h"


//  Drawable object for a Memory raster.
// No locking is ever needed, and there's never
// a workstation cliplist to deal with.  This class still needs
// to return the pipeline name and the user cliplist.  Still
// need to decide what to do about DeviceName and DevFD.

class XglDrawableMem : public XglDrawable {
  private:
    
  public:
    XglDrawableMem(Xgl_obj_desc*, XglDevice *);
    ~XglDrawableMem();

    const char*	getPipeName() const ;

    static XglDrawableMem *	grabWindow(Xgl_obj_desc*, XglDevice *);
    Xgl_boolean			matchDesc(Xgl_obj_desc *) ;

    Xgl_sgn32			getWindowDepth() ;
};


#endif  /* _XGLI_DRAWABLEMEM_H */
