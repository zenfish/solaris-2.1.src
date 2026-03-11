/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)PixRectMemAllocated.cc	1.8	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/utils.h"
#include "xgli/PixRectMemAllocated.h"


XglPixRectMemAllocated::XglPixRectMemAllocated()
{
}

XglPixRectMemAllocated::~XglPixRectMemAllocated()
{
    deallocate();
}


void*
XglPixRectMemAllocated::reallocate(Xgl_usgn32 w,
				   Xgl_usgn32 h,
				   Xgl_usgn32 d)

{
    width = w;
    height = h;
    depth = d;

    
    if((depth == 0) ||
       (width == 0) ||
       (height == 0)) {
	// it is OK to ask for a zero-sized pixrect;
	return NULL;
    }
    
    switch (depth) {
	/* scan lines 16-bit aligned */
      case 1:
      case 8:
	lineBytes = ((((width * depth) + 15) >> 3 ) & ~1);
	break;
	
	/* scan lines 32-bit aligned */	
      case 16:
      case 32:
      case 48:
	lineBytes = ((((width * depth) + 31) >> 3 ) & ~3);
	break;

    }
    
    deallocate();

    baseAddress = (void*)new Xgl_usgn8[height * lineBytes];

    return baseAddress;
}

void
XglPixRectMemAllocated::deallocate()
{
    if (baseAddress)
	XGLI_DELETE_ARRAY(baseAddress);
}
