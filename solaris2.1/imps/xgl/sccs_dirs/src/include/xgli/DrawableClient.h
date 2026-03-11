/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DRAWABLE_CLIENT_H
#define _XGLI_DRAWABLE_CLIENT_H

#pragma ident	"@(#)DrawableClient.h	1.23	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/Drawable.h"

class XglDrawableRtn;
class XglRasterWin;

class XglDrawableClient : public XglDrawable {
  public:
    XglDrawableClient(Xgl_obj_desc*, XglDevice *);
    ~XglDrawableClient();

    static Xgl_boolean	possible(Xgl_obj_desc*, XglDevice*) ;
    static XglDrawableClient * grabWindow(Xgl_obj_desc*, XglDevice*);
    Xgl_boolean		unGrabWindow();
    Xgl_boolean		matchDesc(Xgl_obj_desc *) ;
    void		getDescriptor(void *) const ;

    const char*		getDeviceName() const;
    Dga_window		getDgaWindow() {return dgaWindow;}

//  Xgl_boolean		grabColor(Display* dpy, Colormap cmap);
//  Xgl_boolean		unGrabColor(Display* dpy, Colormap cmap);

    Xgl_boolean		grabWids(int nwids);
    void		getWid(int &nwid, int &start_wid, int &cur_wid) const ;

    Xgl_boolean		grabFCS(int nfcs);

    Xgl_boolean		grabZbuf(int nzbuftype);

    Xgl_boolean		grabStereo(int st_mode);

    Xgl_boolean		grabBuffers(int nbuffers);
    Xgl_boolean		unGrabBuffers();
    void		setWriteBuffer(int buffer, int(*writefunc)(),caddr_t) ;
    void		setReadBuffer(int buffer, int(*readfunc)(),caddr_t) ;
    void		setDisplayBuffer(int buffer, int(*visfunc)(),caddr_t) ;
    int			dbDisplayComplete(int) ;
    void		dbDisplayWait() ;
    u_int		dbGetWid() ;

    void		resize() ;
    void		windowUpdate() ;

    Xgl_sgn32		getWindowDepth();

//  Xgl_usgn32*		getClipMask(Xgl_irect* r) const
//				   { return wsCliplist.getBitmapClipMask();}

//  void		setCursorPosition(int x, int y);
//  void		setCursorImageMemory(Dga_curs_memimage* memimgp);


    // Handle retained drawable

    // called by XglRasterWin::updateRtnDevice()
    void                dgaWinLock() { DGA_WIN_LOCK(dgaWindow); }
    void                dgaWinUnlock() { DGA_WIN_UNLOCK(dgaWindow); }

    int                 getRetainedPath(char* path) const 
                                   { return XDgaGetRetainedPath(dpy, win, path); }
    XglDrawableRtn*     getDrawableRtn() { return drawableRtn; }

    // Sean: called only once in XglRasterWin::createRtnDevice() during
    // setBackingStore() Ed, it's possible to preserve drawableRtn if we
    // want to, but let's decide who maintains it.
    Xgl_boolean		grabRetainedWindow();
    Xgl_boolean		unGrabRetainedWindow();

  protected:
    void		winLock_f() ;
    void		winUnLock_f() ;
    friend void		cursupdate(caddr_t, Dga_window,
				int,int, Dga_curs_memimage *) ;

    Display		*dpy ;
    int			screen ;
    Window		win ;
    Dga_token		dgaToken;	// "cookie" returned by server.
    Dga_window		dgaWindow;	// dga pointer from libdga
    XglDrawableRtn*     drawableRtn;    // retained drawable if exists
};


	// TODO colormap grabber



#endif  /* _XGLI_DRAWABLE_CLIENT_H */
