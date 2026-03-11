/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DrawableSvr.cc	1.13	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/DrawableSvr.h"
#include "xgli/utils.h"
#include "xgli/XServer.h"


//
// Constructors
//

XglDrawableSvr::XglDrawableSvr(Xgl_obj_desc *desc, XglDevice* dev) 
	: XglDrawableClient(desc, dev)
{
	TRACE("XglDrawableSvr::XglDrawableSvr");

	type = XGL_WIN_SRVR ;
	lockType = DR_LK_FUNC ;
}


//
// Destructor
//


XglDrawableSvr::~XglDrawableSvr()
{
	TRACE("XglDrawableSvr::~XglDrawableSvr");
}


// XglDrawableSvr functions



// Identical to XglDrawableClient::grabWindow.  TODO: optimize
// for server dga?  Nuke entirely?

XglDrawableSvr *
XglDrawableSvr::grabWindow(Xgl_obj_desc* desc, XglDevice* dev)
{
	Xgl_X_window*	p_window ;
	Dga_token	token ;
	Dga_window	clientp ;
	Display		*dpy ;
	Window		win ;
	XglDrawableSvr	*rval ;

        // TODO: check if desc != NULL ???
	XGLI_ASSERT( (desc->win_ras.type & XGL_WIN_MASK) == XGL_WIN_X ) ;
	p_window = (Xgl_X_window*)(desc->win_ras.desc);

#ifdef	TODO
	DGA_INIT() ;
#endif

	dpy = (Display *) p_window->X_display ;
	win = (Window) p_window->X_window ;

	token = XDgaGrabWindow(dpy, win) ;
	if( token == 0 )
	  return NULL ;

	clientp = dga_win_grab((int)win, token) ;
	if( clientp == NULL ) {
	  XDgaUnGrabWindow(dpy, win) ;
	  return NULL ;
	}

	rval = new XglDrawableSvr(desc, dev) ;

	rval->dgaToken = token ;
	rval->dgaWindow = clientp ;
	rval->devFd = dga_win_devfd(clientp) ;	// TODO: nuke this?
//	rval->clipId = clientp->c_clipseq ;	// TODO: nuke this?

	/* exersize the lock TODO: nuke this */
	rval->winLock() ;
        rval->windowUpdate();
	rval->winUnLock() ;

	return rval ;
}




// Get window's depth from window system.  HOW?

Xgl_sgn32
XglDrawableSvr::getWindowDepth()
{
    if (!windowDepth)
        windowDepth = (XglXServer::getWinDepth())(win) ;
    return windowDepth;
}



void
XglDrawableSvr::winLock_f()
{
	if( DGA_WIN_MODIF(dgaWindow) )
	  windowUpdate() ;
}


void
XglDrawableSvr::winUnLock_f() { }
