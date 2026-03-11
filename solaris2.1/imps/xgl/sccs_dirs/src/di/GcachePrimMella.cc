/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GcachePrimMella.cc	1.4	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/Gcache.h"
#include "xgli/GcachePrimMella.h"
#include "xgli/Context.h"
#include "xgli/Context3d.h"
#include "xgli/Context2d.h"
#include "xgli/Device.h"
#include "xgli/RasterWin.h"
#include "xgli/ItfMgr2d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/Utils3d.h"
#include "xgli/ConicData3d.h"


					
Xgl_boolean
XglGcachePrimMella::isA(XgliGcachePrimType t)
{
    if (t == XGL_GCACHE_PRIM_MELLA)
	return TRUE;
    else
	return XglGcachePrimFacetList::isA(t);
}

void
XglGcachePrimMella::cache(XglContext* 	ctx,
		          Xgl_ell_list	*ell_list)
{
    XglPrimData		outPrimData;
    Xgl_usgn32		status;
	
    if (ctx->getObjType() != XGL_3D_CTX) {
	// TODO error reporting
	return;
    }

    if (ell_list->type == XGL_MULTIELLARC_AF3D) {
	/*TODO: generate error message:cannot gcache annotation ellipse */

	return;
    }
    orig_prim_type = XGL_PRIM_ELLIPTICAL_ARC;
    
    saved_nurbs_curve_approx 		= ctx->getNurbsCurveApprox();
    saved_nurbs_curve_approx_value	= ctx->getNurbsCurveApproxValue();
    saved_min_tess			= ctx->getMinTessellation();
    saved_max_tess			= ctx->getMaxTessellation();
    saved_arc_fill_style		= ctx->getArcFillStyle();
    
    saved_ctx_is_3d = TRUE;
    
    XglConicData3d data(XGLI_CONIC_ELLIPTICAL_ARC, (void *) ell_list,
			&primData);

    status = XgliUtMellaToPline((XglContext3d*)ctx, ((XglContext3d*)ctx)->getViewGrp(),
				&data, &outPrimData);
    if (status == 0)
	return;
  
    plm.reset(XGL_PT_FLAG_F3D);
    plm.copy_pt_lists(NULL,
		      outPrimData.getApiData()->point_data.num_pt_lists,
		      outPrimData.getApiData()->point_data.pt_lists);
		      
    display_pll = plm.get_pll();
    
    Xgl_usgn32 num_planes = saveModelClippingState((XglContext3d*)ctx);
    
    if (saved_arc_fill_style == XGL_ARC_OPEN) {
	render_prim_type = XGL_PRIM_MULTIPOLYLINE;
	if (num_planes > 0)
	    modelClipMpline((XglContext3d*)ctx);
    }
    else {
	render_prim_type =  XGL_PRIM_MULTI_SIMPLE_POLYGON;
	flm.reset(XGL_FACET_NORMAL);
	flm.copy_facet_lists(1,
			     outPrimData.getApiData()->facet_data.facet_list);
			      
	display_fll = flm.get_fll();
	if (num_planes > 0)
	    modelClipPgon((XglContext3d*)ctx);
    }
    
    XGLI_DELETE_ARRAY(outPrimData.getApiData()->point_data.pt_lists->pts.flag_f3d);
    XGLI_DELETE_ARRAY(outPrimData.getApiData()->point_data.pt_lists);
    
}

void
XglGcachePrimMella::display(XglContext* c)
{
    if ((c->getObjType() == XGL_3D_CTX) && saved_ctx_is_3d) {
	XglContext3d*	ctx = (XglContext3d*) c;

	if (render_prim_type == XGL_PRIM_MULTIPOLYLINE) {
	    ctx->multiPolyline(NULL,
			       display_pll->num_pt_lists,
			       display_pll->pt_lists);
	}
	else if (render_prim_type ==  XGL_PRIM_MULTI_SIMPLE_POLYGON) {
	    ctx->multiSimplePolygon(XGL_FACET_FLAG_SHAPE_CONVEX,
				    display_fll->facet_lists,
				    NULL,
				    display_pll->num_pt_lists,
				    display_pll->pt_lists);
	}
    }
    else {
	//TODO error mismatch
    }
}

Xgl_boolean
XglGcachePrimMella::validate(XglContext* ctx)
{
    if ((ctx->getObjType() == XGL_3D_CTX) && !saved_ctx_is_3d)
	return FALSE;
    
    if ((saved_nurbs_curve_approx	!=	ctx->getNurbsCurveApprox()) ||
	(saved_nurbs_curve_approx_value	!=	ctx->getNurbsCurveApproxValue()) ||
	(saved_min_tess			!=	ctx->getMinTessellation()) ||
	(saved_max_tess			!=	ctx->getMaxTessellation()) ||
	(saved_arc_fill_style		!=	ctx->getArcFillStyle())) {
	return FALSE;
    }
    if (saved_ctx_is_3d &&
	(ctx->getObjType() == XGL_3D_CTX))
    	return (validateModelClippingState((XglContext3d*)ctx));
    else
	return (TRUE);
}



