/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_PIXRECTXLIB_H
#define _XGLI_PIXRECTXLIB_H

#pragma ident  "@(#)PixRectXlib.h 1.10     92/10/23 SMI"

#include <X11/Xlib.h>
#include <X11/extensions/multibuf.h>
#include "xgli/PixRect.h"
#include "DpLibXlib.h"

//
// A class for Xlib Raster. Given an address of a pixel at (X,Y)
// an application can access other pixels directly.
//

class XglPixRectXlib : public XglPixRect {
    friend XglDpDevXlib;                // for assigning pDrawable
    private:
        // X window descriptor info
        Display*        display;
        int             screen;
        Window          window;
        Drawable        srcBuf;
        Drawable        renderBuf;
        Drawable*       pDrawBuf;
        Drawable*       pDisplayBuf;
        Multibuffer*    buffersUpdate;
        XImage*         xImage;
    
        GC              gc;             // use seperate GC`s for LI3 from LI2
        Xgl_rop_mode    rop;            // cashed rop mode
        Xgl_usgn32      plane_mask;     // cashed plane_mask
        int             getXFunction(const Xgl_rop_mode) const;
    public:
        XglPixRectXlib(XglRasterWin*);
    
        virtual Xgl_usgn32  getValue(Xgl_usgn32 x, Xgl_usgn32 y) const;
        virtual void    setValue(Xgl_usgn32 x, Xgl_usgn32 y, Xgl_usgn32 v);
        virtual void getValueByPointer(Xgl_usgn32 x, Xgl_usgn32 y, void* p);
        virtual void setValueByPointer(Xgl_usgn32 x, Xgl_usgn32 y, const void* p);

        void    setSrcBuf(Xgl_buffer_sel);
        void    setRenderBuf(Xgl_render_mode);
        void    reassign(Xgl_usgn32 width, Xgl_usgn32 height);
        void    setMaskAndRop(Xgl_rop_mode, Xgl_usgn32);
        void    getSrcXImage();
        void    destroySrcXImage();
};

inline
int XglPixRectXlib::getXFunction(const Xgl_rop_mode rop_mode) const
{
    return XglDpLibXlib::xRop[rop_mode];
}


#endif  /* _XGLI_PIXRECTXLIB_H */
