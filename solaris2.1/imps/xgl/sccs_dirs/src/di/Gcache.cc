/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gcache.cc	1.12	92/10/23 SMI"             

#include "xgli/Gcache.h"
#include "xgli/GcachePrim.h"
#include "xgli/GcachePrimMpline.h"
#include "xgli/GcachePrimMarker.h"
#include "xgli/GcachePrimText.h"
#include "xgli/GcachePrimPgon.h"
#include "xgli/GcachePrimMspg.h"
#include "xgli/GcachePrimTstrip.h"
#include "xgli/GcachePrimNCurve.h"
#include "xgli/GcachePrimNSurf.h"
#include "xgli/GcachePrimMella.h"
#include "xgli/utils.h"

//
// Constructors
//

XglGcache::XglGcache(XglSysState* sys_state) : XglObject(sys_state)
{
    //
    // Initialize objType
    //
    
    objType = XGL_GCACHE;

    //
    // Initialize Attributes with XGL default values
    //

    bypass_model_clip = FALSE;
    do_pgon_decomp = FALSE;
    pgon_type = XGL_POLYGON_COMPLEX;
    show_decomp_edges = FALSE;
    use_orig_pts = FALSE;
    nurbs_curve_mode = XGL_GCACHE_NURBS_DYNAMIC;
    nurbs_surf_mode = XGL_GCACHE_NURBS_DYNAMIC;

    //
    // Initialize Cached data
    //

    gcache_prim = NULL;
}


//
// Destructor
//

XglGcache::~XglGcache()
{
    TRACE("XglGcache::~XglGcache");

    if (gcache_prim)
	XGLI_DELETE(gcache_prim);
}


//
// External Functions: Map to API
//

Xgl_primitive_type
XglGcache::getOrigPrimType() const
{
    if (gcache_prim)
	return (gcache_prim->getOrigPrimType());
    else
	return XGL_PRIM_NONE;
}

Xgl_primitive_type
XglGcache::getDisplayPrimType() const
{
    if (gcache_prim)
	return (gcache_prim->getDisplayPrimType());
    else
	return XGL_PRIM_NONE;
}

Xgl_pt_list_list*
XglGcache::getPtListList() const
{
    if (gcache_prim && gcache_prim->isA(XGL_GCACHE_PRIM_PT_LIST))
	return
	(((XglGcachePrimPtList*)gcache_prim)->getDisplayPtListList());
    else
	return NULL;
}

Xgl_facet_list_list*
XglGcache::getFacetListList() const
{
    if (gcache_prim && gcache_prim->isA(XGL_GCACHE_PRIM_FACET_LIST))
	return
	(((XglGcachePrimFacetList*)gcache_prim)->getDisplayFacetListList());
    else
	return NULL;    
}

void
XglGcache::setUseApplGeom(Xgl_boolean b)
{
    use_orig_pts = b;
}

void
XglGcache::setBypassModelClip(Xgl_boolean b)
{
    bypass_model_clip = b;
}

void
XglGcache::setDoPolygonDecomp(Xgl_boolean b)
{
    do_pgon_decomp = b;
}

void
XglGcache::setShowDecompEdges(Xgl_boolean b)
{
    show_decomp_edges = b;
}

void
XglGcache::setPolygonType(Xgl_polygon_type t)
{
    pgon_type = t;
}

void
XglGcache::setIsEmpty(Xgl_boolean b)
{
    if (b && gcache_prim) {
	gcache_prim->deallocate();
    }
}

void
XglGcache::setCurveGcacheMode(Xgl_gcache_nurbs_mode mode)
{
    nurbs_curve_mode = mode;
}

void
XglGcache::setSurfGcacheMode(Xgl_gcache_nurbs_mode mode)
{
    nurbs_surf_mode = mode;
}

void
XglGcache::cacheMultiEllipticalArc(XglContext*	ctx,
				 Xgl_ell_list*	ell_list)
{
    getGcachePrimOfType(XGL_GCACHE_PRIM_MELLA);
    ((XglGcachePrimMella*)gcache_prim)->cache(ctx,
					      ell_list);
}

void
XglGcache::cacheMultiSimplePolygon(XglContext*		ctx,
				 Xgl_facet_flags	facet_flags,
				 Xgl_facet_list*	facets,
				 Xgl_bbox*		bbox,
				 Xgl_usgn32		num_pls,
				 Xgl_pt_list     	pls[])
{
    getGcachePrimOfType(XGL_GCACHE_PRIM_MSPG);
    ((XglGcachePrimMspg*)gcache_prim)->cache(ctx,
					     facet_flags, facets,
					     bbox,
					     num_pls, pls);
}

    
void
XglGcache::cacheMultiMarker(XglContext*	ctx,
			  Xgl_pt_list*  pl)
{
    getGcachePrimOfType(XGL_GCACHE_PRIM_MARKER);
    ((XglGcachePrimMarker*)gcache_prim)->cache(ctx, pl);
}

    
void
XglGcache::cacheMultiPolyline(XglContext*	ctx,
			    Xgl_bbox*		bbox,
			    Xgl_usgn32		n_pl,
			    Xgl_pt_list* 	pls)
{
    getGcachePrimOfType(XGL_GCACHE_PRIM_MPLINE);
    ((XglGcachePrimMpline*)gcache_prim)->cache(ctx, bbox, n_pl, pls);
}

    

