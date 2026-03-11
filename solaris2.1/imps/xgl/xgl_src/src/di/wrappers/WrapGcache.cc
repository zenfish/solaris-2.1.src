/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)WrapGcache.cc	1.13	92/10/23 SMI"	/* SOURCE	*/


#include <stdarg.h>

#include <xgl/xgl.h>
#include "xgli/Gcache.h"
#include "xgli/SysState.h"

//
// Gcache primitives
//

void xgl_gcache_multi_elliptical_arc(Xgl_gcache    gcache,
                                     Xgl_ctx       ctx,
                                     Xgl_ell_list* ell_list)
{
    XglSysState*        sysState;
    
    if (!gcache) {
	TRACE("Gcache is NULL");

	XGLI_DI_ERROR((XglSysState *)NULL, "di-231", XGL_GCACHE, 
		      NULL, NULL);
	return;
    }

    // set current operator in System State
    sysState = ((XglObject*) ctx)->getSysState();
    sysState->setCurOp(XGL_OP_XGL_GCACHE_MULTI_ELLIPTICAL_ARC);
    
    ((XglGcache*)gcache)->cacheMultiEllipticalArc((XglContext*)ctx,
						  ell_list);
}

void xgl_gcache_multi_simple_polygon(Xgl_gcache      gcache,
                                     Xgl_ctx         ctx,
                                     Xgl_facet_flags flags,
                                     Xgl_facet_list* facets,
                                     Xgl_bbox*       bbox,
                                     Xgl_usgn32      num_pls,
                                     Xgl_pt_list     pls[])
{
    XglSysState*        sysState;
    
    if (!gcache) {
	TRACE("Gcache is NULL");

	XGLI_DI_ERROR((XglSysState *)NULL, "di-231", XGL_GCACHE, 
		      NULL, NULL);
	return;
    }

    // set current operator in System State
    sysState = ((XglObject*) ctx)->getSysState();
    sysState->setCurOp(XGL_OP_XGL_GCACHE_MULTI_SIMPLE_POLYGON);
    
    ((XglGcache*)gcache)->cacheMultiSimplePolygon((XglContext*)ctx,
						  flags, facets,
						  bbox,
						  num_pls, pls);

}

void
xgl_gcache_multimarker(Xgl_gcache   gcache,
		       Xgl_ctx      ctx,
		       Xgl_pt_list* pl)
{
    XglSysState*        sysState;
    
    if (!gcache) {
	TRACE("Gcache is NULL");

	XGLI_DI_ERROR((XglSysState *)NULL, "di-231", XGL_GCACHE, 
		      NULL, NULL);
	return;
    }

    // set current operator in System State
    sysState = ((XglObject*) ctx)->getSysState();
    sysState->setCurOp(XGL_OP_XGL_GCACHE_MULTIMARKER);
    
    ((XglGcache*)gcache)->cacheMultiMarker((XglContext*)ctx, pl);
}

void
xgl_gcache_multipolyline(Xgl_gcache  gcache,
			 Xgl_ctx     ctx,
			 Xgl_bbox*   bbox,
			 Xgl_usgn32  n_pls,
			 Xgl_pt_list pls[])
{
    XglSysState*        sysState;
    
    if (!gcache) {
	TRACE("Gcache is NULL");

	XGLI_DI_ERROR((XglSysState *)NULL, "di-231", XGL_GCACHE, 
		      NULL, NULL);
	return;
    }

    // set current operator in System State
    sysState = ((XglObject*) ctx)->getSysState();
    sysState->setCurOp(XGL_OP_XGL_GCACHE_MULTIPOLYLINE);
    
    ((XglGcache*)gcache)->cacheMultiPolyline((XglContext*)ctx,
					     bbox, n_pls, pls);
}

void xgl_gcache_nu_bspline_curve(Xgl_gcache gcache,
                                 Xgl_ctx    ctx,
                                 Xgl_nu_bspline_curve* curve)
{
    XglSysState*        sysState;
   
    if (!gcache) {
        TRACE("Gcache is NULL");
 
        XGLI_DI_ERROR((XglSysState *)NULL, "di-231", XGL_GCACHE,
                      NULL, NULL);
        return;
    }
 
    // set current operator in System State
    sysState = ((XglObject*) ctx)->getSysState();
    sysState->setCurOp(XGL_OP_XGL_GCACHE_NU_BSPLINE_CURVE);
    
    ((XglGcache*)gcache)->cacheNuBspCurve((XglContext*)ctx, curve);
    
}

void xgl_gcache_nurbs_curve(Xgl_gcache gcache,
			    Xgl_ctx ctx, 
			    Xgl_nurbs_curve* curve,
                            Xgl_bounds_f1d* range,
                            Xgl_curve_color_spline* color_spline)
{
    XglSysState*        sysState;
   
    if (!gcache) {
        TRACE("Gcache is NULL");
 
        XGLI_DI_ERROR((XglSysState *)NULL, "di-231", XGL_GCACHE,
                      NULL, NULL);
        return;
    }
 
    // set current operator in System State
    sysState = ((XglObject*) ctx)->getSysState();
    sysState->setCurOp(XGL_OP_XGL_GCACHE_NURBS_CURVE);
    
    ((XglGcache*)gcache)->cacheNurbsCurve((XglContext*)ctx, curve, range, 
						color_spline);
}

