/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)FaceDist.cc	1.9	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/utils.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PipeCtx3d.h"
#include "xgli/PrimData.h"
#include "xgli/ViewCache3d.h"

#define XGLI_DOT_PRODUCT(a, b) \
			((a)->x*(b)->x + (a)->y*(b)->y + (a)->z*(b)->z)

//
//  FaceDist.cc:
//	Face distinguishing utilities
//


const Xgli_surf_attr_3d*  XgliUtFaceDistinguish(
    XglContext3d*    ctx,
    Xgl_pt_f3d*      normal,
    Xgl_pt_f3d*      pt)
{
    XglViewCache3d*    view_cache = ctx->getViewCache();
    const Xgl_pt_d3d&  eye = view_cache->getEyeMc();
    float              dot;

    if (view_cache->getParallelProj()) {

	//
	//  If the projection is parallel, then we can just use the eye
	//  vector directly.
	//
	dot = XGLI_DOT_PRODUCT(normal, &eye);
    } else {

	//
	//  The projection is perspective, so we manufacture the eye vector
	//  from the eye point, and the given point on the surface.
	//
	Xgl_pt_f3d   vec;

	vec.x = pt->x - eye.x;
	vec.y = pt->y - eye.y;
	vec.z = pt->z - eye.z;
	dot = XGLI_DOT_PRODUCT(normal, &vec);
    }

    //
    //  If the dot is < 0 then angle between the normal and the eye is > 90
    //  degrees, so the surface is back-facing.
    //
    if (dot > 0)
	return(ctx->getSurfBackAttr3d());
    else
	return(ctx->getSurfFrontAttr3d());
}
