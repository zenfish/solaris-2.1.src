/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DrawableMem.cc	1.8	92/10/23 SMI"	/* SOURCE	*/


#include "xgli/DrawableMem.h"


//
// Constructors
//

XglDrawableMem::XglDrawableMem(Xgl_obj_desc*, XglDevice *dev)
	: XglDrawable(dev)
{
    TRACE("XglDrawableMem::XglDrawableMem");
    drawclass = DRW_MEM_RAS;
    lockType = DR_LK_NONE;
    devFd = -1;
    windowWidth  = 0;
    windowHeight = 0;
    windowDepth = 0;
    
}

XglDrawableMem::~XglDrawableMem()
{
    
}

// Return the character string name for the driver for this framebuffer.
// This is always type "xglSUNWmem"

const char *
XglDrawableMem::getPipeName() const
{
	return "xglSUNWmem" ;
}


// Grab the window.  Always succeeds.

XglDrawableMem *
XglDrawableMem::grabWindow(Xgl_obj_desc* desc, XglDevice *dev)
{
	// TODO: fill with info about window?
	return new XglDrawableMem(desc, dev) ;
}


Xgl_boolean
XglDrawableMem::matchDesc(Xgl_obj_desc*)
{
	return FALSE ;
}


Xgl_sgn32
XglDrawableMem::getWindowDepth()
{
	return windowDepth ;
}
