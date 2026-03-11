/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DRAWABLE_RTN_H
#define _XGLI_DRAWABLE_RTN_H

#pragma ident	"@(#)DrawableRtn.h	1.16	92/10/23 SMI"

#include "xgli/Drawable.h"

class XglDrawableClient;
union Dga_retained_device_info;


class XglDrawableRtn : public XglDrawable {
  public:
    XglDrawableRtn(Xgl_obj_desc*, XglDevice *, XglDrawableClient*);
    ~XglDrawableRtn();

    // grab-window is not supported for retained grabber, since this is
    // done by the parent drawable.

    const char*		getDeviceName() const;
    Xgl_sgn32		getWindowDepth();

    void		windowUpdate() ;

    virtual const char* getPipeName() const;
                                   // return either mem or fb name
                                   // depending on whether it's cached in HW

    // TODO: would it make more sense to have different drawableRtn for
    //       winras and memras??
    // use for winras - return baseDrw's descriptor
    void                getDescriptor(void* desc) const;

#ifdef XGL_CORE
    // use for memras
    caddr_t		getRtnPixels() { return dga_rtn_pixels(baseDrw->getDgaWindow()); }
    Xgl_usgn32		getLineBytes() {return lineBytes;}

    void                getRtnDimensions(Xgl_sgn16* w,
					 Xgl_sgn16* h,
					 Xgl_usgn32* line_bytes) 
			    { dga_rtn_dimensions( baseDrw->getDgaWindow(),
				w, h, (u_int*)line_bytes); }

    // Internal function

    Xgl_boolean         checkRtn();  
                                   // call dga_rtn_active()
                                   // call dga_rtn_cached(); set cachedinHW
                                   // call dga_rtn_devtype() if cachedinHW 
                                   //      set fbType;
    Xgl_usgn32          getCachedInHw() const { return cachedInHw; }
    Dga_retained_device_info* RtnDevinfo() 
                        { return (Dga_retained_device_info*)
				dga_rtn_devinfo(baseDrw->getDgaWindow()); }
#endif

private:
    XglDrawableClient*  baseDrw;
    Xgl_usgn8           devFbType;	// from dga_rtn_devtype();
					// needed for getPipeName()
    Xgl_usgn32          cachedInHw;     // from dga_rtn_cached()
    Xgl_usgn32		lineBytes ;	// for memRas
};



#endif  /* _XGLI_DRAWABLE_RTN_H */
