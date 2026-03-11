/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DrawableCgm.cc	1.9	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/DrawableCgm.h"


//
// Constructors
//

XglDrawableCgm::XglDrawableCgm(Xgl_obj_desc*, XglDevice *dev)
	: XglDrawable(dev)
{
    TRACE("XglDrawableCgm::XglDrawableCgm");
    drawclass = DRW_CGM ;
}


XglDrawableCgm::~XglDrawableCgm()
{}


// Return the character string name for the driver for this framebuffer.
// This is always type "xglSUNWcgm"

const char *
XglDrawableCgm::getPipeName() const
{
	return "xglSUNWcgm" ;
}


// Grab the window.  Always succeeds.

XglDrawableCgm *
XglDrawableCgm::grabWindow(Xgl_obj_desc* desc, XglDevice *device)
{
	// TODO: fill with info about window?
	return new XglDrawableCgm(desc, device) ;
}


Xgl_boolean
XglDrawableCgm::matchDesc(Xgl_obj_desc*)
{
	return FALSE ;
}
