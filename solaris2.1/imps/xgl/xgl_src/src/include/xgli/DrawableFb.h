/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DRAWABLE_FB_H
#define _XGLI_DRAWABLE_FB_H

#pragma ident	"@(#)DrawableFb.h	1.11	92/10/23 SMI"	/* SOURCE	*/

#ifndef _XGLI_DRAWABLE_H
#include "xgli/Drawable.h"
#endif


	// DGA on a raw framebuffer, i.e. not under any window system.

class XglDrawableFb : public XglDrawable {
  public:
    XglDrawableFb(Xgl_obj_desc *, XglDevice *);
    ~XglDrawableFb();

    static Xgl_boolean	possible(Xgl_obj_desc*, XglDevice *) ;
    static XglDrawableFb *	grabWindow(Xgl_obj_desc*, XglDevice *);
    virtual Xgl_boolean	unGrabWindow();
    virtual Xgl_boolean	matchDesc(Xgl_obj_desc *) ;
    virtual void	getDescriptor(void *) const;

    virtual const char*	getDeviceName() const;

//  virtual void	grabRetainedWindow(Xgl_X_window *);
//  virtual void	unGrabUnRetainedWindow(Xgl_X_window *);
//  virtual void	getRetainedPath(Xgl_X_window *);

//  virtual Xgl_boolean	grabColor(Display* dpy, Colormap cmap);
//  virtual Xgl_boolean	unGrabColor(Display* dpy, Colormap cmap);

//  virtual void	grabWids(Xgl_X_window*, int nwids);

//  virtual void	grabFCS(Xgl_X_window*, int nfcs);

//  virtual void	grabZbuf(Xgl_X_window*, int nzbuftype);

//  virtual void	grabStereo(Xgl_X_window*, int st_mode);

//  virtual void	grabBuffers(Xgl_X_window*, int nbuffers);
//  virtual void	unGrabBuffers(Xgl_X_window*);

    virtual void	windowUpdate();		// TODO
//  virtual void        cursorGrabberUpdate();        // TODO

//  virtual Xgl_usgn32*	getClipMask(Xgl_irect* r) const
//				   { return wsCliplist.getBitmapClipMask();}

//  virtual void	setCursorPosition(int x, int y);
//  virtual void	setCursorImageMemory(Dga_curs_memimage* memimgp);

  private:
    char		*devname ;
};


#endif  /* _XGLI_DRAWABLE_FB_H */
