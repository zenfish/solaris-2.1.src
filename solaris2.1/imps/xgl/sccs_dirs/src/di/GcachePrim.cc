/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GcachePrim.cc	1.2	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/Gcache.h"
#include "xgli/GcachePrim.h"
#include "xgli/Context3d.h"
#include "xgli/utils.h"

#ifdef _SOLARIS1

#include <malloc.h>

#else

#include <stdlib.h>

#endif



XglGcachePrim::XglGcachePrim(XglGcache* gc)
{
    num_saved_planes = 0;
    num_alloced_planes = 0;
    saved_planes = NULL;
    model_clipped = FALSE;
    gcache_obj = gc;
}

XglGcachePrim::~XglGcachePrim()
{
    if (saved_planes) {
	XGLI_FREE(saved_planes);
    }
}

Xgl_boolean
XglGcachePrim::isA(XgliGcachePrimType t)
{
    return (t == XGL_GCACHE_PRIM);
}

    
// TODO -- The following two routines are incorrect!
//	They use the model clip planes directly from the context.
//      The context model clip planes are really in World Coordinates.
//	These routines should get the model clip planes from the
//      ViewGrpItf (which we plan to make part of the ctx)
//
    
Xgl_usgn32
XglGcachePrim::saveModelClippingState(XglContext3d* ctx)
{
    register	int 			i;
    register	Xgl_plane*		dest_pl;
    register	const Xgl_plane*	src_pl;
    
    num_saved_planes = ctx->getModelClipPlaneNum();

    if (num_saved_planes == 0) {
	model_clipped = FALSE;
	return 0;
    }
    model_clipped = TRUE;
	
    if (num_alloced_planes < num_saved_planes) {
	if (saved_planes)
	    XGLI_FREE(saved_planes);

	saved_planes = (Xgl_plane*)
	    malloc((unsigned)(sizeof(Xgl_plane) * num_saved_planes));

	if (saved_planes == NULL) {
	    //TODO error process for malloc failure
	    return 0;
	}
	num_alloced_planes = num_saved_planes;
    }
    dest_pl = saved_planes;
    src_pl = ctx->getModelClipPlanes();

    for (i = 0; i < num_saved_planes; i++) {
	*dest_pl++ = *src_pl++;
    }

    return num_saved_planes;
}

#define PT_F3D_NEQ(p1, p2)              \
         (((p1).x != (p2).x) ||         \
          ((p1).y != (p2).y) ||         \
          ((p1).z != (p2).z))
   
	
Xgl_boolean
XglGcachePrim::validateModelClippingState(XglContext3d* ctx)
{
    register	int 			i;
    register	Xgl_plane*		saved_pl;
    register	const Xgl_plane*	ctx_pl;

    if (num_saved_planes != ctx->getModelClipPlaneNum()) {
	return FALSE;
    }
    
    saved_pl = saved_planes;
    ctx_pl = ctx->getModelClipPlanes();

    for (i = 0; i < num_saved_planes; i++) {
	if (PT_F3D_NEQ(saved_pl->pt, ctx_pl->pt) ||
	    PT_F3D_NEQ(saved_pl->normal, ctx_pl->normal)) {
	    return(FALSE);
	}
	saved_pl++;
	ctx_pl++;
    }
    return(TRUE);
}

