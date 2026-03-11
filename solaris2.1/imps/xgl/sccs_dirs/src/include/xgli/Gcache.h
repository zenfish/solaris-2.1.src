/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_GCACHE_H
#define _XGLI_GCACHE_H

#pragma ident	"@(#)Gcache.h	1.13	92/10/23 SMI"

#include "xgli/Object.h"
#include "xgli/Gcache.h"
#include "xgli/GcachePrim.h"
#include "xgli/GcachePrimPtList.h"
#include "xgli/GcachePrimFacetList.h"

class XglGcachePrim;


class XglGcache : public XglObject {
    friend XglSysState;
  public:

    ////////////////////////////////////
    // External Functions: Map to API //
    ////////////////////////////////////


    //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    /////////////////////
    // Get() functions //
    /////////////////////
    
    Xgl_boolean 		getIsEmpty() const;
    Xgl_boolean 		getUseApplGeom() const;
    Xgl_boolean 		getBypassModelClip() const;
    Xgl_primitive_type 		getOrigPrimType() const;
    Xgl_primitive_type 		getDisplayPrimType() const;
    Xgl_pt_list_list* 		getPtListList() const;
    Xgl_facet_list_list* 	getFacetListList() const;
    Xgl_boolean 		getDoPolygonDecomp() const;
    Xgl_boolean 		getShowDecompEdges() const;
    Xgl_polygon_type 		getPolygonType() const;
    Xgl_gcache_nurbs_mode       getCurveGcacheMode() const;
    Xgl_gcache_nurbs_mode       getSurfGcacheMode() const;

    // internal get function
    XglGcachePrim*		getGcachePrim() const;

    /////////////////////
    // Set() functions //
    /////////////////////
    void			setUseApplGeom(Xgl_boolean);
    void			setBypassModelClip(Xgl_boolean);
    void			setDoPolygonDecomp(Xgl_boolean);
    void			setShowDecompEdges(Xgl_boolean);
    void			setPolygonType(Xgl_polygon_type);
    //
    void			setIsEmpty(Xgl_boolean);
    void			setCurveGcacheMode(Xgl_gcache_nurbs_mode);
    void			setSurfGcacheMode(Xgl_gcache_nurbs_mode);

    //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

    void cacheMultiEllipticalArc(XglContext*       ,
				 Xgl_ell_list* );

    void cacheMultiSimplePolygon(XglContext*         ,
				 Xgl_facet_flags ,
				 Xgl_facet_list* ,
				 Xgl_bbox*       ,
				 Xgl_usgn32      ,
				 Xgl_pt_list     []);
    
    void cacheMultiMarker(XglContext*      ,
			  Xgl_pt_list* );
    
    void cacheMultiPolyline(XglContext*     ,
			    Xgl_bbox*   ,
			    Xgl_usgn32  ,
			    Xgl_pt_list []);
    
    void cache_nu_bspline_curve(XglContext*          ,
                            Xgl_nurbs_curve* );

    void cachePolygon(XglContext*        ,
		      Xgl_facet_type ,
		      Xgl_facet*     ,
		      Xgl_bbox*      ,
		      Xgl_usgn32     ,
		      Xgl_pt_list    []);

    void cacheStrokeText(XglContext*     ,
			 void*       ,
			 Xgl_pt_f3d* , // TODO: can be 2d
			 Xgl_pt_f3d  []);

    void cacheTriangleStrip(XglContext*         ,
			    Xgl_facet_list* ,
			    Xgl_pt_list*    );

    void cacheNuBspCurve(XglContext*,
			 Xgl_nu_bspline_curve*);

    void cacheNurbsCurve(XglContext*,
			 Xgl_nurbs_curve*,
                         Xgl_bounds_f1d*,
                         Xgl_curve_color_spline*);

    void cacheNurbsSurf(XglContext*,
			Xgl_nurbs_surf*,
                        Xgl_trim_loop_list*,
                        Xgl_nurbs_surf_simple_geom*,
                        Xgl_surf_color_spline*,
                        Xgl_surf_data_spline_list*);

  private:
    //
    // Attributes
    //

    Xgl_boolean		use_orig_pts;	    /* If TRUE, try to used original
					     * geometry; application will keep
					     * it allocated.
					     */
    Xgl_boolean		bypass_model_clip;  /* If TRUE, don't do model clipping
					     * on already model-clipped gcached
					     * geometry.
					     */
					     
    Xgl_boolean		do_pgon_decomp;	    /* If TRUE do pgon decomp. */
    Xgl_boolean		show_decomp_edges;  /* If TRUE edges of
					       decomposed pgon
					     */
    Xgl_polygon_type	pgon_type;	    /* type of pgon--helps decomp */

    Xgl_gcache_nurbs_mode  nurbs_curve_mode; /* nurbs curve gcache mode */

    Xgl_gcache_nurbs_mode  nurbs_surf_mode;  /* nurbs surface gcache mode */

    //
    // Cached Data
    //

    XglGcachePrim*	gcache_prim;
    
    //
    // Internal Functions
    //
    // The creation of a Gcache can be done only by the
    // friend XglSysState
    XglGcache(XglSysState*);

    // The destruction can be done only by the object itself
    //     see XglObject::destroy()
    virtual ~XglGcache();

    void    getGcachePrimOfType(XgliGcachePrimType);
};


//
// External Functions: Map to API
//

inline Xgl_boolean XglGcache::getIsEmpty() const
{
    return (gcache_prim == NULL);
}

inline Xgl_boolean XglGcache::getUseApplGeom() const
{
    return (use_orig_pts);
}

inline Xgl_boolean XglGcache::getBypassModelClip() const
{
    return bypass_model_clip;
}

inline Xgl_boolean XglGcache::getDoPolygonDecomp() const
{
    return do_pgon_decomp;
}

inline Xgl_boolean XglGcache::getShowDecompEdges() const
{
    return show_decomp_edges;
}

inline Xgl_polygon_type XglGcache::getPolygonType() const
{
    return pgon_type;
}

inline Xgl_gcache_nurbs_mode XglGcache::getCurveGcacheMode() const
{
    return nurbs_curve_mode;
}

inline Xgl_gcache_nurbs_mode XglGcache::getSurfGcacheMode() const
{
    return nurbs_surf_mode;
}


//
// Internal Functions
//

inline XglGcachePrim* XglGcache::getGcachePrim() const
{
    return gcache_prim;
}

#endif  /* _XGLI_GCACHE_H */
