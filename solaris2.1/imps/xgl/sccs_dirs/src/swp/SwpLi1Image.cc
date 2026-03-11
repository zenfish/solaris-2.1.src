
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)SwpLi1Image.cc	1.11	92/10/23 SMI"
 
#include "xgli/utils.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "SwpCtx3dDef.h" 
#include "xgli/Context2d.h"
#include "xgli/ItfMgr2d.h"
#include "xgli/PipeCtx2d.h"
#include "SwpCtx2dDef.h" 

int XglSwpCtx3dDef::li1Image(Xgl_pt_f3d*     position,
    	                     Xgl_bounds_i2d* rectangle,
	                     XglRaster*      src_ras,
                             Xgl_boolean     do_retained)
{
	return 0;
}

int XglSwpCtx2dDef::li1Image(Xgl_pt_f2d*     position,
    	                     Xgl_bounds_i2d* rectangle,
	                     XglRaster*      src_ras,
                             Xgl_boolean     do_retained)
{
	return 0;
}
