/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GcachePrimPtList.cc	1.3	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/GcachePrimPtList.h"
#include "xgli/Context3d.h"
#include "xgli/Utils3d.h"

XglGcachePrimPtList::XglGcachePrimPtList(XglGcache* gc) : XglGcachePrim(gc)
{
}

XglGcachePrimPtList::~XglGcachePrimPtList()
{

}


Xgl_boolean
XglGcachePrimPtList::isA(XgliGcachePrimType t)
{
    if (t == XGL_GCACHE_PRIM_PT_LIST)
	return TRUE;
    else
	return XglGcachePrim::isA(t);
}


void
XglGcachePrimPtList::deallocate()
{
    plm.free_lists();
}


void
XglGcachePrimPtList::modelClipMpline(XglContext3d* ctx)
{
    Xgli_api_data	out_api_data;
    
    XglViewGrp3dItf*	viewGrp = ctx->getViewGrp();

    setupPrimData();

    XgliUtModelClipMpline(ctx, viewGrp, primData.getApiData(),
			  &out_api_data);

    plm.use_pt_lists(NULL,
		     out_api_data.point_data.num_pt_lists,
		     out_api_data.point_data.pt_lists);

    display_pll = plm.get_pll();
    
}


void
XglGcachePrimPtList::modelClipMarker(XglContext3d* ctx)
{
    Xgli_api_data	out_api_data;
    XglViewGrp3dItf*	viewGrp = ctx->getViewGrp();

    setupPrimData();
    
    XgliUtModelClipMarker(ctx, viewGrp, primData.getApiData(),
			  &out_api_data);

    plm.use_pt_lists(NULL,
		     out_api_data.point_data.num_pt_lists,
		     out_api_data.point_data.pt_lists);

    display_pll = plm.get_pll();
}