void xgl_gcache_nurbs_surface(Xgl_gcache gcache,
			      Xgl_ctx ctx, 
			      Xgl_nurbs_surf* surface,
                              Xgl_trim_loop_list* trimming,
                              Xgl_nurbs_surf_simple_geom* hints,
                              Xgl_surf_color_spline* color_spline,
                              Xgl_surf_data_spline_list* data_splines)
{
    XglSysState*        sysState;
   
    if (!gcache) {
        TRACE("Gcache is NULL");
 
        XGLI_DI_ERROR((XglSysState *)NULL, "di-231", XGL_GCACHE,
                      NULL, NULL);
        return;
    }
 
    // set current operator in System State
    sysState = ((XglObject*) ctx)->getSysState();
    sysState->setCurOp(XGL_OP_XGL_GCACHE_NURBS_SURFACE);
    
    ((XglGcache*)gcache)->cacheNurbsSurf((XglContext*)ctx, surface, trimming, 
					hints, color_spline, data_splines);
			
}

void xgl_gcache_polygon(Xgl_gcache     gcache,
                        Xgl_ctx        ctx,
                        Xgl_facet_type facet_type,
                        Xgl_facet*     facet,
                        Xgl_bbox*      bbox,
                        Xgl_usgn32     num_pls,
                        Xgl_pt_list    pls[])
{
    XglSysState*        sysState;
    
    if (!gcache) {
	TRACE("Gcache is NULL");

	XGLI_DI_ERROR((XglSysState *)NULL, "di-231", XGL_GCACHE, 
		      NULL, NULL);
	return;
    }

    // set current operator in System State
    sysState = ((XglObject*) ctx)->getSysState();
    sysState->setCurOp(XGL_OP_XGL_GCACHE_POLYGON);
    
    ((XglGcache*)gcache)->cachePolygon((XglContext*)ctx,
				       facet_type, facet, bbox,
				       num_pls, pls);
}

void xgl_gcache_stroke_text(Xgl_gcache  gcache,
                            Xgl_ctx     ctx,
                            void*       str,
                            void*       spot,
                            void*       dir)
{
    XglSysState*        sysState;
    
    if (!gcache) {
	TRACE("Gcache is NULL");

	XGLI_DI_ERROR((XglSysState *)NULL, "di-231", XGL_GCACHE, 
		      NULL, NULL);
	return;
    }

    // set current operator in System State
    sysState = ((XglObject*) ctx)->getSysState();
    sysState->setCurOp(XGL_OP_XGL_GCACHE_STROKE_TEXT);
    
    ((XglGcache*)gcache)->cacheStrokeText((XglContext*)ctx,
					  str, (Xgl_pt_f3d*) spot, 
					       (Xgl_pt_f3d*) dir);
}

void xgl_gcache_triangle_strip(Xgl_gcache      gcache,
                               Xgl_ctx         ctx,
                               Xgl_facet_list* fl,
                               Xgl_pt_list*    pl)
{
    XglSysState*        sysState;
    
    if (!gcache) {
	TRACE("Gcache is NULL");

	XGLI_DI_ERROR((XglSysState *)NULL, "di-231", XGL_GCACHE, 
		      NULL, NULL);
	return;
    }

    // set current operator in System State
    sysState = ((XglObject*) ctx)->getSysState();
    sysState->setCurOp(XGL_OP_XGL_GCACHE_TRIANGLE_STRIP);
    
    ((XglGcache*)gcache)->cacheTriangleStrip((XglContext*)ctx,
					     fl, pl);
}


// Dummy functions.

void   xgl_gcache_annotation_text (Xgl_gcache, Xgl_ctx, void*, 
				       void* /* Xgl_pt_f2d or Xgl_pt_f3d */,
				       void* /* Xgl_pt_f2d or Xgl_pt_f3d */)
{}

void   xgl_gcache_multiarc (Xgl_gcache, Xgl_ctx, 
				Xgl_arc_list*)
{}

void   xgl_gcache_multicircle (Xgl_gcache, Xgl_ctx, Xgl_circle_list*)
{}

void   xgl_gcache_multirectangle (Xgl_gcache, Xgl_ctx,
				      Xgl_rect_list*)
{}

void   xgl_gcache_quadrilateral_mesh (Xgl_gcache, Xgl_ctx, 
					  Xgl_usgn32, Xgl_usgn32,
					  Xgl_facet_list*, Xgl_pt_list*)
{}

void   xgl_gcache_triangle_list (Xgl_gcache, Xgl_ctx, 
				     Xgl_facet_list*, Xgl_pt_list*,
				     Xgl_tlist_flags)
{}

void   xgl_gcache_image (Xgl_gcache, Xgl_ctx, 
			     void* /* Xgl_pt_f2d or Xgl_pt_f3d */,
			     Xgl_bounds_i2d*, Xgl_ras)
{}


//
// XglGcache* gcache will be assumed
//    1) non-null
//    2) of type XglGcache
//
// (responsibility of the caller)

