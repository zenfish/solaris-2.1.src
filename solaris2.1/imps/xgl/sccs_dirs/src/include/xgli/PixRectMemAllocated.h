/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_PIXRECTMEMALLOCATED_H
#define _XGLI_PIXRECTMEMALLOCATED_H

#pragma ident	"@(#)PixRectMemAllocated.h	1.5	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/PixRectMem.h"

//
// An Object which manages (i.e. allocates and deallocates) a
// memory-based Pix Rect of the given dimensions.
//

class XglPixRectMemAllocated : public XglPixRectMem {
  public:

    XglPixRectMemAllocated();
    ~XglPixRectMemAllocated();
    
    //
    // Returns the address of the newly allocated memory raster.
    // If allocations fails, the return value is NULL.
    //
    void*	reallocate(Xgl_usgn32 width,
			   Xgl_usgn32 height,
			   Xgl_usgn32 depth);

    //
    // Release memory used for the PixRect back to the system.
    //
    void	deallocate();
    
};


#endif  /* _XGLI_PIXRECTMEMALLOCATED_H */
