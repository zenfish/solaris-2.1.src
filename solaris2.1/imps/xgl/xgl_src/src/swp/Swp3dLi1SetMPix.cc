/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp3dLi1SetMPix.cc	1.2	92/10/23 SMI"	/* SOURCE	*/


#include "xgli/Utils3d.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "SwpCtx3dDef.h" 


int XglSwpCtx3dDef::li1SetMultiPixel(Xgl_usgn32 count, Xgl_pt_i2d* pt, 
				     Xgl_color* color, 
				     Xgl_boolean do_retained)
{
    for (Xgl_usgn32 i = 0; i < count; i++, pt++, color++) {
	itfMgr->li1SetPixel(pt, color, do_retained);
    }
    return 1; //return success (ignoring setpixel return value)
}
