/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)PixRectMemAssigned.cc	1.4	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/PixRectMemAssigned.h"

void
XglPixRectMemAssigned::reassign(void*	b,
				    Xgl_usgn32	w,
				    Xgl_usgn32	h,
				    Xgl_usgn32	d,
				    Xgl_usgn32	stride)
{
    baseAddress = b;
    width = w;
    height = h;
    depth = d;
    lineBytes = stride;

}
