/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GcachePrimNSurf.cc	1.3	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/Gcache.h"
#include "xgli/GcachePrimNSurf.h"
#include "xgli/Context2d.h"
#include "xgli/Context3d.h"
#include "xgli/Device.h"
#include "xgli/RasterWin.h"
#include "xgli/ItfMgr2d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/SysState.h"
#include "xgli/GlobalState.h" 

Xgl_boolean
XglGcachePrimNSurf::isA(XgliGcachePrimType t)
{
    if (t == XGL_GCACHE_PRIM_NURBS_SURF)
        return TRUE;
    else
        return FALSE;
}

Xgl_boolean
XglGcachePrimNSurf::isLight(XglContext3d* ctx)
{
    Xgl_usgn32 lightnum;
    if((lightnum = ctx->getLightNum()) == 0)
                return FALSE;
    else {
        Xgl_boolean *lightswitch;
        lightswitch = new Xgl_boolean[lightnum];
        ((XglContext3d*)ctx)->getLightSwitches(lightswitch);
        for(Xgl_usgn32 i = 0; i < lightnum; i++)
            if(lightswitch[i] != FALSE) {
                delete lightswitch;
                return TRUE;
            }
        delete lightswitch;
        return FALSE;
    }
}

Xgl_boolean
XglGcachePrimNSurf::validate(XglContext* ctx)
{
    if (cache_mode == XGL_GCACHE_NURBS_STATIC) {
        if (saved_ctx_is_3d && (ctx->getObjType() == XGL_3D_CTX))
            return (validateModelClippingState((XglContext3d*)ctx) && 
		   (approx_type == ctx->getNurbsSurfApprox()) &&
            	   (approx_val_u == ctx->getNurbsSurfApproxValueU()) &&  
            	   (approx_val_v == ctx->getNurbsSurfApproxValueV()) &&  
            	   (param_style == ctx->getNurbsSurfParamStyle()) &&  
            	   (iso_placement == ctx->getNurbsSurfIsoCurvePlacement()) &&  
            	   (iso_u_num == ctx->getNurbsSurfIsoCurveUNum()) &&  
            	   (iso_v_num == ctx->getNurbsSurfIsoCurveUNum()) &&  
            	   (min_tess == ctx->getMinTessellation()) &&
            	   (max_tess == ctx->getMaxTessellation()) &&
		   (do_lighting == isLight((XglContext3d*)ctx)));
	else ;// TODO: error processing
    }
    else return TRUE;
}

void
XglGcachePrimNSurf::cache(XglContext* ctx, 
                  Xgl_nurbs_surf* surface,
                  Xgl_trim_loop_list* trimming,
                  Xgl_nurbs_surf_simple_geom* hints,
                  Xgl_surf_color_spline* color_spline,
                  Xgl_surf_data_spline_list* data_splines)
{

    orig_prim_type = XGL_PRIM_NURBS_SURFACE;
    render_prim_type = XGL_PRIM_NURBS_SURFACE;

    saved_ctx_is_3d = (ctx->getObjType() == XGL_3D_CTX);
    if (saved_ctx_is_3d)
        saveModelClippingState((XglContext3d*)ctx);
    cache_mode = gcache_obj->getSurfGcacheMode();
    if(cache_mode == XGL_GCACHE_NURBS_STATIC) {
        approx_type = ctx->getNurbsSurfApprox();
        approx_val_u = ctx->getNurbsSurfApproxValueU();
        approx_val_v = ctx->getNurbsSurfApproxValueV();
        param_style = ctx->getNurbsSurfParamStyle();
        iso_placement = ctx->getNurbsSurfIsoCurvePlacement();
        iso_u_num = ctx->getNurbsSurfIsoCurveUNum();
        iso_v_num = ctx->getNurbsSurfIsoCurveVNum();
        min_tess = ctx->getMinTessellation();
        max_tess = ctx->getMaxTessellation();
        do_lighting = isLight((XglContext3d*)ctx);
    }

    // call swp to get void point to the cache object
    XglNurbsSurfData sd(surface, trimming, hints, color_spline, data_splines);

    cache_data = gcache_obj->getSysState()->getGlobalState()->createNurbsSurfGcache((XglContext3d*)ctx, ((XglContext3d*)ctx)->getViewGrp(), cache_mode, &sd);
}

void
XglGcachePrimNSurf::display(XglContext* c)
{
    Xgl_boolean do_retained;

    do_retained = ((c->getDevice()->getObjType() == XGL_WIN_RAS) &&
                   (((XglRasterWin*)c->getDevice())->getDoRetained()));

    if ((c->getObjType() == XGL_3D_CTX) && saved_ctx_is_3d) {
        XglContext3d*   ctx = (XglContext3d*) c;

	ctx->getItfMgr()->li1NurbsSurf(NULL, cache_data, FALSE, do_retained);
    }
    else {
	// TODO: error mismatch
    }
}

void
XglGcachePrimNSurf::deallocate()
{
    gcache_obj->getSysState()->getGlobalState()->destroyNurbsSurfGcache(cache_data);
    cache_data = NULL;
}
