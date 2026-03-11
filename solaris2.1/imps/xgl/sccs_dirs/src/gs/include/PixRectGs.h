/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_PIXRECTGS_H
#define _XGLI_PIXRECTGS_H

#pragma ident	"@(#)PixRectGs.h	1.4	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/PixRect.h"
#include "GsInfo.h"
#include "GsBuff.h"

class XglContext;

class XglPixRectGs : public XglPixRect {
  friend XglDpDevGs;                  // for assigning Drawable
  friend XglDpCtxGs;

  public:
    //
    // Constructor
    //
    XglPixRectGs::XglPixRectGs(Cg12_info*      fb_info, 
			       Gpsi_dev_info*  gpsi_dev_info,
                               Gpsi_ctx_cache* cache_info) :

                               fbInfo(fb_info),
                               gpsiDevInfo(gpsi_dev_info),
                               cache(cache_info){}
    //
    // Destructor
    //
   ~XglPixRectGs(){};
    
    //
    // These methods must be supplied by subclasses.
    // They get and set a value at a given (X,Y) location.
    //
    // Note: it is undefined what happens if the (X,Y) location
    // is greater than the size of the PixRect or if the pixel
    // at that location is not visible (i.e. obscured).
    // This should be taken care of at a higher level.
    //
    virtual Xgl_usgn32 getValue(Xgl_usgn32, Xgl_usgn32) const;
    virtual void       setValue(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32);

    void reassign(void*, Xgl_usgn32, Xgl_usgn32, Xgl_usgn32, Xgl_usgn32);

    //
    // Pure virtual functions must be defined by subclasses. 
    // Currenly, there is no purpose for these in the GS pipeline.
    // The get/setValueByPointer() are only defined because of
    // the requirement in PixRect.h as pure virtual functions.
    //
    virtual void getValueByPointer(Xgl_usgn32, Xgl_usgn32, void*){};
    virtual void setValueByPointer(Xgl_usgn32, Xgl_usgn32, const void*){};

  private:
    Cg12_info*      fbInfo;
    Gpsi_dev_info*  gpsiDevInfo;
    Gpsi_ctx_cache* cache;
};

#endif  /* _XGLI_PIXRECTGS_H */
