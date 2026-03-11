/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GcachePrimMpline.cc	1.2	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/Gcache.h"
#include "xgli/GcachePrimMpline.h"
#include "xgli/Context2d.h"
#include "xgli/Context3d.h"
#include "xgli/Device.h"
#include "xgli/RasterWin.h"
#include "xgli/ItfMgr2d.h"
#include "xgli/ItfMgr3d.h"

Xgl_boolean
XglGcachePrimMpline::isA(XgliGcachePrimType t)
{
    if (t == XGL_GCACHE_PRIM_MPLINE)
	return TRUE;
    else
	return XglGcachePrimPtList::isA(t);
}

void
XglGcachePrimMpline::display(XglContext* c)
{
    Xgl_boolean	do_retained;
    
    setupPrimData();
    do_retained = ((c->getDevice()->getObjType() == XGL_WIN_RAS) &&
		   (((XglRasterWin*)c->getDevice())->getDoRetained()));
    
    if ((c->getObjType() == XGL_3D_CTX) && saved_ctx_is_3d) {
	XglContext3d*	ctx = (XglContext3d*) c;

	ctx->assignCurStrokeAsLine();
	ctx->initItfMgrUdTableFlag();
	ctx->getItfMgr()->li1MultiPolyline(&primData, FALSE, do_retained);
	ctx->getUpdateTable()->setViewGroupChanged(FALSE);
    }
    else if ((c->getObjType() == XGL_2D_CTX) && !saved_ctx_is_3d) {
	XglContext2d*	ctx = (XglContext2d*) c;

	ctx->assignCurStrokeAsLine();
	ctx->initItfMgrUdTableFlag();
	ctx->getItfMgr()->li1MultiPolyline(&primData, FALSE, do_retained);
	ctx->getUpdateTable()->setViewGroupChanged(FALSE);	
    }
    else {
	//TODO error mismatch
    }
}

Xgl_boolean
XglGcachePrimMpline::validate(XglContext* ctx)
{
    if (saved_ctx_is_3d && (ctx->getObjType() == XGL_3D_CTX))
	return (validateModelClippingState((XglContext3d*)ctx));
    else
	return (TRUE);
}

void
XglGcachePrimMpline::cache(XglContext* ctx,
			   Xgl_bbox	*bbox,
			   Xgl_usgn32	n_pls,
			   Xgl_pt_list	*pls)
{
    if ((n_pls == 0) || (pls == NULL)) {
	orig_prim_type = XGL_PRIM_NONE;
	render_prim_type = XGL_PRIM_NONE;
	return;
    }
    else {
	orig_prim_type = XGL_PRIM_MULTIPOLYLINE;
	render_prim_type = XGL_PRIM_MULTIPOLYLINE;
    }
    saved_ctx_is_3d = (ctx->getObjType() == XGL_3D_CTX);
    
    if (gcache_obj->getUseApplGeom()) {
	appl_pll.bbox = bbox;
	appl_pll.num_pt_lists = n_pls;
	appl_pll.pt_lists = pls;
	display_pll = &(appl_pll);
    }
    else {
	plm.reset(pls[0].pt_type);
	plm.copy_pt_lists(bbox, n_pls, pls);
	display_pll = plm.get_pll();
    }

    if (saved_ctx_is_3d) {
	Xgl_usgn32 num_planes = saveModelClippingState((XglContext3d*)ctx);
	if (num_planes > 0)
	    modelClipMpline((XglContext3d*)ctx);
    }
    
}
