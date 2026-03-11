/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_PIXRECTMEMASSIGNED_H
#define _XGLI_PIXRECTMEMASSIGNED_H

#pragma ident	"@(#)PixRectMemAssigned.h	1.4	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/PixRectMem.h"


//
// A PixRect which created on existing memory; for example,
// a mmapped framebuffer or an XglPixRectMemAllocated object.
//

class XglPixRectMemAssigned : public XglPixRectMem {
  public:
    void	reassign(void* 		baseAddrs,
			 Xgl_usgn32	width,
			 Xgl_usgn32	height,
			 Xgl_usgn32	depth,
			 Xgl_usgn32	lineBytes);

};

#endif  /* _XGLI_PIXRECTMEMASSIGNED_H */