void xgli_gcache_set(XglGcache* gcache, va_list* vlist)
{
    Xgl_attribute	att_type;
    Xgl_usgn32		attr_val_num = 1;

    while (att_type = va_arg(*vlist, Xgl_attribute)) {
	switch(att_type) {
	    case XGL_OBJ_APPLICATION_DATA:
                gcache->setApplicationData(va_arg(*vlist, void*));
                break;
	    case XGL_GCACHE_IS_EMPTY:
		gcache->setIsEmpty(va_arg(*vlist, Xgl_boolean));
	    break;
	    
	    case XGL_GCACHE_USE_APPL_GEOM:
		gcache->setUseApplGeom(va_arg(*vlist, Xgl_boolean));
	    break;
	    
	    case XGL_GCACHE_BYPASS_MODEL_CLIP:
		gcache->setBypassModelClip(va_arg(*vlist,
							   Xgl_boolean));
	    break;
	    
	    case XGL_GCACHE_DO_POLYGON_DECOMP:
		gcache->setDoPolygonDecomp(va_arg(*vlist, Xgl_boolean));
	    break;
	
	    case XGL_GCACHE_SHOW_DECOMP_EDGES:
		gcache->setShowDecompEdges(va_arg(*vlist, Xgl_boolean));
	    break;
	
	    case XGL_GCACHE_POLYGON_TYPE:
		gcache->setPolygonType(va_arg(*vlist, Xgl_polygon_type));
	    break;
		
	    case XGL_GCACHE_NURBS_CURVE_MODE:
		gcache->setCurveGcacheMode(va_arg(*vlist, Xgl_gcache_nurbs_mode));
	    break;

	    case XGL_GCACHE_NURBS_SURF_MODE:
		gcache->setSurfGcacheMode(va_arg(*vlist, Xgl_gcache_nurbs_mode));
	    break;

            default:
		{
		    XglSysState*        sysState;
 
		    sysState = gcache->getSysState();
		    if (sysState->getErrorDetection()) {
			char buf[20];
			XGLI_ERR_INT_TO_STR(buf, attr_val_num);
			XGLI_DI_ERROR(sysState, "di-126", XGL_GCACHE,
				buf, NULL);
		    }
		}
		break;
	}
	attr_val_num += 2;
    }
}


void xgli_gcache_get(XglGcache* gcache, Xgl_attribute attr, void* val)
{
    switch(attr) {
        case XGL_OBJ_TYPE:
            *(Xgl_obj_type*) val = gcache->getObjType();
            break;
        case XGL_OBJ_APPLICATION_DATA:
            *(void**) val = gcache->getApplicationData();
            break;
        case XGL_OBJ_SYS_STATE:
            *(XglSysState**) val = gcache->getSysState();
            break;
	case XGL_GCACHE_IS_EMPTY:
	    *(Xgl_boolean *)(val) = gcache->getIsEmpty();  
	break;
		
	case XGL_GCACHE_USE_APPL_GEOM:
	    *(Xgl_boolean *)(val) = gcache->getUseApplGeom(); 
	break;
	
	case XGL_GCACHE_BYPASS_MODEL_CLIP:
	    *(Xgl_boolean *)(val) = gcache->getBypassModelClip(); 
	break;
	
	case XGL_GCACHE_ORIG_PRIM_TYPE:
	    *(Xgl_primitive_type *)(val) = gcache->getOrigPrimType(); 
	break;
	
	case XGL_GCACHE_DISPLAY_PRIM_TYPE:
	    *(Xgl_primitive_type *)(val) = gcache->getDisplayPrimType(); 
	break;
	
	case XGL_GCACHE_PT_LIST_LIST:
	    *(Xgl_pt_list_list **)(val) = gcache->getPtListList(); 
	break;
	
	case XGL_GCACHE_FACET_LIST_LIST:
	    *(Xgl_facet_list_list **)(val) = gcache->getFacetListList();
	break;
	
	case XGL_GCACHE_DO_POLYGON_DECOMP:
	    *(Xgl_boolean *)(val) = gcache->getDoPolygonDecomp(); 
	break;
	
	case XGL_GCACHE_SHOW_DECOMP_EDGES:
	    *(Xgl_boolean *)(val) = gcache->getShowDecompEdges(); 
	break;
	
	case XGL_GCACHE_POLYGON_TYPE:
	    *(Xgl_polygon_type *)(val) = gcache->getPolygonType(); 
	break;

	case XGL_GCACHE_NURBS_CURVE_MODE:
	    *(Xgl_gcache_nurbs_mode *)(val) = gcache->getCurveGcacheMode(); 
	break;

	case XGL_GCACHE_NURBS_SURF_MODE:
	    *(Xgl_gcache_nurbs_mode *)(val) = gcache->getSurfGcacheMode(); 
	break;

        default:
            {   
                XglSysState*        sysState;

                sysState = gcache->getSysState();
                if (sysState->getErrorDetection()) {
                    XGLI_DI_ERROR(sysState, "di-126", XGL_GCACHE, NULL, NULL);
                }
            }    
            break;
    }
}    
