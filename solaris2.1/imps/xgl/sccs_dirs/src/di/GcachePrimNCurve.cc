/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GcachePrimNCurve.cc	1.2	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/Gcache.h"
#include "xgli/GcachePrimNCurve.h"
#include "xgli/Context2d.h"
#include "xgli/Context3d.h"
#include "xgli/Device.h"
#include "xgli/RasterWin.h"
#include "xgli/ItfMgr2d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/SysState.h"
#include "xgli/GlobalState.h"

Xgl_boolean
XglGcachePrimNCurve::isA(XgliGcachePrimType t)
{
    if (t == XGL_GCACHE_PRIM_NURBS_CURVE)
        return TRUE;
    else
        return FALSE;
}

Xgl_boolean
XglGcachePrimNCurve::validate(XglContext* ctx)
{
    if (cache_mode == XGL_GCACHE_NURBS_STATIC) {
        if (saved_ctx_is_3d && (ctx->getObjType() == XGL_3D_CTX))
            return (validateModelClippingState((XglContext3d*)ctx) && 
		   (approx_type == ctx->getNurbsCurveApprox()) &&
            	   (approx_val == ctx->getNurbsCurveApproxValue()) &&  
            	   (min_tess == ctx->getMinTessellation()) &&
            	   (max_tess == ctx->getMaxTessellation()));
        else
            return ((approx_type == ctx->getNurbsCurveApprox()) &&
            	    (approx_val == ctx->getNurbsCurveApproxValue()) &&  
            	    (min_tess == ctx->getMinTessellation()) &&
            	    (max_tess == ctx->getMaxTessellation()));
    }
    else return TRUE;
}

void
XglGcachePrimNCurve::cache(XglContext* ctx, 
                         Xgl_nurbs_curve* curve,
                         Xgl_bounds_f1d* range,
                         Xgl_curve_color_spline* color_spline)
{

    orig_prim_type = XGL_PRIM_NURBS_CURVE;
    render_prim_type = XGL_PRIM_NURBS_CURVE;

    saved_ctx_is_3d = (ctx->getObjType() == XGL_3D_CTX);
    if (saved_ctx_is_3d)
        saveModelClippingState((XglContext3d*)ctx);
    cache_mode = gcache_obj->getCurveGcacheMode();
    if(cache_mode == XGL_GCACHE_NURBS_STATIC) {
        approx_type = ctx->getNurbsCurveApprox();
        approx_val = ctx->getNurbsCurveApproxValue();
        min_tess = ctx->getMinTessellation();
        max_tess = ctx->getMaxTessellation();
    }

    // call swp to get void point to the cache object
    Xgl_curve_color_spline* cs;
    if(saved_ctx_is_3d)
	cs = color_spline;
    else
	cs = NULL;
    XglNurbsCurveData cd(curve, range, cs);

    if(saved_ctx_is_3d)
        cache_data = gcache_obj->getSysState()->getGlobalState()->createNurbsCurveGcache(ctx, ((XglContext3d*)ctx)->getViewGrp(), cache_mode, &cd);
    else
        cache_data = gcache_obj->getSysState()->getGlobalState()->createNurbsCurveGcache(ctx, ((XglContext2d*)ctx)->getViewGrp(), cache_mode, &cd);
}

void
XglGcachePrimNCurve::cache(XglContext* ctx, Xgl_nu_bspline_curve* curve)
{
 
    orig_prim_type = XGL_PRIM_NURBS_CURVE;
    render_prim_type = XGL_PRIM_NURBS_CURVE;
 
    saved_ctx_is_3d = (ctx->getObjType() == XGL_3D_CTX);
    if (saved_ctx_is_3d)
        saveModelClippingState((XglContext3d*)ctx);
    cache_mode = gcache_obj->getCurveGcacheMode();
    if(cache_mode == XGL_GCACHE_NURBS_STATIC) {
        approx_type = ctx->getNurbsCurveApprox();
        approx_val = ctx->getNurbsCurveApproxValue();
        min_tess = ctx->getMinTessellation();
        max_tess = ctx->getMaxTessellation();
    }
 
    Xgl_nurbs_curve nurbs_curve;

    nurbs_curve.order = curve->order;
    nurbs_curve.num_knots = curve->num_knots;
    nurbs_curve.knot_vector = curve->knot_vector;
    nurbs_curve.ctrl_pts = curve->ctrl_pts;

    XglNurbsCurveData cd(&nurbs_curve, &(curve->range), NULL);

    // call swp to get void point to the cache object
    if(saved_ctx_is_3d)
        cache_data = gcache_obj->getSysState()->getGlobalState()->createNurbsCurveGcache(ctx, ((XglContext3d*)ctx)->getViewGrp(), cache_mode, &cd);
    else
        cache_data = gcache_obj->getSysState()->getGlobalState()->createNurbsCurveGcache(ctx, ((XglContext2d*)ctx)->getViewGrp(), cache_mode, &cd);
}

void
XglGcachePrimNCurve::display(XglContext* c)
{
    Xgl_boolean do_retained;

    do_retained = ((c->getDevice()->getObjType() == XGL_WIN_RAS) &&
                   (((XglRasterWin*)c->getDevice())->getDoRetained()));

    if ((c->getObjType() == XGL_3D_CTX) && saved_ctx_is_3d) {
        XglContext3d*   ctx = (XglContext3d*) c;

	ctx->getItfMgr()->li1NurbsCurve(NULL, cache_data, FALSE, do_retained);
    }
    else if ((c->getObjType() == XGL_2D_CTX) && !saved_ctx_is_3d) {
        XglContext2d*   ctx = (XglContext2d*) c;

	ctx->getItfMgr()->li1NurbsCurve(NULL, cache_data, FALSE, do_retained);
    }
    else {
	// TODO: error mismatch
    }
}

void
XglGcachePrimNCurve::deallocate()
{
    gcache_obj->getSysState()->getGlobalState()->destroyNurbsCurveGcache(cache_data);
    cache_data = NULL;
}
