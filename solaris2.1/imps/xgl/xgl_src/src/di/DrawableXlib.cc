/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DrawableXlib.cc	1.16	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/DrawableXlib.h"
#include "xgli/DrawableClient.h"


//
// Constructors
//

XglDrawableXlib::XglDrawableXlib(Xgl_obj_desc *desc, XglDevice *dev)
	: XglDrawable(dev)
{
    TRACE("XglDrawableXlib::XglDrawableXlib");

    Xgl_X_window*	p_window ;
    XWindowAttributes   wa;

    type = XGL_WIN_NONE ;
    drawclass = DRW_WIN_RAS ;

    p_window = (Xgl_X_window*)(desc->win_ras.desc);

    dpy = (Display *) p_window->X_display ;
    screen = p_window->X_screen ;
    win = (Window) p_window->X_window ;

    XGetWindowAttributes(dpy, win, &wa);
    // The Visual structure is different with C++ ...
    visualClass  = (int)wa.visual->c_class;
    windowWidth  = wa.width;
    windowHeight = wa.height;
    windowDepth  = wa.depth;
    clipStatus   = DRW_EXPOSED;
}

XglDrawableXlib::~XglDrawableXlib()
{}


// Return the character string name for the driver for this framebuffer.
// This is always type "xglSUNWxlib"

const char *
XglDrawableXlib::getPipeName() const
{
    return "xglSUNWxlib" ;
}


// Grab the window

XglDrawableXlib *
XglDrawableXlib::grabWindow(Xgl_obj_desc* desc, XglDevice *dev)
{
    XglDrawableXlib	*rval ;

    if( (desc->win_ras.type & XGL_WIN_MASK) != XGL_WIN_X ) {
        // TODO: error processing:
        return NULL ;
    }

    rval =  new XglDrawableXlib(desc, dev) ;
    if (rval == NULL) {
        // TODO: error processing:
        return NULL;
    }

    rval->resize() ;
    return rval ;
}


Xgl_boolean
XglDrawableXlib::matchDesc(Xgl_obj_desc* desc)
{
	Xgl_X_window*    loc_desc;

	if( (desc->win_ras.type & XGL_WIN_MASK) != XGL_WIN_X )
	    return FALSE ;

	loc_desc  = (Xgl_X_window*)(desc->win_ras.desc);

	return ( dpy == loc_desc->X_display &&
		 screen  == loc_desc->X_screen  &&
		 win  == loc_desc->X_window   );
}


// Fills in the incoming data with the stored descriptor used
// at creation time. 

void
XglDrawableXlib::getDescriptor(void *desc) const
{
	TRACE("XglDrawableXlib::getDescriptor");

	Xgl_X_window*	p_window = (Xgl_X_window*) desc;

	p_window->X_display = (void *)dpy ;
	p_window->X_screen = screen ;
	p_window->X_window = (Xgl_usgn32) win ;
}


// Notification that the window has been resized.
// This is the only place where we actually update the window
// dimensions

void
XglDrawableXlib::resize()
{
	Window	root ;
	int	x,y ;
	unsigned int	w,h, bw, d ;

	XGetGeometry(dpy,win, &root, &x,&y,&w,&h, &bw, &d) ;
	windowWidth = w ;
	windowHeight = h ;
	clipFlag = TRUE ;
}


Xgl_sgn32
XglDrawableXlib::getWindowDepth()
{
    return windowDepth;
}

