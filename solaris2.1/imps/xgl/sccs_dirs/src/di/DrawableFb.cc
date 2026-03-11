/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DrawableFb.cc	1.18	92/10/23 SMI"	/* SOURCE	*/

#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#ifdef	_SOLARIS1
#include <sun/fbio.h>
#else
#include <sys/fbio.h>
#endif
#include "xgli/utils.h"
#include "xgli/DrawableFb.h"

	// TODO: debug only

#ifndef	XGL_WIN_SCREEN_RAS
#define	XGL_WIN_SCREEN_RAS	4	// TODO: nuke this when xgl.h
#endif					// is updated.


//
// Constructors
//


XglDrawableFb::XglDrawableFb(Xgl_obj_desc *desc, XglDevice *dev)
	: XglDrawable(dev)
{
	char		*name ;

	TRACE("XglDrawableFb::XglDrawableFb");
	type = XGL_WIN_SCREEN_RAS ;

	name = (char *)(desc->win_ras.desc) ;

	devname = new char[strlen(name)+1] ;
	strcpy(devname, name) ;
}


//
// Destructor
//

XglDrawableFb::~XglDrawableFb()
{
	TRACE("XglDrawableFb::~XglDrawableFb");
	delete devname ;
}


//
//  Internal Functions
//



// Determine if access is possible on this window.  This may require
// creating an entire Drawable context and then destroying it.
// TODO: do this without actually creating a Drawable context.
// TODO: nuke this entirely.

Xgl_boolean XglDrawableFb::possible(Xgl_obj_desc* desc, XglDevice *dev)
{
	XglDrawableFb	*rval ;
	rval = grabWindow(desc, dev) ;
	if( rval != NULL )
	  rval->unGrabWindow() ;
	return rval != NULL ;
}


// Grab the framebuffer.  Return NULL on error.  There shouldn't be an
// error if possible() returned TRUE, but anything can happen.
// Note that the framebuffer is opened every time this function is
// called.  TODO: close fb here?

XglDrawableFb *
XglDrawableFb::grabWindow(Xgl_obj_desc* desc, XglDevice *dev)
{
	XglDrawableFb	*rval ;
	struct fbtype	fbtype ;

	XGLI_ASSERT( (desc->win_ras.type & XGL_WIN_MASK) == XGL_WIN_SCREEN_RAS);

	rval = new XglDrawableFb(desc, dev) ;

	rval->devFd = open(rval->devname,O_RDWR) ;
	ioctl(rval->devFd, FBIOGTYPE, &fbtype) ;
	rval->windowX = 0 ;
	rval->windowY = 0 ;
	rval->windowWidth = fbtype.fb_width ;
	rval->windowHeight = fbtype.fb_height ;
	rval->wsClipList.num_irects = 1 ;
	rval->wsClipList.rects = new Xgl_irect[1] ;
	rval->wsClipList.rects[0].xmin = rval->windowX ;
	rval->wsClipList.rects[0].ymin = rval->windowY ;
	rval->wsClipList.rects[0].xmax = rval->windowWidth ;
	rval->wsClipList.rects[0].ymax = rval->windowHeight ;

	return rval ;
}


// Ungrab the window.  Return FALSE on error.  There shouldn't be an
// error, but anything can happen.  Currently assumes that there's
// one open of the frambuffer per grab, and closes the fb at this time.

Xgl_boolean
XglDrawableFb::unGrabWindow()
{
	close(devFd) ;
	delete this ;
	return TRUE ;
}


Xgl_boolean
XglDrawableFb::matchDesc(Xgl_obj_desc* desc)
{
	char		*name ;

	if( (desc->win_ras.type & XGL_WIN_MASK) != XGL_WIN_SCREEN_RAS )
	  return FALSE ;

	name = (char *)(desc->win_ras.desc) ;
	return strcmp(devname,name) == 0 ;
}


void
XglDrawableFb::getDescriptor(void *desc) const
{
	strcpy((char *)desc, devname) ;
}


// Return character device name.  This is not a copy operation, it
// simply returns the string from the drawable object.
const char *
XglDrawableFb::getDeviceName() const
{
	return devname ;
}

// TODO
void XglDrawableFb::windowUpdate()
{
}
