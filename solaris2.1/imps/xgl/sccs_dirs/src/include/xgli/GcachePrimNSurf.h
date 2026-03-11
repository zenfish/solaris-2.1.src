/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_GCACHEPRIMNSURF_H
#define _XGLI_GCACHEPRIMNSURF_H

#pragma	ident	"@(#)GcachePrimNSurf.h	1.2	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/GcachePrim.h"
#include "xgli/PrimData.h"

class XglContext3d;

class XglGcachePrimNSurf : public XglGcachePrim {

  protected:
    Xgl_gcache_nurbs_mode 	cache_mode;
    Xgl_surf_approx	  	approx_type;
    float		  	approx_val_u;
    float		  	approx_val_v;
    Xgl_nurbs_surf_param_style 	param_style;
    Xgl_iso_curve_placement 	iso_placement;
    Xgl_usgn32		  	iso_u_num;
    Xgl_usgn32		  	iso_v_num;
    Xgl_usgn32		  	min_tess;
    Xgl_usgn32		  	max_tess;
    Xgl_boolean		  	do_lighting;

    void*			cache_data;
    
  public:
    XglGcachePrimNSurf(XglGcache* gc) : XglGcachePrim(gc) {cache_data = NULL;};
    ~XglGcachePrimNSurf() { deallocate(); };
    
    void    cache(XglContext* ctx,
                  Xgl_nurbs_surf* surface,
                  Xgl_trim_loop_list* trimming,
                  Xgl_nurbs_surf_simple_geom* hints,
                  Xgl_surf_color_spline* color_splines,
                  Xgl_surf_data_spline_list* data_splines);

    virtual void	display(XglContext*);
    virtual Xgl_boolean	validate(XglContext*);
    virtual void	deallocate();
    
    // returns true if the object is this type or derived from it
    virtual Xgl_boolean	isA(XgliGcachePrimType);

  private:
    Xgl_boolean isLight(XglContext3d*);
};

#endif  /* _XGLI_GCACHEPRIMNSURF_H */
