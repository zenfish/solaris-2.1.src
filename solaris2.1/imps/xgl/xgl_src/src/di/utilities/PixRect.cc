/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)PixRect.cc	1.7	92/10/23 SMI"	/* SOURCE	*/



#include "xgli/PixRect.h"

XglPixRect::XglPixRect()
{
    width = height = depth = 0;
    isMemoryFlag = FALSE;
}


XglPixRect::~XglPixRect()
{
}


//
// This is simple, quick implementation. Subclasses could do
// this much better.

void
XglPixRect::fillRectangle(Xgl_usgn32 xmin,
			  Xgl_usgn32 xmax,
			  Xgl_usgn32 ymin,
			  Xgl_usgn32 ymax,
			  Xgl_usgn32 val)
{
    register Xgl_usgn32		x,y;

    for (y = ymin; y < ymax; y++) {
	for (x = xmin; x < xmax; x++) {
	    setValue(x, y, val);
	}
    }
}
