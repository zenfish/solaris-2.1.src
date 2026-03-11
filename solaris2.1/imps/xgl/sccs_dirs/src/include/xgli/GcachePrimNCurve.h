/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_GCACHEPRIMNCURVE_H
#define _XGLI_GCACHEPRIMNCURVE_H

#pragma	ident	"@(#)GcachePrimNCurve.h	1.2	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/GcachePrim.h"
#include "xgli/PlManager.h"
#include "xgli/PrimData.h"

class XglContext3d;

class XglGcachePrimNCurve : public XglGcachePrim {

  protected:
    Xgl_gcache_nurbs_mode cache_mode;
    Xgl_curve_approx	  approx_type;
    float		  approx_val;
    Xgl_usgn32		  min_tess;
    Xgl_usgn32		  max_tess;

    void*		  cache_data;
    
  public:
    XglGcachePrimNCurve(XglGcache* gc) : XglGcachePrim(gc) {cache_data = NULL;};
    ~XglGcachePrimNCurve() { deallocate(); };
    
    void    cache(XglContext* ctx,
                         Xgl_nurbs_curve* curve,
                         Xgl_bounds_f1d* range,
                         Xgl_curve_color_spline* color_spline);

    void    cache(XglContext* ctx, Xgl_nu_bspline_curve* curve);

    virtual void	display(XglContext*);
    virtual Xgl_boolean	validate(XglContext*);
    virtual void	deallocate();
    
    // returns true if the object is this type or derived from it
    virtual Xgl_boolean	isA(XgliGcachePrimType);
};

#endif  /* _XGLI_GCACHEPRIMNCURVE_H */