void
XglGcache::cachePolygon(XglContext*		ctx,
		      Xgl_facet_type		facet_type,
		      Xgl_facet*		facet,
		      Xgl_bbox*			bbox,
		      Xgl_usgn32		num_pls,
		      Xgl_pt_list    		pls[])
{
    getGcachePrimOfType(XGL_GCACHE_PRIM_PGON);
    ((XglGcachePrimPgon*)gcache_prim)->cache(ctx, facet_type, facet,
					     bbox, num_pls, pls);
}


void
XglGcache::cacheStrokeText(XglContext*	ctx,
			 void*		str,
			 Xgl_pt_f3d*	spot, 
			 Xgl_pt_f3d	dir[])
{
    getGcachePrimOfType(XGL_GCACHE_PRIM_TEXT);
    ((XglGcachePrimText*)gcache_prim)->cache(ctx, str, spot, dir);
}


void
XglGcache::cacheTriangleStrip(XglContext*	ctx,
			    Xgl_facet_list*	fl,
			    Xgl_pt_list*    	pl)
{
    getGcachePrimOfType(XGL_GCACHE_PRIM_TSTRIP);

    ((XglGcachePrimTstrip*)gcache_prim)->cache(ctx, fl, pl);
}

void
XglGcache::cacheNuBspCurve(XglContext* ctx,
			 Xgl_nu_bspline_curve* curve)
{
    getGcachePrimOfType(XGL_GCACHE_PRIM_NURBS_CURVE);
    ((XglGcachePrimNCurve*)gcache_prim)->cache(ctx, curve);
}

void
XglGcache::cacheNurbsCurve(XglContext* ctx,
                         Xgl_nurbs_curve* curve,
                         Xgl_bounds_f1d* range,
                         Xgl_curve_color_spline* color_spline)
{
    getGcachePrimOfType(XGL_GCACHE_PRIM_NURBS_CURVE);
    ((XglGcachePrimNCurve*)gcache_prim)->cache(ctx, curve, range, color_spline);
}

void
XglGcache::cacheNurbsSurf(XglContext* ctx,
                        Xgl_nurbs_surf* surface,
                        Xgl_trim_loop_list* trimming,
                        Xgl_nurbs_surf_simple_geom* hints,
                        Xgl_surf_color_spline* color_splines,
                        Xgl_surf_data_spline_list* data_splines)
{
    getGcachePrimOfType(XGL_GCACHE_PRIM_NURBS_SURF);
    ((XglGcachePrimNSurf*)gcache_prim)->cache(ctx, surface, trimming, hints, 
						color_splines, data_splines);
}


//
// Internal Functions
//

void
XglGcache::getGcachePrimOfType(XgliGcachePrimType t)
{
    if (gcache_prim && gcache_prim->isA(t))
	return;

    if (gcache_prim)
	XGLI_DELETE(gcache_prim);

    switch (t) {
      case XGL_GCACHE_PRIM_MARKER:
	gcache_prim = new XglGcachePrimMarker(this);
	break;
      case XGL_GCACHE_PRIM_MPLINE:
	gcache_prim = new XglGcachePrimMpline(this);
	break;
      case XGL_GCACHE_PRIM_TEXT:
	gcache_prim = new XglGcachePrimText(this);
	break;
      case XGL_GCACHE_PRIM_NURBS_CURVE:
	gcache_prim = new XglGcachePrimNCurve(this);
	break;
      case XGL_GCACHE_PRIM_NURBS_SURF:
	gcache_prim = new XglGcachePrimNSurf(this);
	break;
      case XGL_GCACHE_PRIM_PGON:
	gcache_prim = new XglGcachePrimPgon(this);
	break;
      case XGL_GCACHE_PRIM_MSPG:
	gcache_prim = new XglGcachePrimMspg(this);
	break;
      case XGL_GCACHE_PRIM_TSTRIP:
	gcache_prim = new XglGcachePrimTstrip(this);
	break;
      case XGL_GCACHE_PRIM_MELLA:
	gcache_prim = new XglGcachePrimMella(this);
	break;

      default:
	fprintf(stderr,"trying to create an unsported gcache type\n");
	gcache_prim = NULL;
	break;

    }
}
