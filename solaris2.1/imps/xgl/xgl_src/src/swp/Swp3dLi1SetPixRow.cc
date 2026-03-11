/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp3dLi1SetPixRow.cc	1.2	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/Utils3d.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "SwpCtx3dDef.h" 


int XglSwpCtx3dDef::li1SetPixelRow(Xgl_usgn32 start_col, 
				   Xgl_usgn32 row,
				   Xgl_usgn32 count, 
				   Xgl_color* color, 
				   Xgl_boolean do_retained)
{
    Xgl_pt_i2d pt;
    pt.y = row;
    pt.x = start_col;
    for (Xgl_usgn32 i = 0; i < count; i++, pt.x++, color++) {
	itfMgr->li1SetPixel(&pt, color, do_retained);
    }
    return 1; //return success (ignoring setpixel return value)
}
